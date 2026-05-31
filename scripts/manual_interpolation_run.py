#!/usr/bin/env python3
"""
BUILDER Manual Interpolation — MNE interpolate_bads (spherical spline).

Reads eeg.f32 + meta.json; optionally epochs.fif.
Marks user-selected channels as bad, interpolates, writes back pipeline data.
"""
from __future__ import annotations

import sys
from pathlib import Path

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

from signalstudio_sdk.reject_io import load_run_params
from reject_common import (
    apply_safe_montage,
    build_raw_from_workdir,
    load_epochs_bundle,
    load_meta,
    read_json,
    render_manual_interpolation_topoplot,
    save_epochs_bundle,
    volts_to_uv,
    write_eeg_f32,
    write_json,
    write_manual_interpolation_monitor_json,
    write_meta_channel_names,
)


def _parse_bad_list(params: dict) -> list[str]:
    raw = params.get("badChannels") or params.get("channelsToRepair") or []
    if isinstance(raw, str):
        parts = [p.strip() for p in raw.replace(",", "|").split("|")]
        return [p for p in parts if p]
    if isinstance(raw, list):
        return [str(x).strip() for x in raw if str(x).strip()]
    return []


def _has_epochs(work_dir: Path) -> bool:
    return (work_dir / "epochs.fif").exists() or (work_dir / "epochs_clean.fif").exists()


def _load_epochs_any(work_dir: Path):
    import mne

    clean = work_dir / "epochs_clean.fif"
    if clean.exists():
        return mne.read_epochs(clean, preload=True, verbose=False)
    return load_epochs_bundle(work_dir)


def _extract_ch_positions(info) -> list[dict]:
    out: list[dict] = []
    for ch in info["chs"]:
        if ch["kind"] != 2:  # FIFFV_EEG_CH
            continue
        loc = ch["loc"]
        if loc is None or len(loc) < 3:
            continue
        out.append(
            {
                "name": ch["ch_name"],
                "x_m": float(loc[0]),
                "y_m": float(loc[1]),
                "z_m": float(loc[2]),
            }
        )
    return out


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: manual_interpolation_run.py <work_dir>", file=sys.stderr)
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

        bads = _parse_bad_list(params)
        ignore_missing = bool(params.get("ignoreMissing", True))
        interpolate_epochs = bool(params.get("interpolateEpochs", True))
        plot_topo = bool(params.get("plotTopo", True))

        if not bads:
            write_manual_interpolation_monitor_json(
                work_dir,
                ch_names=names_before,
                repaired=[],
                ch_positions=_extract_ch_positions(
                    build_raw_from_workdir(work_dir)[0].info
                ),
                plot_ok=False,
            )
            write_json(
                result_path,
                {
                    "ok": True,
                    "skipped": True,
                    "n_channels": len(names_before),
                    "message": "No bad channels selected",
                },
            )
            return 0

        name_set = {n for n in names_before}
        missing = [c for c in bads if c not in name_set]
        if missing and not ignore_missing:
            raise RuntimeError(f"Unknown channels: {', '.join(missing)}")
        bads_use = [c for c in bads if c in name_set]
        if not bads_use:
            raise RuntimeError("None of the selected bad channels exist in the recording.")

        raw, _, _ = build_raw_from_workdir(work_dir)
        apply_safe_montage(raw)
        raw.info["bads"] = list(bads_use)
        raw.interpolate_bads(reset_bads=True, verbose=False)

        data_v = raw.get_data()
        names_after = list(raw.ch_names)
        write_eeg_f32(work_dir, volts_to_uv(data_v))
        write_meta_channel_names(
            work_dir,
            channel_names=names_after,
            n_samples=int(raw.n_times),
        )

        epochs_updated = False
        n_epochs = 0
        if interpolate_epochs and _has_epochs(work_dir):
            epochs = _load_epochs_any(work_dir)
            n_epochs = len(epochs)
            apply_safe_montage(epochs)
            epochs.info["bads"] = list(bads_use)
            epochs.interpolate_bads(reset_bads=True, verbose=False)
            save_epochs_bundle(work_dir, epochs)
            epochs_updated = True
            clean_path = work_dir / "epochs_clean.fif"
            if clean_path.exists():
                clean_path.unlink()
            info_for_plot = epochs.info
        else:
            info_for_plot = raw.info

        ch_xy = _extract_ch_positions(info_for_plot)
        plot_ok = False
        plot_name = ""
        if plot_topo:
            png_path = work_dir / "manual_interpolation_topoplot.png"
            plot_ok = render_manual_interpolation_topoplot(
                info_for_plot,
                repaired=bads_use,
                out_png=png_path,
            )
            if plot_ok:
                plot_name = png_path.name

        write_manual_interpolation_monitor_json(
            work_dir,
            ch_names=names_after,
            repaired=bads_use,
            ch_positions=ch_xy,
            epochs_updated=epochs_updated,
            n_epochs=n_epochs,
            plot_png=plot_name,
            plot_ok=plot_ok,
        )

        msg = (
            f"Interpolated {len(bads_use)} channel(s): {', '.join(bads_use)} "
            f"(spherical spline)"
        )
        write_json(
            result_path,
            {
                "ok": True,
                "n_channels_before": len(names_before),
                "n_channels_after": len(names_after),
                "n_repaired": len(bads_use),
                "repaired": bads_use,
                "epochs_updated": epochs_updated,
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