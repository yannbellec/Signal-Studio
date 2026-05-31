#!/usr/bin/env python3
"""
BUILDER PSD Welch — MNE epochs.compute_psd(method='welch').

Reads epochs.fif (or epochs_clean.fif), params.json
Writes psd_welch_monitor.json, psd_welch_plot.png (optional), result.json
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
    render_psd_welch_plot_2d,
    subset_epochs_by_event,
    write_json,
    write_psd_welch_monitor_json,
)


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: psd_welch_run.py <work_dir>", file=sys.stderr)
        return 2

    work_dir = Path(sys.argv[1])
    result_path = work_dir / "result.json"
    try:
        params = load_run_params(work_dir)
        epochs = load_epochs_for_reject(work_dir, params)
        n_before = len(epochs)

        event_id = (params.get("eventId") or "").strip()
        epochs_use, condition = subset_epochs_by_event(epochs, event_id)
        min_epochs = int(params.get("minEpochs", 1))
        if event_id and len(epochs_use) < min_epochs:
            raise RuntimeError(
                f"Only {len(epochs_use)} epochs for '{condition}' (min {min_epochs})."
            )
        if len(epochs_use) < 1:
            raise RuntimeError("No epochs available for Welch PSD.")

        fmin = float(params.get("fmin", 0.0))
        fmax = float(params.get("fmax", 50.0))
        n_fft = params.get("n_fft")
        n_overlap = params.get("n_overlap")

        psd_kw: dict = {
            "method": "welch",
            "fmin": fmin,
            "fmax": fmax,
        }
        if n_fft is not None and str(n_fft).strip().lower() not in ("", "auto"):
            psd_kw["n_fft"] = int(n_fft)
        if n_overlap is not None:
            psd_kw["n_overlap"] = int(n_overlap)

        spectrum = epochs_use.compute_psd(**psd_kw)
        data_v2 = np.asarray(spectrum.get_data(), dtype=np.float64)
        if data_v2.ndim == 3:
            data_mean = np.mean(data_v2, axis=0)
        elif data_v2.ndim == 2:
            data_mean = data_v2
        else:
            raise RuntimeError(f"Unexpected PSD shape {data_v2.shape}")

        freqs = np.asarray(spectrum.freqs, dtype=np.float64)
        data_uv2 = data_mean * 1e12
        ch_names = list(epochs_use.ch_names)

        plot_png_name = ""
        plot_ok = False
        if bool(params.get("plot2d", True)):
            png_path = work_dir / "psd_welch_plot.png"
            grand = np.mean(data_uv2, axis=0)
            plot_ok = render_psd_welch_plot_2d(
                freqs,
                grand,
                png_path,
                title=f"Welch PSD ({condition}, n={len(epochs_use)})",
                scale_db=bool(params.get("scaleDb", True)),
                fmax_hz=fmax,
            )
            if plot_ok:
                plot_png_name = "psd_welch_plot.png"

        sfreq = float(epochs_use.info["sfreq"])
        write_psd_welch_monitor_json(
            work_dir,
            freqs_hz=freqs,
            power_uv2_hz=data_uv2,
            ch_names=ch_names,
            n_epochs=len(epochs_use),
            n_epochs_total=n_before,
            condition=condition,
            sfreq=sfreq,
            fmin_hz=fmin,
            fmax_hz=fmax,
            plot_png=plot_png_name,
            plot_ok=plot_ok,
        )

        write_json(
            result_path,
            {
                "ok": True,
                "n_epochs_before": n_before,
                "n_epochs_after": len(epochs_use),
                "n_epochs": len(epochs_use),
                "condition": condition,
                "n_channels": len(ch_names),
                "n_freqs": int(freqs.size),
                "fmin_hz": fmin,
                "fmax_hz": fmax,
                "plot_2d": plot_ok,
                "message": (
                    f"PSD Welch: {len(epochs_use)} epochs ({condition}), "
                    f"{len(ch_names)} ch, {int(freqs.size)} freq bins"
                    + (" + 2D plot" if plot_ok else "")
                ),
            },
        )
        return 0
    except Exception as exc:
        write_json(result_path, {"ok": False, "error": str(exc)})
        print(f"psd_welch_run: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())