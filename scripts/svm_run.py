#!/usr/bin/env python3
"""
Support Vector Machine (sklearn.svm.SVC) for Signal Studio BUILDER.

meta.json actions:
  build_spec — untrained SVC descriptor (kernel, C)
  fit        — train on eeg.f32 + markers (binary BCI)
  predict    — classify with saved joblib

Writes result.json in work_dir.
"""
from __future__ import annotations

import json
import sys
import traceback
from pathlib import Path

import numpy as np

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

BANDS = (
    ("delta", 0.5, 4.0),
    ("theta", 4.0, 8.0),
    ("alpha", 8.0, 13.0),
    ("beta", 13.0, 30.0),
    ("gamma", 30.0, 45.0),
)


def _write_result(path: Path, payload: dict) -> None:
    path.write_text(json.dumps(payload, ensure_ascii=False, indent=2), encoding="utf-8")


def _load_meta(work_dir: Path) -> dict:
    return json.loads((work_dir / "meta.json").read_text(encoding="utf-8"))


def _load_eeg(work_dir: Path, meta: dict) -> np.ndarray:
    """Return (n_channels, n_samples) float32 µV."""
    n_ch = int(meta["n_channels"])
    n_samp = int(meta["n_samples"])
    raw = np.fromfile(work_dir / "eeg.f32", dtype=np.float32)
    expected = n_ch * n_samp
    if raw.size < expected:
        raise ValueError(f"eeg.f32 size {raw.size} < expected {expected}")
    return raw[:expected].reshape(n_ch, n_samp)


def _bandpower_features(epoch_ct: np.ndarray, sfreq: float) -> np.ndarray:
    from scipy.signal import welch

    if epoch_ct.size == 0:
        return np.zeros(len(BANDS), dtype=np.float64)
    x = np.mean(epoch_ct, axis=0).astype(np.float64)
    nperseg = min(len(x), max(int(sfreq), 32))
    if nperseg < 16:
        return np.zeros(len(BANDS), dtype=np.float64)
    freqs, psd = welch(x, fs=sfreq, nperseg=nperseg, noverlap=nperseg // 2)
    out = np.zeros(len(BANDS), dtype=np.float64)
    for i, (_, f0, f1) in enumerate(BANDS):
        mask = (freqs >= f0) & (freqs < f1)
        if not np.any(mask):
            continue
        p = float(np.mean(psd[mask]) + 1e-30)
        out[i] = np.log10(p)
    return out


def _extract_features(eeg: np.ndarray, sfreq: float, epoch_len_sec: float, markers: list, label_mode: str, n_classes: int):
    epoch_len = max(8, int(epoch_len_sec * sfreq))
    step = epoch_len
    starts = list(range(0, max(1, eeg.shape[1] - epoch_len + 1), step))
    if not starts:
        starts = [0]
    X = []
    y = []
    centers = []
    for s in starts:
        seg = eeg[:, s : s + epoch_len]
        if seg.shape[1] < epoch_len // 2:
            continue
        X.append(_bandpower_features(seg, sfreq))
        centers.append((s + epoch_len / 2) / sfreq)
    X = np.asarray(X, dtype=np.float64)
    if X.shape[0] == 0:
        raise ValueError("No epochs for feature extraction")

    if label_mode == "markers" and markers:
        labels = np.zeros(X.shape[0], dtype=np.int64)
        texts = [str(m.get("text", "")).strip().lower() for m in markers]
        uniq = sorted(set(t for t in texts if t))
        if len(uniq) < 2:
            uniq = ["class_0", "class_1"]
        class_map = {t: i % n_classes for i, t in enumerate(uniq[:n_classes])}
        for i, t_sec in enumerate(centers):
            best = None
            best_dt = 1e9
            for m in markers:
                dt = abs(float(m.get("time", 0)) - t_sec)
                if dt < best_dt:
                    best_dt = dt
                    best = str(m.get("text", "")).strip().lower()
            labels[i] = class_map.get(best or "", 0)
        y = labels
    else:
        seg_dur = (centers[-1] - centers[0]) / max(1, len(centers) - 1) if len(centers) > 1 else 1.0
        total = centers[-1] if centers else 1.0
        window = total / float(n_classes)
        y = np.array([int(min(n_classes - 1, max(0, t // max(window, 1e-6)))) for t in centers], dtype=np.int64)

    return X, y


def _make_svc(kernel: str, C: float):
    from sklearn.svm import SVC

    k = kernel.lower().strip()
    if k not in ("linear", "rbf"):
        k = "rbf"
    return SVC(kernel=k, C=float(C), probability=True, random_state=42)


def action_build_spec(work_dir: Path, meta: dict) -> dict:
    kernel = str(meta.get("kernel", "linear")).lower()
    C = float(meta.get("C", 1.0))
    svc = _make_svc(kernel, C)
    spec = {
        "sklearn": "sklearn.svm.SVC",
        "kernel": kernel,
        "C": C,
        "trained": False,
        "params": svc.get_params(),
        "role": "Binary classifier — robust separation of two brain states.",
    }
    spec_path = work_dir / "svm_model_spec.json"
    spec_path.write_text(json.dumps(spec, indent=2), encoding="utf-8")
    return {
        "ok": True,
        "summary": f"Untrained SVC ({kernel}, C={C:.2f})",
        "model_spec_file": spec_path.name,
        "spec": spec,
    }


def action_fit(work_dir: Path, meta: dict) -> dict:
    import joblib

    eeg = _load_eeg(work_dir, meta)
    sfreq = float(meta.get("sfreq", 250.0))
    markers = meta.get("markers") or []
    X, y = _extract_features(
        eeg,
        sfreq,
        float(meta.get("epoch_length_sec", 1.0)),
        markers,
        str(meta.get("label_mode", "markers")),
        int(meta.get("n_classes", 2)),
    )
    if len(np.unique(y)) < 2:
        return {"ok": False, "error": "Need at least two classes in training labels."}

    kernel = str(meta.get("kernel", "linear")).lower()
    C = float(meta.get("C", 1.0))
    clf = _make_svc(kernel, C)
    clf.fit(X, y)
    acc = float(clf.score(X, y))
    out_path = Path(meta.get("output_model_path", work_dir / "svm_model.joblib"))
    out_path.parent.mkdir(parents=True, exist_ok=True)
    joblib.dump(clf, out_path)
    return {
        "ok": True,
        "summary": f"SVC trained ({kernel}, C={C:.2f}) — accuracy {acc:.1%} on epochs",
        "train_accuracy": acc,
        "n_epochs": int(X.shape[0]),
        "n_features": int(X.shape[1]),
        "model_path": str(out_path),
    }


def action_predict(work_dir: Path, meta: dict) -> dict:
    import joblib

    model_path = Path(meta["model_path"])
    clf = joblib.load(model_path)
    eeg = _load_eeg(work_dir, meta)
    sfreq = float(meta.get("sfreq", 250.0))
    markers = meta.get("markers") or []
    X, _ = _extract_features(
        eeg,
        sfreq,
        float(meta.get("epoch_length_sec", 1.0)),
        markers,
        str(meta.get("label_mode", "markers")),
        int(meta.get("n_classes", 2)),
    )
    pred = clf.predict(X)
    proba = clf.predict_proba(X) if hasattr(clf, "predict_proba") else None
    return {
        "ok": True,
        "summary": f"Classified {X.shape[0]} epochs",
        "predictions": pred.tolist(),
        "probabilities": proba.tolist() if proba is not None else [],
    }


def main() -> int:
    if len(sys.argv) < 2:
        print("Usage: svm_run.py <work_dir>", file=sys.stderr)
        return 2
    work_dir = Path(sys.argv[1]).resolve()
    result_path = work_dir / "result.json"
    try:
        meta = _load_meta(work_dir)
        action = str(meta.get("action", "build_spec"))
        if action == "build_spec":
            payload = action_build_spec(work_dir, meta)
        elif action == "fit":
            payload = action_fit(work_dir, meta)
        elif action == "predict":
            payload = action_predict(work_dir, meta)
        else:
            payload = {"ok": False, "error": f"Unknown action: {action}"}
    except Exception as exc:
        payload = {"ok": False, "error": str(exc), "traceback": traceback.format_exc()}
    _write_result(result_path, payload)
    return 0 if payload.get("ok") else 1


if __name__ == "__main__":
    sys.exit(main())
