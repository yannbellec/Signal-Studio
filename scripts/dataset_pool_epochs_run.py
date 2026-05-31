#!/usr/bin/env python3
"""
BUILDER Dataset Pool — merge per-recording epochs.fif with subject provenance.

Stages: work_dir/epochs_inputs/epochs_input_0.fif, ...
Writes epochs.fif (small pools) or pool_epochs_data.f32 memmap (large pools).

Harmonization (params.json):
  channelMode: intersection (default) | strict
  sfreqMode: resample_to_lowest (default) | resample_to_target | strict
  targetSfreq: float, used when sfreqMode=resample_to_target

Memory (params.json):
  mergeStrategy: auto (default) | streaming | in_memory
  maxPooledRamMb: soft RAM budget for in-memory merge (default 4096)
"""
from __future__ import annotations

import gc
import sys
from pathlib import Path
from typing import Any

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

from signalstudio_sdk.reject_io import load_run_params
from reject_common import (  # noqa: E402
    POOL_DATA_FILENAME,
    POOL_EVENTS_FILENAME,
    concatenate_epochs_compat,
    read_json,
    save_epochs_bundle,
    save_memmap_pool_bundle,
    write_json,
)


def _collect_input_fif_paths(work_dir: Path) -> list[Path]:
    inputs_dir = work_dir / "epochs_inputs"
    if inputs_dir.is_dir():
        paths = sorted(inputs_dir.glob("epochs_input_*.fif"))
        if paths:
            return paths
    primary = work_dir / "epochs.fif"
    if primary.exists():
        return [primary]
    return []


def _tag_epochs_metadata(ep, *, subject_id: int, recording_index: int, pool_file_index: int, file_label: str):
    import pandas as pd

    n_ep = len(ep)
    if n_ep <= 0:
        return ep
    if ep.metadata is None or len(ep.metadata) == 0:
        ep.metadata = pd.DataFrame(index=range(n_ep))
    else:
        ep.metadata = ep.metadata.copy()
    ep.metadata["subject_id"] = int(subject_id)
    ep.metadata["recording_index"] = int(recording_index)
    ep.metadata["pool_file_index"] = int(pool_file_index)
    if file_label:
        ep.metadata["source_file"] = str(file_label)
    return ep


def _common_channels_in_ref_order(reference_names: list[str], other_names: list[str]) -> list[str]:
    other = set(other_names)
    return [c for c in reference_names if c in other]


def _inspect_epochs_path(path: Path) -> dict[str, Any]:
    import mne

    ep = mne.read_epochs(path, preload=False, verbose=False)
    return {
        "path": path,
        "n_epochs": len(ep),
        "ch_names": list(ep.ch_names),
        "sfreq": float(ep.info["sfreq"]),
        "n_times": len(ep.times),
        "tmin": float(ep.tmin),
        "event_id": {str(k): int(v) for k, v in (ep.event_id or {}).items()},
    }


def _plan_channels(
    inspections: list[dict[str, Any]],
    *,
    mode: str,
    file_labels: list[str],
) -> tuple[list[str], list[dict]]:
    if len(inspections) <= 1:
        ch = list(inspections[0]["ch_names"]) if inspections else []
        return ch, []

    reports: list[dict] = []
    mode = str(mode).strip().lower()
    if mode in ("strict", "require_same", "exact"):
        ref = list(inspections[0]["ch_names"])
        for j, ins in enumerate(inspections[1:], start=1):
            if list(ins["ch_names"]) != ref:
                label = file_labels[j] if j < len(file_labels) else f"file_{j}"
                raise RuntimeError(
                    f"Channel mismatch ({label}): expected {len(ref)} channels matching file 0, "
                    f"got {len(ins['ch_names'])} with different names/order. "
                    f"Use Resample + Drop Channels upstream, or set channelMode=intersection in pool params."
                )
        return ref, []

    common = list(inspections[0]["ch_names"])
    for j, ins in enumerate(inspections[1:], start=1):
        common = _common_channels_in_ref_order(common, list(ins["ch_names"]))
        if not common:
            label = file_labels[j] if j < len(file_labels) else f"file_{j}"
            raise RuntimeError(
                f"No common EEG channel names between file 0 and {label}. "
                "Rename channels (Drop Channels / montage) or preprocess files before Pooled merge."
            )

    for i, ins in enumerate(inspections):
        label = file_labels[i] if i < len(file_labels) else f"file_{i}"
        dropped = [c for c in ins["ch_names"] if c not in common]
        if dropped or list(ins["ch_names"]) != common:
            reports.append(
                {
                    "file_index": i,
                    "file_label": label,
                    "n_channels_before": len(ins["ch_names"]),
                    "n_channels_after": len(common),
                    "dropped_channels": dropped,
                    "kept_channels": list(common),
                }
            )
    return common, reports


def _plan_sfreq(
    inspections: list[dict[str, Any]],
    *,
    mode: str,
    target_sfreq: float | None,
    file_labels: list[str],
) -> tuple[float, list[dict]]:
    if len(inspections) <= 1:
        return float(inspections[0]["sfreq"]) if inspections else 0.0, []

    reports: list[dict] = []
    sfreqs = [float(ins["sfreq"]) for ins in inspections]
    mode = str(mode).strip().lower()

    if mode in ("strict", "exact"):
        rounded = {round(s, 4) for s in sfreqs}
        if len(rounded) > 1:
            detail = ", ".join(
                f"{file_labels[i] if i < len(file_labels) else f'file_{i}'}={sfreqs[i]:.2f} Hz"
                for i in range(len(sfreqs))
            )
            raise RuntimeError(
                f"Sampling rate mismatch ({detail}). Add a Resample card upstream or use sfreqMode=resample_to_lowest."
            )
        return float(sfreqs[0]), []

    if mode == "resample_to_target":
        if target_sfreq is None or float(target_sfreq) <= 0:
            raise RuntimeError("sfreqMode=resample_to_target requires targetSfreq > 0 in pool params.")
        tgt = float(target_sfreq)
    else:
        tgt = float(min(sfreqs))

    for i, ins in enumerate(inspections):
        label = file_labels[i] if i < len(file_labels) else f"file_{i}"
        cur = float(ins["sfreq"])
        if abs(cur - tgt) > 1e-3:
            reports.append(
                {
                    "file_index": i,
                    "file_label": label,
                    "sfreq_before": cur,
                    "sfreq_after": tgt,
                }
            )
    return tgt, reports


def _plan_n_times(inspections: list[dict[str, Any]], file_labels: list[str]) -> tuple[int, dict | None]:
    if len(inspections) <= 1:
        return int(inspections[0]["n_times"]) if inspections else 0, None

    n_times = [int(ins["n_times"]) for ins in inspections]
    if len(set(n_times)) == 1:
        return n_times[0], None

    min_n = min(n_times)
    if min_n < 2:
        raise RuntimeError("Epochs too short to pool after harmonization.")

    per_file = []
    for i, ins in enumerate(inspections):
        if n_times[i] != min_n:
            label = file_labels[i] if i < len(file_labels) else f"file_{i}"
            per_file.append(
                {
                    "file_index": i,
                    "file_label": label,
                    "n_times_before": n_times[i],
                    "n_times_after": min_n,
                }
            )
    return min_n, {"cropped_to_n_times": min_n, "per_file": per_file}


def _harmonize_channels(
    epochs_list: list,
    *,
    mode: str,
    file_labels: list[str],
    common_channels: list[str] | None = None,
) -> tuple[list, list[dict]]:
    if len(epochs_list) <= 1:
        return epochs_list, []

    reports: list[dict] = []
    mode = str(mode).strip().lower()
    if mode in ("strict", "require_same", "exact"):
        ref = list(epochs_list[0].ch_names)
        for j, ep in enumerate(epochs_list[1:], start=1):
            if list(ep.ch_names) != ref:
                label = file_labels[j] if j < len(file_labels) else f"file_{j}"
                raise RuntimeError(
                    f"Channel mismatch ({label}): expected {len(ref)} channels matching file 0, "
                    f"got {len(ep.ch_names)} with different names/order. "
                    f"Use Resample + Drop Channels upstream, or set channelMode=intersection in pool params."
                )
        return epochs_list, []

    common = list(common_channels) if common_channels else list(epochs_list[0].ch_names)
    if not common_channels:
        for j, ep in enumerate(epochs_list[1:], start=1):
            common = _common_channels_in_ref_order(common, list(ep.ch_names))
            if not common:
                label = file_labels[j] if j < len(file_labels) else f"file_{j}"
                raise RuntimeError(
                    f"No common EEG channel names between file 0 and {label}. "
                    "Rename channels (Drop Channels / montage) or preprocess files before Pooled merge."
                )

    out = []
    for i, ep in enumerate(epochs_list):
        label = file_labels[i] if i < len(file_labels) else f"file_{i}"
        dropped = [c for c in ep.ch_names if c not in common]
        if list(ep.ch_names) != common:
            ep = ep.copy().pick(common)
        if dropped or list(ep.ch_names) != common:
            reports.append(
                {
                    "file_index": i,
                    "file_label": label,
                    "n_channels_before": len(dropped) + len(common),
                    "n_channels_after": len(common),
                    "dropped_channels": dropped,
                    "kept_channels": list(common),
                }
            )
        out.append(ep)
    return out, reports


def _harmonize_sfreq(
    epochs_list: list,
    *,
    mode: str,
    target_sfreq: float | None,
    file_labels: list[str],
    planned_sfreq: float | None = None,
) -> tuple[list, list[dict]]:
    if len(epochs_list) <= 1:
        return epochs_list, []

    reports: list[dict] = []
    sfreqs = [float(ep.info["sfreq"]) for ep in epochs_list]
    mode = str(mode).strip().lower()

    if mode in ("strict", "exact"):
        rounded = {round(s, 4) for s in sfreqs}
        if len(rounded) > 1:
            detail = ", ".join(
                f"{file_labels[i] if i < len(file_labels) else f'file_{i}'}={sfreqs[i]:.2f} Hz"
                for i in range(len(sfreqs))
            )
            raise RuntimeError(
                f"Sampling rate mismatch ({detail}). Add a Resample card upstream or use sfreqMode=resample_to_lowest."
            )
        return epochs_list, []

    tgt = float(planned_sfreq) if planned_sfreq is not None else float(min(sfreqs))
    if mode == "resample_to_target":
        if target_sfreq is None or float(target_sfreq) <= 0:
            raise RuntimeError("sfreqMode=resample_to_target requires targetSfreq > 0 in pool params.")
        tgt = float(target_sfreq)

    out = []
    for i, ep in enumerate(epochs_list):
        label = file_labels[i] if i < len(file_labels) else f"file_{i}"
        cur = float(ep.info["sfreq"])
        if abs(cur - tgt) > 1e-3:
            ep = ep.copy().resample(tgt, npad="auto", verbose=False)
            reports.append(
                {
                    "file_index": i,
                    "file_label": label,
                    "sfreq_before": cur,
                    "sfreq_after": tgt,
                }
            )
        out.append(ep)
    return out, reports


def _harmonize_epoch_length(
    epochs_list: list,
    *,
    file_labels: list[str],
    target_n_times: int | None = None,
) -> tuple[list, dict | None]:
    if len(epochs_list) <= 1:
        return epochs_list, None

    n_times = [int(ep.get_data(copy=False).shape[-1]) for ep in epochs_list]
    if len(set(n_times)) == 1:
        return epochs_list, None

    min_n = int(target_n_times) if target_n_times is not None else min(n_times)
    if min_n < 2:
        raise RuntimeError("Epochs too short to pool after harmonization.")

    out = []
    per_file = []
    for i, ep in enumerate(epochs_list):
        label = file_labels[i] if i < len(file_labels) else f"file_{i}"
        if n_times[i] != min_n:
            ep = ep.copy()[:, :, :min_n]
            per_file.append(
                {
                    "file_index": i,
                    "file_label": label,
                    "n_times_before": n_times[i],
                    "n_times_after": min_n,
                }
            )
        out.append(ep)
    return out, {"cropped_to_n_times": min_n, "per_file": per_file}


def _apply_pooled_namespace_to_meta(
    work_dir: Path,
    event_id: dict[str, int],
    marker_to_global: dict[str, int],
    marker_to_event: dict[str, str],
    event_counts: dict[str, int] | None = None,
) -> None:
    meta_path = work_dir / "epochs_meta.json"
    sidecar: dict[str, Any] = {}
    if meta_path.exists():
        try:
            sidecar = read_json(meta_path)
        except Exception:
            sidecar = {}
    if not isinstance(sidecar, dict):
        sidecar = {}

    sidecar["event_id"] = {str(k): int(v) for k, v in event_id.items()}
    if event_counts is not None:
        sidecar["event_counts"] = {str(k): int(v) for k, v in event_counts.items()}
    if marker_to_global:
        sidecar["marker_to_global_code"] = {str(k): int(v) for k, v in marker_to_global.items()}
    if marker_to_event:
        sidecar["marker_to_event"] = {str(k): str(v) for k, v in marker_to_event.items()}
        sidecar["marker_ids"] = sorted(marker_to_event.keys())

    storage_path = work_dir / "pool_storage.json"
    if storage_path.exists():
        try:
            storage = read_json(storage_path)
            if isinstance(storage, dict):
                storage["event_id"] = sidecar["event_id"]
                write_json(storage_path, storage)
        except Exception:
            pass

    write_json(meta_path, sidecar)


def _merge_event_ids(global_id: dict[str, int], local_id: dict[str, int]) -> dict[str, int]:
    """Merge event_id dicts by event name; preserve numeric string aliases for each code."""
    out = dict(global_id)
    used_codes = set(out.values())
    next_code = (max(used_codes) + 1) if used_codes else 1
    for name, code in local_id.items():
        key = str(name).strip()
        if not key:
            continue
        code_i = int(code)
        if key in out:
            existing = int(out[key])
            out[str(code_i)] = existing
            out[str(existing)] = existing
            continue
        if code_i in used_codes:
            while next_code in used_codes:
                next_code += 1
            code_i = next_code
            next_code += 1
        out[key] = code_i
        out[str(code_i)] = code_i
        used_codes.add(code_i)
    return out


def _remap_events(events, local_id: dict[str, int], global_id: dict[str, int]):
    inv_local = {int(v): str(k) for k, v in local_id.items()}
    out = events.copy()
    for i in range(len(out)):
        code = int(out[i, 2])
        name = inv_local.get(code, str(code))
        if name in global_id:
            out[i, 2] = int(global_id[name])
        elif str(code) in global_id:
            out[i, 2] = int(global_id[str(code)])
        else:
            out[i, 2] = int(global_id.get(name, code))
    return out


def _event_counts_for_namespace(event_id: dict[str, int], events) -> dict[str, int]:
    from collections import Counter
    import numpy as np

    ev = np.asarray(events, dtype=int)
    if len(ev) == 0:
        return {}
    code_counts = Counter(int(ev[i, 2]) for i in range(len(ev)))
    counts: dict[str, int] = {}
    for code, cnt in code_counts.items():
        cnt_i = int(cnt)
        counts[str(code)] = cnt_i
        for name, mapped in event_id.items():
            if int(mapped) == int(code):
                counts[str(name)] = cnt_i
    return counts


def _register_marker_alias(
    event_id: dict[str, int],
    marker_to_global: dict[str, int],
    marker_to_event: dict[str, str],
    *,
    marker_id: str,
    global_code: int,
    event_key: str,
    unique_codes: set[int],
) -> None:
    if int(global_code) not in unique_codes:
        return
    mid = str(marker_id).strip()
    key = str(event_key).strip() or str(int(global_code))
    if not mid:
        return
    code_i = int(global_code)
    event_id[mid] = code_i
    event_id[key] = code_i
    event_id[str(code_i)] = code_i
    marker_to_global[mid] = code_i
    marker_to_event[mid] = key


def _build_pooled_event_namespace(
    work_dir: Path,
    global_event_id: dict[str, int],
    events,
) -> tuple[dict[str, int], dict[str, int], dict[str, str], dict[str, int]]:
    """Build pooled event_id + marker maps anchored on codes present in merged events."""
    import numpy as np

    event_id = {str(k): int(v) for k, v in global_event_id.items()}
    ev = np.asarray(events, dtype=int)
    unique_codes = {int(ev[i, 2]) for i in range(len(ev))} if len(ev) else set()
    marker_to_global: dict[str, int] = {}
    marker_to_event: dict[str, str] = {}

    for code in sorted(unique_codes):
        event_id[str(code)] = int(code)

    inputs_dir = work_dir / "epochs_inputs"

    def _resolve_local_code_to_global(
        local_id: dict[str, int],
        local_inv: dict[int, str],
        mid_s: str,
        ev_key: str,
    ) -> tuple[int | None, str]:
        local_code: int | None = None
        preferred_key = ev_key
        if ev_key in local_id:
            local_code = int(local_id[ev_key])
        elif mid_s in local_id:
            local_code = int(local_id[mid_s])
            preferred_key = mid_s
        elif mid_s.isdigit():
            code_i = int(mid_s)
            if code_i in local_inv:
                local_code = code_i
                preferred_key = local_inv[code_i]
            elif code_i in local_id.values():
                local_code = code_i
                preferred_key = mid_s
        if local_code is None:
            return None, preferred_key

        local_name = local_inv.get(int(local_code), preferred_key or str(local_code))
        global_code: int | None = None
        global_key = local_name
        if local_name in event_id:
            global_code = int(event_id[local_name])
        elif str(local_code) in event_id:
            global_code = int(event_id[str(local_code)])
            global_key = str(local_code)
        elif int(local_code) in unique_codes:
            global_code = int(local_code)
            global_key = str(local_code)
        else:
            for name, mapped in event_id.items():
                if int(mapped) == int(local_code):
                    global_code = int(mapped)
                    global_key = str(name)
                    break
        if global_code is None:
            return None, global_key
        return int(global_code), global_key

    if inputs_dir.is_dir():
        for meta_path in sorted(inputs_dir.glob("epochs_meta_input_*.json")):
            try:
                meta = read_json(meta_path)
            except Exception:
                continue
            if not isinstance(meta, dict):
                continue

            local_id = {str(k): int(v) for k, v in (meta.get("event_id") or {}).items()}
            local_inv = {int(v): str(k) for k, v in local_id.items()}
            local_marker_map = (
                meta.get("marker_to_event") if isinstance(meta.get("marker_to_event"), dict) else {}
            )
            local_marker_ids = meta.get("marker_ids") if isinstance(meta.get("marker_ids"), list) else []

            candidates: set[str] = set()
            for mid in local_marker_ids:
                mid_s = str(mid).strip()
                if mid_s:
                    candidates.add(mid_s)
            for mid in local_marker_map.keys():
                mid_s = str(mid).strip()
                if mid_s:
                    candidates.add(mid_s)
            for key in local_id.keys():
                key_s = str(key).strip()
                if key_s:
                    candidates.add(key_s)

            for mid_s in sorted(candidates):
                ev_key = str(local_marker_map.get(mid_s, mid_s)).strip()
                global_code, global_key = _resolve_local_code_to_global(
                    local_id, local_inv, mid_s, ev_key
                )
                if global_code is None:
                    continue
                _register_marker_alias(
                    event_id,
                    marker_to_global,
                    marker_to_event,
                    marker_id=mid_s,
                    global_code=global_code,
                    event_key=global_key,
                    unique_codes=unique_codes,
                )
                if not mid_s.isdigit() and mid_s in local_id:
                    event_id[mid_s] = int(global_code)

        for fif_path in sorted(inputs_dir.glob("epochs_input_*_epo.fif")):
            try:
                import mne

                ep = mne.read_epochs(fif_path, preload=False, verbose=False)
            except Exception:
                continue
            local_id = {str(k): int(v) for k, v in (ep.event_id or {}).items()}
            local_inv = {int(v): str(k) for k, v in local_id.items()}
            for key, code in local_id.items():
                key_s = str(key).strip()
                code_i = int(code)
                global_code, global_key = _resolve_local_code_to_global(
                    local_id, local_inv, key_s, key_s
                )
                if global_code is None:
                    if code_i in unique_codes:
                        global_code = code_i
                        global_key = key_s
                    else:
                        continue
                event_id[key_s] = int(global_code)
                event_id[str(int(global_code))] = int(global_code)
                if key_s.isdigit() or key_s == str(int(global_code)):
                    _register_marker_alias(
                        event_id,
                        marker_to_global,
                        marker_to_event,
                        marker_id=key_s,
                        global_code=int(global_code),
                        event_key=global_key,
                        unique_codes=unique_codes,
                    )

    for name, code in list(event_id.items()):
        if int(code) in unique_codes:
            event_id[str(name)] = int(code)
            event_id[str(int(code))] = int(code)

    event_counts = _event_counts_for_namespace(event_id, ev)
    return event_id, marker_to_global, marker_to_event, event_counts


def _finalize_pooled_event_namespace(
    work_dir: Path,
    global_event_id: dict[str, int],
    events,
) -> tuple[dict[str, int], dict[str, int], dict[str, str]]:
    event_id, marker_to_global, marker_to_event, _ = _build_pooled_event_namespace(
        work_dir, global_event_id, events
    )
    return event_id, marker_to_global, marker_to_event


def _estimate_pooled_bytes(total_epochs: int, n_channels: int, n_times: int) -> int:
    return int(total_epochs) * int(n_channels) * int(n_times) * 4


def _estimate_peak_file_bytes(inspections: list[dict[str, Any]], n_channels: int, n_times: int) -> int:
    peak_epochs = max(int(ins["n_epochs"]) for ins in inspections) if inspections else 0
    return _estimate_pooled_bytes(peak_epochs, n_channels, n_times)


def _choose_merge_strategy(
    *,
    merge_strategy: str,
    total_bytes: int,
    peak_file_bytes: int,
    max_pooled_ram_mb: float,
) -> str:
    mode = str(merge_strategy or "auto").strip().lower()
    if mode in ("streaming", "memmap", "disk"):
        return "streaming"
    if mode in ("in_memory", "memory", "fif"):
        return "in_memory"

    budget = max(256.0, float(max_pooled_ram_mb)) * 1024 * 1024
    # In-memory merge holds all files + concatenated copy (~2.5x dataset).
    in_memory_peak = float(total_bytes) * 2.5
    if in_memory_peak <= budget * 0.5 and total_bytes <= budget:
        return "in_memory"
    if peak_file_bytes <= budget:
        return "streaming"
    raise RuntimeError(
        f"Pooled dataset too large for available RAM budget ({max_pooled_ram_mb:.0f} MB). "
        f"Largest single file needs ~{peak_file_bytes / (1024 * 1024):.0f} MB after harmonization; "
        f"full pool is ~{total_bytes / (1024 * 1024):.0f} MB. "
        "Use Per file mode, fewer/shorter recordings, or increase maxPooledRamMb in pool params."
    )


def _merge_pooled_marker_meta(work_dir: Path, global_event_id: dict[str, int]) -> dict[str, Any]:
    """Merge marker namespace; prefer _finalize_pooled_event_namespace when events are available."""
    inputs_dir = work_dir / "epochs_inputs"
    merged_map: dict[str, str] = {}
    marker_to_global: dict[str, int] = {}
    marker_ids: set[str] = set()
    global_keys = {str(k) for k in global_event_id.keys()}
    global_codes = {int(v) for v in global_event_id.values()}

    for meta_path in sorted(inputs_dir.glob("epochs_meta_input_*.json")):
        try:
            meta = read_json(meta_path)
        except Exception:
            continue
        if not isinstance(meta, dict):
            continue
        local_id = {str(k): int(v) for k, v in (meta.get("event_id") or {}).items()}
        local_map = meta.get("marker_to_event") or {}
        if not isinstance(local_map, dict):
            local_map = {}
        local_marker_ids = meta.get("marker_ids") if isinstance(meta.get("marker_ids"), list) else list(local_map.keys())

        for mid in local_marker_ids:
            mid_s = str(mid).strip()
            if not mid_s:
                continue
            ev_s = str(local_map.get(mid_s, mid_s)).strip()
            target = ""
            if ev_s in global_keys:
                target = ev_s
            elif mid_s in global_keys:
                target = mid_s
            elif ev_s in local_id and str(local_id[ev_s]) in {str(c) for c in global_codes}:
                target = ev_s
            elif mid_s.isdigit() and int(mid_s) in global_codes:
                target = mid_s
            if target:
                merged_map[mid_s] = target
                marker_ids.add(mid_s)
                gcode = global_event_id.get(target, global_event_id.get(mid_s))
                if gcode is None and mid_s.isdigit():
                    gcode = int(mid_s) if int(mid_s) in global_codes else None
                if gcode is not None:
                    marker_to_global[mid_s] = int(gcode)

        for mid, ev_key in local_map.items():
            mid_s = str(mid).strip()
            ev_s = str(ev_key).strip()
            if not mid_s or mid_s in merged_map:
                continue
            target = ev_s if ev_s in global_keys else (mid_s if mid_s in global_keys else "")
            if target:
                merged_map[mid_s] = target
                marker_ids.add(mid_s)
                if target in global_event_id:
                    marker_to_global[mid_s] = int(global_event_id[target])

    if not merged_map and global_event_id:
        for key in sorted(global_event_id.keys(), key=lambda x: str(x)):
            ks = str(key).strip()
            if ks:
                merged_map[ks] = ks
                marker_ids.add(ks)
                marker_to_global[ks] = int(global_event_id[ks])

    out: dict[str, Any] = {}
    if merged_map:
        out["marker_to_event"] = merged_map
        out["marker_ids"] = sorted(marker_ids)
    if marker_to_global:
        out["marker_to_global_code"] = marker_to_global
    return out


def _write_pool_sidecar(
    work_dir: Path,
    merged,
    sources_meta: list[dict],
    harmonization: dict,
    *,
    merge_strategy: str,
    estimated_bytes: int,
) -> None:
    meta_path = work_dir / "epochs_meta.json"
    sidecar: dict = {}
    if meta_path.exists():
        try:
            sidecar = read_json(meta_path)
        except Exception:
            sidecar = {}

    subject_ids: list[int] = []
    if merged.metadata is not None and "subject_id" in merged.metadata.columns:
        subject_ids = [int(x) for x in merged.metadata["subject_id"].tolist()]
    elif len(sources_meta) == 1:
        n = int(sources_meta[0].get("n_epochs", 0))
        subject_ids = [0] * n

    sidecar["subject_ids"] = subject_ids
    sidecar["n_subjects"] = len(set(subject_ids)) if subject_ids else len(sources_meta)
    sidecar["pooled"] = True
    sidecar["pooled_sources"] = sources_meta
    sidecar["pool_harmonization"] = harmonization
    sidecar["pool_merge_strategy"] = merge_strategy
    sidecar["pool_estimated_bytes"] = int(estimated_bytes)

    write_json(meta_path, sidecar)
    write_json(
        work_dir / "dataset_pool_manifest.json",
        {
            "subject_ids": subject_ids,
            "n_subjects": sidecar["n_subjects"],
            "pooled_sources": sources_meta,
            "pool_harmonization": harmonization,
            "pool_merge_strategy": merge_strategy,
            "pool_estimated_bytes": int(estimated_bytes),
        },
    )


def _reconcile_pooled_event_metadata(work_dir: Path) -> None:
    """Rebuild pooled event_id / marker maps from actual merged events (post-merge safety net)."""
    import numpy as np

    events_arr = None
    global_event_id: dict[str, int] = {}

    meta_path = work_dir / "epochs_meta.json"
    if meta_path.exists():
        try:
            meta = read_json(meta_path)
            if isinstance(meta, dict):
                global_event_id = {str(k): int(v) for k, v in (meta.get("event_id") or {}).items()}
        except Exception:
            pass

    fif_path = work_dir / "epochs.fif"
    events_npy = work_dir / POOL_EVENTS_FILENAME
    if fif_path.exists():
        try:
            import mne

            ep = mne.read_epochs(fif_path, preload=False, verbose=False)
            events_arr = ep.events
            if not global_event_id and ep.event_id:
                global_event_id = {str(k): int(v) for k, v in ep.event_id.items()}
        except Exception:
            events_arr = None
    if events_arr is None and events_npy.exists():
        try:
            events_arr = np.load(events_npy)
        except Exception:
            events_arr = None

    if events_arr is None or len(events_arr) == 0:
        return

    final_event_id, marker_to_global, marker_to_event, event_counts = _build_pooled_event_namespace(
        work_dir, global_event_id, events_arr
    )

    if fif_path.exists():
        try:
            import mne

            ep = mne.read_epochs(fif_path, preload=True, verbose=False)
            ep.event_id = final_event_id
            save_epochs_bundle(work_dir, ep)
        except Exception:
            pass

    _apply_pooled_namespace_to_meta(
        work_dir,
        final_event_id,
        marker_to_global,
        marker_to_event,
        event_counts,
    )


def _merge_streaming(
    work_dir: Path,
    paths: list[Path],
    *,
    rec_indices: list,
    labels_for_files: list[str],
    channel_mode: str,
    sfreq_mode: str,
    target_sfreq_f: float | None,
    common_channels: list[str],
    target_sfreq: float,
    target_n_times: int,
    channel_reports: list[dict],
    sfreq_reports: list[dict],
    time_report: dict | None,
    harmonization: dict,
    estimated_bytes: int,
) -> tuple[list[dict], list[int], dict[str, int], float]:
    import mne
    import numpy as np

    inspections = [_inspect_epochs_path(p) for p in paths]
    total_epochs = sum(int(ins["n_epochs"]) for ins in inspections)
    n_ch = len(common_channels)
    n_t = int(target_n_times)
    if total_epochs <= 0 or n_ch <= 0 or n_t <= 0:
        raise RuntimeError("Empty pooled dataset after harmonization plan.")

    data_path = work_dir / POOL_DATA_FILENAME
    mm = np.memmap(
        data_path,
        dtype=np.float32,
        mode="w+",
        shape=(total_epochs, n_ch, n_t),
    )
    events_out = np.zeros((total_epochs, 3), dtype=int)
    subject_ids: list[int] = []
    sources_meta: list[dict] = []
    global_event_id: dict[str, int] = {}
    tmin = float(inspections[0]["tmin"]) if inspections else 0.0

    offset = 0
    for i, p in enumerate(paths):
        ep = mne.read_epochs(p, preload=True, verbose=False)
        rec_idx = int(rec_indices[i]) if i < len(rec_indices) else i
        label = labels_for_files[i]
        subject_id = i
        ep = _tag_epochs_metadata(
            ep,
            subject_id=subject_id,
            recording_index=rec_idx,
            pool_file_index=i,
            file_label=label,
        )
        ep, _ = _harmonize_channels(
            [ep], mode=channel_mode, file_labels=[label], common_channels=common_channels
        )
        ep = ep[0]
        ep, _ = _harmonize_sfreq(
            [ep],
            mode=sfreq_mode,
            target_sfreq=target_sfreq_f,
            file_labels=[label],
            planned_sfreq=target_sfreq,
        )
        ep = ep[0]
        ep, _ = _harmonize_epoch_length([ep], file_labels=[label], target_n_times=n_t)
        ep = ep[0]

        n_ep = len(ep)
        if n_ep <= 0:
            del ep
            gc.collect()
            continue

        local_id = {str(k): int(v) for k, v in (ep.event_id or {}).items()}
        global_event_id = _merge_event_ids(global_event_id, local_id)
        file_data = ep.get_data(copy=True).astype(np.float32, copy=False)
        mm[offset : offset + n_ep] = file_data
        if ep.events is not None and len(ep.events) >= n_ep:
            events_out[offset : offset + n_ep] = _remap_events(ep.events[:n_ep], local_id, global_event_id)
        subject_ids.extend([subject_id] * n_ep)

        sources_meta.append(
            {
                "pool_file_index": i,
                "subject_id": subject_id,
                "recording_index": rec_idx,
                "file_label": label,
                "n_epochs": n_ep,
                "sfreq": float(ep.info["sfreq"]),
                "n_channels": len(ep.ch_names),
                "n_times": int(file_data.shape[-1]),
            }
        )
        offset += n_ep
        del ep, file_data
        gc.collect()

    if offset != total_epochs:
        raise RuntimeError(
            f"Pooled epoch count mismatch after streaming merge ({offset} vs {total_epochs} planned)."
        )

    mm.flush()
    final_event_id, marker_to_global, marker_to_event, event_counts = _build_pooled_event_namespace(
        work_dir, global_event_id, events_out
    )
    save_memmap_pool_bundle(
        work_dir,
        data_memmap=mm,
        events=events_out,
        ch_names=common_channels,
        sfreq=target_sfreq,
        tmin=tmin,
        event_id=final_event_id,
        subject_ids=subject_ids,
        sources_meta=sources_meta,
        harmonization={**harmonization, "merge_strategy": "streaming"},
        estimated_bytes=estimated_bytes,
        marker_to_global_code=marker_to_global,
        marker_to_event=marker_to_event,
        event_counts=event_counts,
    )
    return sources_meta, subject_ids, final_event_id, tmin


def _merge_in_memory(
    work_dir: Path,
    paths: list[Path],
    *,
    rec_indices: list,
    labels_for_files: list[str],
    channel_mode: str,
    sfreq_mode: str,
    target_sfreq_f: float | None,
    harmonization: dict,
    estimated_bytes: int,
    copy_annotations: str,
) -> tuple[Any, list[dict]]:
    import mne

    epochs_list = []
    sources_meta: list[dict] = []
    for i, p in enumerate(paths):
        ep = mne.read_epochs(p, preload=True, verbose=False)
        rec_idx = int(rec_indices[i]) if i < len(rec_indices) else i
        label = labels_for_files[i]
        subject_id = i
        ep = _tag_epochs_metadata(
            ep,
            subject_id=subject_id,
            recording_index=rec_idx,
            pool_file_index=i,
            file_label=label,
        )
        epochs_list.append(ep)
        sources_meta.append(
            {
                "pool_file_index": i,
                "subject_id": subject_id,
                "recording_index": rec_idx,
                "file_label": label,
                "n_epochs": len(ep),
                "sfreq": float(ep.info["sfreq"]),
                "n_channels": len(ep.ch_names),
                "n_times": int(ep.get_data(copy=False).shape[-1]),
            }
        )

    channel_reports: list[dict] = []
    sfreq_reports: list[dict] = []
    time_report: dict | None = None

    if len(epochs_list) > 1:
        epochs_list, channel_reports = _harmonize_channels(
            epochs_list, mode=channel_mode, file_labels=labels_for_files
        )
        epochs_list, sfreq_reports = _harmonize_sfreq(
            epochs_list,
            mode=sfreq_mode,
            target_sfreq=target_sfreq_f,
            file_labels=labels_for_files,
        )
        epochs_list, time_report = _harmonize_epoch_length(epochs_list, file_labels=labels_for_files)

    harmonization.update(
        {
            "channels": channel_reports,
            "sfreq": sfreq_reports,
            "epoch_times": time_report,
            "final_n_channels": len(epochs_list[0].ch_names) if epochs_list else 0,
            "final_sfreq": float(epochs_list[0].info["sfreq"]) if epochs_list else 0.0,
            "final_n_times": int(epochs_list[0].get_data(copy=False).shape[-1]) if epochs_list else 0,
            "merge_strategy": "in_memory",
        }
    )

    if len(epochs_list) == 1:
        merged = epochs_list[0]
    else:
        merged = concatenate_epochs_compat(
            epochs_list,
            add_keys=False,
            copy_annotations=str(copy_annotations).strip().lower(),
        )
        if merged.metadata is not None and "subject_id" not in merged.metadata.columns:
            raise RuntimeError("Pooled merge lost subject_id metadata — check MNE version.")

    global_event_id = {str(k): int(v) for k, v in (merged.event_id or {}).items()}
    merged_events = merged.events if merged.events is not None else []
    final_event_id, marker_to_global, marker_to_event, event_counts = _build_pooled_event_namespace(
        work_dir, global_event_id, merged_events
    )
    merged.event_id = final_event_id
    save_epochs_bundle(work_dir, merged)
    _write_pool_sidecar(
        work_dir,
        merged,
        sources_meta,
        harmonization,
        merge_strategy="in_memory",
        estimated_bytes=estimated_bytes,
    )
    _apply_pooled_namespace_to_meta(
        work_dir, final_event_id, marker_to_global, marker_to_event, event_counts
    )
    return merged, sources_meta


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: dataset_pool_epochs_run.py <work_dir>", file=sys.stderr)
        return 2

    work_dir = Path(sys.argv[1])
    result_path = work_dir / "result.json"
    try:
        params = load_run_params(work_dir)
        paths = _collect_input_fif_paths(work_dir)
        if not paths:
            raise RuntimeError("No epochs inputs in work_dir/epochs_inputs/")

        rec_indices = params.get("recording_indices", [])
        file_labels = params.get("file_labels", [])
        if not isinstance(rec_indices, list):
            rec_indices = []
        if not isinstance(file_labels, list):
            file_labels = []

        if bool(params.get("requireSameChannels", False)) and "channelMode" not in params:
            channel_mode = "strict"
        else:
            channel_mode = str(params.get("channelMode", "intersection"))

        sfreq_mode = str(params.get("sfreqMode", "resample_to_lowest"))
        target_sfreq = params.get("targetSfreq")
        target_sfreq_f = float(target_sfreq) if target_sfreq is not None else None
        merge_strategy_param = str(params.get("mergeStrategy", "auto"))
        max_pooled_ram_mb = float(params.get("maxPooledRamMb", 4096))

        labels_for_files = [str(file_labels[i]) if i < len(file_labels) else p.name for i, p in enumerate(paths)]

        inspections = [_inspect_epochs_path(p) for p in paths]
        common_channels, channel_reports = _plan_channels(
            inspections, mode=channel_mode, file_labels=labels_for_files
        )
        target_sfreq, sfreq_reports = _plan_sfreq(
            inspections,
            mode=sfreq_mode,
            target_sfreq=target_sfreq_f,
            file_labels=labels_for_files,
        )
        target_n_times, time_report = _plan_n_times(inspections, labels_for_files)

        total_epochs = sum(int(ins["n_epochs"]) for ins in inspections)
        n_ch = len(common_channels)
        estimated_bytes = _estimate_pooled_bytes(total_epochs, n_ch, target_n_times)
        peak_file_bytes = _estimate_peak_file_bytes(inspections, n_ch, target_n_times)
        chosen_strategy = _choose_merge_strategy(
            merge_strategy=merge_strategy_param,
            total_bytes=estimated_bytes,
            peak_file_bytes=peak_file_bytes,
            max_pooled_ram_mb=max_pooled_ram_mb,
        )

        harmonization = {
            "channel_mode": channel_mode,
            "sfreq_mode": sfreq_mode,
            "target_sfreq": target_sfreq_f,
            "channels": channel_reports,
            "sfreq": sfreq_reports,
            "epoch_times": time_report,
            "final_n_channels": n_ch,
            "final_sfreq": target_sfreq,
            "final_n_times": target_n_times,
            "merge_strategy": chosen_strategy,
            "estimated_pooled_bytes": estimated_bytes,
            "max_pooled_ram_mb": max_pooled_ram_mb,
        }

        if chosen_strategy == "streaming":
            sources_meta, subject_ids, _, _ = _merge_streaming(
                work_dir,
                paths,
                rec_indices=rec_indices,
                labels_for_files=labels_for_files,
                channel_mode=channel_mode,
                sfreq_mode=sfreq_mode,
                target_sfreq_f=target_sfreq_f,
                common_channels=common_channels,
                target_sfreq=target_sfreq,
                target_n_times=target_n_times,
                channel_reports=channel_reports,
                sfreq_reports=sfreq_reports,
                time_report=time_report,
                harmonization=harmonization,
                estimated_bytes=estimated_bytes,
            )
            total_epochs = len(subject_ids)
            n_subjects = len(sources_meta)
        else:
            merged, sources_meta = _merge_in_memory(
                work_dir,
                paths,
                rec_indices=rec_indices,
                labels_for_files=labels_for_files,
                channel_mode=channel_mode,
                sfreq_mode=sfreq_mode,
                target_sfreq_f=target_sfreq_f,
                harmonization=harmonization,
                estimated_bytes=estimated_bytes,
                copy_annotations=str(params.get("copyAnnotations", "copy")),
            )
            total_epochs = len(merged)
            n_subjects = len(sources_meta)

        parts = [
            f"Pooled {n_subjects} file(s) -> {total_epochs} epochs",
            f"subject_id 0..{max(0, n_subjects - 1)}",
            f"{harmonization['final_n_channels']} ch @ {harmonization['final_sfreq']:.1f} Hz",
            f"merge={chosen_strategy} (~{estimated_bytes / (1024 * 1024):.0f} MB on disk)",
        ]
        if channel_reports:
            dropped_total = sum(len(r.get("dropped_channels", [])) for r in channel_reports)
            if dropped_total:
                parts.append(f"channel intersection (-{dropped_total} ch-file drops)")
        if sfreq_reports:
            parts.append(f"resampled {len(sfreq_reports)} file(s) to {harmonization['final_sfreq']:.1f} Hz")
        if chosen_strategy == "streaming":
            parts.append("RAM-safe streaming merge (memmap)")
        msg = "; ".join(parts)

        _reconcile_pooled_event_metadata(work_dir)

        write_json(
            result_path,
            {
                "ok": True,
                "n_epochs_after": total_epochs,
                "n_subjects": n_subjects,
                "message": msg,
                "harmonization": harmonization,
                "merge_strategy": chosen_strategy,
                "estimated_pooled_bytes": estimated_bytes,
            },
        )
        return 0
    except Exception as exc:
        write_json(result_path, {"ok": False, "error": str(exc)})
        print(str(exc), file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())