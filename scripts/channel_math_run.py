#!/usr/bin/env python3
"""
BUILDER Channel Math — MNE combine_evoked (target - standard).

Reads epochs.fif (or epochs_clean.fif), params.json
Writes channel_math_monitor.json, channel_math_joint.png, evoked-diff.fif, result.json
"""
from __future__ import annotations

import sys
from pathlib import Path

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

from signalstudio_sdk.reject_io import load_run_params
from reject_common import (
    load_epochs_for_reject,
    read_json,
    render_evoked_plot_joint,
    subset_epochs_by_event,
    write_evoked_monitor_json,
    write_json,
)


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: channel_math_run.py <work_dir>", file=sys.stderr)
        return 2

    work_dir = Path(sys.argv[1])
    result_path = work_dir / "result.json"
    try:
        import mne

        params = load_run_params(work_dir)
        epochs = load_epochs_for_reject(work_dir, params)
        n_before = len(epochs)

        event_target = (params.get("eventTarget") or params.get("eventId") or "target").strip()
        event_standard = (params.get("eventStandard") or "standard").strip()
        min_epochs = int(params.get("minEpochs", 1))

        epochs_target, label_target = subset_epochs_by_event(epochs, event_target)
        epochs_standard, label_standard = subset_epochs_by_event(epochs, event_standard)

        if len(epochs_target) < min_epochs:
            raise RuntimeError(
                f"Only {len(epochs_target)} epochs for target '{label_target}' (min {min_epochs})."
            )
        if len(epochs_standard) < min_epochs:
            raise RuntimeError(
                f"Only {len(epochs_standard)} epochs for standard '{label_standard}' (min {min_epochs})."
            )

        evoked_target = epochs_target.average()
        evoked_standard = epochs_standard.average()

        evoked_diff = mne.combine_evoked(
            [evoked_target, evoked_standard],
            weights=[1.0, -1.0],
        )
        evoked_diff.save(work_dir / "evoked-diff.fif", overwrite=True)

        condition = f"{label_target} - {label_standard}"
        plot_joint = bool(params.get("plotJoint", True))
        joint_png = work_dir / "channel_math_joint.png"
        joint_ok = False
        if plot_joint:
            joint_ok = render_evoked_plot_joint(
                evoked_diff,
                joint_png,
                title=(
                    f"Difference ({condition}, n={len(epochs_target)}/{len(epochs_standard)})"
                ),
            )

        write_evoked_monitor_json(
            work_dir,
            "channel_math_monitor.json",
            evoked=evoked_diff,
            n_epochs=len(epochs_target),
            n_epochs_total=n_before,
            n_epochs_standard=len(epochs_standard),
            condition=condition,
            joint_image="channel_math_joint.png" if joint_ok else "",
            plot_joint_requested=plot_joint,
            plot_joint_ok=joint_ok,
            operation="combine_evoked",
        )

        write_json(
            result_path,
            {
                "ok": True,
                "n_epochs_before": n_before,
                "n_epochs_after": len(epochs_target),
                "n_epochs": len(epochs_target),
                "n_epochs_standard": len(epochs_standard),
                "event_target": label_target,
                "event_standard": label_standard,
                "condition": condition,
                "plot_joint": joint_ok,
                "message": (
                    f"Channel Math: {label_target}({len(epochs_target)})"
                    f" - {label_standard}({len(epochs_standard)}) -> difference"
                    + (" + joint plot" if joint_ok else "")
                ),
            },
        )
        return 0
    except Exception as exc:
        write_json(result_path, {"ok": False, "error": str(exc)})
        print(f"channel_math_run: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())