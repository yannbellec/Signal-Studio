#!/usr/bin/env python3
"""
Signal Studio — universal EEG import bridge (MNE / pyxdf → HDF5 signal_studio_import_v1).

Stdout: NDJSON lines only (progress, done, error). Debug logs → stderr.
No silent decimation. OOM → explicit error.
"""
from __future__ import annotations

import argparse
import errno
import json
import os
import re
import sys
import tempfile
import uuid
from typing import Any, Dict, List, Optional, Tuple

import numpy as np

SCHEMA_VERSION = "signal_studio_import_v1"
MIN_XDF_EEG_HZ = 100.0
VALID_XDF_EEG_RATES = {250, 500, 1000}


def _log(msg: str) -> None:
    print(f"DEBUG: {msg}", file=sys.stderr)
    sys.stderr.flush()


def _emit(obj: Dict[str, Any]) -> None:
    print(json.dumps(obj, ensure_ascii=False), flush=True)


def _emit_progress(stage: str, percent: float) -> None:
    _emit({"type": "progress", "stage": stage, "percent": float(percent)})


def _emit_error(code: str, message: str) -> None:
    _emit({"type": "error", "code": code, "message": message})


def _resolve_source_path(path: str) -> str:
    p = os.path.abspath(os.path.expanduser(path))
    if not os.path.isfile(p):
        raise FileNotFoundError(f"Source file not found: {p}")
    return p


def _extension_lower(path: str) -> str:
    p = path.lower()
    if p.endswith(".edf.event"):
        return ".edf.event"
    base, ext = os.path.splitext(path)
    ext_l = ext.lower()
    if ext_l == ".txt":
        if base.lower().endswith(".vhdr"):
            return ".vhdr"
        if base.lower().endswith(".vmrk"):
            return ".vmrk"
    return ext_l


def _physionet_edf_event_sidecar_path(edf_path: str) -> Optional[str]:
    if not edf_path.lower().endswith(".edf"):
        return None
    sidecar = edf_path + ".event"
    return sidecar if os.path.isfile(sidecar) else None


def _markers_from_physionet_edf_event(path: str) -> Tuple[np.ndarray, List[str]]:
    with open(path, "rb") as f:
        data = f.read()
    pat = re.compile(rb"T([0-2])\s+duration:\s+([\d.]+)")
    onsets: List[float] = []
    descs: List[str] = []
    t = 0.0
    for m in pat.finditer(data):
        onsets.append(t)
        descs.append("T" + m.group(1).decode("ascii"))
        t += float(m.group(2))
    return np.asarray(onsets, dtype=np.float64), descs


def _merge_physionet_edf_event_sidecar(
    edf_path: str, onsets: np.ndarray, descs: List[str]
) -> Tuple[np.ndarray, List[str]]:
    sidecar = _physionet_edf_event_sidecar_path(edf_path)
    if sidecar is None:
        return onsets, descs
    sc_on, sc_desc = _markers_from_physionet_edf_event(sidecar)
    n_edf = len(onsets)
    n_sc = len(sc_on)
    if n_sc > n_edf or (n_edf <= 1 and n_sc > 0):
        return sc_on, sc_desc
    return onsets, descs


def _brainvision_header_path(path: str, ext: str) -> str:
    if ext == ".vhdr":
        return path
    if ext in (".eeg", ".dat", ".vmrk"):
        base = os.path.splitext(path)[0]
        for candidate in (base + ".vhdr", base + ".VHDR"):
            if os.path.isfile(candidate):
                return candidate
        vhdr_txt = base + ".vhdr.txt"
        if os.path.isfile(vhdr_txt):
            return vhdr_txt
    return path


def _data_to_microvolts(raw: Any) -> np.ndarray:
    """Return (n_channels, n_samples) float32 in µV."""
    import mne

    try:
        data = raw.get_data(units="uV")
    except (TypeError, ValueError):
        data = raw.get_data()
        data = np.asarray(data, dtype=np.float64) * 1e6

    data = np.asarray(data, dtype=np.float32)
    if data.ndim != 2:
        raise ValueError(f"Expected 2D EEG data, got shape {data.shape}")

    max_abs = float(np.max(np.abs(data))) if data.size else 0.0
    if max_abs > 1e7:
        _log(f"WARNING: very large amplitude max={max_abs} µV — check units")

    return data


def _annotations_to_markers(raw: Any) -> Tuple[np.ndarray, List[str]]:
    import mne

    if raw.annotations is None or len(raw.annotations) == 0:
        return np.array([], dtype=np.float64), []

    onsets = np.asarray(raw.annotations.onset, dtype=np.float64)
    descs = [str(d).strip() for d in raw.annotations.description]

    # Some EDF+ readers expose one long annotation; events_from_annotations can expand trials.
    if len(onsets) <= 1:
        try:
            events, event_id = mne.events_from_annotations(raw, verbose="ERROR")
            if len(events) > len(onsets):
                sfreq = float(raw.info["sfreq"])
                if sfreq > 0.0:
                    inv = {v: k for k, v in event_id.items()}
                    onsets = np.asarray([float(ev[0]) / sfreq for ev in events], dtype=np.float64)
                    descs = [str(inv.get(int(ev[2]), ev[2])) for ev in events]
        except Exception:
            pass

    return onsets, descs


def _channel_names_from_raw(raw: Any, n_channels: int) -> List[str]:
    names = [str(n).strip() for n in raw.ch_names[:n_channels]]
    for i, name in enumerate(names):
        if not name:
            names[i] = f"EEG {i + 1}"
    return names


def _montage_positions(raw: Any, n_channels: int) -> Optional[np.ndarray]:
    try:
        montage = raw.get_montage()
        if montage is None:
            return None
        pos = montage.get_positions()["ch_pos"]
        out = np.full((n_channels, 3), np.nan, dtype=np.float32)
        for i, ch in enumerate(raw.ch_names[:n_channels]):
            if ch in pos and pos[ch] is not None:
                out[i, :] = np.asarray(pos[ch], dtype=np.float32)[:3]
        if np.all(np.isnan(out)):
            return None
        return out
    except Exception as e:
        _log(f"montage skip: {e}")
        return None


def _load_mne_raw(path: str, ext: str) -> Tuple[Any, str]:
    import mne

    _emit_progress("read_raw", 15)
    if ext in (".edf",):
        raw = mne.io.read_raw_edf(path, preload=True, verbose="ERROR")
        fmt = "edf"
    elif ext in (".bdf",):
        raw = mne.io.read_raw_bdf(path, preload=True, verbose="ERROR")
        fmt = "bdf"
    elif ext in (".vhdr",):
        hdr = _brainvision_header_path(path, ext)
        raw = mne.io.read_raw_brainvision(hdr, preload=True, verbose="ERROR")
        fmt = "brainvision"
    elif ext in (".set",):
        raw = mne.io.read_raw_eeglab(path, preload=True, verbose="ERROR")
        fmt = "eeglab"
    elif ext in (".fif", ".fif.gz"):
        raw = mne.io.read_raw_fif(path, preload=True, verbose="ERROR")
        fmt = "fif"
    elif ext in (".cnt",):
        raw = mne.io.read_raw_cnt(path, preload=True, verbose="ERROR")
        fmt = "cnt"
    elif ext in (".gdf",):
        raw = mne.io.read_raw_gdf(path, preload=True, verbose="ERROR")
        fmt = "gdf"
    else:
        raw = mne.io.read_raw(path, preload=True, verbose="ERROR")
        fmt = ext.lstrip(".") or "unknown"
    return raw, fmt


def _xdf_get_stream_srate(stream: Dict[str, Any]) -> Optional[float]:
    try:
        info = stream.get("info") or {}
        ns = info.get("nominal_srate")
        if isinstance(ns, (list, tuple)) and len(ns) > 0:
            srate = float(ns[0])
        else:
            srate = float(ns)
        if srate <= 0 or srate < MIN_XDF_EEG_HZ:
            return None
        return srate
    except (TypeError, ValueError, IndexError):
        return None


def _xdf_stream_name(stream: Dict[str, Any], idx: int) -> str:
    info = stream.get("info") or {}
    name = info.get("name")
    if isinstance(name, (list, tuple)) and len(name) > 0:
        return str(name[0])
    if isinstance(name, str):
        return name
    return f"Stream {idx}"


def _xdf_stream_type(stream: Dict[str, Any]) -> Optional[str]:
    info = stream.get("info") or {}
    t = info.get("type")
    if isinstance(t, (list, tuple)) and len(t) > 0:
        return str(t[0]).strip()
    if isinstance(t, str):
        return t.strip()
    return None


def _select_xdf_eeg_stream(streams: List[Dict[str, Any]]) -> Dict[str, Any]:
    candidates: List[Tuple[float, int, Dict[str, Any]]] = []
    for idx, stream in enumerate(streams):
        stype = _xdf_stream_type(stream)
        srate = _xdf_get_stream_srate(stream)
        if stype == "EEG" and srate is not None:
            candidates.append((srate, idx, stream))

    if candidates:
        for preferred in VALID_XDF_EEG_RATES:
            for srate, _idx, stream in candidates:
                if abs(srate - preferred) < 0.5:
                    return stream
        candidates.sort(key=lambda x: -x[0])
        return candidates[0][2]

    for idx, stream in enumerate(streams):
        srate = _xdf_get_stream_srate(stream)
        if srate is not None:
            return stream

    for idx, stream in enumerate(streams):
        name = _xdf_stream_name(stream, idx)
        srate = _xdf_get_stream_srate(stream)
        if srate is not None and "EEG" in name.upper():
            return stream

    raise ValueError("No EEG stream found in XDF file (need stream >= 100 Hz).")


def _xdf_extract_channel_names(stream: Dict[str, Any], n_channels: int) -> List[str]:
    names: Optional[List[str]] = None
    info = stream.get("info") or {}
    desc = info.get("desc") or {}
    channels = desc.get("channels") or {}
    ch_list = channels.get("channel")
    if isinstance(ch_list, list):
        names = []
        for ch in ch_list:
            if isinstance(ch, dict):
                label = ch.get("label") or ch.get("name")
                if isinstance(label, (list, tuple)) and label:
                    label = label[0]
                names.append(str(label).strip() if label else "")
            if names is not None and len(names) >= n_channels:
                break
    if names and len(names) == n_channels:
        return [n if n else f"EEG {i+1}" for i, n in enumerate(names)]
    return [f"EEG {i + 1}" for i in range(n_channels)]


def _xdf_marker_streams(streams: List[Dict[str, Any]], eeg_stream: Dict[str, Any]) -> List[Tuple[float, str]]:
    markers: List[Tuple[float, str]] = []
    for idx, stream in enumerate(streams):
        if stream is eeg_stream:
            continue
        ts = stream.get("time_stamps")
        series = stream.get("time_series")
        if ts is None or series is None:
            continue
        ts = np.asarray(ts, dtype=np.float64).ravel()
        series = np.asarray(series)
        if series.ndim == 1:
            series = series.reshape(-1, 1)
        n = min(len(ts), series.shape[0])
        name = _xdf_stream_name(stream, idx)
        for i in range(n):
            val = series[i, 0] if series.shape[1] > 0 else 0
            try:
                label = str(val).strip()
            except Exception:
                label = name
            if not label:
                label = name
            markers.append((float(ts[i]), label))
    markers.sort(key=lambda x: x[0])
    return markers


def _load_xdf(path: str) -> Tuple[np.ndarray, List[str], float, np.ndarray, List[str], str]:
    import mne
    import pyxdf

    _emit_progress("read_xdf", 10)
    streams, _header = pyxdf.load_xdf(path, dejitter_timestamps=True, synchronize_clocks=True)
    eeg_stream = _select_xdf_eeg_stream(streams)

    eeg_data = np.asarray(eeg_stream["time_series"], dtype=np.float64)
    timestamps = np.asarray(eeg_stream["time_stamps"], dtype=np.float64).ravel()
    if eeg_data.ndim == 1:
        eeg_data = eeg_data.reshape(-1, 1)

    srate = float(eeg_stream["info"]["nominal_srate"][0])
    if srate < MIN_XDF_EEG_HZ:
        raise ValueError(f"XDF EEG stream rate {srate} Hz is below minimum {MIN_XDF_EEG_HZ} Hz")

    n_samples, n_channels = eeg_data.shape
    channel_names = _xdf_extract_channel_names(eeg_stream, n_channels)

    # (channels, samples) — assume XDF stored in V or µV; scale heuristically
    data_c_s = eeg_data.T.astype(np.float32)
    max_abs = float(np.max(np.abs(data_c_s))) if data_c_s.size else 0.0
    if max_abs < 1.0:
        data_c_s = data_c_s * 1e6

    info = mne.create_info(channel_names, sfreq=srate, ch_types="eeg")
    raw = mne.io.RawArray(data_c_s, info, verbose="ERROR")

    xdf_markers = _xdf_marker_streams(streams, eeg_stream)
    ann_onsets = np.array([m[0] for m in xdf_markers], dtype=np.float64) if xdf_markers else np.array([])
    ann_descs = [m[1] for m in xdf_markers]

    return data_c_s, channel_names, srate, ann_onsets, ann_descs, "xdf"


def _load_csv(path: str) -> Tuple[np.ndarray, List[str], float, np.ndarray, List[str], str]:
    import mne
    import pandas as pd

    _emit_progress("read_csv", 15)
    df = pd.read_csv(path, sep=None, engine="python")
    cols = [str(c).strip() for c in df.columns]
    col_lower = [c.lower() for c in cols]

    time_idx = -1
    for i, cl in enumerate(col_lower):
        if cl in ("time", "timestamp", "sec", "seconds", "t"):
            time_idx = i
            break

    eeg_indices: List[int] = []
    channel_names: List[str] = []
    for i, cl in enumerate(col_lower):
        if i == time_idx:
            continue
        if cl in ("marker", "trigger", "event", "status"):
            continue
        eeg_indices.append(i)
        channel_names.append(cols[i])

    if not eeg_indices:
        raise ValueError("No EEG columns found in CSV")

    eeg_df = df.iloc[:, eeg_indices].apply(pd.to_numeric, errors="coerce").fillna(0.0)
    data = eeg_df.to_numpy(dtype=np.float32).T
    n_channels, n_samples = data.shape

    if time_idx >= 0:
        times = pd.to_numeric(df.iloc[:, time_idx], errors="coerce").to_numpy(dtype=np.float64)
        times = times[np.isfinite(times)]
        if len(times) > 1 and times[-1] > times[0]:
            srate = (len(times) - 1) / (times[-1] - times[0])
        else:
            srate = 250.0
    else:
        srate = 250.0

    max_abs = float(np.max(np.abs(data))) if data.size else 0.0
    if max_abs < 1.0:
        data = data * 1e6

    info = mne.create_info(channel_names, sfreq=float(srate), ch_types="eeg")
    raw = mne.io.RawArray(data, info, verbose="ERROR")
    onsets, descs = _annotations_to_markers(raw)
    return data, channel_names, float(srate), onsets, descs, "csv"


def _load_fdt_standalone(path: str, nbchan: int, srate: float) -> Tuple[np.ndarray, List[str], float, np.ndarray, List[str], str]:
    import mne

    n_floats = os.path.getsize(path) // 4
    if n_floats % nbchan != 0:
        raise ValueError(f"FDT size not divisible by nbchan={nbchan}")
    pnts = n_floats // nbchan
    flat = np.fromfile(path, dtype=np.float32)
    data = flat.reshape(nbchan, pnts, order="C").astype(np.float32)
    max_abs = float(np.max(np.abs(data))) if data.size else 0.0
    if max_abs < 1.0:
        data = data * 1e6
    channel_names = [f"CH{i + 1}" for i in range(nbchan)]
    info = mne.create_info(channel_names, sfreq=srate, ch_types="eeg")
    mne.io.RawArray(data, info, verbose="ERROR")
    return data, channel_names, srate, np.array([], dtype=np.float64), [], "fdt"


def _export_hdf5(
    out_path: str,
    source_path: str,
    source_format: str,
    data_uv: np.ndarray,
    channel_names: List[str],
    sample_rate: float,
    marker_times: np.ndarray,
    marker_descs: List[str],
    montage_xyz: Optional[np.ndarray],
) -> None:
    import h5py

    _emit_progress("export_hdf5", 85)
    n_channels, n_samples = data_uv.shape
    total_duration = n_samples / sample_rate if sample_rate > 0 else 0.0

    with h5py.File(out_path, "w") as f:
        f.attrs["schema_version"] = SCHEMA_VERSION
        f.attrs["source_path"] = source_path
        f.attrs["source_format"] = source_format
        f.attrs["unit"] = "uV"

        meta = f.create_group("metadata")
        meta.attrs["sample_rate"] = float(sample_rate)
        meta.attrs["n_channels"] = int(n_channels)
        meta.attrs["n_samples"] = int(n_samples)
        meta.attrs["total_duration"] = float(total_duration)

        dt = h5py.string_dtype(encoding="utf-8")
        meta.create_dataset("channel_names", data=np.array(channel_names, dtype=object), dtype=dt)

        data_grp = f.create_group("data")
        data_grp.create_dataset(
            "eeg",
            data=data_uv.astype(np.float32, copy=False),
            compression="gzip",
            compression_opts=4,
        )

        if len(marker_times) > 0:
            mk = f.create_group("markers")
            mk.create_dataset("times", data=marker_times.astype(np.float64))
            desc_clean = [str(d) for d in marker_descs[: len(marker_times)]]
            while len(desc_clean) < len(marker_times):
                desc_clean.append("")
            mk.create_dataset("descriptions", data=np.array(desc_clean, dtype=object), dtype=dt)

        if montage_xyz is not None:
            f.create_group("montage").create_dataset("positions", data=montage_xyz.astype(np.float32))


def convert_source(
    source_path: str,
    output_path: Optional[str] = None,
    nbchan: int = 0,
    srate: float = 0.0,
) -> str:
    path = _resolve_source_path(source_path)
    ext = _extension_lower(path)

    if ext == ".fdt":
        set_sibling = os.path.splitext(path)[0] + ".set"
        if os.path.isfile(set_sibling):
            raw, fmt = _load_mne_raw(set_sibling, ".set")
            data_uv = _data_to_microvolts(raw)
            channel_names = _channel_names_from_raw(raw, data_uv.shape[0])
            sfreq = float(raw.info["sfreq"])
            onsets, descs = _annotations_to_markers(raw)
            montage = _montage_positions(raw, data_uv.shape[0])
        else:
            if nbchan < 1 or srate <= 0:
                raise ValueError("FDT without .set requires --nbchan and --srate")
            data_uv, channel_names, sfreq, onsets, descs, fmt = _load_fdt_standalone(path, nbchan, srate)
            montage = None
    elif ext == ".xdf":
        data_uv, channel_names, sfreq, onsets, descs, fmt = _load_xdf(path)
        montage = None
    elif ext == ".csv":
        data_uv, channel_names, sfreq, onsets, descs, fmt = _load_csv(path)
        montage = None
    elif ext in (".eeg", ".dat", ".vmrk"):
        hdr = _brainvision_header_path(path, ext)
        raw, fmt = _load_mne_raw(hdr, ".vhdr")
        data_uv = _data_to_microvolts(raw)
        channel_names = _channel_names_from_raw(raw, data_uv.shape[0])
        sfreq = float(raw.info["sfreq"])
        onsets, descs = _annotations_to_markers(raw)
        montage = _montage_positions(raw, data_uv.shape[0])
    else:
        raw, fmt = _load_mne_raw(path, ext)
        _emit_progress("normalize", 50)
        data_uv = _data_to_microvolts(raw)
        channel_names = _channel_names_from_raw(raw, data_uv.shape[0])
        sfreq = float(raw.info["sfreq"])
        onsets, descs = _annotations_to_markers(raw)
        if ext == ".edf":
            onsets, descs = _merge_physionet_edf_event_sidecar(path, onsets, descs)
        montage = _montage_positions(raw, data_uv.shape[0])

    if output_path is None:
        output_path = os.path.join(
            tempfile.gettempdir(),
            f"signal_studio_import_{uuid.uuid4().hex}.h5",
        )

    _export_hdf5(
        output_path,
        path,
        fmt,
        data_uv,
        channel_names,
        sfreq,
        onsets,
        descs,
        montage,
    )
    return output_path


def main() -> int:
    parser = argparse.ArgumentParser(description="Signal Studio universal EEG → HDF5 bridge")
    parser.add_argument("source_path", help="Input EEG file")
    parser.add_argument("--output", "-o", help="Output .h5 path (default: temp file)")
    parser.add_argument("--nbchan", type=int, default=0, help="FDT channel count (orphan .fdt)")
    parser.add_argument("--srate", type=float, default=0.0, help="FDT sample rate Hz (orphan .fdt)")
    args = parser.parse_args()

    try:
        _emit_progress("start", 0)
        out = convert_source(
            args.source_path,
            output_path=args.output,
            nbchan=args.nbchan,
            srate=args.srate,
        )

        import h5py

        with h5py.File(out, "r") as f:
            meta = f["metadata"]
            n_ch = int(meta.attrs["n_channels"])
            n_samp = int(meta.attrs["n_samples"])
            sr = float(meta.attrs["sample_rate"])

        _emit(
            {
                "type": "done",
                "hdf5_path": out,
                "n_channels": n_ch,
                "n_samples": n_samp,
                "sample_rate": sr,
            }
        )
        return 0

    except MemoryError as e:
        _emit_error("OUT_OF_MEMORY", f"Not enough memory to load file: {e}")
        return 1
    except OSError as e:
        # ENOMEM (12) when the OS refuses allocation — common on huge preload.
        if getattr(e, "errno", None) == errno.ENOMEM:
            _emit_error(
                "OUT_OF_MEMORY",
                "Not enough memory to load file (OS cannot allocate).",
            )
            return 1
        _emit_error("IMPORT_FAILED", str(e))
        return 1
    except FileNotFoundError as e:
        _emit_error("FILE_NOT_FOUND", str(e))
        return 1
    except ValueError as e:
        _emit_error("VALIDATION_ERROR", str(e))
        return 1
    except Exception as e:
        _emit_error("IMPORT_FAILED", str(e))
        return 1


if __name__ == "__main__":
    sys.exit(main())
