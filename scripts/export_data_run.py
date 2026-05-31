#!/usr/bin/env python3
"""
BUILDER Export Data — write MNE Raw / Epochs / Evoked to disk (CSV, EDF, EEGLAB .set, FIF).

Reads pipeline work_dir without modifying it. Output path comes from params.json.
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
    load_meta,
    read_json,
    write_export_data_monitor_json,
    write_json,
)


def _format_key(params: dict) -> str:
    raw = (params.get("format") or "fif").strip().lower()
    aliases = {
        "mne": "fif",
        "fif": "fif",
        "edf": "edf",
        "csv": "csv",
        "set": "eeglab",
        "eeglab": "eeglab",
        ".fif": "fif",
        ".edf": "edf",
        ".csv": "csv",
        ".set": "eeglab",
    }
    return aliases.get(raw, raw)


def _ensure_extension(path: Path, fmt: str) -> Path:
    ext_map = {"fif": ".fif", "edf": ".edf", "csv": ".csv", "eeglab": ".set"}
    want = ext_map.get(fmt, ".fif")
    if path.suffix.lower() != want:
        return path.with_suffix(want)
    return path


def _detect_pipeline_object(work_dir: Path):
    import mne

    for name in ("evoked-diff.fif", "evoked-ave.fif", "evoked.fif"):
        p = work_dir / name
        if p.exists():
            ev = mne.read_evokeds(p, verbose=False)
            evoked = ev[0] if isinstance(ev, list) else ev
            return "evoked", evoked, name

    for name in ("epochs_clean.fif", "epochs.fif"):
        p = work_dir / name
        if p.exists():
            epochs = mne.read_epochs(p, preload=True, verbose=False)
            return "epochs", epochs, name

    raw, _, _ = build_raw_from_workdir(work_dir)
    return "raw", raw, "eeg.f32"


def _duration_sec(obj, object_type: str) -> float:
    if object_type == "raw":
        return float(obj.n_times) / float(obj.info["sfreq"])
    if object_type == "epochs":
        return float(len(obj)) * float(obj.times[-1] - obj.times[0] + 1.0 / obj.info["sfreq"])
    if object_type == "evoked":
        return float(obj.times[-1] - obj.times[0]) if len(obj.times) else 0.0
    return 0.0


def _n_channels(obj, object_type: str) -> int:
    if object_type == "evoked":
        return len(obj.ch_names)
    if object_type == "epochs":
        return len(obj.ch_names)
    return len(obj.ch_names)


def _export_csv(obj, object_type: str, out_path: Path) -> None:
    import numpy as np

    out_path.parent.mkdir(parents=True, exist_ok=True)
    if object_type == "raw":
        data = obj.get_data()
        times = obj.times
        header = "time_sec," + ",".join(obj.ch_names)
        rows = []
        for t_idx, t in enumerate(times):
            row = [f"{float(t):.6f}"] + [f"{float(data[ch, t_idx]):.9e}" for ch in range(data.shape[0])]
            rows.append(",".join(row))
        out_path.write_text(header + "\n" + "\n".join(rows), encoding="utf-8")
        return

    if object_type == "epochs":
        data = obj.get_data()  # (n_epochs, n_ch, n_times)
        times = obj.times
        header = "epoch,time_sec," + ",".join(obj.ch_names)
        rows = []
        for ep in range(data.shape[0]):
            for t_idx, t in enumerate(times):
                row = [str(ep), f"{float(t):.6f}"] + [
                    f"{float(data[ep, ch, t_idx]):.9e}" for ch in range(data.shape[1])
                ]
                rows.append(",".join(row))
        out_path.write_text(header + "\n" + "\n".join(rows), encoding="utf-8")
        return

    if object_type == "evoked":
        data = obj.get_data()  # (n_ch, n_times) or (n_conditions, n_ch, n_times)
        if data.ndim == 3:
            data = data[0]
        times = obj.times
        header = "time_sec," + ",".join(obj.ch_names)
        rows = []
        for t_idx, t in enumerate(times):
            row = [f"{float(t):.6f}"] + [f"{float(data[ch, t_idx]):.9e}" for ch in range(data.shape[0])]
            rows.append(",".join(row))
        out_path.write_text(header + "\n" + "\n".join(rows), encoding="utf-8")
        return

    raise RuntimeError(f"Unsupported object type for CSV: {object_type}")


def _export_fif(obj, object_type: str, out_path: Path) -> None:
    out_path.parent.mkdir(parents=True, exist_ok=True)
    if object_type == "raw":
        obj.save(out_path, overwrite=True, verbose=False)
        return
    if object_type == "epochs":
        obj.save(out_path, overwrite=True, verbose=False)
        return
    if object_type == "evoked":
        obj.save(out_path, overwrite=True, verbose=False)
        return
    raise RuntimeError(f"Unsupported object type for FIF: {object_type}")


def _export_edf(obj, object_type: str, out_path: Path) -> None:
    import mne

    out_path.parent.mkdir(parents=True, exist_ok=True)
    if object_type == "raw":
        mne.export.export_raw(
            obj,
            out_path.with_suffix(""),
            fmt="edf",
            overwrite=True,
            verbose=False,
        )
        return
    if object_type == "epochs":
        raws = [obj[i].as_type("raw") for i in range(len(obj))]
        if not raws:
            raise RuntimeError("No epochs to export as EDF.")
        raw_cat = mne.concatenate_raws(raws)
        mne.export.export_raw(
            raw_cat,
            out_path.with_suffix(""),
            fmt="edf",
            overwrite=True,
            verbose=False,
        )
        return
    if object_type == "evoked":
        raw_ev = obj.as_type("raw")
        mne.export.export_raw(
            raw_ev,
            out_path.with_suffix(""),
            fmt="edf",
            overwrite=True,
            verbose=False,
        )
        return
    raise RuntimeError(f"Unsupported object type for EDF: {object_type}")


def _export_eeglab(obj, object_type: str, out_path: Path) -> None:
    import mne

    out_path.parent.mkdir(parents=True, exist_ok=True)
    base = out_path.with_suffix("")
    if object_type == "raw":
        mne.export.export_raw(obj, base, fmt="eeglab", overwrite=True, verbose=False)
        return
    if object_type == "epochs":
        mne.export.export_epochs(obj, base, overwrite=True, verbose=False)
        return
    if object_type == "evoked":
        mne.export.export_evokeds(obj, base, overwrite=True, verbose=False)
        return
    raise RuntimeError(f"Unsupported object type for EEGLAB: {object_type}")


def _write_object(obj, object_type: str, fmt: str, out_path: Path) -> None:
    if fmt == "csv":
        _export_csv(obj, object_type, out_path)
    elif fmt == "fif":
        _export_fif(obj, object_type, out_path)
    elif fmt == "edf":
        _export_edf(obj, object_type, out_path)
    elif fmt == "eeglab":
        _export_eeglab(obj, object_type, out_path)
    else:
        raise RuntimeError(f"Unknown export format: {fmt}")


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: export_data_run.py <work_dir>", file=sys.stderr)
        return 2

    work_dir = Path(sys.argv[1])
    result_path = work_dir / "result.json"
    try:
        params = load_run_params(work_dir)
        fmt = _format_key(params)
        out_raw = (params.get("outputPath") or params.get("output_path") or "").strip()
        if not out_raw:
            raise RuntimeError("Output path is empty. Use Browse to choose a file.")

        out_path = _ensure_extension(Path(out_raw).expanduser(), fmt)
        obj_type, obj, source_file = _detect_pipeline_object(work_dir)
        meta = load_meta(work_dir)
        sfreq = float(meta.get("sfreq", obj.info["sfreq"]))

        _write_object(obj, obj_type, fmt, out_path)

        if not out_path.exists():
            raise RuntimeError(f"Export failed: {out_path} was not created.")

        size_bytes = out_path.stat().st_size
        n_ch = _n_channels(obj, obj_type)
        dur = _duration_sec(obj, obj_type)
        n_epochs = int(len(obj)) if obj_type == "epochs" else 0

        fmt_labels = {
            "csv": ".csv",
            "edf": ".edf",
            "eeglab": ".set (EEGLAB)",
            "fif": ".fif (MNE)",
        }
        fmt_label = fmt_labels.get(fmt, fmt)

        write_export_data_monitor_json(
            work_dir,
            object_type=obj_type,
            format_label=fmt_label,
            output_path=str(out_path.resolve()),
            n_channels=n_ch,
            duration_sec=dur,
            file_size_bytes=size_bytes,
            n_epochs=n_epochs,
            sfreq=sfreq,
            source_file=source_file,
        )

        size_mb = size_bytes / (1024.0 * 1024.0)
        msg = f"File exported successfully ({size_mb:.1f} MB)"
        write_json(
            result_path,
            {
                "ok": True,
                "message": msg,
                "object_type": obj_type,
                "format": fmt,
                "output_path": str(out_path.resolve()),
                "file_size_bytes": size_bytes,
                "file_size_mb": size_mb,
                "n_channels": n_ch,
                "duration_sec": dur,
            },
        )
        return 0
    except Exception as exc:
        write_json(result_path, {"ok": False, "error": str(exc)})
        print(str(exc), file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())