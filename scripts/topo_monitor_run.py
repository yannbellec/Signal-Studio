#!/usr/bin/env python3
"""TOPO MONITOR — DATA (epochs/features) or MODEL (EEGNet spatial weights) topomap."""
from __future__ import annotations

import json
import sys
import traceback
from pathlib import Path

import numpy as np

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

from eegnet_torch import build_model, pick_device  # noqa: E402


def _write_result(work_dir: Path, payload: dict) -> None:
    (work_dir / "result.json").write_text(json.dumps(payload, ensure_ascii=False, indent=2), encoding="utf-8")


def _load_meta(work_dir: Path) -> dict:
    return json.loads((work_dir / "meta.json").read_text(encoding="utf-8"))


def _load_manifest(path: Path) -> dict:
    return json.loads(path.read_text(encoding="utf-8"))


def _ch_positions_from_info(ch_names: list[str]):
    import mne

    montage = mne.channels.make_standard_montage("standard_1020")
    pos = []
    for name in ch_names:
        try:
            loc = montage.get_positions()["ch_pos"][name]
            pos.append((float(loc[0]), float(loc[1])))
        except Exception:
            pos.append((0.0, 0.0))
    return pos


def _values_from_data_manifest(man: dict) -> tuple[list[str], np.ndarray]:
    kind = man.get("kind", "")
    if kind == "tensor3d" and "X" in man:
        X = np.load(man["X"])
        if X.ndim == 3:
            vals = np.mean(X, axis=(0, 2))
            n_ch = int(X.shape[1])
            ch_names = [f"Ch{i+1}" for i in range(n_ch)]
            return ch_names, vals.astype(np.float64)
    if kind == "data_matrix" and "X" in man:
        X = np.load(man["X"])
        if X.ndim == 2:
            if man.get("feature_type") == "bandpower":
                n_ch = int(man.get("n_channels", max(1, X.shape[1] // 5)))
                band = max(1, X.shape[1] // n_ch)
                vals = np.mean(X.reshape(X.shape[0], n_ch, band), axis=(0, 2))
                ch_names = [f"Ch{i+1}" for i in range(n_ch)]
                return ch_names, vals.astype(np.float64)
            vals = np.mean(X, axis=0)
            ch_names = [f"Ch{i+1}" for i in range(len(vals))]
            return ch_names, vals.astype(np.float64)
    if kind in ("split", "scaled_split"):
        key = "X_train"
        X = np.load(man[key])
        if X.ndim == 3:
            vals = np.mean(X, axis=(0, 2))
            n_ch = X.shape[1]
            ch_names = [f"Ch{i+1}" for i in range(n_ch)]
            return ch_names, vals.astype(np.float64)
        vals = np.mean(X, axis=0)
        ch_names = [f"Ch{i+1}" for i in range(len(vals))]
        return ch_names, vals.astype(np.float64)
    raise ValueError(f"Unsupported DATA manifest kind: {kind}")


def _values_from_epochs_dir(epochs_dir: Path) -> tuple[list[str], np.ndarray]:
    from reject_common import load_epochs_bundle

    epochs = load_epochs_bundle(epochs_dir)
    data = epochs.get_data(copy=True)
    vals = np.mean(data, axis=(0, 2)) * 1e6
    return list(epochs.ch_names), vals.astype(np.float64)


def _spatial_weights_vector(model) -> np.ndarray:
    conv = model.block2[0]
    w = conv.weight.detach().cpu().numpy()
    if w.ndim == 4:
        w = np.abs(w[:, 0, :, 0])
        if w.shape[0] > 1:
            return np.linalg.norm(w, axis=0)
        return w[0]
    return np.abs(w).reshape(-1)


def _load_eegnet_from_manifest(man: dict):
    import torch

    ckpt_path = man.get("model") or man.get("trained_model")
    spec_path = man.get("model_spec")
    if ckpt_path and Path(ckpt_path).exists():
        ckpt = torch.load(ckpt_path, map_location="cpu", weights_only=False)
        spec = ckpt.get("spec", {})
        model = build_model(
            int(spec["n_channels"]),
            int(spec["n_times"]),
            int(spec.get("n_classes", 2)),
            F1=int(spec.get("F1", 8)),
            D=int(spec.get("D", 2)),
            dropout=float(spec.get("dropout", 0.5)),
        )
        model.load_state_dict(ckpt["state_dict"])
        return model, int(spec["n_channels"])
    if spec_path and Path(spec_path).exists():
        spec = json.loads(Path(spec_path).read_text(encoding="utf-8"))
        model = build_model(
            int(spec["n_channels"]),
            int(spec["n_times"]),
            int(spec.get("n_classes", 2)),
            F1=int(spec.get("F1", 8)),
            D=int(spec.get("D", 2)),
            dropout=float(spec.get("dropout", 0.5)),
        )
        return model, int(spec["n_channels"])
    raise ValueError("MODEL manifest has no checkpoint or spec")


def _jitter_positions(pos: np.ndarray, scale: float = 2e-3) -> np.ndarray:
    """Break exact cocircularity/coplanarity so Qhull Delaunay succeeds."""
    rng = np.random.default_rng(0)
    out = pos.astype(np.float64, copy=True)
    out += rng.normal(0.0, scale, out.shape)
    return out


def _circle_positions_jittered(n: int) -> np.ndarray:
    """Fallback layout: circle with varying radius (not cocircular)."""
    angles = np.linspace(0, 2 * np.pi, n, endpoint=False)
    radii = 0.48 + 0.04 * np.sin(angles * 2.7)
    return np.column_stack([radii * np.cos(angles), radii * np.sin(angles)])


def _standard_scalp_positions(n_channels: int) -> np.ndarray:
    """Pick n_channels locations spread on standard_1020 (avoids cocircular ring)."""
    import mne

    montage = mne.channels.make_standard_montage("standard_1020")
    ch_pos = montage.get_positions()["ch_pos"]
    names = list(ch_pos.keys())

    def angle_key(nm: str) -> float:
        x, y = ch_pos[nm][0], ch_pos[nm][1]
        return float(np.arctan2(y, x))

    names_sorted = sorted(names, key=angle_key)
    if n_channels >= len(names_sorted):
        pick = names_sorted
    else:
        idx = np.linspace(0, len(names_sorted) - 1, n_channels, dtype=int)
        pick = [names_sorted[int(i)] for i in idx]

    pos = np.array([[float(ch_pos[nm][0]), float(ch_pos[nm][1])] for nm in pick], dtype=np.float64)
    return _jitter_positions(pos)


def _positions_for_topomap(ch_names: list[str]) -> np.ndarray:
    """2D positions for MNE topomap — standard_1020 when names match, else spread on 10-20."""
    import mne

    n = len(ch_names)
    if n < 1:
        return np.zeros((0, 2))

    generic = all(name.upper().strip().startswith("CH") for name in ch_names)
    if generic:
        return _standard_scalp_positions(n)

    montage = mne.channels.make_standard_montage("standard_1020")
    ch_pos = montage.get_positions()["ch_pos"]
    pos = np.full((n, 2), np.nan, dtype=np.float64)
    matched = 0
    for i, name in enumerate(ch_names):
        key = name.upper().strip()
        if key in ch_pos:
            loc = ch_pos[key]
            pos[i, 0] = float(loc[0])
            pos[i, 1] = float(loc[1])
            matched += 1
        else:
            for alias, loc in ch_pos.items():
                if alias.upper() == key:
                    pos[i, 0] = float(loc[0])
                    pos[i, 1] = float(loc[1])
                    matched += 1
                    break
    if matched >= max(3, n // 2):
        bad = ~np.isfinite(pos[:, 0])
        if np.any(bad):
            fill = _standard_scalp_positions(int(np.sum(bad)))
            pos[bad] = fill
        return _jitter_positions(pos)
    return _standard_scalp_positions(n)


def _render_topomap(
    ch_names: list[str],
    values: np.ndarray,
    out_png: Path,
    title: str,
    cmap: str = "RdBu_r",
    contours: int = 6,
) -> None:
    import matplotlib

    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    import mne

    pos = _positions_for_topomap(ch_names)
    fig, ax = plt.subplots(figsize=(7.0, 6.0), facecolor="#141418")
    n_contours = int(max(0, min(12, contours)))
    try:
        im, _ = mne.viz.plot_topomap(
            values,
            pos,
            axes=ax,
            show=False,
            cmap=cmap,
            contours=n_contours,
            sensors=True,
            extrapolate="head",
        )
    except Exception:
        pos = _jitter_positions(pos, scale=5e-3)
        im, _ = mne.viz.plot_topomap(
            values,
            pos,
            axes=ax,
            show=False,
            cmap=cmap,
            contours=n_contours,
            sensors=True,
            extrapolate="head",
        )
    ax.set_title(title, color="#e8e8ec", fontsize=16, pad=8)
    fig.colorbar(im, ax=ax, fraction=0.05, pad=0.03)
    fig.savefig(out_png, dpi=200, facecolor=fig.get_facecolor(), bbox_inches="tight", pad_inches=0.08)
    plt.close(fig)


def main() -> int:
    work_dir = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".")
    try:
        meta = _load_meta(work_dir)
        source = meta.get("source", "data")
        out_png = work_dir / "plot.png"

        if source == "model":
            man = _load_manifest(Path(meta["upstream_model_manifest"]))
            model, n_ch = _load_eegnet_from_manifest(man)
            vals = _spatial_weights_vector(model)
            ch_names = [f"Ch{i+1}" for i in range(min(len(vals), n_ch))]
            vals = vals[: len(ch_names)]
            title = "EEGNet spatial attention"
        else:
            man = _load_manifest(Path(meta["upstream_manifest"]))
            try:
                ch_names, vals = _values_from_data_manifest(man)
            except ValueError:
                epochs_dir = Path(meta.get("epochs_dir", ""))
                if epochs_dir.is_dir():
                    ch_names, vals = _values_from_epochs_dir(epochs_dir)
                else:
                    raise
            title = "Signal (DATA)"

        if len(vals) < 3:
            raise ValueError("Need at least 3 channels for topomap.")

        cmap = str(meta.get("colormap", "RdBu_r"))
        contours = int(meta.get("contours", 6))
        _render_topomap(ch_names, vals, out_png, title, cmap=cmap, contours=contours)
        _write_result(
            work_dir,
            {
                "ok": True,
                "source": source,
                "plot_png": str(out_png),
                "n_channels": int(len(vals)),
                "summary": title,
            },
        )
        return 0
    except Exception as e:
        _write_result(work_dir, {"ok": False, "error": str(e), "trace": traceback.format_exc()})
        return 1


if __name__ == "__main__":
    sys.exit(main())
