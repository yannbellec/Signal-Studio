#!/usr/bin/env python3
"""
BUILDER Functional Connectivity — mne_connectivity.spectral_connectivity_epochs
or band-pass Pearson correlation.

Reads epochs.fif; writes functional_connectivity_monitor.json, heatmap/chord PNGs.
"""
from __future__ import annotations

import sys
from pathlib import Path

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

import numpy as np

from signalstudio_sdk.reject_io import load_run_params
from reject_common import (
    infer_channel_type,
    load_epochs_for_reject,
    read_json,
    render_functional_connectivity_chord,
    render_functional_connectivity_heatmap,
    write_functional_connectivity_monitor_json,
    write_json,
)


BANDS = {
    "theta": (4.0, 8.0),
    "alpha": (8.0, 13.0),
    "beta": (13.0, 30.0),
}


def _eeg_pick(epochs):
    picks = [i for i, n in enumerate(epochs.ch_names) if infer_channel_type(n) == "eeg"]
    if picks:
        return epochs.copy().pick([epochs.ch_names[i] for i in picks])
    return epochs


def _band_from_params(params: dict) -> tuple[str, float, float]:
    band = str(params.get("band", params.get("frequencyBand", "alpha"))).strip().lower()
    if band in BANDS:
        return band, BANDS[band][0], BANDS[band][1]
    fmin = float(params.get("fmin", params.get("fminHz", 8.0)))
    fmax = float(params.get("fmax", params.get("fmaxHz", 12.0)))
    if fmax <= fmin:
        fmax = fmin + 1.0
    return band, fmin, fmax


def _method_from_params(params: dict) -> tuple[str, str]:
    raw = str(params.get("method", params.get("metric", "wpli"))).strip().lower()
    if raw in ("plv", "phase locking", "phase_locking"):
        return "plv", "PLV"
    if raw in ("corr", "correlation", "pearson"):
        return "correlation", "Correlation"
    if raw in ("wpli", "wpli2", "weighted phase lag index"):
        return "wpli", "wPLI"
    return "wpli", "wPLI"


def _correlation_matrix(epochs, fmin: float, fmax: float) -> np.ndarray:
    from mne.filter import filter_data

    data = epochs.get_data()
    sfreq = float(epochs.info["sfreq"])
    filtered = filter_data(
        data, sfreq, l_freq=fmin, h_freq=fmax, method="fir", verbose=False
    )
    n_ep = filtered.shape[0]
    mats = []
    for i in range(n_ep):
        c = np.corrcoef(filtered[i])
        if c.ndim == 2:
            mats.append(c)
    if not mats:
        raise RuntimeError("No epochs for correlation matrix.")
    mat = np.nanmean(np.stack(mats, axis=0), axis=0)
    np.fill_diagonal(mat, 1.0)
    mat = np.abs(mat)
    return np.clip(mat, 0.0, 1.0)


def _spectral_matrix(epochs, method: str, fmin: float, fmax: float) -> np.ndarray:
    from mne_connectivity import spectral_connectivity_epochs

    sfreq = float(epochs.info["sfreq"])
    out = spectral_connectivity_epochs(
        epochs,
        method=method,
        mode="multitaper",
        sfreq=sfreq,
        fmin=fmin,
        fmax=fmax,
        faverage=True,
        n_jobs=1,
        verbose=False,
    )
    con = out[0] if isinstance(out, tuple) else out
    dense = np.asarray(con.get_data(output="dense"), dtype=np.float64)
    dense = np.squeeze(dense)
    if dense.ndim == 3:
        dense = dense[..., 0]
    if dense.ndim != 2:
        raise RuntimeError(f"Unexpected connectivity shape {dense.shape}")
    if dense.shape[0] != dense.shape[1]:
        if dense.shape[0] == len(epochs.ch_names) and dense.shape[1] == len(epochs.ch_names):
            pass
        elif dense.T.shape[0] == dense.shape[1]:
            dense = dense.T
    mat = np.clip(dense, 0.0, 1.0)
    np.fill_diagonal(mat, 1.0)
    return mat


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: functional_connectivity_run.py <work_dir>", file=sys.stderr)
        return 2

    work_dir = Path(sys.argv[1])
    result_path = work_dir / "result.json"
    try:
        params = load_run_params(work_dir)
        epochs = _eeg_pick(load_epochs_for_reject(work_dir, params))
        n_epochs = len(epochs)
        if n_epochs < 2:
            raise RuntimeError("Need at least 2 epochs for functional connectivity.")

        method_key, method_label = _method_from_params(params)
        band_name, fmin, fmax = _band_from_params(params)

        if method_key == "correlation":
            matrix = _correlation_matrix(epochs, fmin, fmax)
        else:
            matrix = _spectral_matrix(epochs, method_key, fmin, fmax)

        ch_names = list(epochs.ch_names)
        plot_heatmap = bool(params.get("plotHeatmap", True))
        plot_chord = bool(params.get("plotChord", True))

        heatmap_png = work_dir / "functional_connectivity_heatmap.png"
        chord_png = work_dir / "functional_connectivity_chord.png"
        heat_ok = False
        chord_ok = False
        if plot_heatmap:
            heat_ok = render_functional_connectivity_heatmap(
                matrix,
                ch_names,
                heatmap_png,
                title=f"{method_label} {band_name} ({fmin:.0f}-{fmax:.0f} Hz)",
            )
        if plot_chord:
            chord_ok = render_functional_connectivity_chord(
                matrix,
                ch_names,
                chord_png,
                title=f"{method_label} — {band_name}",
            )

        write_functional_connectivity_monitor_json(
            work_dir,
            matrix=matrix,
            ch_names=ch_names,
            method=method_key,
            method_label=method_label,
            band=band_name,
            fmin_hz=fmin,
            fmax_hz=fmax,
            n_epochs=n_epochs,
            heatmap_png=heatmap_png.name if heat_ok else "",
            chord_png=chord_png.name if chord_ok else "",
            heatmap_ok=heat_ok,
            chord_ok=chord_ok,
        )

        write_json(
            result_path,
            {
                "ok": True,
                "message": f"{method_label} {band_name} {len(ch_names)}ch x{n_epochs} ep",
                "epochs_before": n_epochs,
                "epochs_after": n_epochs,
            },
        )
        print(result_path.read_text(encoding="utf-8"))
        return 0
    except Exception as exc:
        write_json(result_path, {"ok": False, "error": str(exc)})
        print(str(exc), file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())