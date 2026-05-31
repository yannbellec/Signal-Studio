#!/usr/bin/env python3
"""
BUILDER Epoching — MNE Epochs from continuous EEG + markers.

Reads work_dir/meta.json, eeg.f32, markers.json, params.json
Writes epochs.fif, epochs_meta.json, result.json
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
    load_markers,
    load_meta,
    marker_id_to_event_code,
    markers_to_mne_events,
    read_json,
    save_epochs_bundle,
    write_json,
)


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: epoching_run.py <work_dir>", file=sys.stderr)
        return 2
    work_dir = Path(sys.argv[1])
    result_path = work_dir / "result.json"
    try:
        import mne

        meta = load_meta(work_dir)
        params = load_run_params(work_dir)
        raw, _, _ = build_raw_from_workdir(work_dir)
        sfreq = float(meta["sfreq"])
        markers = load_markers(work_dir)
        events = markers_to_mne_events(markers, sfreq)
        if events.shape[0] == 0:
            raise RuntimeError(
                "No events for epoching. Pipeline: EEG → READ EVENTS → Epoching (markers required)."
            )

        tmin = float(params.get("tmin", -0.2))
        tmax = float(params.get("tmax", 0.8))
        baseline_correct = bool(params.get("baselineCorrect", False))
        baseline = params.get("baseline")
        baseline_tuple = None
        if baseline_correct and baseline is not None:
            if isinstance(baseline, (list, tuple)) and len(baseline) == 2:
                baseline_tuple = (float(baseline[0]), float(baseline[1]))
            elif isinstance(baseline, dict):
                baseline_tuple = (
                    float(baseline.get("bmin", tmin)),
                    float(baseline.get("bmax", 0.0)),
                )

        reject_by_annotation = bool(params.get("rejectByAnnotation", True))

        event_repeated_raw = params.get("eventRepeated", params.get("event_repeated", "drop"))
        if isinstance(event_repeated_raw, int):
            event_repeated = ("drop", "merge", "error")[
                max(0, min(2, int(event_repeated_raw)))
            ]
        else:
            event_repeated = str(event_repeated_raw).strip().lower() or "drop"
        if event_repeated not in ("drop", "merge", "error"):
            event_repeated = "drop"

        event_id_filter = (params.get("eventId") or "").strip()
        event_id: dict | None = None
        if event_id_filter:
            try:
                code = int(event_id_filter)
                event_id = {event_id_filter: code}
            except ValueError:
                event_id = {event_id_filter: marker_id_to_event_code(event_id_filter)}

        epochs = mne.Epochs(
            raw,
            events,
            event_id=event_id,
            tmin=tmin,
            tmax=tmax,
            baseline=baseline_tuple,
            preload=True,
            reject_by_annotation=reject_by_annotation,
            event_repeated=event_repeated,
            verbose=False,
        )
        if len(epochs) < 1:
            raise RuntimeError("Epoching produced zero epochs.")

        save_epochs_bundle(work_dir, epochs)
        bl_msg = (
            f", baseline {baseline_tuple[0]:.2f}…{baseline_tuple[1]:.2f} s"
            if baseline_tuple is not None
            else ", no baseline"
        )
        ann_msg = ", drop BAD" if reject_by_annotation else ", keep BAD overlap"
        write_json(
            result_path,
            {
                "ok": True,
                "n_epochs": len(epochs),
                "tmin": tmin,
                "tmax": tmax,
                "baseline": list(baseline_tuple) if baseline_tuple else None,
                "reject_by_annotation": reject_by_annotation,
                "event_repeated": event_repeated,
                "n_events": int(events.shape[0]),
                "message": f"Epoching: {len(epochs)} epochs{bl_msg}{ann_msg}",
            },
        )
        return 0
    except Exception as exc:
        write_json(result_path, {"ok": False, "error": str(exc)})
        print(f"epoching_run: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())