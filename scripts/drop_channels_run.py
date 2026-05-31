#!/usr/bin/env python3
"""
BUILDER Drop Channels — MNE Raw.drop_channels / Epochs.drop_channels.

Reads eeg.f32 + meta.json; optionally epochs.fif.
Writes reduced channel EEG, updated meta, drop_channels_monitor.json.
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
    render_drop_channels_summary_plot,
    save_epochs_bundle,
    volts_to_uv,
    write_drop_channels_monitor_json,
    write_eeg_f32,
    write_json,
    write_meta_channel_names,
)


def _parse_drop_list(params: dict) -> list[str]:
    raw = params.get("channelsToDrop")
    if raw is None:
        raw = params.get("dropChannels", [])
    if isinstance(raw, str):
        parts = [p.strip() for p in raw.replace(",", "|").split("|")]
        return [p for p in parts if p]
    if isinstance(raw, list):
        return [str(x).strip() for x in raw if str(x).strip()]
    return []


def _has_epochs(work_dir: Path) -> bool:
    return (work_dir / "epochs.fif").exists()


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: drop_channels_run.py <work_dir>", file=sys.stderr)
        return 2

    work_dir = Path(sys.argv[1])
    result_path = work_dir / "result.json"
    try:
        params = load_run_params(work_dir)
        meta = load_meta(work_dir)
        names_before = list(meta.get("channel_names") or [])
        if not names_before:
            n_ch = int(meta["n_channels"])
            names_before = [f"EEG{i+1:03d}" for i in range(n_ch)]

        to_drop = _parse_drop_list(params)
        ignore_missing = bool(params.get("ignoreMissing", True))
        drop_epochs = bool(params.get("dropEpochs", True))
        min_keep = max(1, int(params.get("minKeep", 1)))
        plot_summary = bool(params.get("plotSummary", True))

        if not to_drop:
            write_drop_channels_monitor_json(
                work_dir,
                ch_names_before=names_before,
                ch_names_after=names_before,
                dropped=[],
                plot_ok=False,
            )
            write_json(
                result_path,
                {
                    "ok": True,
                    "skipped": True,
                    "n_channels_before": len(names_before),
                    "n_channels_after": len(names_before),
                    "message": "No channels selected to drop",
                },
            )
            return 0

        name_set = {n for n in names_before}
        missing = [c for c in to_drop if c not in name_set]
        if missing and not ignore_missing:
            raise RuntimeError(f"Unknown channels: {', '.join(missing)}")

        drop_use = [c for c in to_drop if c in name_set]
        names_after = [n for n in names_before if n not in drop_use]
        if len(names_after) < min_keep:
            raise RuntimeError(
                f"Would keep {len(names_after)} channel(s) (min {min_keep}). "
                f"Drop fewer channels."
            )

        raw, _, _ = build_raw_from_workdir(work_dir)
        if drop_use:
            raw.drop_channels(drop_use, on_missing="ignore")
        data_v = raw.get_data()
        names_after_mne = list(raw.ch_names)
        write_eeg_f32(work_dir, volts_to_uv(data_v))
        write_meta_channel_names(
            work_dir,
            channel_names=names_after_mne,
            n_samples=int(raw.n_times),
        )

        epochs_dropped = False
        n_epochs = 0
        if drop_epochs and _has_epochs(work_dir) and drop_use:
            epochs = load_epochs_bundle(work_dir)
            n_epochs = len(epochs)
            epochs.drop_channels(drop_use, on_missing="ignore")
            save_epochs_bundle(work_dir, epochs)
            epochs_dropped = True
            clean_path = work_dir / "epochs_clean.fif"
            if clean_path.exists():
                clean_path.unlink()

        plot_ok = False
        plot_name = ""
        if plot_summary:
            png_path = work_dir / "drop_channels_summary.png"
            plot_ok = render_drop_channels_summary_plot(
                work_dir,
                ch_names_before=names_before,
                ch_names_after=names_after_mne,
                dropped=drop_use,
                out_png=png_path,
            )
            if plot_ok:
                plot_name = png_path.name

        write_drop_channels_monitor_json(
            work_dir,
            ch_names_before=names_before,
            ch_names_after=names_after_mne,
            dropped=drop_use,
            epochs_dropped=epochs_dropped,
            n_epochs=n_epochs,
            plot_png=plot_name,
            plot_ok=plot_ok,
        )

        msg = f"Dropped {len(drop_use)}: {', '.join(drop_use)} ({len(names_before)}->{len(names_after_mne)} ch)"
        write_json(
            result_path,
            {
                "ok": True,
                "n_channels_before": len(names_before),
                "n_channels_after": len(names_after_mne),
                "n_samples_before": int(meta.get("n_samples", 0)),
                "n_samples_after": int(raw.n_times),
                "dropped": drop_use,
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