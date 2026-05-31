#!/usr/bin/env python3
"""
BUILDER Averaging (Evoked) — MNE epochs.average() + plot_joint artifacts.

Reads epochs.fif (or epochs_clean.fif), params.json
Writes averaging_monitor.json, averaging_joint.png, evoked-ave.fif, result.json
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
    write_averaging_monitor_json,
    write_json,
)


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: averaging_run.py <work_dir>", file=sys.stderr)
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
        if len(epochs_use) < min_epochs:
            raise RuntimeError(
                f"Only {len(epochs_use)} epochs for '{condition}' (min {min_epochs})."
            )

        evoked = epochs_use.average()
        evoked.save(work_dir / "evoked-ave.fif", overwrite=True)

        plot_joint = bool(params.get("plotJoint", True))
        joint_png = work_dir / "averaging_joint.png"
        joint_ok = False
        if plot_joint:
            joint_ok = render_evoked_plot_joint(
                evoked,
                joint_png,
                title=f"Evoked ({condition}, n={len(epochs_use)})",
            )

        write_averaging_monitor_json(
            work_dir,
            evoked=evoked,
            n_epochs=len(epochs_use),
            n_epochs_total=n_before,
            condition=condition,
            joint_image="averaging_joint.png" if joint_ok else "",
            plot_joint_requested=plot_joint,
            plot_joint_ok=joint_ok,
        )

        write_json(
            result_path,
            {
                "ok": True,
                "n_epochs_before": n_before,
                "n_epochs_after": len(epochs_use),
                "n_epochs": len(epochs_use),
                "condition": condition,
                "plot_joint": joint_ok,
                "message": (
                    f"Averaging: {len(epochs_use)} epochs"
                    f" ({condition}) -> evoked"
                    + (" + joint plot" if joint_ok else "")
                ),
            },
        )
        return 0
    except Exception as exc:
        write_json(result_path, {"ok": False, "error": str(exc)})
        print(f"averaging_run: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())