#!/usr/bin/env python3
"""PSD MONITOR — DATA (Welch on EEG) or MODEL (FFT of EEGNet temporal filter)."""
from __future__ import annotations

import json
import sys
import traceback
from pathlib import Path

import numpy as np

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

from eegnet_torch import build_model  # noqa: E402


def _write_result(work_dir: Path, payload: dict) -> None:
    (work_dir / "result.json").write_text(json.dumps(payload, ensure_ascii=False, indent=2), encoding="utf-8")


def _load_meta(work_dir: Path) -> dict:
    return json.loads((work_dir / "meta.json").read_text(encoding="utf-8"))


def _load_manifest(path: Path) -> dict:
    return json.loads(path.read_text(encoding="utf-8"))


def _welch_1d(x: np.ndarray, sfreq: float, fmax: float) -> tuple[np.ndarray, np.ndarray]:
    from scipy import signal

    n = len(x)
    nperseg = min(256, max(32, n // 4))
    freqs, psd = signal.welch(x, fs=sfreq, nperseg=nperseg)
    mask = freqs <= fmax
    return freqs[mask], psd[mask]


def _psd_from_epochs(epochs, fmax: float) -> tuple[np.ndarray, np.ndarray]:
    sfreq = float(epochs.info["sfreq"])
    data = epochs.get_data(copy=True)
    x = data.reshape(data.shape[0], -1).mean(axis=0)
    return _welch_1d(x.astype(np.float64), sfreq, fmax)


def _psd_from_data_manifest(man: dict, meta: dict) -> tuple[np.ndarray, np.ndarray]:
    fmax = float(meta.get("fmax", 50.0))
    kind = man.get("kind", "")
    if kind == "tensor3d" and "X" in man:
        X = np.load(man["X"])
        n_times = int(X.shape[2])
        sfreq = float(man.get("sample_rate", 250.0))
        x = np.mean(X, axis=(0, 1))
        return _welch_1d(x, sfreq, fmax)
    if kind in ("split", "scaled_split"):
        key = "X_train"
        X = np.load(man[key])
        if X.ndim == 3:
            n_times = int(X.shape[2])
            sfreq = float(man.get("sample_rate", 250.0))
            x = np.mean(X, axis=(0, 1))
            return _welch_1d(x, sfreq, fmax)
    raise ValueError(f"Unsupported DATA manifest for PSD: {kind}")


def _temporal_filter_psd(model, sfreq: float, fmax: float) -> tuple[np.ndarray, np.ndarray]:
    conv = model.block1[0]
    w = conv.weight.detach().cpu().numpy()
    if w.ndim == 4:
        kernel = np.mean(np.abs(w[:, 0, 0, :]), axis=0)
    else:
        kernel = np.abs(w).reshape(-1)
    return _welch_1d(kernel.astype(np.float64), sfreq, fmax)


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
        return model, spec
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
        return model, spec
    raise ValueError("MODEL manifest has no checkpoint or spec")


def _render_psd(freqs: np.ndarray, psd: np.ndarray, out_png: Path, title: str) -> None:
    import matplotlib

    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    fig, ax = plt.subplots(figsize=(8.0, 5.0), facecolor="#141418")
    ax.semilogy(freqs, psd + 1e-30, color="#40c8e8", linewidth=2.0)
    ax.set_xlabel("Hz", color="#b0b0b8", fontsize=13)
    ax.set_ylabel("Power", color="#b0b0b8", fontsize=13)
    ax.set_title(title, color="#e8e8ec", fontsize=16, pad=8)
    ax.tick_params(colors="#b0b0b8", labelsize=11)
    ax.grid(True, alpha=0.25, color="#606068")
    ax.set_xlim(float(freqs[0]) if len(freqs) else 0.0, float(freqs[-1]) if len(freqs) else 50.0)
    for spine in ax.spines.values():
        spine.set_color("#404048")
    fig.savefig(out_png, dpi=200, facecolor=fig.get_facecolor(), bbox_inches="tight", pad_inches=0.12)
    plt.close(fig)


def main() -> int:
    work_dir = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".")
    try:
        meta = _load_meta(work_dir)
        source = meta.get("source", "data")
        fmax = float(meta.get("fmax", 50.0))
        out_png = work_dir / "plot.png"

        if source == "model":
            man = _load_manifest(Path(meta["upstream_model_manifest"]))
            model, spec = _load_eegnet_from_manifest(man)
            sfreq = float(spec.get("sample_rate", 250.0))
            freqs, psd = _temporal_filter_psd(model, sfreq, fmax)
            title = "EEGNet temporal filter (MODEL)"
        else:
            man = _load_manifest(Path(meta["upstream_manifest"]))
            try:
                freqs, psd = _psd_from_data_manifest(man, meta)
            except ValueError:
                from reject_common import load_epochs_bundle

                epochs_dir = Path(meta.get("epochs_dir", ""))
                if not epochs_dir.is_dir():
                    raise
                epochs = load_epochs_bundle(epochs_dir)
                freqs, psd = _psd_from_epochs(epochs, fmax)
            title = "Welch PSD (DATA)"

        _render_psd(freqs, psd, out_png, title)
        _write_result(
            work_dir,
            {
                "ok": True,
                "source": source,
                "plot_png": str(out_png),
                "summary": title,
            },
        )
        return 0
    except Exception as e:
        _write_result(work_dir, {"ok": False, "error": str(e), "trace": traceback.format_exc()})
        return 1


if __name__ == "__main__":
    sys.exit(main())
