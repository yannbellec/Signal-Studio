#!/usr/bin/env python3
"""
BUILDER Concatenate Epochs — MNE concatenate_epochs on multiple Epochs bundles.

Expects work_dir/epochs_inputs/epochs_input_0.fif, epochs_input_1.fif, ...
Writes merged epochs.fif, epochs_meta.json, concatenate_epochs_monitor.json.
"""
from __future__ import annotations

import sys
from pathlib import Path

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

from signalstudio_sdk.reject_io import load_run_params
from reject_common import (
    concatenate_epochs_compat,
    load_epochs_bundle,
    read_json,
    render_concatenate_epochs_summary_plot,
    save_epochs_bundle,
    write_concatenate_epochs_monitor_json,
    write_json,
)


def _collect_input_fif_paths(work_dir: Path) -> list[Path]:
    inputs_dir = work_dir / "epochs_inputs"
    if inputs_dir.is_dir():
        paths = sorted(inputs_dir.glob("epochs_input_*.fif"))
        if paths:
            return paths
    # Fallback: single primary epochs.fif only (no merge)
    primary = work_dir / "epochs.fif"
    if primary.exists():
        return [primary]
    return []


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: concatenate_epochs_run.py <work_dir>", file=sys.stderr)
        return 2

    work_dir = Path(sys.argv[1])
    result_path = work_dir / "result.json"
    try:
        import mne

        params = load_run_params(work_dir)
        paths = _collect_input_fif_paths(work_dir)
        if len(paths) < 2:
            raise RuntimeError(
                "Need at least two Epochs inputs (epochs_inputs/epochs_input_0.fif, "
                "epochs_input_1.fif). Connect IN A and IN B with Epoching upstream."
            )

        epochs_list = []
        counts_before: list[int] = []
        labels: list[str] = []
        for i, p in enumerate(paths):
            ep = mne.read_epochs(p, preload=True, verbose=False)
            epochs_list.append(ep)
            counts_before.append(len(ep))
            labels.append(f"input_{i}")

        require_same_channels = bool(params.get("requireSameChannels", True))
        if require_same_channels:
            ref_ch = list(epochs_list[0].ch_names)
            for j, ep in enumerate(epochs_list[1:], start=1):
                if list(ep.ch_names) != ref_ch:
                    raise RuntimeError(
                        f"Channel mismatch: input_0 has {len(ref_ch)} ch, input_{j} has "
                        f"{len(ep.ch_names)} ch. Align montages or disable require match."
                    )

        add_keys = bool(params.get("addKeys", True))
        copy_ann = str(params.get("copyAnnotations", "drop")).strip().lower()
        if copy_ann not in ("drop", "copy"):
            copy_ann = "drop"
        plot_summary = bool(params.get("plotSummary", True))

        merged = concatenate_epochs_compat(
            epochs_list,
            add_keys=add_keys,
            copy_annotations=copy_ann,
        )
        save_epochs_bundle(work_dir, merged)

        plot_ok = False
        plot_name = ""
        if plot_summary:
            png_path = work_dir / "concatenate_epochs_summary.png"
            plot_ok = render_concatenate_epochs_summary_plot(
                work_dir,
                input_labels=labels,
                n_epochs_per_input=counts_before,
                n_epochs_after=len(merged),
                out_png=png_path,
            )
            if plot_ok:
                plot_name = png_path.name

        write_concatenate_epochs_monitor_json(
            work_dir,
            input_labels=labels,
            n_epochs_per_input=counts_before,
            n_epochs_after=len(merged),
            add_keys=add_keys,
            copy_annotations=copy_ann,
            plot_png=plot_name,
            plot_ok=plot_ok,
        )

        total_before = sum(counts_before)
        msg = (
            f"Concatenated {len(paths)} inputs: {total_before} -> {len(merged)} epochs "
            f"({', '.join(str(c) for c in counts_before)})"
        )
        write_json(
            result_path,
            {
                "ok": True,
                "n_epochs_before": total_before,
                "n_epochs_after": len(merged),
                "n_inputs": len(paths),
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