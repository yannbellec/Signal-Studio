#!/usr/bin/env python3
"""
BUILDER Resampling — MNE Raw.resample / Epochs.resample.

Reads eeg.f32 + meta.json; optionally epochs.fif.
Writes resampled eeg.f32, updated meta.json, optional epochs.fif, resample_monitor.json.
"""
from __future__ import annotations

import sys
from pathlib import Path

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

from signalstudio_sdk.reject_io import load_run_params
from reject_common import (
    build_raw_from_workdir,
    load_epochs_bundle,
    load_meta,
    read_json,
    render_resample_summary_plot,
    save_epochs_bundle,
    volts_to_uv,
    write_eeg_f32,
    write_json,
    write_meta_sfreq_samples,
    write_resample_monitor_json,
)


def _has_epochs(work_dir: Path) -> bool:
    return (work_dir / "epochs.fif").exists()


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: resample_run.py <work_dir>", file=sys.stderr)
        return 2

    work_dir = Path(sys.argv[1])
    result_path = work_dir / "result.json"
    try:
        params = load_run_params(work_dir)
        meta = load_meta(work_dir)
        sfreq_before = float(meta["sfreq"])
        n_samples_before = int(meta["n_samples"])
        target_sf = float(params.get("targetSfHz", 250.0))
        target_sf = max(1.0, min(2000.0, target_sf))

        input_mode = (params.get("inputMode") or "auto").strip().lower()
        resample_epochs_flag = bool(params.get("resampleEpochs", True))
        skip_if_near = bool(params.get("skipIfNear", True))
        plot_summary = bool(params.get("plotSummary", True))
        npad = (params.get("npad") or "auto").strip()
        if npad not in ("auto", "zero"):
            npad = "auto"

        if skip_if_near and abs(sfreq_before - target_sf) < 0.5:
            write_resample_monitor_json(
                work_dir,
                sfreq_before=sfreq_before,
                sfreq_after=sfreq_before,
                n_samples_before=n_samples_before,
                n_samples_after=n_samples_before,
                raw_resampled=False,
                epochs_resampled=False,
                skipped=True,
                skip_reason="Already at target sample rate",
            )
            write_json(
                result_path,
                {
                    "ok": True,
                    "skipped": True,
                    "sfreq_before": sfreq_before,
                    "sfreq_after": sfreq_before,
                    "message": f"Skipped: already {sfreq_before:.1f} Hz",
                },
            )
            return 0

        do_raw = input_mode in ("auto", "raw", "both")
        do_epochs = input_mode in ("auto", "epochs", "both") and resample_epochs_flag

        raw_resampled = False
        epochs_resampled = False
        n_epochs = 0
        sfreq_after = sfreq_before
        n_samples_after = n_samples_before

        if do_raw:
            raw, _, _ = build_raw_from_workdir(work_dir)
            raw.resample(target_sf, npad=npad, verbose=False)
            data_v = raw.get_data()
            write_eeg_f32(work_dir, volts_to_uv(data_v))
            sfreq_after = float(raw.info["sfreq"])
            n_samples_after = int(raw.n_times)
            write_meta_sfreq_samples(
                work_dir, sfreq=sfreq_after, n_samples=n_samples_after
            )
            raw_resampled = True

        if do_epochs and _has_epochs(work_dir):
            epochs = load_epochs_bundle(work_dir)
            n_epochs = len(epochs)
            epochs.resample(target_sf, npad=npad, verbose=False)
            save_epochs_bundle(work_dir, epochs)
            epochs_resampled = True
            clean_path = work_dir / "epochs_clean.fif"
            if clean_path.exists():
                clean_path.unlink()
            if not raw_resampled:
                sfreq_after = float(epochs.info["sfreq"])

        if not raw_resampled and not epochs_resampled:
            raise RuntimeError(
                "Nothing to resample: enable raw and/or epochs, or run Epoching first."
            )

        plot_ok = False
        plot_name = ""
        if plot_summary:
            png_path = work_dir / "resample_summary.png"
            plot_ok = render_resample_summary_plot(
                work_dir,
                sfreq_before=sfreq_before,
                sfreq_after=sfreq_after,
                n_samples_before=n_samples_before,
                n_samples_after=n_samples_after,
                out_png=png_path,
            )
            if plot_ok:
                plot_name = png_path.name

        write_resample_monitor_json(
            work_dir,
            sfreq_before=sfreq_before,
            sfreq_after=sfreq_after,
            n_samples_before=n_samples_before,
            n_samples_after=n_samples_after,
            raw_resampled=raw_resampled,
            epochs_resampled=epochs_resampled,
            n_epochs=n_epochs,
            plot_png=plot_name,
            plot_ok=plot_ok,
        )

        parts = []
        if raw_resampled:
            parts.append(
                f"Raw {sfreq_before:.0f}→{sfreq_after:.0f} Hz, "
                f"{n_samples_before:,}→{n_samples_after:,} samples"
            )
        if epochs_resampled:
            parts.append(f"{n_epochs} epochs @ {sfreq_after:.0f} Hz")
        msg = "; ".join(parts) if parts else "Resample complete"

        write_json(
            result_path,
            {
                "ok": True,
                "sfreq_before": sfreq_before,
                "sfreq_after": sfreq_after,
                "n_samples_before": n_samples_before,
                "n_samples_after": n_samples_after,
                "raw_resampled": raw_resampled,
                "epochs_resampled": epochs_resampled,
                "n_epochs": n_epochs,
                "message": msg,
            },
        )
        return 0
    except Exception as exc:
        write_json(result_path, {"ok": False, "error": str(exc)})
        print(str(exc), file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())