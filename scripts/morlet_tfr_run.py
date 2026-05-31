#!/usr/bin/env python3
"""
BUILDER Morlet TFR — MNE tfr_morlet (time-frequency spectrogram).

Reads epochs.fif (or epochs_clean.fif), params.json
Writes morlet_tfr_monitor.json, morlet_tfr_heatmap.png, result.json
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
    render_morlet_tfr_heatmap,
    subset_epochs_by_event,
    write_json,
    write_morlet_tfr_monitor_json,
)


def _eeg_pick_indices(epochs) -> list[int]:
    picks = []
    for i, name in enumerate(epochs.ch_names):
        if infer_channel_type(name) == "eeg":
            picks.append(i)
    return picks if picks else list(range(len(epochs.ch_names)))


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: morlet_tfr_run.py <work_dir>", file=sys.stderr)
        return 2

    work_dir = Path(sys.argv[1])
    result_path = work_dir / "result.json"
    try:
        from mne.time_frequency import tfr_morlet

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
            raise RuntimeError("No epochs available for Morlet TFR.")

        fmin = float(params.get("fmin", 4.0))
        fmax = float(params.get("fmax", 40.0))
        n_freqs = int(params.get("nFreqs", 20))
        n_freqs = max(4, min(80, n_freqs))
        freqs = np.linspace(fmin, fmax, n_freqs)

        n_cycles_val = float(params.get("nCycles", 7.0))
        mode = (params.get("nCyclesMode") or "fixed").strip().lower()
        if mode in ("adaptive", "proportional", "f/2", "freq"):
            n_cycles = freqs / 2.0
            mode_label = "adaptive"
        else:
            n_cycles = np.full_like(freqs, n_cycles_val, dtype=np.float64)
            mode_label = "fixed"

        decim = max(1, int(params.get("decim", 1)))
        average = bool(params.get("averageEpochs", True))
        use_fft = bool(params.get("useFft", True))
        zero_mean = bool(params.get("zeroMean", False))

        power = tfr_morlet(
            epochs_use,
            freqs=freqs,
            n_cycles=n_cycles,
            average=average,
            return_itc=False,
            decim=decim,
            use_fft=use_fft,
            zero_mean=zero_mean,
            n_jobs=1,
        )

        data = np.asarray(power.data, dtype=np.float64)
        if data.ndim == 4:
            data = np.mean(data, axis=0)
        if data.ndim != 3:
            raise RuntimeError(f"Unexpected TFR shape {data.shape}")

        ch_idx = int(params.get("channelIndex", -1))
        eeg_picks = _eeg_pick_indices(epochs_use)
        if ch_idx < 0 or ch_idx >= data.shape[0]:
            sel = np.mean(data[eeg_picks, :, :], axis=0)
            ch_idx = -1
        else:
            sel = data[ch_idx, :, :]

        times_ms = np.asarray(power.times, dtype=np.float64) * 1000.0
        power_uv2 = sel * 1e12
        power_db = 10.0 * np.log10(np.maximum(power_uv2, 1e-30))

        plot_png_name = ""
        plot_ok = False
        if bool(params.get("plotHeatmap", True)):
            cmap = (params.get("colormap") or "viridis").strip().lower()
            png_path = work_dir / "morlet_tfr_heatmap.png"
            plot_ok = render_morlet_tfr_heatmap(
                times_ms,
                freqs,
                power_db,
                png_path,
                title=f"Morlet TFR ({condition}, n={len(epochs_use)})",
                colormap=cmap,
            )
            if plot_ok:
                plot_png_name = "morlet_tfr_heatmap.png"

        write_morlet_tfr_monitor_json(
            work_dir,
            times_ms=times_ms,
            freqs_hz=freqs,
            power_db=power_db,
            ch_names=list(epochs_use.ch_names),
            channel_index=ch_idx,
            n_epochs=len(epochs_use),
            n_epochs_total=n_before,
            condition=condition,
            sfreq=float(epochs_use.info["sfreq"]),
            fmin_hz=fmin,
            fmax_hz=fmax,
            n_cycles=n_cycles_val,
            n_cycles_mode=mode_label,
            decim=decim,
            average_epochs=average,
            use_fft=use_fft,
            zero_mean=zero_mean,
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
                "n_freqs": int(freqs.size),
                "n_times": int(times_ms.size),
                "plot_heatmap": plot_ok,
                "message": (
                    f"Morlet TFR: {len(epochs_use)} epochs ({condition}), "
                    f"{int(freqs.size)} freqs x {int(times_ms.size)} times"
                    + (" + heatmap" if plot_ok else "")
                ),
            },
        )
        return 0
    except Exception as exc:
        write_json(result_path, {"ok": False, "error": str(exc)})
        print(f"morlet_tfr_run: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())