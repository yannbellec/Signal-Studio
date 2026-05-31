#!/usr/bin/env python3
"""
Functional Connectivity Matrix monitor — dual input for Signal Studio BUILDER.

DATA: classical band coherence from epochs (functional_connectivity_run logic).
MODEL: spatial self-attention matrix from trained EEG-Transformer.
"""
from __future__ import annotations

import json
import sys
import traceback
from pathlib import Path

import numpy as np

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

from reject_common import (  # noqa: E402
    infer_channel_type,
    load_epochs_for_reject,
    read_json,
    render_functional_connectivity_chord,
    render_functional_connectivity_heatmap,
    write_functional_connectivity_monitor_json,
    write_json,
)
from eeg_transformer_torch import build_model as build_transformer, pick_device  # noqa: E402
from eegnet_torch import build_model as build_eegnet  # noqa: E402


def _write_result(path: Path, payload: dict) -> None:
    path.write_text(json.dumps(payload, ensure_ascii=False, indent=2), encoding="utf-8")


def _render_heatmap_compat(
    mat: np.ndarray,
    ch_names: list[str],
    out_png: Path,
    *,
    title: str,
    subtitle: str,
    colormap: str,
    zoom_pct: int,
) -> bool:
    """Call render_functional_connectivity_heatmap; tolerate older reject_common without subtitle."""
    kwargs = {
        "title": title,
        "subtitle": subtitle,
        "colormap": colormap,
        "zoom_pct": zoom_pct,
    }
    try:
        return render_functional_connectivity_heatmap(mat, ch_names, out_png, **kwargs)
    except TypeError:
        merged = f"{title}\n{subtitle}" if subtitle else title
        return render_functional_connectivity_heatmap(
            mat, ch_names, out_png, title=merged, colormap=colormap
        )


def _render_chord_compat(
    mat: np.ndarray,
    ch_names: list[str],
    out_png: Path,
    *,
    title: str,
    subtitle: str,
    colormap: str,
    zoom_pct: int,
) -> bool:
    kwargs = {
        "title": title,
        "subtitle": subtitle,
        "colormap": colormap,
        "zoom_pct": zoom_pct,
    }
    try:
        return render_functional_connectivity_chord(mat, ch_names, out_png, **kwargs)
    except TypeError:
        merged = f"{title}\n{subtitle}" if subtitle else title
        return render_functional_connectivity_chord(
            mat, ch_names, out_png, title=merged, colormap=colormap
        )


def _load_meta(work_dir: Path) -> dict:
    return json.loads((work_dir / "meta.json").read_text(encoding="utf-8"))


def _eeg_pick(epochs):
    picks = [i for i, n in enumerate(epochs.ch_names) if infer_channel_type(n) == "eeg"]
    if picks:
        return epochs.copy().pick([epochs.ch_names[i] for i in picks])
    return epochs


def _data_coherence(epochs_dir: Path, params: dict) -> tuple[np.ndarray, list[str], str]:
    from functional_connectivity_run import _band_from_params, _correlation_matrix  # noqa: WPS433

    epochs = load_epochs_for_reject(epochs_dir)
    epochs = _eeg_pick(epochs)
    ch_names = list(epochs.ch_names)
    _, fmin, fmax = _band_from_params(params)
    mat = _correlation_matrix(epochs, fmin, fmax)
    mat = np.nan_to_num(mat, nan=0.0, posinf=0.0, neginf=0.0)
    return mat, ch_names, f"Correlation {fmin:.1f}-{fmax:.1f} Hz"


def _model_attention_matrix(
    model_path: Path,
    spec: dict,
    data_manifest: Path | None,
    params: dict | None = None,
) -> tuple[np.ndarray, list[str], str]:
    import torch

    ckpt = torch.load(model_path, map_location="cpu", weights_only=False)
    spec = {**spec, **ckpt.get("spec", {})}
    model_type = str(spec.get("model", "eegnet")).lower()
    n_ch = int(spec.get("n_channels", 32))
    n_classes = int(spec.get("n_classes", 2))
    ch_names = [f"Ch{i+1}" for i in range(n_ch)]

    sample = None
    if data_manifest and data_manifest.exists():
        man = read_json(data_manifest)
        for key in ("X_test", "X_train", "X"):
            p = man.get(key)
            if p and Path(p).exists():
                sample = np.load(p)
                break

    device = pick_device()
    if model_type == "eeg_transformer":
        n_patches = int(spec.get("n_patches", 1))
        patch_len = int(spec.get("patch_len", 32))
        model = build_transformer(
            n_ch, n_patches, patch_len, n_classes,
            n_heads=int(spec.get("n_heads", 8)),
            n_layers=int(spec.get("n_layers", 4)),
            embed_dim=int(spec.get("embed_dim", 64)),
            dropout=float(spec.get("dropout", 0.1)),
        )
    else:
        n_t = int(spec.get("n_times", 256))
        model = build_eegnet(
            n_ch, n_t, n_classes,
            F1=int(spec.get("F1", 8)),
            D=int(spec.get("D", 2)),
            dropout=float(spec.get("dropout", 0.5)),
        )

    model.load_state_dict(ckpt["state_dict"])
    model = model.to(device)
    model.eval()

    params = params or {}

    if model_type == "eeg_transformer":
        if sample is None:
            if spec.get("tensor_kind") == "tensor4d":
                sample = np.zeros((2, n_ch, int(spec["n_patches"]), int(spec["patch_len"])), dtype=np.float32)
            else:
                patch_len = int(spec.get("patch_len", 32))
                n_p = int(spec.get("n_patches", 8))
                sample = np.zeros((2, n_ch, n_p * patch_len), dtype=np.float32)
        xt = torch.tensor(sample[: min(8, len(sample))], dtype=torch.float32, device=device)
        with torch.no_grad():
            _ = model(xt)
        attn_layer = int(params.get("attn_layer", -1))
        attn_head = int(params.get("attn_head", 0))
        threshold_pct = float(params.get("attn_threshold_pct", 15.0))
        conn = model.connectivity_matrix(layer=attn_layer, head=attn_head, threshold=0.0)
        if conn is None:
            raise RuntimeError("No spatial attention captured — run forward on transformer first.")
        mat = conn.cpu().numpy()
        if threshold_pct > 0:
            abs_flat = np.abs(mat[np.isfinite(mat)])
            if abs_flat.size > 0:
                thr = float(np.percentile(abs_flat, threshold_pct))
                mat = mat.copy()
                mat[np.abs(mat) < thr] = 0.0
        title = f"EEG-Transformer attention (L{attn_layer + 1 if attn_layer >= 0 else 'last'}, H{attn_head + 1})"
    else:
        w = None
        if hasattr(model, "block2") and len(model.block2) > 0:
            conv = model.block2[0]
            if hasattr(conv, "weight"):
                w = conv.weight.detach().cpu().numpy()
        if w is None:
            mat = np.eye(n_ch, dtype=np.float32)
            title = "EEGNet (identity fallback)"
        else:
            w = np.abs(w).mean(axis=(0, 1))
            if w.ndim == 2 and w.shape[0] == n_ch:
                mat = w.astype(np.float32)
            else:
                mat = np.corrcoef(w.reshape(n_ch, -1)) if w.size >= n_ch else np.eye(n_ch)
            title = "EEGNet spatial filter magnitude"

    mat = np.asarray(mat, dtype=np.float32)
    if mat.shape[0] != mat.shape[1]:
        mat = np.eye(n_ch, dtype=np.float32)
    if mat.shape[0] != n_ch:
        n_ch = mat.shape[0]
        ch_names = [f"Ch{i+1}" for i in range(n_ch)]
    return mat, ch_names, title


def main() -> int:
    work_dir = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".")
    try:
        meta = _load_meta(work_dir)
        mode = str(meta.get("input_mode", "data")).lower()
        params = meta.get("params") or {}
        out_json = work_dir / "fc_matrix_monitor.json"
        heat_png = work_dir / "fc_matrix_heatmap.png"
        chord_png = work_dir / "fc_matrix_chord.png"

        if mode == "model":
            model_manifest = Path(meta["model_manifest"])
            man_m = read_json(model_manifest)
            model_path = Path(man_m["model"])
            spec_path = Path(man_m.get("model_spec", work_dir / "model_spec.json"))
            spec = read_json(spec_path) if spec_path.exists() else {}
            data_man = Path(meta["data_manifest"]) if meta.get("data_manifest") else None
            mat, ch_names, subtitle = _model_attention_matrix(model_path, spec, data_man, params)
        else:
            epochs_dir = Path(meta["epochs_dir"])
            mat, ch_names, subtitle = _data_coherence(epochs_dir, params)

        np.fill_diagonal(mat, 1.0)
        mat = np.clip(mat, -1.0, 1.0)

        colormap = str(params.get("colormap", "viridis"))
        view_mode = int(params.get("view_mode", 1))
        zoom_pct = int(params.get("zoom_pct", 100))
        band = str(params.get("band", "alpha"))
        fmin = float(params.get("fmin", 8.0))
        fmax = float(params.get("fmax", 13.0))

        write_functional_connectivity_monitor_json(
            work_dir,
            matrix=mat,
            ch_names=ch_names,
            method="attention" if mode == "model" else "correlation",
            method_label=subtitle,
            band=band,
            fmin_hz=fmin,
            fmax_hz=fmax,
            n_epochs=1,
            heatmap_png=heat_png.name,
            chord_png=chord_png.name if view_mode != 0 else "",
            heatmap_ok=False,
            chord_ok=False,
        )
        heat_ok = _render_heatmap_compat(
            mat,
            ch_names,
            heat_png,
            title="Functional Connectivity",
            subtitle=subtitle,
            colormap=colormap,
            zoom_pct=zoom_pct,
        )
        chord_ok = False
        if view_mode != 0:
            chord_ok = _render_chord_compat(
                mat,
                ch_names,
                chord_png,
                title="Connectivity Chord",
                subtitle=subtitle,
                colormap=colormap,
                zoom_pct=zoom_pct,
            )
        write_functional_connectivity_monitor_json(
            work_dir,
            matrix=mat,
            ch_names=ch_names,
            method="attention" if mode == "model" else "correlation",
            method_label=subtitle,
            band=band,
            fmin_hz=fmin,
            fmax_hz=fmax,
            n_epochs=1,
            heatmap_png=heat_png.name,
            chord_png=chord_png.name if chord_ok else "",
            heatmap_ok=heat_ok,
            chord_ok=chord_ok,
        )

        _write_result(work_dir / "result.json", {
            "ok": True,
            "json_path": str(out_json),
            "heatmap_png": str(heat_png),
            "chord_png": str(chord_png) if chord_png.exists() else "",
            "plot_png": str(heat_png),
        })
        return 0
    except Exception as e:
        _write_result(work_dir / "result.json", {
            "ok": False,
            "error": str(e),
            "trace": traceback.format_exc(),
        })
        return 1


if __name__ == "__main__":
    sys.exit(main())
