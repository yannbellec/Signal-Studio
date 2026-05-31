#!/usr/bin/env python3
"""
BUILDER MNE threshold reject — peak-to-peak / flat on Epochs or annotate on Raw.

Epochs mode: per MNE channel type (eeg, eog, …) via drop_bad(reject={...}, flat={...}).
Raw mode: annotate_amplitude with the same per-type thresholds where supported.
"""
from __future__ import annotations

import sys
from pathlib import Path

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

from signalstudio_sdk.reject_io import load_run_params
from reject_common import (
    apply_channel_types,
    build_raw_from_workdir,
    load_epochs_bundle,
    load_markers,
    load_meta,
    filter_reject_flat_for_present_types,
    mne_reject_flat_from_params,
    read_json,
    save_epochs_bundle,
    stitch_epochs_to_continuous,
    volts_to_uv,
    write_eeg_f32,
    write_json,
    write_threshold_monitor_json,
)


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: mne_threshold_reject_run.py <work_dir>", file=sys.stderr)
        return 2
    work_dir = Path(sys.argv[1])
    result_path = work_dir / "result.json"
    try:
        import mne

        params = load_run_params(work_dir)
        meta = load_meta(work_dir)
        n_ch = int(meta["n_channels"])
        n_samp = int(meta["n_samples"])
        sfreq = float(meta["sfreq"])
        reject_v, flat_v, _ = mne_reject_flat_from_params(params)
        target = (params.get("target") or "epochs").strip().lower()

        if target == "raw":
            raw, _, names = build_raw_from_workdir(work_dir)
            present = apply_channel_types(raw, names)
            reject_v, flat_v, thresh_summary = filter_reject_flat_for_present_types(
                reject_v, flat_v, present
            )
            ann, _ = mne.preprocessing.annotate_amplitude(
                raw,
                peak=reject_v,
                flat=flat_v,
                min_duration=float(params.get("minDuration", 0.005)),
                verbose=False,
            )
            if ann is not None and len(ann) > 0:
                raw.set_annotations(raw.annotations + ann)
            data_v = raw.get_data()
            write_eeg_f32(work_dir, volts_to_uv(data_v))
            n_bad = len(ann) if ann is not None else 0
            markers = load_markers(work_dir)
            epoch_onsets = [float(m.get("timeSec", m.get("time", 0))) for m in markers]
            write_threshold_monitor_json(
                work_dir,
                mode="raw",
                sfreq=sfreq,
                annotations=ann,
                epoch_onsets_sec=epoch_onsets,
            )
            write_json(
                result_path,
                {
                    "ok": True,
                    "target": "raw",
                    "n_annotations": n_bad,
                    "channel_types": sorted(present),
                    "reject": {k: v * 1e6 for k, v in reject_v.items()},
                    "flat": {k: v * 1e6 for k, v in flat_v.items()},
                    "message": f"MNE Raw annotate: {n_bad} BAD segment(s) ({thresh_summary})",
                },
            )
            return 0

        epochs = load_epochs_bundle(work_dir)
        names = list(epochs.ch_names)
        present = apply_channel_types(epochs, names)
        reject_v, flat_v, thresh_summary = filter_reject_flat_for_present_types(
            reject_v, flat_v, present
        )
        n_before = len(epochs)
        event_ids_before = [int(epochs.events[i, 0]) for i in range(n_before)]
        markers = load_markers(work_dir)
        epoch_onsets = [float(m.get("timeSec", m.get("time", 0))) for m in markers]
        if not epoch_onsets and n_before > 0:
            epoch_onsets = [float(epochs.events[i, 0]) / sfreq for i in range(n_before)]
        epochs.drop_bad(reject=reject_v, flat=flat_v, verbose=False)
        n_after = len(epochs)
        n_dropped = n_before - n_after

        if n_after < 1:
            raise RuntimeError(
                f"MNE threshold rejected all {n_before} epochs ({thresh_summary}). "
                "On dense EEG (many channels), one bad channel drops the whole epoch. "
                "Try raising peak eeg (e.g. 250–500 µV), raising flat eeg (e.g. 0.5–2 µV), "
                "or set Target to Continuous (Raw) to mark BAD segments without dropping trials."
            )

        kept_ids = set(int(x) for x in epochs.events[:, 0])
        dropped_idx = [
            i for i, eid in enumerate(event_ids_before) if eid not in kept_ids
        ]

        save_epochs_bundle(work_dir, epochs)
        write_threshold_monitor_json(
            work_dir,
            mode="epochs",
            sfreq=sfreq,
            dropped_epoch_indices=dropped_idx,
            epoch_onsets_sec=epoch_onsets,
            tmin=float(epochs.tmin),
            tmax=float(epochs.tmax),
        )
        concat_v = stitch_epochs_to_continuous(epochs, n_samp, sfreq)
        write_eeg_f32(work_dir, volts_to_uv(concat_v))

        write_json(
            result_path,
            {
                "ok": True,
                "target": "epochs",
                "n_epochs_before": n_before,
                "n_epochs_after": n_after,
                "n_epochs_dropped": n_dropped,
                "channel_types": sorted(present),
                "reject": {k: v * 1e6 for k, v in reject_v.items()},
                "flat": {k: v * 1e6 for k, v in flat_v.items()},
                "message": (
                    f"MNE threshold: {n_after}/{n_before} epochs kept"
                    f" ({thresh_summary})"
                ),
            },
        )
        return 0
    except Exception as exc:
        write_json(result_path, {"ok": False, "error": str(exc)})
        print(f"mne_threshold_reject: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())