"""
Extract event/marker times from EEG / marker files for Signal Studio.

Output JSON on stdout:
  { "markers": [{"time": float, "text": str}, ...], "source": str, "error": null|str }

C++ handles: .vmrk, .vhdr, .csv, .tsv, .txt, .json, .h5
This script: .edf, .bdf, .set, .xdf, .fif, .mat, and fallback table/text/json.
"""
from __future__ import annotations

import csv
import json
import os
import sys
import time
import datetime
import re
from typing import Any, List, Dict, Optional, Tuple


def _stream_info_field(stream: dict, key: str) -> Optional[str]:
    info = stream.get("info") or {}
    val = info.get(key)
    if isinstance(val, list) and val:
        return str(val[0]).strip()
    if isinstance(val, str):
        return val.strip()
    return None


def _stream_nominal_srate(stream: dict) -> float:
    info = stream.get("info") or {}
    val = info.get("nominal_srate")
    try:
        if isinstance(val, list) and val:
            return float(val[0])
        if isinstance(val, (int, float)):
            return float(val)
    except (TypeError, ValueError):
        pass
    return 0.0


def _is_marker_like_stream(stream: dict) -> bool:
    stype = (_stream_info_field(stream, "type") or "").lower()
    name = (_stream_info_field(stream, "name") or "").lower()
    if stype in ("markers", "marker", "events", "event", "stim"):
        return True
    if "marker" in name or "event" in name or "trigger" in name or name.startswith("m_"):
        return True
    srate = _stream_nominal_srate(stream)
    if srate > 0.0 and srate < 100.0 and stype not in ("eeg",):
        if "eeg" not in name:
            return True
    return False


def _markers_from_xdf(path: str) -> Tuple[List[Dict[str, Any]], str]:
    import pyxdf

    streams, _header = pyxdf.load_xdf(path)
    out: List[Dict[str, Any]] = []
    for stream in streams:
        if not _is_marker_like_stream(stream):
            continue
        ts = stream.get("time_stamps")
        data = stream.get("time_series")
        if ts is None or len(ts) == 0:
            continue
        n = len(ts)
        for i in range(n):
            t = float(ts[i])
            text = ""
            if data is not None:
                try:
                    import numpy as np

                    row = np.asarray(data)
                    if row.ndim == 2 and row.shape[0] > i:
                        cell = row[i, 0] if row.shape[1] > 0 else row[i]
                    elif row.ndim == 1 and row.shape[0] > i:
                        cell = row[i]
                    else:
                        cell = row.flat[i] if row.size > i else ""
                    if isinstance(cell, (bytes, bytearray)):
                        text = cell.decode("utf-8", errors="replace").strip()
                    else:
                        text = str(cell).strip()
                except Exception:
                    text = str(data).strip()
            if not text:
                text = f"EVT_{i + 1}"
            out.append({"time": t, "text": text})
    out.sort(key=lambda m: m["time"])
    return out, "xdf"


def _physionet_edf_event_sidecar_path(edf_path: str) -> Optional[str]:
    if not edf_path.lower().endswith(".edf"):
        return None
    sidecar = edf_path + ".event"
    return sidecar if os.path.isfile(sidecar) else None


def _markers_from_physionet_edf_event(path: str) -> Tuple[List[Dict[str, Any]], str]:
    with open(path, "rb") as f:
        data = f.read()
    pat = re.compile(rb"T([0-2])\s+duration:\s+([\d.]+)")
    out: List[Dict[str, Any]] = []
    t = 0.0
    for m in pat.finditer(data):
        out.append({"time": t, "text": "T" + m.group(1).decode("ascii")})
        t += float(m.group(2))
    return out, "physionet_edf_event"


def _merge_physionet_edf_event_sidecar(
    edf_path: str, markers: List[Dict[str, Any]], source: str
) -> Tuple[List[Dict[str, Any]], str]:
    sidecar = _physionet_edf_event_sidecar_path(edf_path)
    if sidecar is None:
        return markers, source
    sc_markers, sc_source = _markers_from_physionet_edf_event(sidecar)
    n_edf = len(markers)
    n_sc = len(sc_markers)
    if n_sc > n_edf or (n_edf <= 1 and n_sc > 0):
        return sc_markers, sc_source + "_sidecar"
    return markers, source


def _markers_from_mne_raw(path: str, loader: str) -> Tuple[List[Dict[str, Any]], str]:
    import mne

    if loader == "eeglab":
        raw = mne.io.read_raw_eeglab(path, preload=False, verbose="ERROR")
    elif loader == "bdf":
        raw = mne.io.read_raw_bdf(path, preload=False, verbose="ERROR")
    elif loader == "fif":
        raw = mne.io.read_raw_fif(path, preload=False, verbose="ERROR")
    else:
        raw = mne.io.read_raw_edf(path, preload=False, verbose="ERROR")

    out: List[Dict[str, Any]] = []
    ann = raw.annotations
    if ann is not None and len(ann) > 0:
        for onset, duration, desc in zip(ann.onset, ann.duration, ann.description):
            text = str(desc).strip() if desc is not None else ""
            if not text:
                text = "event"
            out.append({"time": float(onset), "text": text})

        if len(out) <= 1:
            try:
                events, event_id = mne.events_from_annotations(raw, verbose="ERROR")
                if len(events) > len(out):
                    sfreq = float(raw.info["sfreq"])
                    inv = {v: k for k, v in event_id.items()}
                    out = []
                    for ev in events:
                        if len(ev) < 3:
                            continue
                        t_sec = float(ev[0]) / sfreq if sfreq > 0 else 0.0
                        out.append({"time": t_sec, "text": str(inv.get(int(ev[2]), ev[2]))})
            except Exception:
                pass

        if out:
            return out, f"mne_{loader}_annotations"

    try:
        events, event_id = mne.events_from_annotations(raw, verbose="ERROR")
        inv = {v: k for k, v in event_id.items()}
        sfreq = float(raw.info["sfreq"])
        for ev in events:
            if len(ev) < 3:
                continue
            sample, _prev, code = int(ev[0]), int(ev[1]), int(ev[2])
            t_sec = sample / sfreq if sfreq > 0 else 0.0
            text = str(inv.get(code, code))
            out.append({"time": t_sec, "text": text})
        if out:
            return out, f"mne_{loader}_events"
    except Exception:
        pass

    return out, f"mne_{loader}_none"


def _markers_from_mat(path: str) -> Tuple[List[Dict[str, Any]], str]:
    from scipy.io import loadmat

    mat = loadmat(path, struct_as_record=False, squeeze_me=True)
    if "event" in mat:
        ev = mat["event"]
    elif "events" in mat:
        ev = mat["events"]
    else:
        return [], "mat_none"

    out: List[Dict[str, Any]] = []
    try:
        latency = getattr(ev, "latency", None)
        type_ = getattr(ev, "type", None)
        if latency is None:
            return [], "mat_no_latency"
        import numpy as np

        lat = np.atleast_1d(np.asarray(latency, dtype=np.float64)).ravel()
        if type_ is not None:
            types = np.atleast_1d(type_).ravel()
        else:
            types = [f"EVT_{i + 1}" for i in range(len(lat))]
        for i, t in enumerate(lat):
            text = str(types[i]) if i < len(types) else f"EVT_{i + 1}"
            out.append({"time": float(t), "text": text})
    except Exception:
        return [], "mat_parse_error"
    return out, "mat_event"


def _markers_from_table_file(path: str, sfreq_hint: float) -> Tuple[List[Dict[str, Any]], str]:
    ext = os.path.splitext(path)[1].lower()
    delim = "\t" if ext == ".tsv" else ","
    rows: list[dict[str, str]] = []
    with open(path, newline="", encoding="utf-8", errors="replace") as f:
        reader = csv.DictReader(f, delimiter=delim)
        if reader.fieldnames is None:
            return [], "table_no_header"
        for row in reader:
            rows.append({k.strip().lower(): (v or "").strip() for k, v in row.items() if k})

    if not rows:
        return [], "table_empty"

    def col(*names: str) -> Optional[str]:
        for n in names:
            if n in rows[0]:
                return n
        return None

    onset_k = col("onset", "time", "latency", "timestamp", "t", "seconds", "sec")
    type_k = col("trial_type", "type", "event", "label", "description", "value", "code", "name")
    sample_k = col("sample", "samples", "point", "index")
    if onset_k is None and sample_k is None:
        return [], "table_no_onset"

    sfreq = sfreq_hint if sfreq_hint > 0 else 250.0
    out: List[Dict[str, Any]] = []
    for row in rows:
        t = 0.0
        if onset_k is not None and row.get(onset_k, "") != "":
            t = float(row[onset_k])
        elif sample_k is not None and row.get(sample_k, "") != "":
            t = float(row[sample_k]) / sfreq
        else:
            continue
        if t > 1e6:
            t /= sfreq
        text = row.get(type_k, "event") if type_k else "event"
        if not text:
            text = "event"
        out.append({"time": t, "text": text})
    return out, "table_python"


def _markers_from_json_file(path: str) -> Tuple[List[Dict[str, Any]], str]:
    with open(path, encoding="utf-8", errors="replace") as f:
        root = json.load(f)
    out: List[Dict[str, Any]] = []
    if isinstance(root, list):
        items = root
    elif isinstance(root, dict):
        items = root.get("markers") or root.get("events") or []
    else:
        return [], "json_invalid"
    for item in items:
        if not isinstance(item, dict):
            continue
        t = float(item.get("time", item.get("onset", item.get("latency", 0))))
        text = str(
            item.get("text")
            or item.get("trial_type")
            or item.get("label")
            or item.get("type")
            or "event"
        ).strip()
        if not text:
            text = "event"
        out.append({"time": t, "text": text})
    return out, "json_python"


def _markers_from_text_file(path: str, sfreq_hint: float) -> Tuple[List[Dict[str, Any]], str]:
    out: List[Dict[str, Any]] = []
    sfreq = sfreq_hint if sfreq_hint > 0 else 250.0
    with open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            line = line.strip()
            if not line or line.startswith("#"):
                continue
            parts = line.split()
            if len(parts) < 1:
                continue
            t = float(parts[0])
            text = parts[1] if len(parts) > 1 else "event"
            if t > 1e6:
                t /= sfreq
            out.append({"time": t, "text": text})
    return out, "text_python"


def load_markers(path: str, sfreq_hint: float = 0.0, duration_hint: float = 0.0) -> Tuple[List[Dict[str, Any]], str, Optional[str]]:
    path_lower = path.lower()
    if path_lower.endswith(".edf.event"):
        try:
            markers, source = _markers_from_physionet_edf_event(path)
            return markers, source, None
        except Exception as e:
            return [], "", str(e)

    ext = os.path.splitext(path)[1].lower()

    if ext == ".xdf":
        try:
            markers, source = _markers_from_xdf(path)
            return markers, source, None
        except ImportError:
            return [], "", "pyxdf not installed (pip install pyxdf)"
        except Exception as e:
            return [], "", str(e)

    if ext in (".edf", ".bdf"):
        try:
            loader = "bdf" if ext == ".bdf" else "edf"
            markers, source = _markers_from_mne_raw(path, loader)
            if ext == ".edf":
                markers, source = _merge_physionet_edf_event_sidecar(path, markers, source)
            return markers, source, None
        except ImportError:
            return [], "", "mne not installed (pip install mne)"
        except Exception as e:
            return [], "", str(e)

    if ext == ".set":
        try:
            markers, source = _markers_from_mne_raw(path, "eeglab")
            return markers, source, None
        except ImportError:
            return [], "", "mne not installed (pip install mne)"
        except Exception as e:
            return [], "", str(e)

    if ext == ".fif":
        try:
            markers, source = _markers_from_mne_raw(path, "fif")
            return markers, source, None
        except ImportError:
            return [], "", "mne not installed (pip install mne)"
        except Exception as e:
            return [], "", str(e)

    if ext == ".mat":
        try:
            markers, source = _markers_from_mat(path)
            return markers, source, None
        except ImportError:
            return [], "", "scipy not installed (pip install scipy)"
        except Exception as e:
            return [], "", str(e)

    if ext in (".csv", ".tsv"):
        try:
            markers, source = _markers_from_table_file(path, sfreq_hint)
            return markers, source, None
        except Exception as e:
            return [], "", str(e)

    if ext == ".json":
        try:
            markers, source = _markers_from_json_file(path)
            return markers, source, None
        except Exception as e:
            return [], "", str(e)

    if ext in (".txt", ".log"):
        try:
            markers, source = _markers_from_text_file(path, sfreq_hint)
            return markers, source, None
        except Exception as e:
            return [], "", str(e)

    return [], "", f"unsupported extension for Python events loader: {ext}"


if __name__ == "__main__":
    log_filepath = os.path.join(
        os.path.dirname(os.path.abspath(__file__)),
        f"events_loader_error_{datetime.datetime.now().strftime('%Y%m%d_%H%M%S')}.log",
    )
    try:
        sys.stderr = open(log_filepath, "w")
        print(f"PYTHON_ERROR_LOG_PATH: {log_filepath}", flush=True)
    except Exception as e:
        print(f"ERROR: Could not open log file: {e}", file=sys.stderr)

    t0 = time.time()
    if len(sys.argv) < 2:
        print(json.dumps({"markers": [], "source": "", "error": "No file path provided."}))
        sys.exit(1)

    file_path = sys.argv[1]
    sfreq_hint = float(sys.argv[2]) if len(sys.argv) > 2 else 0.0
    duration_hint = float(sys.argv[3]) if len(sys.argv) > 3 else 0.0

    try:
        markers, source, err = load_markers(file_path, sfreq_hint, duration_hint)
        if err:
            print(json.dumps({"markers": [], "source": source, "error": err}))
            sys.exit(1)
        print(json.dumps({"markers": markers, "source": source, "error": None}))
    except Exception as e:
        print(json.dumps({"markers": [], "source": "", "error": str(e)}))
        sys.exit(1)
    finally:
        try:
            sys.stderr.write(f"DEBUG: events_loader done in {time.time() - t0:.2f}s\n")
            sys.stderr.close()
        except Exception:
            pass
