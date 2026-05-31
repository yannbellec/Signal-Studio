#!/usr/bin/env python3
"""
ML pipeline cards for Signal Studio BUILDER (sklearn formatting).

Recommended EEG feature path: Epoching -> Bandpower Extractor -> Train/Test Split -> Standard Scaler
(fit on train, transform test) -> SVM / Model Fit / Predict.

Epochs Vectorizer flattens (n_epochs, n_channels * n_times) and causes curse of dimensionality on
typical 250 Hz x 64 ch x 1 s epochs (~16k features per trial). Use only for very short or
downsampled epochs; otherwise use bandpower_extractor (5 bands x n_channels features).

meta.json fields:
  step, work_dir, epochs_dir (optional), upstream_manifest (optional path),
  params (card-specific)

Writes result.json and artifact_manifest.json in work_dir.
"""
from __future__ import annotations

import json
import sys
import traceback
from dataclasses import dataclass
from pathlib import Path

import numpy as np

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

from reject_common import load_epochs_bundle, write_json  # noqa: E402
from signalstudio_ml_utils import TangentSpaceTransformer  # noqa: E402

BANDS_ML = (
    ("delta", 0.5, 4.0),
    ("theta", 4.0, 8.0),
    ("alpha", 8.0, 13.0),
    ("beta", 13.0, 30.0),
    ("gamma", 30.0, 45.0),
)


def _write_result(path: Path, payload: dict) -> None:
    path.write_text(json.dumps(payload, ensure_ascii=False, indent=2), encoding="utf-8")


def _meta_from_card_io(io: dict) -> dict:
    legacy = io.get("legacy") or {}
    paths = io.get("paths") or {}
    upstream = io.get("upstream") or {}
    params = io.get("params") or {}

    def _manifest(port: str) -> str | None:
        block = upstream.get(port) or {}
        raw = block.get("manifest")
        return str(raw) if raw else None

    meta: dict = {
        "step": str(legacy.get("step") or params.get("_step") or ""),
        "params": params,
    }
    epochs_dir = paths.get("epochs_dir")
    if epochs_dir:
        meta["epochs_dir"] = epochs_dir
    for meta_key, port in (
        ("upstream_manifest", "data"),
        ("upstream_test_manifest", "test_data"),
        ("upstream_target_manifest", "target"),
        ("upstream_model_manifest", "model"),
    ):
        manifest = _manifest(port)
        if manifest:
            meta[meta_key] = manifest
    return meta


def _load_meta(work_dir: Path) -> dict:
    card_io_path = work_dir / "card_io.json"
    if card_io_path.exists():
        io = json.loads(card_io_path.read_text(encoding="utf-8"))
        meta = _meta_from_card_io(io)
        if meta.get("step"):
            return meta
    return json.loads((work_dir / "meta.json").read_text(encoding="utf-8"))


def _load_manifest(path: Path) -> dict:
    if not path.exists():
        raise FileNotFoundError(f"Missing upstream manifest: {path}")
    return json.loads(path.read_text(encoding="utf-8"))


def _save_manifest(work_dir: Path, manifest: dict) -> Path:
    out = work_dir / "artifact_manifest.json"
    write_json(out, manifest)
    return out


def _resolve_xy(manifest: dict, data_port: int = 0, target_port: int = 0):
    """Resolve X and optional y from manifest using port indices."""
    kind = manifest.get("kind", "")
    if kind in ("split", "scaled_split"):
        keys_x = ["X_train", "X_test"]
        keys_y = ["y_train", "y_test"]
        x_key = keys_x[min(data_port, 1)]
        y_key = keys_y[min(target_port, 1)]
        X = np.load(manifest[x_key])
        y = np.load(manifest[y_key]) if y_key in manifest else None
        return X, y
    X = np.load(manifest["X"])
    y = None
    if "y" in manifest and manifest["y"]:
        y = np.load(manifest["y"])
    return X, y


def _pyriemann_estimator_key(name: str) -> str:
    m = {
        "scm": "scm",
        "ledoit-wolf": "lwf",
        "lwf": "lwf",
        "oas": "oas",
        "mcd": "mcd",
    }
    return m.get(str(name).lower().replace(" ", "-"), "lwf")


def _pyriemann_metric_key(name: str) -> str:
    m = {
        "riemann": "riemann",
        "log-euclidean": "logeuclid",
        "logeuclid": "logeuclid",
        "kullback-leibler": "kullback",
        "kullback": "kullback",
    }
    return m.get(str(name).lower().replace(" ", "-"), "riemann")


def _build_pyriemann_classifier(spec: dict):
    from sklearn.linear_model import LogisticRegression
    from sklearn.pipeline import make_pipeline
    from sklearn.preprocessing import FunctionTransformer
    from sklearn.svm import SVC

    algorithm = str(spec.get("algorithm", "tangent_lr")).lower()
    metric = _pyriemann_metric_key(spec.get("metric", "riemann"))

    if algorithm == "mdm":
        from pyriemann.classification import MDM

        return MDM(metric=metric)

    transformer = FunctionTransformer(TangentSpaceTransformer(metric), validate=False)
    if algorithm == "tangent_svm":
        clf = SVC(kernel="rbf", probability=True, C=1.0, gamma="scale", random_state=42)
    else:
        clf = LogisticRegression(max_iter=2000, random_state=42)
    return make_pipeline(transformer, clf)


def step_covariance_estimator(
    work_dir: Path,
    epochs_dir: Path,
    estimator: str = "ledoit-wolf",
    filter_bank: bool = False,
    class0: str = "",
    class1: str = "",
    cutoff_mode: str = "Drop other",
    auto_classes_from_file: bool = False,
    user_auto_enabled: bool = False,
) -> dict:
    from pyriemann.estimation import Covariances

    epochs = load_epochs_bundle(epochs_dir)
    resolution = resolve_binary_class_labels(
        epochs,
        epochs_dir,
        class0,
        class1,
        auto_classes_from_file,
        user_auto_enabled=user_auto_enabled,
    )
    class0, class1 = resolution.class0, resolution.class1
    if class0 and class1:
        epochs, _, _ = _epochs_with_binary_labels(
            epochs, class0, class1, epochs_dir=epochs_dir, cutoff_mode=cutoff_mode
        )
    data = epochs.get_data().astype(np.float64)
    sfreq = float(epochs.info["sfreq"])
    est_key = _pyriemann_estimator_key(estimator)
    cov_est = Covariances(estimator=est_key)

    if not filter_bank:
        X = cov_est.fit_transform(data)
        summary = f"Covariance {X.shape[0]}x{X.shape[1]}x{X.shape[2]} ({est_key})"
        n_bands = 1
    else:
        from scipy.signal import butter, sosfiltfilt

        bands = (
            ("delta", 0.5, 4.0),
            ("theta", 4.0, 8.0),
            ("alpha", 8.0, 13.0),
            ("beta", 13.0, 30.0),
        )
        stacks = []
        for _, f0, f1 in bands:
            if f1 >= sfreq / 2.0:
                continue
            sos = butter(4, [f0, f1], btype="band", fs=sfreq, output="sos")
            filt = sosfiltfilt(sos, data, axis=-1)
            stacks.append(cov_est.fit_transform(filt))
        if not stacks:
            X = cov_est.fit_transform(data)
            n_bands = 1
        else:
            X = np.stack(stacks, axis=1)
            n_bands = X.shape[1]
        summary = f"Covariance {X.shape[0]} trials, {n_bands} bands, {X.shape[-1]} ch ({est_key})"

    x_path = work_dir / "X.npy"
    np.save(x_path, X)
    manifest = {
        "kind": "covariance_stack",
        "tensor_kind": "covariance4d" if X.ndim == 4 else "covariance3d",
        "X": str(x_path),
        "n_samples": int(X.shape[0]),
        "n_channels": int(X.shape[-1]),
        "n_bands": int(X.shape[1]) if X.ndim == 4 else 1,
        "estimator": est_key,
        "filter_bank": bool(filter_bank),
    }
    if class0 and class1:
        manifest["class0"] = class0
        manifest["class1"] = class1
    _save_manifest(work_dir, manifest)
    result = {
        "ok": True,
        "summary": summary + (f" ({class0}/{class1})" if class0 and class1 else ""),
        "n_samples": int(X.shape[0]),
        "n_features": int(X.shape[-1]),
    }
    apply_binary_class_result_fields(result, resolution)
    return result


def _bandpower_matrix(epochs) -> np.ndarray:
    from scipy.signal import welch

    sfreq = float(epochs.info["sfreq"])
    n_bands = len(BANDS_ML)
    try:
        data = epochs._data
    except Exception:
        data = epochs.get_data(copy=False)
    n_ep, n_ch, n_t = data.shape
    out = np.zeros((n_ep, n_ch * n_bands), dtype=np.float64)
    for ep in range(n_ep):
        row = []
        for ch in range(n_ch):
            x = np.asarray(data[ep, ch, :], dtype=np.float64)
            nperseg = min(len(x), max(int(sfreq), 32))
            if nperseg < 16:
                row.extend([0.0] * n_bands)
                continue
            freqs, psd = welch(x, fs=sfreq, nperseg=nperseg, noverlap=nperseg // 2)
            for _, f0, f1 in BANDS_ML:
                mask = (freqs >= f0) & (freqs < f1)
                if not np.any(mask):
                    row.append(0.0)
                else:
                    p = float(np.mean(psd[mask]) + 1e-30)
                    row.append(np.log10(p))
        out[ep, :] = row
    return out


def _load_epochs_meta(epochs_dir: Path | None) -> dict:
    if epochs_dir is None:
        return {}
    meta_path = epochs_dir / "epochs_meta.json"
    if not meta_path.exists():
        return {}
    try:
        data = json.loads(meta_path.read_text(encoding="utf-8"))
        return data if isinstance(data, dict) else {}
    except Exception:
        return {}


def _marker_to_event_map(meta: dict | None) -> dict[str, str]:
    raw = (meta or {}).get("marker_to_event") or {}
    if not isinstance(raw, dict):
        return {}
    out: dict[str, str] = {}
    for mid, ev_key in raw.items():
        marker_id = str(mid).strip()
        event_key = str(ev_key).strip()
        if marker_id and event_key:
            out[marker_id] = event_key
    return out


def _marker_to_global_code_map(meta: dict | None) -> dict[str, int]:
    raw = (meta or {}).get("marker_to_global_code") or {}
    if not isinstance(raw, dict):
        return {}
    out: dict[str, int] = {}
    for mid, code in raw.items():
        marker_id = str(mid).strip()
        if not marker_id:
            continue
        try:
            out[marker_id] = int(code)
        except (TypeError, ValueError):
            continue
    return out


def _resolve_event_code(
    label: str,
    *,
    event_id: dict,
    code_to_label: dict[int, str],
    unique_codes: list[int],
    marker_to_event: dict[str, str] | None = None,
    marker_to_global_code: dict[str, int] | None = None,
) -> int:
    label = str(label).strip()
    if not label:
        raise ValueError("Empty class label.")

    marker_map = marker_to_event or {}
    global_code_map = marker_to_global_code or {}
    label_lower = label.lower()

    if label in global_code_map:
        code = int(global_code_map[label])
        if code in unique_codes:
            return code
    for mid, code in global_code_map.items():
        if str(mid).strip().lower() == label_lower:
            code_i = int(code)
            if code_i in unique_codes:
                return code_i

    def code_for_event_key(ev_key: str) -> int | None:
        key = str(ev_key).strip()
        if not key:
            return None
        if key in event_id:
            return int(event_id[key])
        if key.isdigit():
            code_i = int(key)
            if code_i in unique_codes:
                return code_i
        for k, v in event_id.items():
            if str(k).strip() == key or str(v).strip() == key:
                return int(v)
        return None

    for marker_id, ev_key in marker_map.items():
        if str(marker_id).strip().lower() == label_lower:
            resolved = code_for_event_key(ev_key)
            if resolved is not None:
                return resolved

    if label.isdigit():
        code_i = int(label)
        if code_i in unique_codes:
            return code_i
        for k, v in event_id.items():
            if str(k).strip() == label or int(v) == code_i:
                return int(v)

    for code, name in code_to_label.items():
        if str(name).strip().lower() == label_lower:
            return int(code)
    for code in unique_codes:
        if str(code) == label:
            return int(code)
    for k, v in event_id.items():
        if str(k).strip().lower() == label_lower or str(v).strip() == label:
            return int(v)

    marker_hint = sorted(set(marker_map.keys()) | set(global_code_map.keys()))
    pooled_hint = ""
    if global_code_map:
        pooled_hint = f" Pooled marker_to_global_code: {global_code_map}."
    raise ValueError(
        f"Class label '{label}' not found in pooled epochs (event_id keys: {list(event_id.keys())}, "
        f"event codes present: {unique_codes})."
        + (
            f" Event Mapper marker names: {marker_hint}."
            if marker_hint
            else ""
        )
        + pooled_hint
        + " Use Auto from file or match event_id / marker IDs exactly."
    )


def _binarize_labels(
    epochs,
    class0: str,
    class1: str,
    cutoff_mode: str = "Drop other",
    epochs_dir: Path | None = None,
):
    events = epochs.events
    if events is None or len(events) == 0:
        raise ValueError("Epochs have no events for label extraction.")
    event_id = epochs.event_id or {}
    inv = {int(v): str(k) for k, v in event_id.items()}
    code_to_label = {int(events[i, 2]): inv.get(int(events[i, 2]), str(events[i, 2])) for i in range(len(events))}
    unique_codes = sorted(set(int(events[i, 2]) for i in range(len(events))))
    meta = _load_epochs_meta(epochs_dir)
    marker_to_event = _marker_to_event_map(meta)
    marker_to_global_code = _marker_to_global_code_map(meta)

    c0 = _resolve_event_code(
        class0,
        event_id=event_id,
        code_to_label=code_to_label,
        unique_codes=unique_codes,
        marker_to_event=marker_to_event,
        marker_to_global_code=marker_to_global_code,
    )
    c1 = _resolve_event_code(
        class1,
        event_id=event_id,
        code_to_label=code_to_label,
        unique_codes=unique_codes,
        marker_to_event=marker_to_event,
        marker_to_global_code=marker_to_global_code,
    )
    mode = str(cutoff_mode or "Drop other").strip().lower()
    map_other_to = None
    if "map" in mode and "1" in mode:
        map_other_to = 1
    elif "map" in mode and "0" in mode:
        map_other_to = 0

    y = np.zeros(len(epochs), dtype=np.int32)
    for i in range(len(epochs)):
        code = int(epochs.events[i, 2])
        if code == c0:
            y[i] = 0
        elif code == c1:
            y[i] = 1
        elif map_other_to is not None:
            y[i] = map_other_to
        else:
            y[i] = -1
    keep = y >= 0
    if not np.any(keep):
        available = sorted(set(code_to_label.values()))
        raise ValueError(
            f"No epochs matched class0/class1 labels ({class0!r}, {class1!r}). "
            f"Available event_id keys: {available}. "
            f"Set classes on Bandpower / Label Extractor to match your EDF markers."
        )
    return y[keep], keep


def _epochs_with_binary_labels(
    epochs,
    class0: str,
    class1: str,
    epochs_dir: Path | None = None,
    cutoff_mode: str = "Drop other",
):
    """Subset epochs to class0/class1 only (same rows as Label Extractor)."""
    y, keep = _binarize_labels(
        epochs, class0, class1, cutoff_mode=cutoff_mode, epochs_dir=epochs_dir
    )
    return epochs[keep], y, keep


def step_epochs_vectorizer(
    work_dir: Path,
    epochs_dir: Path | None = None,
    upstream_manifest: Path | None = None,
    class0: str = "",
    class1: str = "",
    cutoff_mode: str = "Drop other",
    auto_classes_from_file: bool = False,
    user_auto_enabled: bool = False,
) -> dict:
    n_epochs_total = -1
    event_labels: list = []
    resolution = None
    if upstream_manifest is not None and upstream_manifest.exists():
        man = _load_manifest(upstream_manifest)
        if man.get("kind") == "xdawn_epochs":
            X3 = np.load(man["X"])
            n_ep, n_ch, n_t = X3.shape
            if n_ch * n_t > 2000 and n_ep < n_ch * n_t:
                raise ValueError(
                    f"Epochs Vectorizer: {n_ch * n_t} features per trial but only {n_ep} epochs - "
                    "severe overfitting risk on xDAWN output."
                )
            X = X3.reshape(n_ep, -1)
            class0 = class0 or str(man.get("class0", ""))
            class1 = class1 or str(man.get("class1", ""))
            event_labels = list(man.get("event_labels", []))
            n_epochs_total = int(n_ep)
        else:
            X, _ = _resolve_xy(man, data_port=0)
            n_ep = int(X.shape[0])
            n_epochs_total = n_ep
    elif epochs_dir is not None:
        epochs = load_epochs_bundle(epochs_dir)
        n_epochs_total = len(epochs)
        resolution = resolve_binary_class_labels(
            epochs,
            epochs_dir,
            class0,
            class1,
            auto_classes_from_file,
            user_auto_enabled=user_auto_enabled,
        )
        class0, class1 = resolution.class0, resolution.class1
        if class0 and class1:
            epochs, _, _ = _epochs_with_binary_labels(
                epochs, class0, class1, epochs_dir=epochs_dir, cutoff_mode=cutoff_mode
            )
        n_ep, n_ch, n_t = epochs.get_data().shape
        if n_ch * n_t > 2000 and n_ep < n_ch * n_t:
            raise ValueError(
                f"Epochs Vectorizer: {n_ch * n_t} features per trial but only {n_ep} epochs - "
                "severe overfitting risk. Use bandpower_extractor or downsample/shorten epochs."
            )
        X = epochs.get_data().reshape(len(epochs), -1)
        event_labels = list((epochs.event_id or {}).keys())
    else:
        raise ValueError("epochs_dir or upstream_manifest (xDAWN DATA) required for vectorizer")

    x_path = work_dir / "X.npy"
    np.save(x_path, X)
    manifest = {
        "kind": "data_matrix",
        "X": str(x_path),
        "n_samples": int(X.shape[0]),
        "n_features": int(X.shape[1]),
        "event_labels": event_labels,
    }
    if class0 and class1:
        manifest["class0"] = class0
        manifest["class1"] = class1
        if n_epochs_total > 0:
            manifest["n_epochs_total"] = int(n_epochs_total)
    _save_manifest(work_dir, manifest)
    result = {
        "ok": True,
        "summary": f"Vectorized {X.shape[0]} trials x {X.shape[1]} features"
        + (f" (classes {class0}/{class1})" if class0 and class1 else ""),
        "n_samples": int(X.shape[0]),
        "n_features": int(X.shape[1]),
        "event_labels": event_labels,
    }
    if resolution is not None:
        apply_binary_class_result_fields(result, resolution)
    elif class0 and class1:
        result["class0"] = class0
        result["class1"] = class1
    return result


def _is_rest_event_key(key: str) -> bool:
    k = str(key).strip().lower()
    return k in ("t0", "0", "rest", "baseline")


def pick_binary_classes_from_epochs(epochs, epochs_dir: Path | None = None) -> tuple[str, str]:
    """Pick two labels that exist in this file's event_id (e.g. '1', '59'), never T0/T1 by guess."""
    from collections import Counter

    event_id = epochs.event_id or {}
    inv = {int(v): str(k) for k, v in event_id.items()}

    meta = _load_epochs_meta(epochs_dir)
    marker_to_event = _marker_to_event_map(meta)
    marker_ids = meta.get("marker_ids") or []
    counts = meta.get("event_counts") or {}

    if marker_to_event and isinstance(counts, dict):
        scored_markers: list[tuple[str, int]] = []
        ids_to_score = list(marker_ids) if isinstance(marker_ids, list) and marker_ids else list(marker_to_event.keys())
        for mid in ids_to_score:
            mid_s = str(mid).strip()
            if not mid_s or _is_rest_event_key(mid_s):
                continue
            ev_key = marker_to_event.get(mid_s, "")
            if not ev_key and mid_s in event_id:
                ev_key = mid_s
            if not ev_key:
                continue
            c = int(counts.get(ev_key, counts.get(str(ev_key), 0)))
            if c > 0:
                scored_markers.append((mid_s, c))
        scored_markers.sort(key=lambda x: -x[1])
        if len(scored_markers) >= 2:
            return scored_markers[0][0], scored_markers[1][0]

    if isinstance(counts, dict) and len(counts) >= 2:
        scored: list[tuple[str, int]] = []
        for key in event_id.keys():
            if _is_rest_event_key(key):
                continue
            c = int(counts.get(key, counts.get(str(key), 0)))
            if c > 0:
                scored.append((str(key), c))
        scored.sort(key=lambda x: -x[1])
        if len(scored) >= 2:
            return scored[0][0], scored[1][0]

    code_counts = Counter(int(epochs.events[i, 2]) for i in range(len(epochs)))
    scored_codes: list[tuple[str, int]] = []
    for code, cnt in code_counts.most_common():
        label = str(inv.get(code, code))
        if _is_rest_event_key(label) or code == 0:
            continue
        scored_codes.append((label, cnt))
    if len(scored_codes) < 2:
        raise ValueError(
            "Need at least two non-rest event types in epochs. "
            f"event_id keys: {list(event_id.keys())}"
        )
    return scored_codes[0][0], scored_codes[1][0]


@dataclass(frozen=True)
class BinaryClassResolution:
    class0: str
    class1: str
    used_fallback: bool = False
    requested_class0: str = ""
    requested_class1: str = ""


def format_class_fallback_warning(res: BinaryClassResolution) -> str:
    return (
        "Requested classes not found. Falling back to most frequent events: "
        f"[{res.class0}, {res.class1}]. "
        "Ensure these are scientifically correct for your dataset!"
    )


def validate_binary_class_labels_config(
    params: dict,
    *,
    expected_count: int = 2,
    step_name: str = "",
) -> None:
    """Reject truncated or missing binary class configuration before pipeline run."""
    prefix = f"{step_name}: " if step_name else ""
    auto = bool(params.get("auto_classes_from_file", False))
    user_auto = bool(params.get("user_auto_classes_enabled", False))
    if user_auto and auto:
        return

    classes_raw = params.get("classes")
    if classes_raw is not None:
        if not isinstance(classes_raw, list):
            raise ValueError(
                f"Invalid Configuration: {prefix}'classes' must be a list of "
                f"{expected_count} labels, got {type(classes_raw).__name__}."
            )
        if len(classes_raw) != expected_count:
            raise ValueError(
                f"Invalid Configuration: {prefix}'classes' has {len(classes_raw)} "
                f"entr{'y' if len(classes_raw) == 1 else 'ies'} {classes_raw!r}; "
                f"expected exactly {expected_count} binary class labels."
            )
        for idx, label in enumerate(classes_raw):
            if not str(label).strip():
                raise ValueError(
                    f"Invalid Configuration: {prefix}classes[{idx}] is empty in "
                    f"classes={classes_raw!r}; expected non-empty labels."
                )
        return

    c0 = str(params.get("class0", "")).strip()
    c1 = str(params.get("class1", "")).strip()
    if not c0:
        c0 = str(params.get("requested_class0", "")).strip()
    if not c1:
        c1 = str(params.get("requested_class1", "")).strip()
    if not c0 or not c1:
        have = [x for x in (c0, c1) if x]
        raise ValueError(
            f"Invalid Configuration: {prefix}binary class labels incomplete "
            f"({have!r}); expected exactly {expected_count} non-empty labels "
            f"(classes list or class0/class1)."
        )


def binary_class_params_from_dict(params: dict) -> tuple[str, str, bool, bool, str]:
    """Shared param parsing for Label Extractor and linked feature extractors."""
    auto = bool(params.get("auto_classes_from_file", False))
    user_auto = bool(params.get("user_auto_classes_enabled", False))
    cutoff = str(params.get("cutoff_mode", "Drop other"))

    if not auto:
        c0 = str(params.get("class0", "")).strip()
        c1 = str(params.get("class1", "")).strip()
        if not c0:
            c0 = str(params.get("requested_class0", "")).strip()
        if not c1:
            c1 = str(params.get("requested_class1", "")).strip()
        if c0 and c1:
            return c0, c1, auto, user_auto, cutoff

    classes_raw = params.get("classes")
    if isinstance(classes_raw, list) and len(classes_raw) >= 2:
        class0 = str(classes_raw[0]).strip()
        class1 = str(classes_raw[1]).strip()
    elif auto:
        class0 = str(params.get("requested_class0", params.get("class0", "")))
        class1 = str(params.get("requested_class1", params.get("class1", "")))
    else:
        class0 = str(params.get("class0", "")).strip()
        class1 = str(params.get("class1", "")).strip()
        if not class0:
            class0 = str(params.get("requested_class0", "")).strip()
        if not class1:
            class1 = str(params.get("requested_class1", "")).strip()

    return class0, class1, auto, user_auto, cutoff


def apply_binary_class_result_fields(result: dict, resolution: BinaryClassResolution) -> None:
    result["class0"] = resolution.class0
    result["class1"] = resolution.class1
    if resolution.used_fallback:
        result["class_auto_fallback"] = True
        result["warning"] = format_class_fallback_warning(resolution)
    else:
        result.pop("class_auto_fallback", None)
        result.pop("warning", None)


def _binary_class_mismatch_message(man_x: dict, man_y: dict) -> str | None:
    if not all(man_x.get(k) and man_y.get(k) for k in ("class0", "class1")):
        return None
    c0x, c1x = str(man_x["class0"]), str(man_x["class1"])
    c0y, c1y = str(man_y["class0"]), str(man_y["class1"])
    if c0x == c0y and c1x == c1y:
        return None
    return (
        f"Train/Test Split: feature data uses classes {c0x}/{c1x} but labels use {c0y}/{c1y}. "
        "Sync Label Extractor and feature extractor classes (and Cutoff mode)."
    )


def _strict_class_resolution_error(
    req0: str,
    req1: str,
    epochs,
    epochs_dir: Path | None,
) -> ValueError:
    meta = _load_epochs_meta(epochs_dir)
    event_id = {str(k): int(v) for k, v in (epochs.event_id or {}).items()}
    marker_to_event = _marker_to_event_map(meta)
    marker_to_global = _marker_to_global_code_map(meta)
    codes = sorted(
        {int(epochs.events[i, 2]) for i in range(len(epochs))} if len(epochs) else set()
    )

    def _hint(label: str) -> str:
        try:
            inv = {int(v): str(k) for k, v in event_id.items()}
            unique_codes = codes
            code_to_label = {
                int(epochs.events[i, 2]): inv.get(int(epochs.events[i, 2]), str(epochs.events[i, 2]))
                for i in range(len(epochs))
            }
            _resolve_event_code(
                label,
                event_id=event_id,
                code_to_label=code_to_label,
                unique_codes=unique_codes,
                marker_to_event=marker_to_event,
                marker_to_global_code=marker_to_global,
            )
            return f"'{label}': resolved OK (unexpected — report this bug)"
        except ValueError as exc:
            return f"'{label}': {exc}"

    return ValueError(
        "Label Extractor (strict manual mode): requested classes "
        f"[{req0}, {req1}] could not be resolved in the pooled dataset.\n"
        f"  event_id (name -> code): {event_id}\n"
        f"  marker_to_event (marker_id -> event_id key): {marker_to_event or {}}\n"
        f"  marker_to_global_code (marker_id -> pooled code): {marker_to_global or {}}\n"
        f"  event codes present in epochs.events: {codes}\n"
        f"  Resolution hints: {_hint(req0)} | {_hint(req1)}\n"
        "Strict mode forbids frequency fallback — enable Auto from file or fix class labels / re-run pool merge."
    )


def _require_manual_class_labels(
    epochs,
    epochs_dir: Path | None,
    class0: str,
    class1: str,
) -> tuple[str, str]:
    """Strict manual mode: resolve exactly or raise (never fallback)."""
    req0 = str(class0).strip()
    req1 = str(class1).strip()
    if not req0 or not req1:
        raise ValueError(
            "Label Extractor: Class 0 and Class 1 are required when Auto from file is off."
        )
    if not _class_labels_resolvable(epochs, epochs_dir, req0, req1):
        raise _strict_class_resolution_error(req0, req1, epochs, epochs_dir)
    return req0, req1


def resolve_binary_class_labels(
    epochs,
    epochs_dir: Path | None,
    class0: str,
    class1: str,
    auto_classes_from_file: bool = False,
    user_auto_enabled: bool = False,
) -> BinaryClassResolution:
    """Shared class pick for Label Extractor and linked feature extractors.

    Strict truth: when user_auto_enabled is False (manual UI), frequency fallback is forbidden
    regardless of auto_classes_from_file. Only explicit Auto-from-file ON may auto-pick classes.
    """
    req0 = str(class0).strip()
    req1 = str(class1).strip()

    if user_auto_enabled and auto_classes_from_file:
        picked0, picked1 = pick_binary_classes_from_epochs(epochs, epochs_dir)
        return BinaryClassResolution(
            picked0,
            picked1,
            used_fallback=False,
            requested_class0=req0,
            requested_class1=req1,
        )

    if not user_auto_enabled:
        c0, c1 = _require_manual_class_labels(epochs, epochs_dir, req0, req1)
        return BinaryClassResolution(
            c0,
            c1,
            used_fallback=False,
            requested_class0=req0,
            requested_class1=req1,
        )

    if req0 and req1 and _class_labels_resolvable(epochs, epochs_dir, req0, req1):
        return BinaryClassResolution(
            req0,
            req1,
            used_fallback=False,
            requested_class0=req0,
            requested_class1=req1,
        )

    raise _strict_class_resolution_error(req0 or "?", req1 or "?", epochs, epochs_dir)


def _class_labels_resolvable(
    epochs,
    epochs_dir: Path | None,
    class0: str,
    class1: str,
) -> bool:
    event_id = epochs.event_id or {}
    if not event_id:
        return False
    events = epochs.events
    if events is None or len(events) == 0:
        return False
    inv = {int(v): str(k) for k, v in event_id.items()}
    code_to_label = {
        int(events[i, 2]): inv.get(int(events[i, 2]), str(events[i, 2])) for i in range(len(events))
    }
    unique_codes = sorted(set(int(events[i, 2]) for i in range(len(events))))
    meta = _load_epochs_meta(epochs_dir)
    marker_to_event = _marker_to_event_map(meta)
    marker_to_global_code = _marker_to_global_code_map(meta)

    try:
        _resolve_event_code(
            class0,
            event_id=event_id,
            code_to_label=code_to_label,
            unique_codes=unique_codes,
            marker_to_event=marker_to_event,
            marker_to_global_code=marker_to_global_code,
        )
        _resolve_event_code(
            class1,
            event_id=event_id,
            code_to_label=code_to_label,
            unique_codes=unique_codes,
            marker_to_event=marker_to_event,
            marker_to_global_code=marker_to_global_code,
        )
        return True
    except ValueError:
        return False


def step_label_extractor(
    work_dir: Path,
    epochs_dir: Path,
    class0: str,
    class1: str,
    cutoff_mode: str = "Drop other",
    auto_classes_from_file: bool = False,
    user_auto_enabled: bool = False,
) -> dict:
    epochs = load_epochs_bundle(epochs_dir)
    resolution = resolve_binary_class_labels(
        epochs,
        epochs_dir,
        class0,
        class1,
        auto_classes_from_file,
        user_auto_enabled=user_auto_enabled,
    )
    class0, class1 = resolution.class0, resolution.class1
    y_full, keep = _binarize_labels(
        epochs, class0, class1, cutoff_mode=cutoff_mode, epochs_dir=epochs_dir
    )
    epochs_sub = epochs[keep]
    y = y_full
    y_path = work_dir / "y.npy"
    np.save(y_path, y)
    keep_path = work_dir / "keep_indices.npy"
    np.save(keep_path, np.flatnonzero(keep))
    event_labels = list((epochs.event_id or {}).keys())
    manifest = {
        "kind": "target_vector",
        "y": str(y_path),
        "keep_indices": str(keep_path),
        "n_samples": int(y.shape[0]),
        "class0": class0,
        "class1": class1,
        "cutoff_mode": cutoff_mode,
        "event_labels": event_labels,
        "n_class0": int(np.sum(y == 0)),
        "n_class1": int(np.sum(y == 1)),
    }
    _save_manifest(work_dir, manifest)
    result: dict = {
        "ok": True,
        "summary": f"Labels: {manifest['n_class0']} vs {manifest['n_class1']} ({class0}/{class1})",
        "n_samples": int(y.shape[0]),
        "event_labels": event_labels,
    }
    apply_binary_class_result_fields(result, resolution)
    return result


def step_standard_scaler(work_dir: Path, upstream: Path) -> dict:
    from sklearn.preprocessing import StandardScaler
    import joblib

    man = _load_manifest(upstream)
    kind = man.get("kind", "")

    if kind == "split":
        X_train = np.load(man["X_train"])
        X_test = np.load(man["X_test"])
        scaler = StandardScaler()
        X_train_s = scaler.fit_transform(X_train)
        X_test_s = scaler.transform(X_test)
        paths = {
            "X_train": work_dir / "X_train.npy",
            "X_test": work_dir / "X_test.npy",
        }
        np.save(paths["X_train"], X_train_s)
        np.save(paths["X_test"], X_test_s)
        scaler_path = work_dir / "scaler.joblib"
        joblib.dump(scaler, scaler_path)
        manifest = {
            "kind": "scaled_split",
            "X_train": str(paths["X_train"]),
            "X_test": str(paths["X_test"]),
            "y_train": man.get("y_train"),
            "y_test": man.get("y_test"),
            "scaler": str(scaler_path),
            "n_train": int(X_train_s.shape[0]),
            "n_test": int(X_test_s.shape[0]),
            "n_features": int(X_train_s.shape[1]),
        }
        _save_manifest(work_dir, manifest)
        return {
            "ok": True,
            "summary": (
                f"Scaler fit on train ({X_train_s.shape[0]}), applied to test ({X_test_s.shape[0]}) "
                "- no leakage"
            ),
            "n_samples": int(X_train_s.shape[0] + X_test_s.shape[0]),
            "n_features": int(X_train_s.shape[1]),
        }

    X, _ = _resolve_xy(man)
    scaler = StandardScaler()
    Xs = scaler.fit_transform(X)
    x_path = work_dir / "X.npy"
    np.save(x_path, Xs)
    scaler_path = work_dir / "scaler.joblib"
    joblib.dump(scaler, scaler_path)
    manifest = {
        "kind": "data_matrix",
        "X": str(x_path),
        "scaler": str(scaler_path),
        "n_samples": int(Xs.shape[0]),
        "n_features": int(Xs.shape[1]),
    }
    if "y" in man and man["y"]:
        manifest["y"] = man["y"]
    _save_manifest(work_dir, manifest)
    return {
        "ok": True,
        "summary": f"Scaled {Xs.shape[0]} x {Xs.shape[1]} (zero mean, unit var)",
        "n_samples": int(Xs.shape[0]),
        "n_features": int(Xs.shape[1]),
    }


def step_xdawn_spatial_filter(
    work_dir: Path,
    epochs_dir: Path,
    upstream_target: Path,
    n_filters: int = 4,
    signal_estimator: str = "averaging",
) -> dict:
    import joblib

    from xdawn_core import _align_epochs_with_labels, fit_transform_xdawn, times_ms_from_epoch_window

    epochs = load_epochs_bundle(epochs_dir)
    man_t = _load_manifest(upstream_target)
    keep = np.load(man_t["keep_indices"]) if man_t.get("keep_indices") else None
    y = np.load(man_t["y"])
    X, y = _align_epochs_with_labels(epochs.get_data().astype(np.float32), keep, y)
    state, Xf = fit_transform_xdawn(
        X,
        y,
        n_components=int(n_filters),
        signal_estimator=str(signal_estimator),
        keep_indices=None,
    )
    y = y.astype(np.int64)

    x_path = work_dir / "X_xdawn.npy"
    y_path = work_dir / "y.npy"
    np.save(x_path, Xf)
    np.save(y_path, y)

    tmin = float(epochs.tmin if epochs.tmin is not None else -0.1)
    sfreq = float(epochs.info["sfreq"])
    times_ms = times_ms_from_epoch_window(tmin, Xf.shape[-1], sfreq)

    state_path = work_dir / "xdawn_state.joblib"
    joblib.dump(state, state_path)

    data_manifest = {
        "kind": "xdawn_epochs",
        "tensor_kind": "xdawn3d",
        "X": str(x_path),
        "y": str(y_path),
        "n_samples": int(Xf.shape[0]),
        "n_channels": int(Xf.shape[1]),
        "n_times": int(Xf.shape[2]),
        "sfreq": sfreq,
        "tmin": tmin,
        "times_ms": times_ms.tolist(),
        "class0": man_t.get("class0", ""),
        "class1": man_t.get("class1", ""),
        "signal_estimator": signal_estimator,
        "n_filters": int(n_filters),
    }
    _save_manifest(work_dir, data_manifest)

    model_manifest = {
        "kind": "model",
        "trained": True,
        "backend": "xdawn",
        "model": str(state_path),
        "xdawn_state_path": str(state_path),
        "n_components": int(n_filters),
        "signal_estimator": signal_estimator,
        "sfreq": sfreq,
        "tmin": tmin,
        "n_times": int(Xf.shape[2]),
        "class0": man_t.get("class0", ""),
        "class1": man_t.get("class1", ""),
    }
    model_man_path = work_dir / "xdawn_model_manifest.json"
    write_json(model_man_path, model_manifest)

    return {
        "ok": True,
        "summary": f"xDAWN {Xf.shape[0]} trials -> {Xf.shape[1]} spatial filters ({signal_estimator})",
        "n_samples": int(Xf.shape[0]),
        "n_features": int(Xf.shape[1] * Xf.shape[2]),
        "model_manifest_path": str(model_man_path),
    }


def step_filter_bank_extractor(
    work_dir: Path,
    epochs_dir: Path | None = None,
    upstream_manifest: Path | None = None,
    bands_text: str = "",
    filter_design: str = "butterworth",
    filter_order: int = 4,
    sfreq: float = 250.0,
) -> dict:
    from fbcsp_core import apply_filter_bank, default_bands_text, parse_frequency_bands

    if upstream_manifest and upstream_manifest.exists():
        man = _load_manifest(upstream_manifest)
        X = np.load(man.get("X_train", man["X"])).astype(np.float32)
        if "sfreq" in man:
            sfreq = float(man["sfreq"])
    elif epochs_dir is not None:
        epochs = load_epochs_bundle(epochs_dir)
        X = epochs.get_data().astype(np.float32)
        sfreq = float(epochs.info["sfreq"])
    else:
        raise ValueError("epochs_dir or upstream_manifest required for filter_bank_extractor")

    bands = parse_frequency_bands(bands_text or default_bands_text())
    X_fb, band_labels = apply_filter_bank(
        X, sfreq, bands, design=filter_design, order=int(filter_order)
    )
    x_path = work_dir / "X_filter_bank.npy"
    np.save(x_path, X_fb)
    manifest = {
        "kind": "filter_bank",
        "tensor_kind": "filter_bank4d",
        "X": str(x_path),
        "n_samples": int(X_fb.shape[0]),
        "n_bands": int(X_fb.shape[1]),
        "n_channels": int(X_fb.shape[2]),
        "n_times": int(X_fb.shape[3]),
        "band_labels": band_labels,
        "sfreq": float(sfreq),
        "filter_design": filter_design,
        "filter_order": int(filter_order),
    }
    _save_manifest(work_dir, manifest)
    return {
        "ok": True,
        "summary": f"Filter bank {X_fb.shape[0]} trials x {X_fb.shape[1]} bands ({', '.join(band_labels)})",
        "n_samples": int(X_fb.shape[0]),
        "n_features": int(X_fb.shape[1] * X_fb.shape[2]),
    }


def step_bandpower_extractor(
    work_dir: Path,
    epochs_dir: Path,
    class0: str = "",
    class1: str = "",
    cutoff_mode: str = "Drop other",
    auto_classes_from_file: bool = False,
    user_auto_enabled: bool = False,
) -> dict:
    epochs = load_epochs_bundle(epochs_dir)
    resolution = resolve_binary_class_labels(
        epochs,
        epochs_dir,
        class0,
        class1,
        auto_classes_from_file,
        user_auto_enabled=user_auto_enabled,
    )
    class0, class1 = resolution.class0, resolution.class1
    if class0 and class1:
        epochs, _, _ = _epochs_with_binary_labels(
            epochs, class0, class1, epochs_dir=epochs_dir, cutoff_mode=cutoff_mode
        )
    X = _bandpower_matrix(epochs)
    x_path = work_dir / "X.npy"
    np.save(x_path, X)
    manifest = {
        "kind": "data_matrix",
        "X": str(x_path),
        "n_samples": int(X.shape[0]),
        "n_features": int(X.shape[1]),
        "feature_type": "bandpower",
        "n_bands": len(BANDS_ML),
    }
    if class0 and class1:
        manifest["class0"] = class0
        manifest["class1"] = class1
    _save_manifest(work_dir, manifest)
    result = {
        "ok": True,
        "summary": f"Bandpower {X.shape[0]} x {X.shape[1]} ({len(BANDS_ML)} bands x ch)"
        + (f", classes {class0}/{class1}" if class0 and class1 else ""),
        "n_samples": int(X.shape[0]),
        "n_features": int(X.shape[1]),
    }
    apply_binary_class_result_fields(result, resolution)
    return result


def step_train_test_split(work_dir: Path, data_upstream: Path, target_upstream: Path, test_size: float, shuffle: bool) -> dict:
    from sklearn.model_selection import train_test_split

    man_x = _load_manifest(data_upstream)
    man_y = _load_manifest(target_upstream)
    class_mismatch = _binary_class_mismatch_message(man_x, man_y)
    if class_mismatch:
        raise ValueError(class_mismatch)
    X, _ = _resolve_xy(man_x)
    y = np.load(man_y["y"])
    if X.shape[0] != y.shape[0]:
        raise ValueError(
            f"Train/Test Split: X has {X.shape[0]} rows but y has {y.shape[0]}. "
            "Tensorizer and Label Extractor must use the same classes and Cutoff mode "
            "(e.g. both Drop other, or both Map to 0/1)."
        )
    idx = np.arange(X.shape[0])
    strat = y if len(np.unique(y)) > 1 else None
    X_train, X_test, y_train, y_test, idx_train, idx_test = train_test_split(
        X, y, idx, test_size=test_size, shuffle=shuffle, stratify=strat
    )
    paths = {
        "X_train": work_dir / "X_train.npy",
        "X_test": work_dir / "X_test.npy",
        "y_train": work_dir / "y_train.npy",
        "y_test": work_dir / "y_test.npy",
    }
    np.save(paths["X_train"], X_train)
    np.save(paths["X_test"], X_test)
    np.save(paths["y_train"], y_train)
    np.save(paths["y_test"], y_test)
    manifest = {
        "kind": "split",
        "X_train": str(paths["X_train"]),
        "X_test": str(paths["X_test"]),
        "y_train": str(paths["y_train"]),
        "y_test": str(paths["y_test"]),
        "n_train": int(X_train.shape[0]),
        "n_test": int(X_test.shape[0]),
        "n_features": int(X_train.shape[1]) if X_train.ndim == 2 else int(X_train.shape[1] * X_train.shape[2]),
        "train_indices": [int(i) for i in np.asarray(idx_train).ravel()],
        "test_indices": [int(i) for i in np.asarray(idx_test).ravel()],
        "shuffle": bool(shuffle),
    }
    if X.ndim == 4:
        manifest["n_dims"] = 4
        if man_x.get("tensor_kind", "").startswith("covariance"):
            manifest["n_channels"] = int(X_train.shape[2])
            manifest["n_bands"] = int(X_train.shape[1])
            manifest["tensor_kind"] = "covariance4d"
        elif man_x.get("tensor_kind") == "filter_bank4d":
            manifest["n_channels"] = int(X_train.shape[2])
            manifest["n_bands"] = int(X_train.shape[1])
            manifest["n_times"] = int(X_train.shape[3])
            manifest["tensor_kind"] = "filter_bank4d"
            if "band_labels" in man_x:
                manifest["band_labels"] = man_x["band_labels"]
        else:
            manifest["n_channels"] = int(X_train.shape[1])
            manifest["n_patches"] = int(X_train.shape[2])
            manifest["patch_len"] = int(X_train.shape[3])
            manifest["tensor_kind"] = "tensor4d"
    elif X.ndim == 3:
        manifest["n_dims"] = 3
        if man_x.get("tensor_kind", "").startswith("covariance"):
            manifest["n_channels"] = int(X_train.shape[1])
            manifest["tensor_kind"] = "covariance3d"
        else:
            manifest["n_channels"] = int(X_train.shape[1])
            manifest["n_times"] = int(X_train.shape[2])
            manifest["tensor_kind"] = "tensor3d"
    _save_manifest(work_dir, manifest)
    return {
        "ok": True,
        "summary": f"Split train={X_train.shape[0]} test={X_test.shape[0]}",
        "n_samples": int(X.shape[0]),
        "n_features": int(X.shape[1]),
    }


def step_svm_build_spec(work_dir: Path, kernel: str, C: float, gamma: str) -> dict:
    from sklearn.svm import SVC

    kw = {"kernel": kernel, "C": float(C), "probability": True, "random_state": 42}
    if kernel == "rbf":
        kw["gamma"] = gamma
    model = SVC(**kw)
    import joblib

    spec = {
        "sklearn": "sklearn.svm.SVC",
        "kernel": kernel,
        "C": float(C),
        "gamma": gamma if kernel == "rbf" else None,
        "trained": False,
    }
    spec_path = work_dir / "model_spec.json"
    write_json(spec_path, spec)
    untrained_path = work_dir / "model_untrained.joblib"
    joblib.dump(model, untrained_path)
    manifest = {
        "kind": "model",
        "trained": False,
        "model_spec": str(spec_path),
        "model": str(untrained_path),
    }
    _save_manifest(work_dir, manifest)
    return {
        "ok": True,
        "summary": f"SVC spec ({kernel}, C={C})",
        "model_spec_path": str(spec_path),
        "model_path": str(untrained_path),
    }


def step_model_fit(work_dir: Path, model_upstream: Path, data_upstream: Path, target_upstream: Path,
                   data_port: int, target_port: int) -> dict:
    import joblib

    man_m = _load_manifest(model_upstream)
    man_x = _load_manifest(data_upstream)
    man_y = _load_manifest(target_upstream)
    X, _ = _resolve_xy(man_x, data_port=data_port)
    if man_y.get("kind") in ("split", "scaled_split"):
        y = np.load(man_y[["y_train", "y_test"][min(target_port, 1)]])
    else:
        y = np.load(man_y["y"])
    spec_path = Path(man_m.get("model_spec") or man_m.get("model"))
    if spec_path.suffix == ".json":
        spec = json.loads(spec_path.read_text(encoding="utf-8"))
    else:
        blob = joblib.load(spec_path)
        spec = blob.get("spec", blob) if isinstance(blob, dict) else {}

    if spec.get("backend") == "pyriemann":
        if spec.get("algorithm") == "mdm" and X.ndim == 4:
            raise ValueError("MDM requires Filter Bank OFF (single covariance per trial).")
        clf = _build_pyriemann_classifier(spec)
        clf.fit(X, y)
        model_path = work_dir / "model_trained.joblib"
        joblib.dump({"pipeline": clf, "spec": spec}, model_path)
        n_feat = int(X.shape[-1])
        manifest = {
            "kind": "model",
            "trained": True,
            "backend": "pyriemann",
            "model": str(model_path),
            "model_spec": str(spec_path),
            "n_samples": int(X.shape[0]),
            "n_channels": n_feat,
            "algorithm": spec.get("algorithm"),
            "metric": spec.get("metric"),
        }
        _save_manifest(work_dir, manifest)
        return {
            "ok": True,
            "summary": f"Riemannian fit {X.shape[0]} trials ({spec.get('algorithm')})",
            "n_samples": int(X.shape[0]),
            "n_features": n_feat,
            "model_path": str(model_path),
        }

    if spec.get("backend") == "blda":
        from xdawn_core import fit_xdawn_classifier_pipeline

        blob = fit_xdawn_classifier_pipeline(X, y, spec, xdawn_state=None)
        model_path = work_dir / "model_trained.joblib"
        joblib.dump(blob, model_path)
        manifest = {
            "kind": "model",
            "trained": True,
            "backend": "blda",
            "model": str(model_path),
            "model_spec": str(spec_path),
            "n_samples": int(X.shape[0]),
            "n_features": int(X.shape[1]) if X.ndim == 2 else int(X.shape[1] * X.shape[2]),
        }
        _save_manifest(work_dir, manifest)
        return {
            "ok": True,
            "summary": f"BLDA fit {X.shape[0]} trials",
            "n_samples": int(X.shape[0]),
            "n_features": int(manifest["n_features"]),
            "model_path": str(model_path),
        }

    if spec.get("backend") == "fbcsp":
        from fbcsp_core import fit_fbcsp_pipeline

        if X.ndim != 4:
            raise ValueError("FBCSP requires 4D filter-bank data (Filter Bank Extractor upstream).")
        band_labels = man_x.get("band_labels")
        state = fit_fbcsp_pipeline(
            X,
            y,
            m_components=int(spec.get("m_components", 4)),
            selection_method=str(spec.get("selection_method", "mibif")),
            k_features=int(spec.get("k_features", 10)),
            final_classifier=str(spec.get("final_classifier", "svm")),
            band_labels=band_labels,
        )
        state["final_classifier_name"] = str(spec.get("final_classifier", "svm"))
        model_path = work_dir / "model_trained.joblib"
        joblib.dump({"fbcsp_state": state, "spec": spec}, model_path)
        manifest = {
            "kind": "model",
            "trained": True,
            "backend": "fbcsp",
            "model": str(model_path),
            "model_spec": str(spec_path),
            "n_samples": int(X.shape[0]),
            "n_bands": int(X.shape[1]),
            "n_channels": int(X.shape[2]),
            "m_components": int(spec.get("m_components", 4)),
            "k_features": int(spec.get("k_features", 10)),
        }
        _save_manifest(work_dir, manifest)
        return {
            "ok": True,
            "summary": f"FBCSP fit {X.shape[0]} trials, {X.shape[1]} bands, k={spec.get('k_features')}",
            "n_samples": int(X.shape[0]),
            "n_features": int(len(state["feature_indices"])),
            "model_path": str(model_path),
        }

    from sklearn.svm import SVC

    kernel = spec.get("kernel", "linear")
    C = float(spec.get("C", 1.0))
    gamma = spec.get("gamma") or "scale"
    kw = {"kernel": kernel, "C": C, "probability": True, "random_state": 42}
    if kernel == "rbf":
        kw["gamma"] = gamma
    clf = SVC(**kw)
    clf.fit(X, y)
    model_path = work_dir / "model_trained.joblib"
    joblib.dump(clf, model_path)
    manifest = {
        "kind": "model",
        "trained": True,
        "model": str(model_path),
        "model_spec": str(spec_path),
        "n_samples": int(X.shape[0]),
        "n_features": int(X.shape[1]),
    }
    _save_manifest(work_dir, manifest)
    return {
        "ok": True,
        "summary": f"Fitted on {X.shape[0]} samples",
        "n_samples": int(X.shape[0]),
        "n_features": int(X.shape[1]),
        "model_path": str(model_path),
    }


def step_model_predict(work_dir: Path, model_upstream: Path, data_upstream: Path, data_port: int) -> dict:
    import joblib

    man_m = _load_manifest(model_upstream)
    man_x = _load_manifest(data_upstream)
    if man_x.get("kind") in ("split", "scaled_split"):
        X = np.load(man_x[["X_train", "X_test"][min(data_port, 1)]])
    else:
        X, _ = _resolve_xy(man_x, data_port=data_port)
    model_path = Path(man_m["model"])
    blob = joblib.load(model_path)
    if isinstance(blob, dict) and "fbcsp_state" in blob:
        from fbcsp_core import predict_fbcsp, transform_fbcsp

        if X.ndim != 4:
            raise ValueError("FBCSP predict requires 4D filter-bank tensor.")
        y_pred = predict_fbcsp(X, blob["fbcsp_state"])
        spec = blob.get("spec", {})
        clf = blob["fbcsp_state"].get("classifier")
        # transform features for predict_proba
        _fbcsp_features = transform_fbcsp(X, blob["fbcsp_state"])
        clf._fbcsp_X = _fbcsp_features
    elif isinstance(blob, dict) and "xdawn_classifier" in blob:
        from xdawn_core import predict_xdawn_classifier, apply_xdawn_state

        y_pred = predict_xdawn_classifier(X, blob)
        spec = blob.get("spec", {})
        xd = blob.get("xdawn_classifier", {})
        clf = xd.get("classifier") if xd.get("backend") != "blda" else None
        if clf is not None:
            xdawn_state = blob.get("xdawn_state")
            X_xd = X
            if xdawn_state is not None and X_xd.ndim == 3:
                X_xd = apply_xdawn_state(X_xd, xdawn_state)
            if X_xd.ndim == 3:
                X_xd = X_xd.reshape(X_xd.shape[0], -1)
            clf._xdawn_X = X_xd
    elif isinstance(blob, dict) and "pipeline" in blob:
        clf = blob["pipeline"]
        spec = blob.get("spec", {})
        y_pred = clf.predict(X)
    else:
        clf = blob
        spec = {}
        y_pred = clf.predict(X)
    y_path = work_dir / "y_pred.npy"
    np.save(y_path, y_pred)
    manifest: dict = {
        "kind": "target_vector",
        "y": str(y_path),
        "n_samples": int(y_pred.shape[0]),
        "role": "predictions",
    }
    if clf is not None and hasattr(clf, "predict_proba"):
        X_for_proba = getattr(clf, "_fbcsp_X", None)
        if X_for_proba is None:
            X_for_proba = getattr(clf, "_xdawn_X", None)
        if X_for_proba is None:
            X_for_proba = X
        proba = np.asarray(clf.predict_proba(X_for_proba), dtype=np.float64)
        y_prob_path = work_dir / "y_prob.npy"
        np.save(y_prob_path, proba)
        manifest["y_prob"] = str(y_prob_path)
        manifest["has_proba"] = True
        manifest["n_classes"] = int(proba.shape[1])
        if hasattr(clf, "classes_"):
            manifest["class_labels"] = [int(c) for c in clf.classes_.tolist()]
        # cleanup temp attributes
        for attr in ("_fbcsp_X", "_xdawn_X"):
            if hasattr(clf, attr):
                delattr(clf, attr)
    else:
        manifest["has_proba"] = False
    _save_manifest(work_dir, manifest)
    acc = None
    if man_x.get("kind") in ("split", "scaled_split") and "y_test" in man_x:
        y_true = np.load(man_x["y_test"])
        if len(y_true) == len(y_pred):
            acc = float(np.mean(y_pred == y_true))
    result = {
        "ok": True,
        "summary": f"Predicted {len(y_pred)} labels" + (f", acc={acc:.1%}" if acc is not None else ""),
        "n_samples": int(y_pred.shape[0]),
    }
    if acc is not None:
        result["accuracy"] = acc
    return result


def _status_obj(level: str, message: str, **extra) -> dict:
    out = {"status": level, "message": message}
    out.update(extra)
    return out


def step_leakage_auditor(
    work_dir: Path,
    train_manifest: Path,
    test_manifest: Path,
    target_manifest: Path | None,
    epochs_dir: Path | None,
    params: dict,
) -> dict:
    """Four integrity checks: temporal overlap, scaler leak, duplicates, class balance."""

    man_train = _load_manifest(train_manifest)
    man_test = _load_manifest(test_manifest)
    split_man = man_train if man_train.get("kind") == "split" else man_test

    if split_man.get("kind") != "split":
        raise ValueError(
            "Leakage Auditor expects a Train/Test Split manifest (kind=split) on TRAIN and TEST DATA inputs."
        )
    X_train = np.load(split_man["X_train"])
    X_test = np.load(split_man["X_test"])
    y_train = np.load(split_man["y_train"])
    y_test = np.load(split_man["y_test"])

    if target_manifest is not None:
        man_y = _load_manifest(target_manifest)
        if "y_train" in man_y:
            y_train = np.load(man_y["y_train"])
        if "y_test" in man_y:
            y_test = np.load(man_y["y_test"])

    margin = float(params.get("temporal_margin_sec", 5.0))
    strict_scaler = bool(params.get("strict_scaler_check", True))
    mean_tol = float(params.get("scaler_mean_tol", 0.08))
    var_tol = float(params.get("scaler_var_tol", 0.12))
    imb_thresh = float(params.get("class_imbalance_threshold", 0.70))
    dup_max = int(params.get("duplicate_max_rows", 8000))

    tests: dict[str, dict] = {}
    worst = 0  # 0 green, 1 orange, 2 red

    def _bump(level: str) -> None:
        nonlocal worst
        rank = {"green": 0, "skip": 0, "orange": 1, "red": 2}
        worst = max(worst, rank.get(level, 0))

    # --- Test 1: temporal leakage ---
    if bool(params.get("check_temporal", True)):
        onsets: list[float] | None = None
        train_idx = split_man.get("train_indices")
        test_idx = split_man.get("test_indices")
        all_onsets = None
        if epochs_dir is not None:
            meta_path = epochs_dir / "epochs_meta.json"
            if meta_path.exists():
                em = json.loads(meta_path.read_text(encoding="utf-8"))
                raw = em.get("epoch_onsets_sec")
                if isinstance(raw, list):
                    all_onsets = [float(v) for v in raw]
        train_idx = split_man.get("train_indices")
        test_idx = split_man.get("test_indices")
        if all_onsets and train_idx and test_idx:
            tr_t = [all_onsets[int(i)] for i in train_idx if 0 <= int(i) < len(all_onsets)]
            te_t = [all_onsets[int(i)] for i in test_idx if 0 <= int(i) < len(all_onsets)]
            if tr_t and te_t:
                max_train = max(tr_t)
                min_test = min(te_t)
                if min_test < max_train + margin:
                    msg = (
                        f"Temporal leak: earliest test trial {min_test:.2f}s is before "
                        f"latest train trial {max_train:.2f}s (+{margin:.1f}s margin). "
                        "Use chronological split (shuffle off, train on past / test on future)."
                    )
                    level = "red" if min_test < max_train else "orange"
                    tests["temporal"] = _status_obj(level, msg, max_train=max_train, min_test=min_test)
                    _bump(level)
                else:
                    tests["temporal"] = _status_obj(
                        "green",
                        f"Chronological OK: test starts {min_test:.2f}s, train ends {max_train:.2f}s (margin {margin:.1f}s).",
                    )
                    _bump("green")
            else:
                tests["temporal"] = _status_obj("skip", "Could not map trial onsets from indices.")
                _bump("skip")
        elif bool(split_man.get("shuffle", True)):
            tests["temporal"] = _status_obj(
                "orange",
                "Shuffle enabled on Train/Test Split — temporal order not guaranteed. "
                "Disable shuffle for EEG chronological evaluation.",
            )
            _bump("orange")
        else:
            tests["temporal"] = _status_obj(
                "skip",
                "No epoch_onsets_sec in epochs_meta.json — run Epoching after update, or connect split from same recording.",
            )
            _bump("skip")
    else:
        tests["temporal"] = _status_obj("skip", "Temporal check disabled.")

    # --- Test 2: scaler leakage on test set ---
    if bool(params.get("check_scaler", True)):
        x2d_test = X_test.reshape(X_test.shape[0], -1) if X_test.ndim > 2 else X_test
        mu = float(np.mean(x2d_test))
        var = float(np.var(x2d_test))
        if strict_scaler:
            near_zero_mu = abs(mu) <= mean_tol
            near_unit_var = abs(var - 1.0) <= var_tol
            if near_zero_mu and near_unit_var:
                tests["scaler"] = _status_obj(
                    "red",
                    f"Test features look globally z-scored (mean≈{mu:.4f}, var≈{var:.4f}). "
                    "Fit Standard Scaler on train only, after split.",
                    mean=mu,
                    var=var,
                )
                _bump("red")
            elif near_zero_mu or near_unit_var:
                tests["scaler"] = _status_obj(
                    "orange",
                    f"Test mean/var suspicious (mean={mu:.4f}, var={var:.4f}). Verify scaling was fit on train only.",
                    mean=mu,
                    var=var,
                )
                _bump("orange")
            else:
                tests["scaler"] = _status_obj("green", f"Test stats OK (mean={mu:.4f}, var={var:.4f}).", mean=mu, var=var)
                _bump("green")
        else:
            tests["scaler"] = _status_obj("green", f"Test mean={mu:.4f}, var={var:.4f} (non-strict mode).", mean=mu, var=var)
            _bump("green")
    else:
        tests["scaler"] = _status_obj("skip", "Scaler check disabled.")

    # --- Test 3: exact duplicates train vs test ---
    if bool(params.get("check_duplicates", True)):
        x2d_tr = X_train.reshape(X_train.shape[0], -1) if X_train.ndim > 2 else X_train
        x2d_te = X_test.reshape(X_test.shape[0], -1) if X_test.ndim > 2 else X_test
        n_tr = min(x2d_tr.shape[0], dup_max)
        n_te = min(x2d_te.shape[0], dup_max)
        dup_pairs = 0
        if n_tr > 0 and n_te > 0:
            for i in range(n_tr):
                diff = np.max(np.abs(x2d_te[:n_te] - x2d_tr[i]), axis=1)
                if np.any(diff < 1e-12):
                    dup_pairs += 1
        if dup_pairs > 0:
            tests["duplicates"] = _status_obj(
                "red",
                f"{dup_pairs} train trial(s) have an exact duplicate in test (checked {n_tr}×{n_te}). "
                "Remove duplicate epochs before splitting.",
                duplicate_pairs=int(dup_pairs),
            )
            _bump("red")
        else:
            tests["duplicates"] = _status_obj(
                "green",
                f"No exact duplicates between train and test (sampled up to {n_tr}×{n_te}).",
            )
            _bump("green")
    else:
        tests["duplicates"] = _status_obj("skip", "Duplicate check disabled.")

    # --- Test 4: class distribution ---
    if bool(params.get("check_classes", True)):
        ytr = np.asarray(y_train).ravel()
        yte = np.asarray(y_test).ravel()
        classes = np.unique(np.concatenate([ytr, yte]))
        if len(classes) < 2:
            tests["classes"] = _status_obj("orange", "Only one class present — classification metrics are undefined.")
            _bump("orange")
        else:
            tr_counts = {int(c): int(np.sum(ytr == c)) for c in classes}
            te_counts = {int(c): int(np.sum(yte == c)) for c in classes}
            tr_total = max(1, len(ytr))
            te_total = max(1, len(yte))
            tr_major = max(tr_counts.values()) / tr_total
            te_unique = len([c for c, n in te_counts.items() if n > 0])
            te_major_frac = max(te_counts.values()) / te_total if te_counts else 1.0
            missing_in_test = [c for c, n in te_counts.items() if n == 0]
            msg_parts = []
            level = "green"
            if tr_major >= imb_thresh:
                msg_parts.append(f"Train imbalanced ({tr_major:.0%} majority).")
                level = "orange"
            if te_unique < len(classes) or missing_in_test:
                msg_parts.append(
                    f"Test missing class(es) {missing_in_test} — use stratified Train/Test Split."
                )
                level = "red" if te_unique < len(classes) else "orange"
            if te_major_frac >= 0.95 and len(classes) > 1:
                msg_parts.append(f"Test is {te_major_frac:.0%} single-class — not representative.")
                if te_major_frac >= 0.99:
                    level = "red"
                elif level == "green":
                    level = "orange"
            if not msg_parts:
                msg_parts.append(f"Class balance OK (train n={len(ytr)}, test n={len(yte)}).")
            tests["classes"] = _status_obj(
                level,
                " ".join(msg_parts),
                train_counts=tr_counts,
                test_counts=te_counts,
            )
            _bump(level)
    else:
        tests["classes"] = _status_obj("skip", "Class balance check disabled.")

    passed = worst < 2
    summary = "Integrity audit passed." if passed else "Integrity audit failed — see traffic lights."
    if worst == 1:
        summary = "Integrity audit: warnings (orange) — review before publication."

    report = {"tests": tests, "passed": passed, "worst_level": worst}
    report_path = work_dir / "leakage_report.json"
    report_path.write_text(json.dumps(report, indent=2), encoding="utf-8")

    out_manifest = {
        "kind": "split",
        "X_train": man_train.get("X_train") or str(work_dir / "X_train.npy"),
        "X_test": man_test.get("X_test") or man_train.get("X_test"),
        "y_train": man_train.get("y_train"),
        "y_test": man_test.get("y_test") or man_train.get("y_test"),
        "n_train": int(X_train.shape[0]),
        "n_test": int(X_test.shape[0]),
        "leakage_passed": passed,
        "leakage_report": str(report_path),
    }
    if out_manifest["X_test"] is None or out_manifest["y_test"] is None:
        np.save(work_dir / "X_train_pass.npy", X_train)
        np.save(work_dir / "X_test_pass.npy", X_test)
        np.save(work_dir / "y_train_pass.npy", y_train)
        np.save(work_dir / "y_test_pass.npy", y_test)
        out_manifest["X_train"] = str(work_dir / "X_train_pass.npy")
        out_manifest["X_test"] = str(work_dir / "X_test_pass.npy")
        out_manifest["y_train"] = str(work_dir / "y_train_pass.npy")
        out_manifest["y_test"] = str(work_dir / "y_test_pass.npy")
    _save_manifest(work_dir, out_manifest)

    return {
        "ok": True,
        "passed": passed,
        "summary": summary,
        "tests": tests,
        "n_train": int(X_train.shape[0]),
        "n_test": int(X_test.shape[0]),
    }


def main() -> int:
    work_dir = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".")
    try:
        meta = _load_meta(work_dir)
        step = meta.get("step", "")
        params = meta.get("params") or {}
        epochs_dir = Path(meta["epochs_dir"]) if meta.get("epochs_dir") else None
        upstream = Path(meta["upstream_manifest"]) if meta.get("upstream_manifest") else None
        upstream_test = Path(meta["upstream_test_manifest"]) if meta.get("upstream_test_manifest") else None
        upstream_target = Path(meta["upstream_target_manifest"]) if meta.get("upstream_target_manifest") else None
        upstream_model = Path(meta["upstream_model_manifest"]) if meta.get("upstream_model_manifest") else None

        if step == "epochs_vectorizer":
            if epochs_dir is None and upstream is None:
                raise ValueError("epochs_dir or DATA upstream required")
            c0, c1, auto, user_auto, cutoff = binary_class_params_from_dict(params)
            result = step_epochs_vectorizer(
                work_dir,
                epochs_dir=epochs_dir,
                upstream_manifest=upstream,
                class0=c0,
                class1=c1,
                cutoff_mode=cutoff,
                auto_classes_from_file=auto,
                user_auto_enabled=user_auto,
            )
        elif step == "label_extractor":
            if epochs_dir is None:
                raise ValueError("epochs_dir required")
            validate_binary_class_labels_config(params, step_name="Label Extractor")
            c0, c1, auto, user_auto, cutoff = binary_class_params_from_dict(params)
            result = step_label_extractor(
                work_dir,
                epochs_dir,
                c0,
                c1,
                cutoff,
                auto,
                user_auto,
            )
        elif step == "standard_scaler":
            if upstream is None:
                raise ValueError("upstream_manifest required")
            result = step_standard_scaler(work_dir, upstream)
        elif step == "xdawn_spatial_filter":
            if epochs_dir is None:
                raise ValueError("epochs_dir required for xDAWN")
            if upstream_target is None:
                raise ValueError("TARGET upstream (Label Extractor) required for xDAWN")
            result = step_xdawn_spatial_filter(
                work_dir,
                epochs_dir,
                upstream_target,
                int(params.get("n_filters", 4)),
                str(params.get("signal_estimator", "averaging")),
            )
        elif step == "filter_bank_extractor":
            result = step_filter_bank_extractor(
                work_dir,
                epochs_dir=epochs_dir,
                upstream_manifest=upstream,
                bands_text=str(params.get("bands_text", "")),
                filter_design=str(params.get("filter_design", "butterworth")),
                filter_order=int(params.get("filter_order", 4)),
                sfreq=float(params.get("sfreq", 250.0)),
            )
        elif step == "bandpower_extractor":
            if epochs_dir is None:
                raise ValueError("epochs_dir required")
            c0, c1, auto, user_auto, cutoff = binary_class_params_from_dict(params)
            result = step_bandpower_extractor(
                work_dir,
                epochs_dir,
                c0,
                c1,
                cutoff,
                auto,
                user_auto,
            )
        elif step == "covariance_estimator":
            if epochs_dir is None:
                raise ValueError("epochs_dir required")
            c0, c1, auto, user_auto, cutoff = binary_class_params_from_dict(params)
            result = step_covariance_estimator(
                work_dir,
                epochs_dir,
                str(params.get("estimator", "ledoit-wolf")),
                bool(params.get("filter_bank", False)),
                c0,
                c1,
                cutoff,
                auto,
                user_auto,
            )
        elif step == "graph_adjacency_builder":
            if epochs_dir is None:
                raise ValueError("epochs_dir required for graph adjacency")
            from gnn_graph_adjacency import build_graph

            result = build_graph(
                epochs_dir,
                str(params.get("edge_method", "Physical Distance")),
                float(params.get("sparsity_radius_cm", 3.0)),
                bool(params.get("learnable_adjacency", False)),
                work_dir,
            )
        elif step == "train_test_split":
            if upstream is None or upstream_target is None:
                raise ValueError("data and target upstream required")
            result = step_train_test_split(
                work_dir, upstream, upstream_target,
                float(params.get("test_size", 0.2)),
                bool(params.get("shuffle", True)),
            )
        elif step == "leakage_auditor":
            if upstream is None or upstream_test is None:
                raise ValueError("train and test DATA upstream required")
            result = step_leakage_auditor(
                work_dir,
                upstream,
                upstream_test,
                upstream_target,
                epochs_dir,
                params if isinstance(params, dict) else {},
            )
        elif step == "svm_build_spec":
            result = step_svm_build_spec(
                work_dir,
                str(params.get("kernel", "linear")),
                float(params.get("C", 1.0)),
                str(params.get("gamma", "scale")),
            )
        elif step == "model_fit":
            if upstream_model is None or upstream is None or upstream_target is None:
                raise ValueError("model, data, target upstream required")
            result = step_model_fit(
                work_dir, upstream_model, upstream, upstream_target,
                int(params.get("data_port", 0)),
                int(params.get("target_port", 0)),
            )
        elif step == "model_predict":
            if upstream_model is None or upstream is None:
                raise ValueError("model and data upstream required")
            result = step_model_predict(
                work_dir, upstream_model, upstream,
                int(params.get("data_port", 1)),
            )
        else:
            raise ValueError(f"Unknown step: {step}")

        result["manifest"] = str(work_dir / "artifact_manifest.json")
        _write_result(work_dir / "result.json", result)
        return 0
    except Exception as exc:
        err_text = str(exc)
        trace_text = traceback.format_exc()
        step_name = ""
        try:
            step_name = str(_load_meta(work_dir).get("step", ""))
        except Exception:
            pass
        _write_result(
            work_dir / "result.json",
            {"ok": False, "error": err_text, "trace": trace_text},
        )
        (work_dir / "ml_run.log").write_text(
            f"step: {step_name}\nerror: {err_text}\n\n{trace_text}",
            encoding="utf-8",
        )
        print(err_text, file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
