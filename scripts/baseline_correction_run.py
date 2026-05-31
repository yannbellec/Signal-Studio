#!/usr/bin/env python3
"""
BUILDER Baseline Correction — MNE Epochs.apply_baseline.

Reads epochs.fif, params.json
Writes corrected epochs.fif, baseline_correction_monitor.json, optional summary PNG.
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
    load_epochs_for_reject,
    read_json,
    render_baseline_correction_summary_plot,
    save_epochs_bundle,
    write_baseline_correction_monitor_json,
    write_json,
)


def _grand_mean_trace_uv(epochs, ch_index: int = 0) -> tuple[np.ndarray, np.ndarray]:
    data_v = epochs.get_data()
    ch = int(np.clip(ch_index, 0, data_v.shape[1] - 1))
    trace_v = np.mean(data_v[:, ch, :], axis=0)
    return epochs.times.copy(), trace_v * 1e6


def _baseline_window_mean_uv(epochs, bmin: float, bmax: float, ch_index: int = 0) -> float:
    times, trace = _grand_mean_trace_uv(epochs, ch_index)
    mask = (times >= bmin) & (times <= bmax)
    if not np.any(mask):
        return 0.0
    return float(np.mean(trace[mask]))


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: baseline_correction_run.py <work_dir>", file=sys.stderr)
        return 2

    work_dir = Path(sys.argv[1])
    result_path = work_dir / "result.json"
    try:
        params = load_run_params(work_dir)
        epochs = load_epochs_for_reject(
            work_dir,
            {"useCleanedEpochs": bool(params.get("useCleanedEpochs", False))},
        )
        n_epochs = len(epochs)
        if n_epochs < 1:
            raise RuntimeError("No epochs to baseline-correct.")

        bmin = float(params.get("baselineBmin", -0.2))
        bmax = float(params.get("baselineBmax", 0.0))
        ch_index = int(params.get("previewChannelIndex", 0))
        plot_summary = bool(params.get("plotSummary", True))

        ep_tmin = float(epochs.tmin)
        ep_tmax = float(epochs.tmax)
        if bmin >= bmax:
            raise RuntimeError(f"baseline tmin ({bmin}) must be < tmax ({bmax})")
        if bmin < ep_tmin - 1e-6 or bmax > ep_tmax + 1e-6:
            raise RuntimeError(
                f"Baseline window [{bmin}, {bmax}] s must lie within epoch span [{ep_tmin}, {ep_tmax}] s"
            )

        ch_name = epochs.ch_names[ch_index] if epochs.ch_names else f"ch{ch_index}"
        times_before, trace_before = _grand_mean_trace_uv(epochs, ch_index)
        offset_before = _baseline_window_mean_uv(epochs, bmin, bmax, ch_index)

        epochs.apply_baseline(baseline=(bmin, bmax))

        times_after, trace_after = _grand_mean_trace_uv(epochs, ch_index)
        offset_after = _baseline_window_mean_uv(epochs, bmin, bmax, ch_index)

        clean_path = work_dir / "epochs_clean.fif"
        if clean_path.exists():
            clean_path.unlink()

        save_epochs_bundle(work_dir, epochs)

        plot_ok = False
        plot_name = ""
        if plot_summary:
            png_path = work_dir / "baseline_correction_summary.png"
            plot_ok = render_baseline_correction_summary_plot(
                work_dir,
                times_sec=times_after.tolist(),
                mean_before_uv=trace_before.tolist(),
                mean_after_uv=trace_after.tolist(),
                baseline_bmin=bmin,
                baseline_bmax=bmax,
                ch_name=ch_name,
                out_png=png_path,
            )
            if plot_ok:
                plot_name = png_path.name

        write_baseline_correction_monitor_json(
            work_dir,
            baseline_bmin=bmin,
            baseline_bmax=bmax,
            epoch_tmin=ep_tmin,
            epoch_tmax=ep_tmax,
            n_epochs=n_epochs,
            preview_ch_name=ch_name,
            offset_before_uv=offset_before,
            offset_after_uv=offset_after,
            times_sec=times_after.tolist(),
            mean_before_uv=trace_before.tolist(),
            mean_after_uv=trace_after.tolist(),
            plot_png=plot_name,
            plot_ok=plot_ok,
        )

        msg = (
            f"Baseline ({bmin:.2f}…{bmax:.2f} s): {offset_before:.1f}→{offset_after:.1f} µV "
            f"({ch_name}, n={n_epochs})"
        )
        write_json(
            result_path,
            {"ok": True, "n_epochs_before": n_epochs, "n_epochs_after": n_epochs, "message": msg},
        )
        return 0
    except Exception as exc:
        write_json(result_path, {"ok": False, "error": str(exc)})
        print(f"baseline_correction_run: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())