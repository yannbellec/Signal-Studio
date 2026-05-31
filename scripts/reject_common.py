#!/usr/bin/env python3
"""Shared I/O for Signal Studio BUILDER reject tools (MNE + autoreject)."""
from __future__ import annotations

import json
import os
from pathlib import Path
from typing import Any

os.environ.setdefault("MNE_LOGGING_LEVEL", "ERROR")
os.environ.setdefault("MNE_SKIP_CONFIG", "1")

import numpy as np

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in __import__("sys").path:
    __import__("sys").path.insert(0, str(_SCRIPT_DIR))

from mne_montage_resolve import apply_safe_montage


def read_json(path: Path) -> dict[str, Any]:
    return json.loads(path.read_text(encoding="utf-8"))


def write_json(path: Path, payload: dict[str, Any]) -> None:
    path.write_text(json.dumps(payload, ensure_ascii=False, indent=0), encoding="utf-8")


def load_meta(work_dir: Path) -> dict[str, Any]:
    return read_json(work_dir / "meta.json")


def load_markers(work_dir: Path) -> list[dict[str, Any]]:
    p = work_dir / "markers.json"
    if not p.exists():
        return []
    data = read_json(p)
    return list(data.get("markers") or [])


def write_eeg_f32(work_dir: Path, data_ct: np.ndarray) -> None:
    """data_ct: (n_channels, n_times) float32 in uV."""
    data_ct.astype(np.float32, copy=False).tofile(work_dir / "eeg.f32")


def read_eeg_f32(work_dir: Path, n_channels: int, n_samples: int) -> np.ndarray:
    raw = np.fromfile(work_dir / "eeg.f32", dtype=np.float32)
    expected = n_channels * n_samples
    if raw.size < expected:
        raise ValueError(f"eeg.f32 size {raw.size} < expected {expected}")
    return raw[:expected].reshape(n_channels, n_samples)


def uv_to_volts(x_uv: np.ndarray) -> np.ndarray:
    x = np.asarray(x_uv, dtype=np.float64)
    if np.nanmax(np.abs(x)) < 1e-3:
        return x * 1e6
    return x * 1e-6


def volts_to_uv(x_v: np.ndarray) -> np.ndarray:
    return np.asarray(x_v, dtype=np.float32) * 1e6


def infer_channel_type(name: str) -> str:
    """Guess MNE channel type from label (EOG, ECG, EMG, …)."""
    u = (name or "").upper().strip()
    if any(tok in u for tok in ("VEOG", "HEOG", "EOG", "EOGV", "EOGL", "EYE")):
        return "eog"
    if any(tok in u for tok in ("ECG", "EKG")):
        return "ecg"
    if "EMG" in u:
        return "emg"
    if any(tok in u for tok in ("STIM", "STATUS", "TRIGGER")):
        return "stim"
    if "MISC" in u:
        return "misc"
    return "eeg"


def infer_channel_types(names: list[str]) -> list[str]:
    return [infer_channel_type(n) for n in names]


def apply_channel_types(obj: Any, names: list[str]) -> set[str]:
    """Assign MNE channel types on Raw or Epochs (required for per-type drop_bad)."""
    types = infer_channel_types(names)
    mapping = {n: t for n, t in zip(names, types)}
    if hasattr(obj, "set_channel_types"):
        obj.set_channel_types(mapping)
    return set(types)


def mne_reject_flat_from_params(params: dict[str, Any]) -> tuple[dict[str, float], dict[str, float], str]:
    """Build MNE drop_bad / annotate_amplitude reject & flat dicts (Volts)."""
    legacy_peak = params.get("peakUv")
    legacy_flat = params.get("flatUv")
    peak_eeg = float(params.get("peakEegUv", legacy_peak if legacy_peak is not None else 150.0))
    peak_eog = float(params.get("peakEogUv", 250.0))
    flat_eeg = float(params.get("flatEegUv", legacy_flat if legacy_flat is not None else 1.0))
    flat_eog = float(params.get("flatEogUv", flat_eeg))
    reject = {"eeg": peak_eeg * 1e-6, "eog": peak_eog * 1e-6}
    flat = {"eeg": flat_eeg * 1e-6, "eog": flat_eog * 1e-6}
    summary = (
        f"EEG {peak_eeg:.0f}/{flat_eeg:.1f} uV"
        f", EOG {peak_eog:.0f}/{flat_eog:.1f} uV"
    )
    return reject, flat, summary


def filter_reject_flat_for_present_types(
    reject: dict[str, float],
    flat: dict[str, float],
    present_types: set[str],
) -> tuple[dict[str, float], dict[str, float], str]:
    """Keep only channel types that exist in the recording (avoids MNE 'No EOG channel' errors)."""
    present = {str(t).lower() for t in present_types}
    rej = {k: v for k, v in reject.items() if k.lower() in present}
    flt = {k: v for k, v in flat.items() if k.lower() in present}
    if not rej:
        raise RuntimeError(
            "No matching channel types for MNE threshold reject. "
            f"Present: {sorted(present)}; configured: {sorted(reject.keys())}."
        )
    parts = []
    if "eeg" in rej:
        parts.append(f"EEG {reject.get('eeg', 0) * 1e6:.0f}/{flat.get('eeg', 0) * 1e6:.1f} uV")
    if "eog" in rej:
        parts.append(f"EOG {reject.get('eog', 0) * 1e6:.0f}/{flat.get('eog', 0) * 1e6:.1f} uV")
    summary = ", ".join(parts) if parts else "thresholds applied"
    return rej, flt, summary


def build_raw_from_workdir(work_dir: Path) -> tuple[Any, np.ndarray, list[str]]:
    import mne

    meta = load_meta(work_dir)
    n_ch = int(meta["n_channels"])
    n_samp = int(meta["n_samples"])
    sfreq = float(meta["sfreq"])
    names = list(meta.get("channel_names") or [f"EEG{i+1:03d}" for i in range(n_ch)])
    data_uv = read_eeg_f32(work_dir, n_ch, n_samp)
    data_v = uv_to_volts(data_uv)
    ch_types = infer_channel_types(names)
    info = mne.create_info(ch_names=names, sfreq=sfreq, ch_types=ch_types)
    raw = mne.io.RawArray(data_v, info, verbose=False)
    apply_safe_montage(raw)
    apply_channel_types(raw, names)
    return raw, data_uv, names


def stable_text_event_code(label: str) -> int:
    """Deterministic MNE event code for non-numeric marker text (parallel-process safe).

    Python's built-in hash() is randomized per process (PYTHONHASHSEED), which breaks
    pooled merges when text markers like 'T1' must map to the same integer in every worker.
    """
    s = str(label).strip()
    if not s:
        raise ValueError("Empty marker label.")
    h = 2166136261
    for ch in s.encode("utf-8"):
        h = (h ^ ch) * 16777619
        h &= 0xFFFFFFFF
    return int(h % 10000) + 1


def marker_id_to_event_code(sid) -> int:
    """Map marker id / label text to a stable integer MNE event code."""
    try:
        return int(sid)
    except (TypeError, ValueError):
        return stable_text_event_code(str(sid))


def markers_to_mne_events(markers: list[dict[str, Any]], sfreq: float) -> np.ndarray:
    if not markers:
        return np.zeros((0, 3), dtype=int)
    rows = []
    for m in markers:
        t_sec = float(m.get("timeSec", m.get("time", 0.0)))
        if t_sec < 0:
            continue
        sid = m.get("id", m.get("sample", 0))
        code = marker_id_to_event_code(sid)
        sample = int(round(t_sec * sfreq))
        rows.append([sample, 0, code])
    if not rows:
        return np.zeros((0, 3), dtype=int)
    events = np.array(rows, dtype=int)
    order = np.argsort(events[:, 0])
    return events[order]


def save_epochs_bundle(work_dir: Path, epochs) -> None:
    """Persist epochs for downstream reject cards."""
    import mne
    from collections import Counter

    ep_path = work_dir / "epochs.fif"
    epochs.save(ep_path, overwrite=True)
    event_id = {str(k): int(v) for k, v in (epochs.event_id or {}).items()}
    code_to_key = {int(v): str(k) for k, v in (epochs.event_id or {}).items()}
    event_counts: dict[str, int] = {}
    if len(epochs) > 0 and epochs.events is not None:
        for code, cnt in Counter(int(epochs.events[i, 2]) for i in range(len(epochs))).items():
            event_counts[code_to_key.get(code, str(code))] = int(cnt)

    sfreq = float(epochs.info["sfreq"])
    epoch_onsets_sec: list[float] = []
    if len(epochs) > 0 and epochs.events is not None and len(epochs.events) > 0:
        n_ep = min(len(epochs), len(epochs.events))
        for i in range(n_ep):
            epoch_onsets_sec.append(float(epochs.events[i, 0]) / sfreq)

    meta: dict = {
        "n_epochs": len(epochs),
        "n_channels": len(epochs.ch_names),
        "tmin": float(epochs.tmin),
        "tmax": float(epochs.times[-1] + epochs.tmin) if len(epochs.times) else float(epochs.tmax),
        "sfreq": sfreq,
        "event_id": event_id,
        "event_counts": event_counts,
    }
    if epoch_onsets_sec:
        meta["epoch_onsets_sec"] = epoch_onsets_sec

    if len(epochs) > 0 and epochs.metadata is not None and "subject_id" in epochs.metadata.columns:
        subject_ids = [int(x) for x in epochs.metadata["subject_id"].tolist()]
        meta["subject_ids"] = subject_ids
        meta["n_subjects"] = len(set(subject_ids))

    markers_path = work_dir / "markers.json"
    if markers_path.exists():
        try:
            markers = load_markers(work_dir)
            marker_to_event: dict[str, str] = {}
            for m in markers:
                mid = str(m.get("id", m.get("label", ""))).strip()
                if not mid:
                    continue
                code = marker_id_to_event_code(mid)
                if code in code_to_key:
                    marker_to_event[mid] = code_to_key[code]
            if marker_to_event:
                meta["marker_ids"] = sorted(marker_to_event.keys())
                meta["marker_to_event"] = marker_to_event
        except Exception:
            pass

    write_json(work_dir / "epochs_meta.json", meta)


POOL_STORAGE_FILENAME = "pool_storage.json"
POOL_DATA_FILENAME = "pool_epochs_data.f32"
POOL_EVENTS_FILENAME = "pool_events.npy"


def read_pool_storage(work_dir: Path) -> dict[str, Any] | None:
    path = work_dir / POOL_STORAGE_FILENAME
    if not path.exists():
        return None
    try:
        payload = read_json(path)
    except Exception:
        return None
    if str(payload.get("format", "")).strip().lower() != "memmap":
        return None
    return payload


def load_pooled_epochs_memmap(work_dir: Path) -> tuple[np.ndarray, dict[str, Any]]:
    """Return read-only memmap (n_epochs, n_channels, n_times) and pool_storage metadata."""
    storage = read_pool_storage(work_dir)
    if storage is None:
        raise FileNotFoundError(f"Missing memmap pool bundle in {work_dir}")
    shape = tuple(int(x) for x in storage["shape"])
    data_path = work_dir / str(storage.get("data_file", POOL_DATA_FILENAME))
    if not data_path.exists():
        raise FileNotFoundError(f"Missing pooled data file {data_path}")
    data = np.memmap(data_path, dtype=np.float32, mode="r", shape=shape)
    return data, storage


def _epochs_from_memmap_pool(work_dir: Path, storage: dict[str, Any]):
    import mne
    import pandas as pd

    data, _ = load_pooled_epochs_memmap(work_dir)
    events_path = work_dir / str(storage.get("events_file", POOL_EVENTS_FILENAME))
    if events_path.exists():
        events = np.load(events_path)
    else:
        events = np.zeros((len(data), 3), dtype=int)
    event_id_raw = storage.get("event_id") or {}
    event_id = {str(k): int(v) for k, v in event_id_raw.items()}
    ch_names = [str(c) for c in storage.get("ch_names", [])]
    sfreq = float(storage.get("sfreq", 256.0))
    tmin = float(storage.get("tmin", 0.0))
    info = mne.create_info(ch_names, sfreq, ch_types="eeg")
    epochs = mne.EpochsArray(
        data,
        info,
        events=events,
        event_id=event_id or None,
        tmin=tmin,
        verbose=False,
    )
    meta_path = work_dir / "epochs_meta.json"
    if meta_path.exists():
        try:
            em = read_json(meta_path)
            sids = em.get("subject_ids")
            if isinstance(sids, list) and len(sids) == len(epochs):
                epochs.metadata = pd.DataFrame({"subject_id": [int(x) for x in sids]})
        except Exception:
            pass
    return epochs


def save_memmap_pool_bundle(
    work_dir: Path,
    *,
    data_memmap: np.ndarray,
    events: np.ndarray,
    ch_names: list[str],
    sfreq: float,
    tmin: float,
    event_id: dict[str, int],
    subject_ids: list[int],
    sources_meta: list[dict[str, Any]],
    harmonization: dict[str, Any],
    estimated_bytes: int,
    marker_to_global_code: dict[str, int] | None = None,
    marker_to_event: dict[str, str] | None = None,
    event_counts: dict[str, int] | None = None,
) -> None:
    """Persist pooled epochs on disk without epochs.fif (streaming merge)."""
    from collections import Counter

    events_path = work_dir / POOL_EVENTS_FILENAME
    np.save(events_path, np.asarray(events, dtype=int))

    if event_counts is None:
        code_to_key = {int(v): str(k) for k, v in event_id.items()}
        event_counts = {}
        for code, cnt in Counter(int(events[i, 2]) for i in range(len(events))).items():
            event_counts[code_to_key.get(code, str(code))] = int(cnt)

    epoch_onsets_sec: list[float] = []
    if len(events) > 0:
        n_ep = min(int(data_memmap.shape[0]), len(events))
        for i in range(n_ep):
            epoch_onsets_sec.append(float(events[i, 0]) / sfreq)

    meta: dict[str, Any] = {
        "n_epochs": int(data_memmap.shape[0]),
        "n_channels": int(data_memmap.shape[1]),
        "tmin": float(tmin),
        "tmax": float(tmin + (data_memmap.shape[2] - 1) / sfreq) if data_memmap.shape[2] else float(tmin),
        "sfreq": float(sfreq),
        "event_id": {str(k): int(v) for k, v in event_id.items()},
        "event_counts": event_counts,
        "subject_ids": [int(x) for x in subject_ids],
        "n_subjects": len(set(subject_ids)) if subject_ids else len(sources_meta),
        "pooled": True,
        "pooled_sources": sources_meta,
        "pool_harmonization": harmonization,
        "pool_storage": "memmap",
    }
    if epoch_onsets_sec:
        meta["epoch_onsets_sec"] = epoch_onsets_sec
    if marker_to_global_code:
        meta["marker_to_global_code"] = {str(k): int(v) for k, v in marker_to_global_code.items()}
    if marker_to_event:
        meta["marker_to_event"] = {str(k): str(v) for k, v in marker_to_event.items()}
        meta["marker_ids"] = sorted(marker_to_event.keys())
    write_json(work_dir / "epochs_meta.json", meta)

    write_json(
        work_dir / POOL_STORAGE_FILENAME,
        {
            "format": "memmap",
            "data_file": POOL_DATA_FILENAME,
            "events_file": POOL_EVENTS_FILENAME,
            "shape": [int(x) for x in data_memmap.shape],
            "dtype": "float32",
            "ch_names": [str(c) for c in ch_names],
            "sfreq": float(sfreq),
            "tmin": float(tmin),
            "event_id": {str(k): int(v) for k, v in event_id.items()},
            "estimated_bytes": int(estimated_bytes),
        },
    )
    write_json(
        work_dir / "dataset_pool_manifest.json",
        {
            "subject_ids": [int(x) for x in subject_ids],
            "n_subjects": meta["n_subjects"],
            "pooled_sources": sources_meta,
            "pool_harmonization": harmonization,
            "pool_storage": "memmap",
        },
    )


def load_epochs_bundle(work_dir: Path):
    import mne

    storage = read_pool_storage(work_dir)
    if storage is not None:
        return _epochs_from_memmap_pool(work_dir, storage)

    ep_path = work_dir / "epochs.fif"
    if not ep_path.exists():
        raise FileNotFoundError(
            f"Missing {ep_path} or {POOL_STORAGE_FILENAME} — run Epoching / Dataset pool merge first."
        )
    return mne.read_epochs(ep_path, preload=True, verbose=False)


def concatenate_epochs_compat(
    epochs_list,
    *,
    copy_annotations: str = "copy",
    add_keys: bool = True,
):
    """Call mne.concatenate_epochs with kwargs supported by the installed MNE version."""
    import inspect
    import mne

    if not epochs_list:
        raise ValueError("concatenate_epochs requires at least one Epochs object")
    if len(epochs_list) == 1:
        return epochs_list[0]

    kwargs: dict = {}
    params = inspect.signature(mne.concatenate_epochs).parameters
    ann = str(copy_annotations or "copy").strip().lower()
    if ann not in ("drop", "copy"):
        ann = "copy"
    if "copy_annotations" in params:
        kwargs["copy_annotations"] = ann
    if "add_keys" in params:
        kwargs["add_keys"] = bool(add_keys)
    return mne.concatenate_epochs(epochs_list, **kwargs)


def stitch_epochs_to_continuous(
    epochs_clean,
    n_times_target: int,
    sfreq: float,
) -> np.ndarray:
    """Concatenate retained epochs; pad/truncate to n_times_target."""
    data = epochs_clean.get_data(copy=True)
    if data.size == 0:
        raise ValueError("No epochs left after rejection.")
    n_ep, n_ch, n_t = data.shape
    concat = data.reshape(n_ch, n_ep * n_t)
    if concat.shape[1] >= n_times_target:
        return concat[:, :n_times_target]
    out = np.zeros((n_ch, n_times_target), dtype=np.float64)
    out[:, : concat.shape[1]] = concat
    return out


def write_threshold_monitor_json(
    work_dir: Path,
    *,
    mode: str,
    sfreq: float,
    annotations: Any = None,
    dropped_epoch_indices: list[int] | None = None,
    epoch_onsets_sec: list[float] | None = None,
    tmin: float = -0.2,
    tmax: float = 0.8,
) -> None:
    """Artifacts for MNE Threshold Raw/BAD monitor (stacked continuous + inspect)."""
    payload: dict[str, Any] = {
        "mode": mode,
        "sfreq": float(sfreq),
        "tmin": float(tmin),
        "tmax": float(tmax),
        "bad_segments": [],
        "dropped_epoch_indices": [],
        "epoch_onsets_sec": [],
    }
    if annotations is not None:
        try:
            for onset, duration, desc in zip(
                annotations.onset, annotations.duration, annotations.description
            ):
                d = (desc or "").upper()
                if "BAD" not in d and "BAD_" not in d:
                    continue
                payload["bad_segments"].append(
                    {
                        "onset_sec": float(onset),
                        "duration_sec": float(duration),
                        "description": str(desc),
                    }
                )
        except Exception:
            pass
    if dropped_epoch_indices is not None:
        payload["dropped_epoch_indices"] = [int(x) for x in dropped_epoch_indices]
    if epoch_onsets_sec is not None:
        payload["epoch_onsets_sec"] = [float(x) for x in epoch_onsets_sec]
    write_json(work_dir / "threshold_monitor.json", payload)


def write_reject_log(work_dir: Path, log_obj: Any) -> None:
    """Serialize autoreject RejectLog for BUILDER (labels: 0=good, 1=bad, 2=interpolated)."""
    payload: dict[str, Any] = {"has_log": log_obj is not None}
    if log_obj is not None:
        try:
            payload["bad_epochs"] = [int(x) for x in np.asarray(log_obj.bad_epochs).ravel().tolist()]
        except Exception:
            payload["bad_epochs"] = []
        try:
            labels = log_obj.labels
            if labels is not None:
                arr = np.asarray(labels)
                if arr.dtype == bool:
                    arr = arr.astype(np.int8)
                else:
                    arr = arr.astype(np.int8, copy=False)
                payload["n_epochs"] = int(arr.shape[0])
                payload["n_channels"] = int(arr.shape[1])
                payload["labels"] = arr.tolist()
        except Exception:
            pass
        try:
            if hasattr(log_obj, "ch_names") and log_obj.ch_names is not None:
                payload["ch_names"] = list(log_obj.ch_names)
        except Exception:
            pass
    write_json(work_dir / "reject_log.json", payload)


def load_epochs_for_reject(work_dir: Path, params: dict):
    """Load MNE Epochs from work_dir (epochs_clean.fif or epochs.fif only)."""
    import mne

    use_clean = bool(params.get("useCleanedEpochs", True))
    clean_path = work_dir / "epochs_clean.fif"
    if use_clean and clean_path.exists():
        return mne.read_epochs(clean_path, preload=True, verbose=False)

    if (work_dir / "epochs.fif").exists():
        return load_epochs_bundle(work_dir)

    raise FileNotFoundError(
        "Missing Epoching upstream. Run Epoching before this card (epochs.fif required)."
    )


def subset_epochs_by_event(epochs, event_id: str):
    if not event_id:
        return epochs, "all"

    eid = epochs.event_id or {}
    key = event_id.strip()
    if key in eid:
        return epochs[key], key

    lower = key.lower()
    for k in eid:
        if str(k).lower() == lower:
            return epochs[str(k)], str(k)

    for k in eid:
        if lower in str(k).lower():
            return epochs[str(k)], str(k)

    raise RuntimeError(
        f"No epochs for event '{event_id}'. Available: {list(eid.keys())}"
    )


def render_evoked_plot_joint(evoked, out_png: Path, title: str) -> bool:
    try:
        import matplotlib

        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError:
        return False

    try:
        figs = evoked.plot_joint(
            title=title,
            show=False,
            ts_args={"show_sensors": True},
            topomap_args={"sensors": True},
        )
        if figs is None:
            return False
        if not isinstance(figs, (list, tuple)):
            figs = [figs]
        if not figs:
            return False
        fig = figs[0]
        fig.savefig(out_png, dpi=192, bbox_inches="tight", facecolor="white")
        plt.close(fig)
        for extra in figs[1:]:
            plt.close(extra)
        return out_png.exists() and out_png.get_size() > 0
    except Exception:
        try:
            plt.close("all")
        except Exception:
            pass
        return False


def write_evoked_monitor_json(
    work_dir: Path,
    monitor_filename: str,
    *,
    evoked: Any,
    n_epochs: int,
    n_epochs_total: int,
    condition: str,
    joint_image: str = "",
    plot_joint_requested: bool = True,
    plot_joint_ok: bool = False,
    operation: str = "average",
    n_epochs_standard: int = 0,
) -> None:
    """Evoked waveform JSON (+ optional plot_joint PNG path) for BUILDER monitors."""
    data_v = evoked.get_data(copy=True)
    if data_v.ndim != 2:
        data_v = np.squeeze(data_v)
    data_uv = (np.asarray(data_v, dtype=np.float64) * 1e6).tolist()
    times_ms = (np.asarray(evoked.times, dtype=np.float64) * 1000.0).tolist()
    ch_names = list(evoked.ch_names)

    sem_uv: list[list[float]] | None = None
    if n_epochs >= 2 and hasattr(evoked, "data"):
        pass
    try:
        if n_epochs >= 2:
            from mne import EvokedArray

            # Recompute SEM from stored epochs is not available here; use zeros placeholder.
            sem_uv = [[0.0] * len(times_ms) for _ in ch_names]
    except Exception:
        sem_uv = None

    peak_times_ms: list[float] = []
    try:
        gfp = np.std(np.asarray(data_v, dtype=np.float64), axis=0)
        if gfp.size > 0:
            order = np.argsort(gfp)[::-1]
            for idx in order[:3]:
                peak_times_ms.append(float(times_ms[int(idx)]))
    except Exception:
        peak_times_ms = []

    payload: dict[str, Any] = {
        "valid": True,
        "operation": operation,
        "condition": condition,
        "n_epochs": int(n_epochs),
        "n_epochs_total": int(n_epochs_total),
        "n_epochs_standard": int(n_epochs_standard),
        "sfreq": float(evoked.info["sfreq"]),
        "tmin_sec": float(evoked.times[0]) if len(evoked.times) else 0.0,
        "tmax_sec": float(evoked.times[-1]) if len(evoked.times) else 0.0,
        "times_ms": times_ms,
        "ch_names": ch_names,
        "data_uv": data_uv,
        "sem_uv": sem_uv,
        "peak_times_ms": peak_times_ms,
        "joint_image": joint_image,
        "plot_joint_requested": bool(plot_joint_requested),
        "plot_joint_ok": bool(plot_joint_ok),
    }
    write_json(work_dir / monitor_filename, payload)


def write_averaging_monitor_json(
    work_dir: Path,
    *,
    evoked: Any,
    n_epochs: int,
    n_epochs_total: int,
    condition: str,
    joint_image: str = "",
    plot_joint_requested: bool = True,
    plot_joint_ok: bool = False,
) -> None:
    write_evoked_monitor_json(
        work_dir,
        "averaging_monitor.json",
        evoked=evoked,
        n_epochs=n_epochs,
        n_epochs_total=n_epochs_total,
        condition=condition,
        joint_image=joint_image,
        plot_joint_requested=plot_joint_requested,
        plot_joint_ok=plot_joint_ok,
        operation="average",
    )


def write_psd_welch_monitor_json(
    work_dir: Path,
    *,
    freqs_hz: np.ndarray,
    power_uv2_hz: np.ndarray,
    ch_names: list[str],
    n_epochs: int,
    n_epochs_total: int,
    condition: str,
    sfreq: float,
    fmin_hz: float,
    fmax_hz: float,
    plot_png: str = "",
    plot_ok: bool = False,
) -> None:
    """Welch PSD (MNE epochs.compute_psd) for BUILDER PSD Welch monitor."""
    freqs = np.asarray(freqs_hz, dtype=np.float64)
    data = np.asarray(power_uv2_hz, dtype=np.float64)
    if data.ndim != 2:
        data = np.squeeze(data)
    if data.ndim != 2:
        raise ValueError(f"power_uv2_hz must be 2D (n_channels, n_freqs), got {data.shape}")

    grand = np.mean(data, axis=0)
    power_db = 10.0 * np.log10(np.maximum(grand, 1e-30))
    per_ch_db = 10.0 * np.log10(np.maximum(data, 1e-30))

    payload: dict[str, Any] = {
        "valid": True,
        "operation": "welch_psd",
        "condition": condition,
        "n_epochs": int(n_epochs),
        "n_epochs_total": int(n_epochs_total),
        "sfreq": float(sfreq),
        "fmin_hz": float(fmin_hz),
        "fmax_hz": float(fmax_hz),
        "freqs_hz": freqs.tolist(),
        "ch_names": list(ch_names),
        "power_uv2_hz": data.tolist(),
        "power_db": per_ch_db.tolist(),
        "grand_avg_uv2_hz": grand.tolist(),
        "grand_avg_db": power_db.tolist(),
        "plot_png": plot_png,
        "plot_ok": bool(plot_ok),
    }
    write_json(work_dir / "psd_welch_monitor.json", payload)


def render_psd_welch_plot_2d(
    freqs_hz: np.ndarray,
    power_uv2_hz: np.ndarray,
    out_png: Path,
    *,
    title: str = "Welch PSD",
    scale_db: bool = True,
    fmax_hz: float | None = None,
) -> bool:
    """Classic 2D line: frequency (Hz) vs power."""
    try:
        import matplotlib

        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError:
        return False

    try:
        freqs = np.asarray(freqs_hz, dtype=np.float64)
        y = np.asarray(power_uv2_hz, dtype=np.float64).ravel()
        if freqs.size != y.size:
            y = np.mean(np.asarray(power_uv2_hz, dtype=np.float64), axis=0)

        if fmax_hz is not None and fmax_hz > 0:
            mask = freqs <= float(fmax_hz)
            freqs = freqs[mask]
            y = y[mask]

        if scale_db:
            y = 10.0 * np.log10(np.maximum(y, 1e-30))
            ylab = "Power (dB re 1 uV^2/Hz)"
        else:
            ylab = "Power (uV^2/Hz)"

        fig, ax = plt.subplots(figsize=(10.0, 5.5), facecolor="white")
        ax.plot(freqs, y, color="#5eb8ff", linewidth=1.8)
        ax.set_xlabel("Frequency (Hz)", fontsize=13)
        ax.set_ylabel(ylab, fontsize=13)
        ax.set_title(title, fontsize=16)
        ax.tick_params(labelsize=11)
        ax.grid(True, alpha=0.25)
        for hz in (50.0, 60.0):
            if freqs.size and hz <= freqs[-1]:
                ax.axvline(hz, color="#ff6b6b", alpha=0.45, linestyle="--", linewidth=1.2)
        fig.tight_layout()
        fig.savefig(out_png, dpi=192, bbox_inches="tight", facecolor="white")
        plt.close(fig)
        return out_png.exists() and out_png.stat().st_size > 0
    except Exception:
        try:
            plt.close("all")
        except Exception:
            pass
        return False


def _downsample_matrix_2d(data: np.ndarray, max_rows: int, max_cols: int) -> np.ndarray:
    """Stride-decimate 2D array (freq x time) for JSON size limits."""
    arr = np.asarray(data, dtype=np.float64)
    if arr.ndim != 2:
        arr = np.squeeze(arr)
    if arr.ndim != 2:
        raise ValueError(f"Expected 2D matrix, got {arr.shape}")
    rf = max(1, int(np.ceil(arr.shape[0] / max_rows)))
    cf = max(1, int(np.ceil(arr.shape[1] / max_cols)))
    return arr[::rf, ::cf]


def write_morlet_tfr_monitor_json(
    work_dir: Path,
    *,
    times_ms: np.ndarray,
    freqs_hz: np.ndarray,
    power_db: np.ndarray,
    ch_names: list[str],
    channel_index: int,
    n_epochs: int,
    n_epochs_total: int,
    condition: str,
    sfreq: float,
    fmin_hz: float,
    fmax_hz: float,
    n_cycles: float,
    n_cycles_mode: str,
    decim: int,
    average_epochs: bool,
    use_fft: bool,
    zero_mean: bool,
    plot_png: str = "",
    plot_ok: bool = False,
    max_time_bins: int = 256,
    max_freq_bins: int = 64,
) -> None:
    """Morlet TFR heatmap JSON for BUILDER (time x frequency power in dB)."""
    times = np.asarray(times_ms, dtype=np.float64)
    freqs = np.asarray(freqs_hz, dtype=np.float64)
    p_db = np.asarray(power_db, dtype=np.float64)
    if p_db.ndim != 2:
        p_db = np.squeeze(p_db)
    if p_db.shape[0] != freqs.size or p_db.shape[1] != times.size:
        if p_db.shape[1] == freqs.size and p_db.shape[0] == times.size:
            p_db = p_db.T
        else:
            raise ValueError(
                f"power_db shape {p_db.shape} incompatible with "
                f"{freqs.size} freqs and {times.size} times"
            )

    p_ds = _downsample_matrix_2d(p_db, max_freq_bins, max_time_bins)
    rf = max(1, int(np.ceil(p_db.shape[0] / p_ds.shape[0])))
    cf = max(1, int(np.ceil(p_db.shape[1] / p_ds.shape[1])))
    times_ds = times[::cf]
    freqs_ds = freqs[::rf]

    payload: dict[str, Any] = {
        "valid": True,
        "operation": "tfr_morlet",
        "condition": condition,
        "n_epochs": int(n_epochs),
        "n_epochs_total": int(n_epochs_total),
        "sfreq": float(sfreq),
        "fmin_hz": float(fmin_hz),
        "fmax_hz": float(fmax_hz),
        "n_cycles": float(n_cycles),
        "n_cycles_mode": n_cycles_mode,
        "decim": int(decim),
        "average_epochs": bool(average_epochs),
        "use_fft": bool(use_fft),
        "zero_mean": bool(zero_mean),
        "channel_index": int(channel_index),
        "ch_names": list(ch_names),
        "times_ms": times_ds.tolist(),
        "freqs_hz": freqs_ds.tolist(),
        "power_db": p_ds.tolist(),
        "tmin_ms": float(times_ds[0]) if times_ds.size else 0.0,
        "tmax_ms": float(times_ds[-1]) if times_ds.size else 0.0,
        "plot_png": plot_png,
        "plot_ok": bool(plot_ok),
    }
    write_json(work_dir / "morlet_tfr_monitor.json", payload)


def render_morlet_tfr_heatmap(
    times_ms: np.ndarray,
    freqs_hz: np.ndarray,
    power_db: np.ndarray,
    out_png: Path,
    *,
    title: str = "Morlet TFR",
    colormap: str = "viridis",
) -> bool:
    """Heatmap: time (X) vs frequency (Y), power as color."""
    try:
        import matplotlib

        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError:
        return False

    try:
        times = np.asarray(times_ms, dtype=np.float64)
        freqs = np.asarray(freqs_hz, dtype=np.float64)
        z = np.asarray(power_db, dtype=np.float64)
        if z.ndim != 2:
            z = np.squeeze(z)
        if z.shape[0] != freqs.size:
            if z.shape[1] == freqs.size:
                z = z.T
        extent = [
            float(times[0]) if times.size else 0.0,
            float(times[-1]) if times.size else 1.0,
            float(freqs[0]) if freqs.size else 0.0,
            float(freqs[-1]) if freqs.size else 1.0,
        ]
        fig, ax = plt.subplots(figsize=(10.0, 5.5), facecolor="white")
        im = ax.imshow(
            z,
            aspect="auto",
            origin="lower",
            extent=extent,
            cmap=colormap if colormap in ("viridis", "jet", "magma", "inferno") else "viridis",
            interpolation="nearest",
        )
        ax.set_xlabel("Time (ms)", fontsize=13)
        ax.set_ylabel("Frequency (Hz)", fontsize=13)
        ax.set_title(title, fontsize=16)
        ax.tick_params(labelsize=11)
        ax.axvline(0.0, color="white", alpha=0.7, linewidth=1.2, linestyle="--")
        fig.colorbar(im, ax=ax, label="Power (dB)")
        fig.tight_layout()
        fig.savefig(out_png, dpi=192, bbox_inches="tight", facecolor="white")
        plt.close(fig)
        return out_png.exists() and out_png.stat().st_size > 0
    except Exception:
        try:
            plt.close("all")
        except Exception:
            pass
        return False


def _downsample_matrix_2d(data: np.ndarray, max_rows: int, max_cols: int) -> np.ndarray:
    """Stride-decimate 2D array (freq x time) for JSON size limits."""
    arr = np.asarray(data, dtype=np.float64)
    if arr.ndim != 2:
        arr = np.squeeze(arr)
    if arr.ndim != 2:
        raise ValueError(f"Expected 2D matrix, got {arr.shape}")
    rf = max(1, int(np.ceil(arr.shape[0] / max_rows)))
    cf = max(1, int(np.ceil(arr.shape[1] / max_cols)))
    return arr[::rf, ::cf]


def write_morlet_tfr_monitor_json(
    work_dir: Path,
    *,
    times_ms: np.ndarray,
    freqs_hz: np.ndarray,
    power_db: np.ndarray,
    ch_names: list[str],
    channel_index: int,
    n_epochs: int,
    n_epochs_total: int,
    condition: str,
    sfreq: float,
    fmin_hz: float,
    fmax_hz: float,
    n_cycles: float,
    n_cycles_mode: str,
    decim: int,
    average_epochs: bool,
    use_fft: bool,
    zero_mean: bool,
    plot_png: str = "",
    plot_ok: bool = False,
    max_time_bins: int = 256,
    max_freq_bins: int = 64,
) -> None:
    """Morlet TFR heatmap JSON for BUILDER (time x frequency power in dB)."""
    times = np.asarray(times_ms, dtype=np.float64)
    freqs = np.asarray(freqs_hz, dtype=np.float64)
    p_db = np.asarray(power_db, dtype=np.float64)
    if p_db.ndim != 2:
        p_db = np.squeeze(p_db)
    if p_db.shape[0] != freqs.size or p_db.shape[1] != times.size:
        if p_db.shape[1] == freqs.size and p_db.shape[0] == times.size:
            p_db = p_db.T
        else:
            raise ValueError(
                f"power_db shape {p_db.shape} incompatible with "
                f"{freqs.size} freqs and {times.size} times"
            )

    p_ds = _downsample_matrix_2d(p_db, max_freq_bins, max_time_bins)
    rf = max(1, int(np.ceil(p_db.shape[0] / p_ds.shape[0])))
    cf = max(1, int(np.ceil(p_db.shape[1] / p_ds.shape[1])))
    times_ds = times[::cf]
    freqs_ds = freqs[::rf]

    payload: dict[str, Any] = {
        "valid": True,
        "operation": "tfr_morlet",
        "condition": condition,
        "n_epochs": int(n_epochs),
        "n_epochs_total": int(n_epochs_total),
        "sfreq": float(sfreq),
        "fmin_hz": float(fmin_hz),
        "fmax_hz": float(fmax_hz),
        "n_cycles": float(n_cycles),
        "n_cycles_mode": n_cycles_mode,
        "decim": int(decim),
        "average_epochs": bool(average_epochs),
        "use_fft": bool(use_fft),
        "zero_mean": bool(zero_mean),
        "channel_index": int(channel_index),
        "ch_names": list(ch_names),
        "times_ms": times_ds.tolist(),
        "freqs_hz": freqs_ds.tolist(),
        "power_db": p_ds.tolist(),
        "tmin_ms": float(times_ds[0]) if times_ds.size else 0.0,
        "tmax_ms": float(times_ds[-1]) if times_ds.size else 0.0,
        "plot_png": plot_png,
        "plot_ok": bool(plot_ok),
    }
    write_json(work_dir / "morlet_tfr_monitor.json", payload)


def render_morlet_tfr_heatmap(
    times_ms: np.ndarray,
    freqs_hz: np.ndarray,
    power_db: np.ndarray,
    out_png: Path,
    *,
    title: str = "Morlet TFR",
    colormap: str = "viridis",
) -> bool:
    """Heatmap: time (X) vs frequency (Y), power as color."""
    try:
        import matplotlib

        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError:
        return False

    try:
        times = np.asarray(times_ms, dtype=np.float64)
        freqs = np.asarray(freqs_hz, dtype=np.float64)
        z = np.asarray(power_db, dtype=np.float64)
        if z.ndim != 2:
            z = np.squeeze(z)
        if z.shape[0] != freqs.size:
            if z.shape[1] == freqs.size:
                z = z.T
        extent = [
            float(times[0]) if times.size else 0.0,
            float(times[-1]) if times.size else 1.0,
            float(freqs[0]) if freqs.size else 0.0,
            float(freqs[-1]) if freqs.size else 1.0,
        ]
        fig, ax = plt.subplots(figsize=(10.0, 5.5), facecolor="white")
        im = ax.imshow(
            z,
            aspect="auto",
            origin="lower",
            extent=extent,
            cmap=colormap if colormap in ("viridis", "jet", "magma", "inferno") else "viridis",
            interpolation="nearest",
        )
        ax.set_xlabel("Time (ms)", fontsize=13)
        ax.set_ylabel("Frequency (Hz)", fontsize=13)
        ax.set_title(title, fontsize=16)
        ax.tick_params(labelsize=11)
        ax.axvline(0.0, color="white", alpha=0.7, linewidth=1.2, linestyle="--")
        fig.colorbar(im, ax=ax, label="Power (dB)")
        fig.tight_layout()
        fig.savefig(out_png, dpi=192, bbox_inches="tight", facecolor="white")
        plt.close(fig)
        return out_png.exists() and out_png.stat().st_size > 0
    except Exception:
        try:
            plt.close("all")
        except Exception:
            pass
        return False


def write_meta_sfreq_samples(
    work_dir: Path,
    *,
    sfreq: float,
    n_samples: int,
) -> None:
    """Update meta.json after resampling continuous EEG."""
    meta = load_meta(work_dir)
    meta["sfreq"] = float(sfreq)
    meta["n_samples"] = int(n_samples)
    write_json(work_dir / "meta.json", meta)


def write_resample_monitor_json(
    work_dir: Path,
    *,
    sfreq_before: float,
    sfreq_after: float,
    n_samples_before: int,
    n_samples_after: int,
    raw_resampled: bool,
    epochs_resampled: bool,
    n_epochs: int = 0,
    skipped: bool = False,
    skip_reason: str = "",
    plot_png: str = "",
    plot_ok: bool = False,
) -> None:
    """Summary for BUILDER Resample monitor (before/after rate and length)."""
    dur_b = float(n_samples_before) / max(sfreq_before, 1e-9)
    dur_a = float(n_samples_after) / max(sfreq_after, 1e-9)
    reduction = float(n_samples_before) / max(float(n_samples_after), 1.0)
    payload: dict[str, Any] = {
        "valid": True,
        "operation": "resample",
        "skipped": bool(skipped),
        "skip_reason": skip_reason,
        "sfreq_before": float(sfreq_before),
        "sfreq_after": float(sfreq_after),
        "n_samples_before": int(n_samples_before),
        "n_samples_after": int(n_samples_after),
        "duration_sec_before": dur_b,
        "duration_sec_after": dur_a,
        "raw_resampled": bool(raw_resampled),
        "epochs_resampled": bool(epochs_resampled),
        "n_epochs": int(n_epochs),
        "reduction_factor": reduction,
        "plot_png": plot_png,
        "plot_ok": bool(plot_ok),
    }
    write_json(work_dir / "resample_monitor.json", payload)


def render_resample_summary_plot(
    work_dir: Path,
    *,
    sfreq_before: float,
    sfreq_after: float,
    n_samples_before: int,
    n_samples_after: int,
    out_png: Path | None = None,
) -> bool:
    """Bar summary: sample count and sfreq before vs after."""
    try:
        import matplotlib

        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError:
        return False

    if out_png is None:
        out_png = work_dir / "resample_summary.png"

    try:
        fig, axes = plt.subplots(1, 2, figsize=(10.0, 5.5), facecolor="white")
        labels = ["Before", "After"]
        samples = [n_samples_before, n_samples_after]
        colors = ["#5a7ab0", "#3d9a6e"]
        axes[0].bar(labels, samples, color=colors)
        axes[0].set_ylabel("Samples", fontsize=13)
        axes[0].set_title("Length", fontsize=14)
        axes[0].tick_params(labelsize=11)
        for i, v in enumerate(samples):
            axes[0].text(i, v, f"{v:,}", ha="center", va="bottom", fontsize=12)

        sfreqs = [sfreq_before, sfreq_after]
        axes[1].bar(labels, sfreqs, color=colors)
        axes[1].set_ylabel("Hz", fontsize=13)
        axes[1].set_title("Sample rate", fontsize=14)
        axes[1].tick_params(labelsize=11)
        for i, v in enumerate(sfreqs):
            axes[1].text(i, v, f"{v:.1f}", ha="center", va="bottom", fontsize=12)

        fig.suptitle("Resampling", fontsize=16)
        fig.tight_layout()
        fig.savefig(out_png, dpi=192, bbox_inches="tight", facecolor="white")
        plt.close(fig)
        return out_png.exists() and out_png.stat().st_size > 0
    except Exception:
        try:
            plt.close("all")
        except Exception:
            pass
        return False


def write_meta_channel_names(
    work_dir: Path,
    *,
    channel_names: list[str],
    n_samples: int | None = None,
) -> None:
    """Update meta.json after dropping channels."""
    meta = load_meta(work_dir)
    meta["n_channels"] = len(channel_names)
    meta["channel_names"] = list(channel_names)
    if n_samples is not None:
        meta["n_samples"] = int(n_samples)
    write_json(work_dir / "meta.json", meta)


def write_drop_channels_monitor_json(
    work_dir: Path,
    *,
    ch_names_before: list[str],
    ch_names_after: list[str],
    dropped: list[str],
    epochs_dropped: bool = False,
    n_epochs: int = 0,
    plot_png: str = "",
    plot_ok: bool = False,
) -> None:
    payload: dict[str, Any] = {
        "valid": True,
        "operation": "drop_channels",
        "n_channels_before": len(ch_names_before),
        "n_channels_after": len(ch_names_after),
        "ch_names_before": list(ch_names_before),
        "ch_names_after": list(ch_names_after),
        "dropped": list(dropped),
        "epochs_dropped": bool(epochs_dropped),
        "n_epochs": int(n_epochs),
        "plot_png": plot_png,
        "plot_ok": bool(plot_ok),
    }
    write_json(work_dir / "drop_channels_monitor.json", payload)


def write_export_data_monitor_json(
    work_dir: Path,
    *,
    object_type: str,
    format_label: str,
    output_path: str,
    n_channels: int,
    duration_sec: float,
    file_size_bytes: int,
    n_epochs: int = 0,
    sfreq: float = 0.0,
    source_file: str = "",
) -> None:
    """Summary for BUILDER Export Data monitor."""
    size_mb = float(file_size_bytes) / (1024.0 * 1024.0) if file_size_bytes > 0 else 0.0
    payload: dict[str, Any] = {
        "valid": True,
        "operation": "export_data",
        "object_type": str(object_type),
        "format": str(format_label),
        "output_path": str(output_path),
        "n_channels": int(n_channels),
        "duration_sec": float(duration_sec),
        "file_size_bytes": int(file_size_bytes),
        "file_size_mb": size_mb,
        "n_epochs": int(n_epochs),
        "sfreq": float(sfreq),
        "source_file": str(source_file),
        "plot_ok": False,
    }
    write_json(work_dir / "export_data_monitor.json", payload)


def write_manual_interpolation_monitor_json(
    work_dir: Path,
    *,
    ch_names: list[str],
    repaired: list[str],
    ch_positions: list[dict[str, Any]],
    epochs_updated: bool = False,
    n_epochs: int = 0,
    plot_png: str = "",
    plot_ok: bool = False,
) -> None:
    payload: dict[str, Any] = {
        "valid": True,
        "operation": "manual_interpolation",
        "n_channels": len(ch_names),
        "n_repaired": len(repaired),
        "ch_names": list(ch_names),
        "repaired": list(repaired),
        "ch_positions": list(ch_positions),
        "epochs_updated": bool(epochs_updated),
        "n_epochs": int(n_epochs),
        "plot_png": plot_png,
        "plot_ok": bool(plot_ok),
    }
    write_json(work_dir / "manual_interpolation_monitor.json", payload)


def render_manual_interpolation_topoplot(
    info: Any,
    *,
    repaired: list[str],
    out_png: Path | None = None,
) -> bool:
    """Mini 2D scalp plot: healthy sensors blue, repaired highlighted."""
    try:
        import matplotlib

        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
        import mne
    except ImportError:
        return False

    if out_png is None:
        out_png = Path("manual_interpolation_topoplot.png")

    try:
        fig, ax = plt.subplots(figsize=(7.0, 7.0), facecolor="white")
        mne.viz.plot_sensors(
            info,
            axes=ax,
            ch_type="eeg",
            show_names=False,
            pointsize=14,
            pointcolor="#5a7ab0",
            linewidth=0,
        )
        if repaired:
            mne.viz.plot_sensors(
                info,
                axes=ax,
                ch_type="eeg",
                channels=list(repaired),
                show_names=True,
                pointsize=30,
                pointcolor="#e85a4c",
                linewidth=1.0,
                edgecolor="#8b2020",
            )
        ax.set_title("Repaired channels", fontsize=16)
        fig.tight_layout()
        fig.savefig(out_png, dpi=192, bbox_inches="tight", facecolor="white")
        plt.close(fig)
        return out_png.exists() and out_png.stat().st_size > 0
    except Exception:
        try:
            plt.close("all")
        except Exception:
            pass
        return False


def write_basic_stats_monitor_json(
    work_dir: Path,
    *,
    channel: str,
    tmin_ms: float,
    tmax_ms: float,
    test_type: str,
    n_epochs_a: int,
    n_epochs_b: int,
    mean_a: float,
    mean_b: float,
    std_a: float,
    std_b: float,
    t_statistic: float,
    p_value: float,
    df: float,
    alpha: float = 0.05,
    significant: bool = False,
    condition_a: str = "A",
    condition_b: str = "B",
) -> None:
    payload: dict[str, Any] = {
        "valid": True,
        "operation": "basic_stats_ttest",
        "channel": channel,
        "tmin_ms": float(tmin_ms),
        "tmax_ms": float(tmax_ms),
        "test_type": test_type,
        "n_epochs_a": int(n_epochs_a),
        "n_epochs_b": int(n_epochs_b),
        "mean_a": float(mean_a),
        "mean_b": float(mean_b),
        "std_a": float(std_a),
        "std_b": float(std_b),
        "t_statistic": float(t_statistic),
        "p_value": float(p_value),
        "df": float(df),
        "alpha": float(alpha),
        "significant": bool(significant),
        "condition_a": condition_a,
        "condition_b": condition_b,
    }
    write_json(work_dir / "basic_stats_monitor.json", payload)


def _downsample_connectivity(
    matrix: np.ndarray, ch_names: list[str], max_n: int = 48
) -> tuple[np.ndarray, list[str]]:
    mat = np.asarray(matrix, dtype=np.float64)
    if mat.ndim != 2 or mat.shape[0] != mat.shape[1]:
        raise ValueError(f"Expected square connectivity matrix, got {mat.shape}")
    n = mat.shape[0]
    if n <= max_n:
        return mat, list(ch_names)
    step = max(1, int(np.ceil(n / max_n)))
    idx = list(range(0, n, step))[:max_n]
    sub = mat[np.ix_(idx, idx)]
    names = [ch_names[i] for i in idx]
    return sub, names


def write_functional_connectivity_monitor_json(
    work_dir: Path,
    *,
    matrix: np.ndarray,
    ch_names: list[str],
    method: str,
    method_label: str,
    band: str,
    fmin_hz: float,
    fmax_hz: float,
    n_epochs: int,
    heatmap_png: str = "",
    chord_png: str = "",
    heatmap_ok: bool = False,
    chord_ok: bool = False,
    max_channels: int = 48,
) -> None:
    mat, names = _downsample_connectivity(matrix, ch_names, max_n=max_channels)
    rows = [[float(x) for x in mat[i]] for i in range(mat.shape[0])]
    payload: dict[str, Any] = {
        "valid": True,
        "operation": "functional_connectivity",
        "method": method,
        "method_label": method_label,
        "band": band,
        "fmin_hz": float(fmin_hz),
        "fmax_hz": float(fmax_hz),
        "n_channels": len(ch_names),
        "n_channels_plot": len(names),
        "n_epochs": int(n_epochs),
        "ch_names": names,
        "matrix": rows,
        "heatmap_png": heatmap_png,
        "chord_png": chord_png,
        "heatmap_ok": bool(heatmap_ok),
        "chord_ok": bool(chord_ok),
    }
    write_json(work_dir / "functional_connectivity_monitor.json", payload)


def _fc_plot_scale(zoom_pct: int) -> float:
    return max(1.0, min(3.0, float(zoom_pct) / 100.0))


def _fc_plot_dpi(zoom_pct: int) -> int:
    return int(192 * _fc_plot_scale(zoom_pct))


def render_functional_connectivity_heatmap(
    matrix: np.ndarray,
    ch_names: list[str],
    out_png: Path,
    *,
    title: str = "Functional connectivity",
    subtitle: str = "",
    colormap: str = "viridis",
    zoom_pct: int = 100,
) -> bool:
    try:
        import matplotlib

        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError:
        return False

    try:
        z = np.asarray(matrix, dtype=np.float64)
        n = z.shape[0]
        scale = _fc_plot_scale(zoom_pct)
        dpi = _fc_plot_dpi(zoom_pct)
        fig, ax = plt.subplots(figsize=(10.0 * scale, 9.0 * scale), facecolor="white")
        zmin = float(np.nanmin(z))
        zmax = float(np.nanmax(z))
        if zmin >= -1e-6 and zmax <= 1.01:
            vmin, vmax = 0.0, 1.0
        else:
            lim = max(abs(zmin), abs(zmax), 1e-6)
            vmin, vmax = -lim, lim
        cmap_name = colormap if colormap in ("viridis", "jet", "magma", "inferno", "plasma") else "viridis"
        im = ax.imshow(
            z,
            vmin=vmin,
            vmax=vmax,
            cmap=cmap_name,
            aspect="equal",
            origin="upper",
            interpolation="nearest",
        )
        step = max(1, n // 12)
        ticks = list(range(0, n, step))
        labels = [ch_names[i] if i < len(ch_names) else str(i) for i in ticks]
        tick_fs = max(11.0, min(14.0, 280.0 / max(n, 1)))
        ax.set_xticks(ticks)
        ax.set_yticks(ticks)
        ax.set_xticklabels(labels, rotation=55, ha="right", fontsize=tick_fs)
        ax.set_yticklabels(labels, fontsize=tick_fs)
        full_title = f"{title}\n{subtitle}" if subtitle else title
        ax.set_title(full_title, fontsize=16, pad=12)
        fig.colorbar(im, ax=ax, fraction=0.046, pad=0.04, label="coupling")
        fig.tight_layout()
        fig.savefig(out_png, dpi=dpi, bbox_inches="tight", facecolor="white")
        plt.close(fig)
        return out_png.exists() and out_png.stat().st_size > 0
    except Exception:
        try:
            plt.close("all")
        except Exception:
            pass
        return False


def render_functional_connectivity_chord(
    matrix: np.ndarray,
    ch_names: list[str],
    out_png: Path,
    *,
    title: str = "Connectivity chord",
    subtitle: str = "",
    colormap: str = "viridis",
    zoom_pct: int = 100,
    max_edges: int = 48,
    percentile: float = 85.0,
) -> bool:
    try:
        import matplotlib

        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
        from matplotlib.path import Path as MplPath
        from matplotlib.patches import PathPatch
    except ImportError:
        return False

    try:
        n = matrix.shape[0]
        if n < 2:
            return False
        mat = np.asarray(matrix, dtype=np.float64).copy()
        np.fill_diagonal(mat, 0.0)
        upper = mat[np.triu_indices(n, k=1)]
        if upper.size == 0:
            return False
        thr = float(np.percentile(upper, percentile))
        edges = []
        for i in range(n):
            for j in range(i + 1, n):
                w = float(mat[i, j])
                if w >= thr:
                    edges.append((i, j, w))
        edges.sort(key=lambda e: e[2], reverse=True)
        edges = edges[:max_edges]
        if not edges:
            thr = float(np.max(upper)) * 0.5
            for i in range(n):
                for j in range(i + 1, n):
                    w = float(mat[i, j])
                    if w >= thr:
                        edges.append((i, j, w))
            edges.sort(key=lambda e: e[2], reverse=True)
            edges = edges[:max_edges]

        angles = np.linspace(0, 2 * np.pi, n, endpoint=False)
        xs = np.cos(angles)
        ys = np.sin(angles)

        scale = _fc_plot_scale(zoom_pct)
        dpi = _fc_plot_dpi(zoom_pct)
        label_fs = max(10.0, min(14.0, 260.0 / max(n, 1)))
        fig, ax = plt.subplots(figsize=(10.0 * scale, 10.0 * scale), facecolor="white")
        ax.set_aspect("equal")
        ax.axis("off")
        cmap_name = colormap if colormap in ("viridis", "jet", "magma", "inferno", "plasma") else "viridis"
        cmap = plt.get_cmap(cmap_name)
        wmax = max((e[2] for e in edges), default=1.0)
        for i, j, w in edges:
            t = 0.35 + 0.65 * (w / wmax if wmax > 0 else 0)
            verts = [
                (xs[i], ys[i]),
                (0.0, 0.0),
                (xs[j], ys[j]),
            ]
            codes = [MplPath.MOVETO, MplPath.CURVE3, MplPath.CURVE3]
            path = MplPath(verts, codes)
            patch = PathPatch(
                path,
                facecolor="none",
                edgecolor=cmap(t),
                linewidth=0.7 + 3.0 * (w / wmax if wmax > 0 else 0),
                alpha=0.55,
            )
            ax.add_patch(patch)

        ax.scatter(xs, ys, s=40, c="#5a7ab0", zorder=3)
        for i in range(n):
            name = ch_names[i] if i < len(ch_names) else str(i)
            ax.text(
                xs[i] * 1.12,
                ys[i] * 1.12,
                name,
                ha="center",
                va="center",
                fontsize=label_fs,
            )
        ax.set_xlim(-1.35, 1.35)
        ax.set_ylim(-1.35, 1.35)
        full_title = f"{title}\n{subtitle}" if subtitle else title
        ax.set_title(full_title, fontsize=16, pad=12)
        fig.tight_layout()
        fig.savefig(out_png, dpi=dpi, bbox_inches="tight", facecolor="white")
        plt.close(fig)
        return out_png.exists() and out_png.stat().st_size > 0
    except Exception:
        try:
            plt.close("all")
        except Exception:
            pass
        return False


def render_drop_channels_summary_plot(
    work_dir: Path,
    *,
    ch_names_before: list[str],
    ch_names_after: list[str],
    dropped: list[str],
    out_png: Path | None = None,
) -> bool:
    try:
        import matplotlib

        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError:
        return False

    if out_png is None:
        out_png = work_dir / "drop_channels_summary.png"

    try:
        fig, axes = plt.subplots(1, 2, figsize=(10.0, 5.5), facecolor="white")
        labels = ["Before", "After"]
        counts = [len(ch_names_before), len(ch_names_after)]
        colors = ["#5a7ab0", "#c85a5a"]
        axes[0].bar(labels, counts, color=colors)
        axes[0].set_ylabel("Channels", fontsize=13)
        axes[0].set_title("Channel count", fontsize=14)
        axes[0].tick_params(labelsize=11)
        for i, v in enumerate(counts):
            axes[0].text(i, v, str(v), ha="center", va="bottom", fontsize=12)

        drop_n = max(1, len(dropped))
        axes[1].barh(["Dropped"], [drop_n], color="#c85a5a")
        axes[1].set_xlabel("Count", fontsize=13)
        axes[1].set_title("Removed", fontsize=14)
        axes[1].tick_params(labelsize=11)
        if dropped:
            txt = ", ".join(dropped[:8])
            if len(dropped) > 8:
                txt += f" (+{len(dropped) - 8})"
            axes[1].text(0.02, 0.02, txt, transform=axes[1].transAxes, fontsize=11, va="bottom")

        fig.suptitle("Drop Channels", fontsize=16)
        fig.tight_layout()
        fig.savefig(out_png, dpi=192, bbox_inches="tight", facecolor="white")
        plt.close(fig)
        return out_png.exists() and out_png.stat().st_size > 0
    except Exception:
        try:
            plt.close("all")
        except Exception:
            pass
        return False


def write_concatenate_epochs_monitor_json(
    work_dir: Path,
    *,
    input_labels: list[str],
    n_epochs_per_input: list[int],
    n_epochs_after: int,
    add_keys: bool = True,
    copy_annotations: str = "drop",
    plot_png: str = "",
    plot_ok: bool = False,
) -> None:
    payload: dict[str, Any] = {
        "valid": True,
        "operation": "concatenate_epochs",
        "input_labels": list(input_labels),
        "n_epochs_per_input": [int(x) for x in n_epochs_per_input],
        "n_epochs_before": int(sum(n_epochs_per_input)),
        "n_epochs_after": int(n_epochs_after),
        "n_inputs": len(input_labels),
        "add_keys": bool(add_keys),
        "copy_annotations": str(copy_annotations),
        "plot_png": plot_png,
        "plot_ok": bool(plot_ok),
    }
    write_json(work_dir / "concatenate_epochs_monitor.json", payload)


def render_concatenate_epochs_summary_plot(
    work_dir: Path,
    *,
    input_labels: list[str],
    n_epochs_per_input: list[int],
    n_epochs_after: int,
    out_png: Path | None = None,
) -> bool:
    try:
        import matplotlib

        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError:
        return False

    if out_png is None:
        out_png = work_dir / "concatenate_epochs_summary.png"

    try:
        fig, ax = plt.subplots(figsize=(10.0, 5.5), facecolor="white")
        x_labels = [str(l) for l in input_labels] + ["Merged"]
        counts = [int(c) for c in n_epochs_per_input] + [int(n_epochs_after)]
        colors = ["#5a7ab0"] * len(n_epochs_per_input) + ["#6ecf8a"]
        ax.bar(x_labels, counts, color=colors)
        ax.set_ylabel("Epochs", fontsize=13)
        ax.set_title("Concatenate Epochs", fontsize=16)
        ax.tick_params(labelsize=11)
        for i, v in enumerate(counts):
            ax.text(i, v, str(v), ha="center", va="bottom", fontsize=12)
        fig.tight_layout()
        fig.savefig(out_png, dpi=192, bbox_inches="tight", facecolor="white")
        plt.close(fig)
        return out_png.exists() and out_png.stat().st_size > 0
    except Exception:
        try:
            plt.close("all")
        except Exception:
            pass
        return False


def write_baseline_correction_monitor_json(
    work_dir: Path,
    *,
    baseline_bmin: float,
    baseline_bmax: float,
    epoch_tmin: float,
    epoch_tmax: float,
    n_epochs: int,
    preview_ch_name: str,
    offset_before_uv: float,
    offset_after_uv: float,
    times_sec: list[float],
    mean_before_uv: list[float],
    mean_after_uv: list[float],
    plot_png: str = "",
    plot_ok: bool = False,
) -> None:
    payload: dict[str, Any] = {
        "valid": True,
        "operation": "baseline_correction",
        "baseline_bmin": float(baseline_bmin),
        "baseline_bmax": float(baseline_bmax),
        "epoch_tmin": float(epoch_tmin),
        "epoch_tmax": float(epoch_tmax),
        "n_epochs": int(n_epochs),
        "preview_ch_name": str(preview_ch_name),
        "offset_before_uv": float(offset_before_uv),
        "offset_after_uv": float(offset_after_uv),
        "times_sec": [float(t) for t in times_sec],
        "mean_before_uv": [float(v) for v in mean_before_uv],
        "mean_after_uv": [float(v) for v in mean_after_uv],
        "plot_png": plot_png,
        "plot_ok": bool(plot_ok),
    }
    write_json(work_dir / "baseline_correction_monitor.json", payload)


def render_baseline_correction_summary_plot(
    work_dir: Path,
    *,
    times_sec: list[float],
    mean_before_uv: list[float],
    mean_after_uv: list[float],
    baseline_bmin: float,
    baseline_bmax: float,
    ch_name: str,
    out_png: Path | None = None,
) -> bool:
    try:
        import matplotlib

        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError:
        return False

    if out_png is None:
        out_png = work_dir / "baseline_correction_summary.png"

    if not times_sec or not mean_after_uv:
        return False

    try:
        fig, ax = plt.subplots(1, 1, figsize=(10.0, 5.5), facecolor="white")
        t = times_sec
        if mean_before_uv and len(mean_before_uv) == len(t):
            ax.plot(t, mean_before_uv, color="#5a7ab0", linewidth=1.6, label="Before (grand mean)")
        ax.plot(t, mean_after_uv, color="#3d8a5a", linewidth=1.8, label="After (grand mean)")
        ax.axvspan(baseline_bmin, baseline_bmax, color="#f0d080", alpha=0.35, label="Baseline window")
        ax.axvline(0.0, color="#888888", linestyle="--", linewidth=1.0)
        ax.axhline(0.0, color="#cccccc", linestyle="-", linewidth=0.8)
        ax.set_xlabel("Time (s)", fontsize=13)
        ax.set_ylabel("µV", fontsize=13)
        ax.set_title(f"Baseline correction — {ch_name}", fontsize=16)
        ax.tick_params(labelsize=11)
        ax.legend(loc="upper right", fontsize=11)
        fig.tight_layout()
        fig.savefig(out_png, dpi=192, bbox_inches="tight", facecolor="white")
        plt.close(fig)
        return out_png.exists() and out_png.stat().st_size > 0
    except Exception:
        try:
            plt.close("all")
        except Exception:
            pass
        return False


def write_forward_model_monitor_json(
    work_dir: Path,
    *,
    template: str,
    model_type: str,
    source_spacing: str,
    n_sources: int,
    n_channels: int,
    n_channels_positioned: int,
    nnz: int,
    ch_positions: list[dict[str, Any]],
    precomputed_src: bool = False,
    precomputed_bem: bool = False,
    plot_png: str = "",
    plot_ok: bool = False,
) -> None:
    payload: dict[str, Any] = {
        "valid": True,
        "operation": "forward_model",
        "template": str(template),
        "model_type": str(model_type),
        "source_spacing": str(source_spacing),
        "n_sources": int(n_sources),
        "n_channels": int(n_channels),
        "n_channels_positioned": int(n_channels_positioned),
        "nnz": int(nnz),
        "precomputed_src": bool(precomputed_src),
        "precomputed_bem": bool(precomputed_bem),
        "ch_positions": list(ch_positions),
        "plot_png": plot_png,
        "plot_ok": bool(plot_ok),
    }
    write_json(work_dir / "forward_model_monitor.json", payload)


def render_forward_model_summary_plot(
    work_dir: Path,
    *,
    ch_positions: list[dict[str, Any]],
    n_sources: int,
    n_channels: int,
    template: str,
    model_type: str,
    out_png: Path | None = None,
) -> bool:
    try:
        import matplotlib

        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError:
        return False

    if out_png is None:
        out_png = work_dir / "forward_model_summary.png"

    if not ch_positions:
        return False

    try:
        fig, axes = plt.subplots(1, 2, figsize=(10.0, 5.5), facecolor="white")
        xs = [float(c["x_m"]) * 1000.0 for c in ch_positions]
        ys = [float(c["y_m"]) * 1000.0 for c in ch_positions]
        axes[0].scatter(xs, ys, c="#5a7ab0", s=40, edgecolors="#2a3548", linewidths=0.5)
        axes[0].set_aspect("equal")
        axes[0].set_xlabel("X (mm)", fontsize=13)
        axes[0].set_ylabel("Y (mm)", fontsize=13)
        axes[0].set_title("EEG sensors (top view)", fontsize=14)
        axes[0].tick_params(labelsize=11)
        axes[0].grid(True, alpha=0.25)

        labels = ["Sources", "Channels"]
        counts = [int(n_sources), int(n_channels)]
        colors = ["#c85a5a", "#3d8a5a"]
        axes[1].bar(labels, counts, color=colors)
        axes[1].set_ylabel("Count", fontsize=13)
        axes[1].set_title("Forward operator", fontsize=14)
        axes[1].tick_params(labelsize=11)
        for i, v in enumerate(counts):
            axes[1].text(i, v, str(v), ha="center", va="bottom", fontsize=12)

        mt = "BEM" if model_type.lower() == "bem" else "Sphere"
        fig.suptitle(f"Forward model — {template} ({mt})", fontsize=16)
        fig.tight_layout()
        fig.savefig(out_png, dpi=192, bbox_inches="tight", facecolor="white")
        plt.close(fig)
        return out_png.exists() and out_png.stat().st_size > 0
    except Exception:
        try:
            plt.close("all")
        except Exception:
            pass
        return False


def write_source_estimate_monitor_json(
    work_dir: Path,
    *,
    method: str,
    snr: float,
    lambda2: float,
    evoked_file: str,
    n_vertices: int,
    n_times: int,
    peak_amp: float,
    peak_time_s: float,
    peak_t_idx: int,
    plot_png: str = "",
    plot_ok: bool = False,
) -> None:
    payload: dict[str, Any] = {
        "valid": True,
        "operation": "source_estimate",
        "method": str(method),
        "snr": float(snr),
        "lambda2": float(lambda2),
        "evoked_file": str(evoked_file),
        "n_vertices": int(n_vertices),
        "n_times": int(n_times),
        "peak_amp": float(peak_amp),
        "peak_time_s": float(peak_time_s),
        "peak_t_idx": int(peak_t_idx),
        "plot_png": plot_png,
        "plot_ok": bool(plot_ok),
    }
    write_json(work_dir / "source_estimate_monitor.json", payload)


def render_source_estimate_brain_plot(
    stc,
    *,
    method: str,
    snr: float,
    peak_time_s: float,
    out_png: Path,
) -> bool:
    """Headless brain heat map: lh/rh vertex scatter colored by |STC| at peak time."""
    try:
        import matplotlib

        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
        from matplotlib import cm
        from matplotlib.colors import Normalize
    except ImportError:
        return False

    try:
        import mne
        from mne import read_source_spaces

        fs_dir = Path(mne.datasets.fetch_fsaverage(verbose=False))
        src = read_source_spaces(
            str(fs_dir / "bem" / "fsaverage-ico-5-src.fif"), verbose=False
        )
        lh_rr = np.asarray(src[0]["rr"], dtype=np.float64)
        rh_rr = np.asarray(src[1]["rr"], dtype=np.float64)

        data = np.asarray(stc.data)
        if data.ndim != 2 or data.shape[1] < 1:
            return False
        t_idx = int(np.argmax(np.abs(data).mean(axis=0)))
        amp = np.abs(data[:, t_idx])
        n_lh = lh_rr.shape[0]
        n_rh = rh_rr.shape[0]
        if amp.shape[0] < n_lh + n_rh:
            return False
        lh_amp = amp[:n_lh]
        rh_amp = amp[n_lh : n_lh + n_rh]

        vmax = float(np.percentile(amp, 99)) if amp.size else 1.0
        if vmax <= 0:
            vmax = 1.0
        norm = Normalize(vmin=0.0, vmax=vmax)
        cmap = cm.get_cmap("hot")

        fig, axes = plt.subplots(1, 3, figsize=(12.0, 5.5), facecolor="white")

        def _scatter_hemi(ax, rr, vals, title: str):
            xy = rr[:, :2] * 1000.0
            ax.scatter(
                xy[:, 0],
                xy[:, 1],
                c=vals,
                cmap=cmap,
                norm=norm,
                s=6,
                linewidths=0,
            )
            ax.set_aspect("equal")
            ax.set_title(title, fontsize=14)
            ax.axis("off")

        _scatter_hemi(axes[0], lh_rr, lh_amp, "Left (lateral)")
        _scatter_hemi(axes[1], rh_rr, rh_amp, "Right (lateral)")
        dorsal_rr = np.vstack([lh_rr, rh_rr])
        dorsal_amp = np.concatenate([lh_amp, rh_amp])
        xy_d = dorsal_rr[:, [0, 2]] * 1000.0
        axes[2].scatter(
            xy_d[:, 0],
            xy_d[:, 1],
            c=dorsal_amp,
            cmap=cmap,
            norm=norm,
            s=5,
            linewidths=0,
        )
        axes[2].set_aspect("equal")
        axes[2].set_title("Dorsal", fontsize=14)
        axes[2].axis("off")

        t_ms = peak_time_s * 1000.0
        fig.suptitle(
            f"Source estimate — {method} (SNR={snr:g}) @ {t_ms:.0f} ms",
            fontsize=16,
        )
        fig.colorbar(
            cm.ScalarMappable(norm=norm, cmap=cmap),
            ax=axes,
            fraction=0.025,
            pad=0.02,
            label="|STC| (a.u.)",
        )
        fig.tight_layout()
        fig.savefig(out_png, dpi=192, bbox_inches="tight", facecolor="white")
        plt.close(fig)
        return out_png.exists() and out_png.stat().st_size > 0
    except Exception:
        try:
            plt.close("all")
        except Exception:
            pass
        return False


def write_cluster_permutation_monitor_json(
    work_dir: Path,
    *,
    evoked_diff: Any,
    stat_mask: np.ndarray,
    n_epochs_a: int,
    n_epochs_b: int,
    condition_a: str,
    condition_b: str,
    p_value_threshold: float,
    n_permutations: int,
    n_significant_clusters: int,
) -> None:
    """Difference ERP + binary stat_mask for ERP monitor overlay."""
    data_v = evoked_diff.get_data(copy=True)
    if data_v.ndim != 2:
        data_v = np.squeeze(data_v)
    data_uv = (np.asarray(data_v, dtype=np.float64) * 1e6).tolist()
    times_ms = (np.asarray(evoked_diff.times, dtype=np.float64) * 1000.0).tolist()
    ch_names = list(evoked_diff.ch_names)
    mask_i = np.asarray(stat_mask, dtype=np.int8)
    mask_list = mask_i.astype(int).tolist()
    coverage = float(np.mean(mask_i)) if mask_i.size else 0.0

    payload: dict[str, Any] = {
        "valid": True,
        "operation": "cluster_permutation",
        "condition": f"{condition_a} vs {condition_b}",
        "condition_a": str(condition_a),
        "condition_b": str(condition_b),
        "n_epochs": int(n_epochs_a + n_epochs_b),
        "n_epochs_total": int(n_epochs_a + n_epochs_b),
        "n_epochs_a": int(n_epochs_a),
        "n_epochs_b": int(n_epochs_b),
        "p_value_threshold": float(p_value_threshold),
        "n_permutations": int(n_permutations),
        "n_significant_clusters": int(n_significant_clusters),
        "mask_coverage": coverage,
        "sfreq": float(evoked_diff.info["sfreq"]),
        "tmin_sec": float(evoked_diff.times[0]) if len(evoked_diff.times) else 0.0,
        "tmax_sec": float(evoked_diff.times[-1]) if len(evoked_diff.times) else 0.0,
        "times_ms": times_ms,
        "ch_names": ch_names,
        "data_uv": data_uv,
        "sem_uv": [[0.0] * len(times_ms) for _ in ch_names],
        "stat_mask": mask_list,
        "joint_image": "",
        "plot_joint_requested": False,
        "plot_joint_ok": False,
    }
    write_json(work_dir / "cluster_permutation_monitor.json", payload)
