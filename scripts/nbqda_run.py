#!/usr/bin/env python3
"""
Naive Bayes / QDA for Signal Studio.

Reads work_dir/meta.json + eeg.f32 (C×T float32 µV), builds MNE RawArray,
extracts epoch features, trains or runs sklearn GaussianNB / QuadraticDiscriminantAnalysis.

meta.json fields (written by C++):
  action: "train" | "predict"
  model: "gnb" | "qda"
  feature_mode: "band_power" | "channel_rms"
  label_mode: "time_segments" | "markers"
  n_classes: int
  n_channels, n_samples, sfreq
  channel_names: [str]
  epoch_length_sec: float (default 1.0)
  model_path: str (predict: path to joblib from prior train)
  markers: [{ "time": float, "text": str }, ...]  (optional)

Writes result.json: ok, error, summary, epoch_times, predictions, probabilities, train_accuracy, ...
"""
from __future__ import annotations

import json
import os
import sys
import traceback
from pathlib import Path
from typing import Any

os.environ.setdefault("MNE_LOGGING_LEVEL", "WARNING")
os.environ.setdefault("MNE_SKIP_CONFIG", "1")

import numpy as np

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

from mne_montage_resolve import apply_safe_montage

BANDS = (
    ("delta", 0.5, 4.0),
    ("theta", 4.0, 8.0),
    ("alpha", 8.0, 13.0),
    ("beta", 13.0, 30.0),
    ("gamma", 30.0, 45.0),
)


def _write_result(path: Path, payload: dict) -> None:
    path.write_text(json.dumps(payload, ensure_ascii=False, indent=2), encoding="utf-8")


def _bandpower_features(epoch_ct: np.ndarray, sfreq: float) -> np.ndarray:
    """epoch_ct: (C, T) in µV — returns 5 band powers (mean log10 power across channels)."""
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


def _channel_rms_features(epoch_ct: np.ndarray) -> np.ndarray:
    """(C,) RMS per channel in µV."""
    c = epoch_ct.shape[0]
    out = np.zeros(c, dtype=np.float64)
    for i in range(c):
        row = epoch_ct[i]
        out[i] = float(np.sqrt(np.mean(row.astype(np.float64) ** 2) + 1e-30))
    return out


def _epoch_starts(n_samples: int, epoch_len: int, overlap: float = 0.0) -> list[int]:
    step = max(1, int(epoch_len * (1.0 - overlap)))
    starts = list(range(0, max(1, n_samples - epoch_len + 1), step))
    if not starts:
        starts = [0]
    return starts


def _labels_time_segments(n_epochs: int, epoch_centers_sec: np.ndarray, n_classes: int, duration_sec: float) -> np.ndarray:
    seg = duration_sec / float(n_classes)
    y = np.zeros(n_epochs, dtype=np.int64)
    for i, t in enumerate(epoch_centers_sec):
        k = int(t / seg) if seg > 0 else 0
        y[i] = int(np.clip(k, 0, n_classes - 1))
    return y


def _labels_from_markers(epoch_centers_sec: np.ndarray, markers: list[dict], n_classes: int) -> np.ndarray:
    if not markers:
        raise ValueError("label_mode=markers but no markers in meta.json")
    # unique marker texts in order of first appearance
    texts: list[str] = []
    for m in markers:
        txt = str(m.get("text", "")).strip()
        if not txt:
            txt = "event"
        if txt not in texts:
            texts.append(txt)
    if len(texts) > n_classes:
        texts = texts[:n_classes]
    text_to_id = {t: i for i, t in enumerate(texts)}
    y = np.zeros(len(epoch_centers_sec), dtype=np.int64)
    for i, t_sec in enumerate(epoch_centers_sec):
        best_id = 0
        best_dt = 1e30
        for m in markers:
            mt = float(m.get("time", 0.0))
            txt = str(m.get("text", "")).strip() or "event"
            dt = abs(t_sec - mt)
            if dt < best_dt and txt in text_to_id:
                best_dt = dt
                best_id = text_to_id[txt]
        y[i] = best_id
    return y


def _extract_xy(
    eeg_ct: np.ndarray,
    sfreq: float,
    feature_mode: str,
    label_mode: str,
    n_classes: int,
    markers: list[dict],
    epoch_length_sec: float,
) -> tuple[np.ndarray, np.ndarray, np.ndarray, list[float]]:
    c, t = eeg_ct.shape
    epoch_len = max(8, int(round(epoch_length_sec * sfreq)))
    starts = _epoch_starts(t, epoch_len)
    duration_sec = t / sfreq
    centers = []
    rows = []
    for s in starts:
        chunk = eeg_ct[:, s : s + epoch_len]
        if chunk.shape[1] < epoch_len:
            pad = np.zeros((c, epoch_len - chunk.shape[1]), dtype=np.float32)
            chunk = np.concatenate([chunk, pad], axis=1)
        if feature_mode == "channel_rms":
            feat = _channel_rms_features(chunk)
        else:
            feat = _bandpower_features(chunk, sfreq)
        rows.append(feat)
        centers.append((s + epoch_len * 0.5) / sfreq)
    X = np.vstack(rows).astype(np.float64)
    centers_arr = np.array(centers, dtype=np.float64)
    if label_mode == "markers":
        y = _labels_from_markers(centers_arr, markers, n_classes)
    else:
        y = _labels_time_segments(len(starts), centers_arr, n_classes, duration_sec)
    return X, y, centers_arr, starts


def _make_classifier(model: str):
    from sklearn.discriminant_analysis import QuadraticDiscriminantAnalysis
    from sklearn.naive_bayes import GaussianNB

    if model == "qda":
        return QuadraticDiscriminantAnalysis(reg_param=0.01)
    return GaussianNB()


def _trapz(y: np.ndarray, x: np.ndarray) -> float:
    """NumPy 2.x: trapz removed — use trapezoid."""
    if hasattr(np, "trapezoid"):
        return float(np.trapezoid(y, x))
    return float(np.trapz(y, x))  # type: ignore[attr-defined]


def _pairwise_gaussian_overlap(m1: float, s1: float, m2: float, s2: float, n: int = 2400) -> float:
    """Overlap coefficient: integral min(N(m1,s1), N(m2,s2)) dx in [0,1]."""
    s1 = max(float(s1), 1e-9)
    s2 = max(float(s2), 1e-9)
    lo = min(m1 - 5.0 * s1, m2 - 5.0 * s2)
    hi = max(m1 + 5.0 * s1, m2 + 5.0 * s2)
    if hi <= lo:
        return 0.0
    xs = np.linspace(lo, hi, n)
    p1 = np.exp(-0.5 * ((xs - m1) / s1) ** 2) / (s1 * np.sqrt(2.0 * np.pi))
    p2 = np.exp(-0.5 * ((xs - m2) / s2) ** 2) / (s2 * np.sqrt(2.0 * np.pi))
    return _trapz(np.minimum(p1, p2), xs)


def _feature_overlap_metrics(model_classes: list[dict[str, float]]) -> dict[str, Any]:
    """Per-feature overlap from sklearn model μ, σ (primary pair = first two classes)."""
    if len(model_classes) < 2:
        return {"overlap": 0.0, "overlap_pct": 0.0, "pairwise": []}
    pairs: list[dict[str, Any]] = []
    max_ov = 0.0
    for i in range(len(model_classes)):
        for j in range(i + 1, len(model_classes)):
            a, b = model_classes[i], model_classes[j]
            ov = _pairwise_gaussian_overlap(a["mean"], a["std"], b["mean"], b["std"])
            max_ov = max(max_ov, ov)
            pairs.append(
                {
                    "class_a": int(a["class_id"]),
                    "class_b": int(b["class_id"]),
                    "overlap": float(ov),
                    "overlap_pct": float(ov * 100.0),
                }
            )
    primary = float(pairs[0]["overlap"]) if pairs else 0.0
    return {
        "overlap": primary,
        "overlap_pct": float(primary * 100.0),
        "overlap_max": float(max_ov),
        "overlap_max_pct": float(max_ov * 100.0),
        "pairwise": pairs,
    }


def _gaussian_params_from_classifier(
    clf: object,
    model_key: str,
    feature_names: list[str],
    X: np.ndarray,
    y: np.ndarray,
) -> dict[str, Any]:
    """Per-feature per-class μ, σ from sklearn + empirical fit on training epochs."""
    class_ids = [int(c) for c in np.asarray(getattr(clf, "classes_", np.unique(y)))]
    n_classes = len(class_ids)
    n_feat = X.shape[1]
    names = list(feature_names)
    while len(names) < n_feat:
        names.append(f"feature_{len(names)}")

    features_out: list[dict[str, Any]] = []

    for j in range(n_feat):
        model_classes: list[dict[str, float]] = []
        empirical_classes: list[dict[str, float]] = []

        for ki, cid in enumerate(class_ids):
            mean_m = 0.0
            std_m = 1e-6
            if model_key == "gnb":
                theta = getattr(clf, "theta_", None)
                var = getattr(clf, "var_", None)
                if theta is not None and var is not None:
                    mean_m = float(theta[ki, j])
                    std_m = float(np.sqrt(max(float(var[ki, j]), 1e-18)))
            else:
                means = getattr(clf, "means_", None)
                covs = getattr(clf, "covariances_", None)
                if means is not None:
                    mean_m = float(means[ki, j])
                if covs is not None:
                    if covs.ndim == 3:
                        std_m = float(np.sqrt(max(float(covs[ki, j, j]), 1e-18)))
                    elif covs.ndim == 2 and ki == 0:
                        std_m = float(np.sqrt(max(float(covs[j, j]), 1e-18)))

            mask = y == cid
            if np.any(mask):
                col = X[mask, j].astype(np.float64)
                mean_e = float(np.mean(col))
                std_e = float(np.std(col) + 1e-18)
            else:
                mean_e = mean_m
                std_e = std_e

            model_classes.append(
                {
                    "class_id": int(cid),
                    "mean": mean_m,
                    "std": std_m,
                    "variance": float(std_m * std_m),
                }
            )
            empirical_classes.append(
                {
                    "class_id": int(cid),
                    "mean": mean_e,
                    "std": std_e,
                    "variance": float(std_e * std_e),
                }
            )

        ov_metrics = _feature_overlap_metrics(model_classes)
        features_out.append(
            {
                "index": int(j),
                "name": names[j],
                "model": model_classes,
                "empirical": empirical_classes,
                "overlap": ov_metrics["overlap"],
                "overlap_pct": ov_metrics["overlap_pct"],
                "overlap_max": ov_metrics["overlap_max"],
                "overlap_max_pct": ov_metrics["overlap_max_pct"],
                "pairwise_overlap": ov_metrics["pairwise"],
            }
        )

    return {
        "ok": True,
        "model_key": model_key,
        "n_classes": int(n_classes),
        "n_features": int(n_feat),
        "feature_names": names[:n_feat],
        "features": features_out,
        "evaluation": "model_parameters",
        "evaluation_description": (
            "Per-class μ, σ from sklearn attributes of the persisted classifier; "
            "empirical stats on all labeled epochs"
        ),
        "model_scope": "saved_joblib_classifier",
    }


def _top_discriminative_feature_indices(X: np.ndarray, y: np.ndarray, k: int = 2) -> list[int]:
    """sklearn.feature_selection.f_classif — ANOVA F-value per feature."""
    n_feat = int(X.shape[1])
    if n_feat <= k:
        return list(range(n_feat))
    from sklearn.feature_selection import f_classif

    scores, _ = f_classif(X, y)
    scores = np.nan_to_num(scores, nan=0.0, posinf=0.0, neginf=0.0)
    order = np.argsort(-scores)
    return [int(order[i]) for i in range(k)]


def _class_mean_cov_2d(
    clf: object,
    model_key: str,
    class_index: int,
    f0: int,
    f1: int,
) -> tuple[np.ndarray, np.ndarray]:
    """Marginal (2D) mean and covariance from sklearn GNB / QDA parameters."""
    if model_key == "gnb":
        theta = np.asarray(getattr(clf, "theta_", None), dtype=np.float64)
        var = np.asarray(getattr(clf, "var_", None), dtype=np.float64)
        mean = np.array([theta[class_index, f0], theta[class_index, f1]], dtype=np.float64)
        v0 = float(max(var[class_index, f0], 1e-18))
        v1 = float(max(var[class_index, f1], 1e-18))
        cov = np.array([[v0, 0.0], [0.0, v1]], dtype=np.float64)
        return mean, cov

    means = np.asarray(getattr(clf, "means_", None), dtype=np.float64)
    covs = getattr(clf, "covariances_", None)
    mean = np.array([means[class_index, f0], means[class_index, f1]], dtype=np.float64)
    if covs is None:
        return mean, np.eye(2, dtype=np.float64) * 1e-6
    covs = np.asarray(covs, dtype=np.float64)
    if covs.ndim == 3:
        cov = covs[class_index][[f0, f1], :][:, [f0, f1]].copy()
    else:
        cov = covs[[f0, f1], :][:, [f0, f1]].copy()
    cov.flat[::3] += 1e-9  # diagonal jitter
    return mean, cov


def _ellipse_polyline(mean: np.ndarray, cov: np.ndarray, n_sigma: float, n_pts: int = 72) -> list[list[float]]:
    """Ellipse at Mahalanobis radius n_sigma along principal axes (σ-contour in 2D)."""
    w, v = np.linalg.eigh(cov)
    w = np.maximum(w, 1e-12)
    scale = np.sqrt(w) * float(n_sigma)
    pts: list[list[float]] = []
    for i in range(n_pts):
        ang = 2.0 * np.pi * float(i) / float(n_pts)
        unit = np.array([np.cos(ang), np.sin(ang)], dtype=np.float64)
        p = mean + v @ (scale * unit)
        pts.append([float(p[0]), float(p[1])])
    return pts


def _interp_edge(v0: float, v1: float, p0: float, p1: float) -> float:
    if abs(v1 - v0) < 1e-15:
        return 0.5 * (p0 + p1)
    t = -v0 / (v1 - v0)
    return float(p0 + t * (p1 - p0))


def _marching_squares_contours(
    gx: np.ndarray, gy: np.ndarray, z: np.ndarray, level: float = 0.0
) -> list[list[list[float]]]:
    """Iso-contour polylines at z == level (marching squares, segment chaining)."""
    ny, nx = z.shape
    segments: list[tuple[tuple[float, float], tuple[float, float]]] = []

    for j in range(ny - 1):
        for i in range(nx - 1):
            z00 = float(z[j, i] - level)
            z10 = float(z[j, i + 1] - level)
            z11 = float(z[j + 1, i + 1] - level)
            z01 = float(z[j + 1, i] - level)
            case = 0
            if z00 > 0:
                case |= 1
            if z10 > 0:
                case |= 2
            if z11 > 0:
                case |= 4
            if z01 > 0:
                case |= 8
            if case in (0, 15):
                continue

            x0, x1 = float(gx[i]), float(gx[i + 1])
            y0, y1 = float(gy[j]), float(gy[j + 1])
            edge_pts: list[tuple[float, float]] = []

            if case in (1, 2, 5, 6, 14):
                edge_pts.append((_interp_edge(z00, z10, x0, x1), y0))
            if case in (2, 3, 6, 7, 11):
                edge_pts.append((x1, _interp_edge(z10, z11, y0, y1)))
            if case in (4, 5, 7, 8, 13):
                edge_pts.append((_interp_edge(z01, z11, x0, x1), y1))
            if case in (8, 9, 10, 11, 13):
                edge_pts.append((x0, _interp_edge(z00, z01, y0, y1)))

            if len(edge_pts) >= 2:
                segments.append((edge_pts[0], edge_pts[1]))
            elif len(edge_pts) == 1 and case in (5, 10):
                # saddle — second segment on opposite edges
                if case == 5:
                    if z00 * z11 < 0:
                        segments.append((edge_pts[0], (x1, y1)))
                    else:
                        segments.append((edge_pts[0], (x0, y0)))
                elif case == 10:
                    if z10 * z01 < 0:
                        segments.append((edge_pts[0], (x0, y1)))
                    else:
                        segments.append((edge_pts[0], (x1, y0)))

    if not segments:
        return []

    def dist2(a: tuple[float, float], b: tuple[float, float]) -> float:
        return (a[0] - b[0]) ** 2 + (a[1] - b[1]) ** 2

    used = [False] * len(segments)
    polylines: list[list[list[float]]] = []
    tol2 = (float(gx[-1] - gx[0]) / nx) ** 2 * 4.0

    for start in range(len(segments)):
        if used[start]:
            continue
        used[start] = True
        a0, a1 = segments[start]
        chain = [list(a0), list(a1)]
        changed = True
        while changed:
            changed = False
            tail = (chain[-1][0], chain[-1][1])
            head = (chain[0][0], chain[0][1])
            for k, seg in enumerate(segments):
                if used[k]:
                    continue
                s0, s1 = seg
                if dist2(tail, s0) < tol2:
                    chain.append(list(s1))
                    used[k] = True
                    changed = True
                elif dist2(tail, s1) < tol2:
                    chain.append(list(s0))
                    used[k] = True
                    changed = True
                elif dist2(head, s1) < tol2:
                    chain.insert(0, list(s0))
                    used[k] = True
                    changed = True
                elif dist2(head, s0) < tol2:
                    chain.insert(0, list(s1))
                    used[k] = True
                    changed = True
        if len(chain) >= 2:
            polylines.append(chain)
    return polylines


def _plot_limits_from_data(X2: np.ndarray, pad_frac: float = 0.12) -> tuple[float, float, float, float]:
    x0, x1 = float(np.min(X2[:, 0])), float(np.max(X2[:, 0]))
    y0, y1 = float(np.min(X2[:, 1])), float(np.max(X2[:, 1]))
    if abs(x1 - x0) < 1e-9:
        x0 -= 0.5
        x1 += 0.5
    if abs(y1 - y0) < 1e-9:
        y0 -= 0.5
        y1 += 0.5
    dx = (x1 - x0) * pad_frac
    dy = (y1 - y0) * pad_frac
    return x0 - dx, x1 + dx, y0 - dy, y1 + dy


def _decision_boundary_polylines(
    clf: object,
    x_min: float,
    x_max: float,
    y_min: float,
    y_max: float,
    n_grid: int = 160,
) -> list[list[list[float]]]:
    """Decision boundary in 2D: log-odds zero contour (binary) or class-change edges (K>2)."""
    gx = np.linspace(x_min, x_max, n_grid)
    gy = np.linspace(y_min, y_max, n_grid)
    xx, yy = np.meshgrid(gx, gy)
    pts = np.column_stack([xx.ravel(), yy.ravel()])

    classes = np.asarray(getattr(clf, "classes_", [0, 1]))
    if classes.size == 2 and hasattr(clf, "predict_log_proba"):
        logp = clf.predict_log_proba(pts)
        z = (logp[:, 1] - logp[:, 0]).reshape(len(gy), len(gx))
        return _marching_squares_contours(gx, gy, z, 0.0)

    pred = clf.predict(pts).reshape(len(gy), len(gx))
    segments: list[list[list[float]]] = []
    for j in range(len(gy)):
        for i in range(len(gx) - 1):
            if pred[j, i] != pred[j, i + 1]:
                xm = 0.5 * (gx[i] + gx[i + 1])
                segments.append([[float(xm), float(gy[j])], [float(xm), float(gy[j])]])
    for j in range(len(gy) - 1):
        for i in range(len(gx)):
            if pred[j, i] != pred[j + 1, i]:
                ym = 0.5 * (gy[j] + gy[j + 1])
                segments.append([[float(gx[i]), float(ym)], [float(gx[i]), float(ym)]])
    return segments


def _downsample_xy(x: np.ndarray, y: np.ndarray, max_pts: int = 200) -> tuple[np.ndarray, np.ndarray]:
    n = len(x)
    if n <= max_pts:
        return x, y
    idx = np.linspace(0, n - 1, max_pts).astype(int)
    return x[idx], y[idx]


VIZ_HOLDOUT_RANDOM_STATE = 42


def _stratified_holdout_indices(
    y: np.ndarray,
    *,
    min_epochs: int = 6,
) -> dict[str, Any] | None:
    from sklearn.model_selection import train_test_split

    y = np.asarray(y, dtype=np.int64)
    n = int(y.size)
    test_size = 0.25 if n >= 12 else 0.33
    if n < min_epochs:
        return None
    indices = np.arange(n, dtype=np.int64)
    try:
        idx_tr, idx_val = train_test_split(
            indices,
            test_size=test_size,
            random_state=VIZ_HOLDOUT_RANDOM_STATE,
            stratify=y,
        )
    except ValueError:
        idx_tr, idx_val = train_test_split(
            indices,
            test_size=test_size,
            random_state=VIZ_HOLDOUT_RANDOM_STATE,
            stratify=None,
        )
    return {
        "train_indices": np.asarray(idx_tr, dtype=np.int64),
        "eval_indices": np.asarray(idx_val, dtype=np.int64),
        "test_size": float(test_size),
        "n_train": int(len(idx_tr)),
        "n_eval": int(len(idx_val)),
    }


def _build_viz_context(
    main_clf: object,
    model_key: str,
    X: np.ndarray,
    y: np.ndarray,
    epoch_times: np.ndarray,
    action: str,
) -> dict[str, Any]:
    """
    Contexte unique pour toutes les visualisations NB/QDA.

    main_clf : classifieur persisté (joblib) — entraîné sur 100 % des époques étiquetées
    (train) ou chargé (predict).

    Métriques (confusion, ROC, calibration, log-proba) : mêmes époques d'évaluation ;
    train = hold-out stratifié ; prédictions du modèle persisté sur le fold de test.
    predict = toutes les époques étiquetées.

    Classement Fisher / frontières 2D : fit sur le split train uniquement (train).
    """
    X = np.asarray(X, dtype=np.float64)
    y = np.asarray(y, dtype=np.int64)
    epoch_times = np.asarray(epoch_times, dtype=np.float64)
    n = int(y.size)
    class_ids = [int(c) for c in np.asarray(getattr(main_clf, "classes_", np.unique(y)))]

    y_pred_all = np.asarray(main_clf.predict(X), dtype=np.int64)
    proba_all: np.ndarray | None = None
    log_proba_all: np.ndarray | None = None
    if hasattr(main_clf, "predict_proba"):
        proba_all = np.asarray(main_clf.predict_proba(X), dtype=np.float64)
    if hasattr(main_clf, "predict_log_proba"):
        log_proba_all = np.asarray(main_clf.predict_log_proba(X), dtype=np.float64)

    ctx: dict[str, Any] = {
        "ok": True,
        "action": action,
        "model_key": model_key,
        "main_clf": main_clf,
        "class_ids": class_ids,
        "n_epochs": n,
        "X_all": X,
        "y_all": y,
        "epoch_times_all": epoch_times,
        "y_pred_all": y_pred_all,
        "proba_all": proba_all,
        "log_proba_all": log_proba_all,
        "saved_model_note": (
            "joblib classifier fit on all labeled epochs"
            if action == "train"
            else "loaded joblib classifier"
        ),
    }

    if action == "train":
        split = _stratified_holdout_indices(y)
        if split is None:
            return {
                "ok": False,
                "error": f"Too few epochs ({n}) for unified hold-out evaluation (min 6).",
            }
        idx_tr = split["train_indices"]
        idx_val = split["eval_indices"]
        test_size = split["test_size"]
        X_train = X[idx_tr]
        y_train = y[idx_tr]
        X_eval = X[idx_val]
        y_eval = y[idx_val]
        epoch_times_eval = epoch_times[idx_val]
        eval_indices = idx_val
        train_indices = idx_tr
        y_pred_eval = y_pred_all[idx_val]
        proba_eval = proba_all[idx_val] if proba_all is not None else None
        log_proba_eval = log_proba_all[idx_val] if log_proba_all is not None else None
        metrics_evaluation = "holdout_stratified"
        metrics_description = (
            f"Hold-out stratified ({len(idx_val)} eval epochs, "
            f"{100.0 * test_size:.0f}% test, random_state={VIZ_HOLDOUT_RANDOM_STATE}); "
            f"predictions from saved classifier (fit on all {n} epochs)"
        )
        feature_fit_description = (
            f"Fisher ranking and 2D GNB/QDA boundaries fit on train split only "
            f"({len(idx_tr)} epochs)"
        )
    else:
        train_indices = np.arange(n, dtype=np.int64)
        eval_indices = train_indices.copy()
        X_train = X
        y_train = y
        X_eval = X
        y_eval = y
        epoch_times_eval = epoch_times
        y_pred_eval = y_pred_all
        proba_eval = proba_all
        log_proba_eval = log_proba_all
        metrics_evaluation = "labeled_epochs"
        metrics_description = f"All labeled epochs ({n} total) with loaded model"
        feature_fit_description = "All labeled epochs (predict)"

    ctx.update(
        {
            "train_indices": train_indices,
            "eval_indices": eval_indices,
            "X_train": X_train,
            "y_train": y_train,
            "X_eval": X_eval,
            "y_eval": y_eval,
            "epoch_times_eval": epoch_times_eval,
            "y_pred_eval": y_pred_eval,
            "proba_eval": proba_eval,
            "log_proba_eval": log_proba_eval,
            "metrics_evaluation": metrics_evaluation,
            "metrics_evaluation_description": metrics_description,
            "feature_fit_description": feature_fit_description,
        }
    )
    return ctx


def _viz_meta_from_context(ctx: dict[str, Any]) -> dict[str, Any]:
    return {
        "saved_model": ctx.get("saved_model_note", ""),
        "metrics_evaluation": ctx.get("metrics_evaluation"),
        "metrics_evaluation_description": ctx.get("metrics_evaluation_description"),
        "parameter_plots": (
            "Gaussian / ellipse parameters from sklearn attributes of the persisted classifier"
        ),
        "feature_ranking": ctx.get("feature_fit_description"),
        "holdout_random_state": (
            VIZ_HOLDOUT_RANDOM_STATE if ctx.get("action") == "train" else None
        ),
    }


def _metrics_eval_proba_split(
    clf: object,
    model_key: str,
    X: np.ndarray,
    y: np.ndarray,
    action: str,
    epoch_times: np.ndarray | None = None,
) -> dict[str, Any]:
    """Probabilités sur le jeu d'évaluation unifié (_build_viz_context)."""
    if epoch_times is None:
        epoch_times = np.zeros(len(y), dtype=np.float64)
    ctx = _build_viz_context(clf, model_key, X, y, epoch_times, action)
    if not ctx.get("ok"):
        return ctx
    if ctx["proba_eval"] is None:
        return {"ok": False, "error": "Classifier has no predict_proba (required for ROC)."}
    return {
        "ok": True,
        "y_true": ctx["y_eval"],
        "proba": ctx["proba_eval"],
        "class_ids": ctx["class_ids"],
        "evaluation": ctx["metrics_evaluation"],
        "evaluation_description": ctx["metrics_evaluation_description"],
    }


def _roc_curve_viz(ctx: dict[str, Any]) -> dict[str, Any]:
    """
    Courbes ROC OVR : sklearn.metrics.roc_curve + roc_auc_score par classe.
    """
    from sklearn.metrics import auc, roc_auc_score, roc_curve

    if not ctx.get("ok"):
        return {"ok": False, "error": ctx.get("error", "ROC evaluation failed.")}
    if ctx["proba_eval"] is None:
        return {"ok": False, "error": "Classifier has no predict_proba (required for ROC)."}

    model_key = str(ctx["model_key"])
    y_true = np.asarray(ctx["y_eval"], dtype=np.int64)
    proba = np.asarray(ctx["proba_eval"], dtype=np.float64)
    class_ids: list[int] = list(ctx["class_ids"])
    if len(class_ids) < 2:
        return {"ok": False, "error": "Need at least 2 classes for ROC curves."}

    class_to_col = {int(c): i for i, c in enumerate(class_ids)}
    curves_ovr: list[dict[str, Any]] = []

    for i, cid in enumerate(class_ids):
        col = class_to_col.get(int(cid))
        if col is None or col >= proba.shape[1]:
            continue
        y_bin = (y_true == cid).astype(np.int64)
        scores = proba[:, col]
        if len(np.unique(y_bin)) < 2:
            curves_ovr.append(
                {
                    "class_id": int(cid),
                    "class_index": int(i),
                    "auc": None,
                    "auc_note": "single class present in evaluation set",
                    "curve": [],
                }
            )
            continue
        fpr, tpr, _thresholds = roc_curve(y_bin, scores, pos_label=1)
        try:
            auc_val = float(roc_auc_score(y_bin, scores))
        except ValueError:
            auc_val = float(auc(fpr, tpr)) if len(fpr) > 1 else None
        fpr_s, tpr_s = _downsample_xy(fpr, tpr)
        curve_pts = [
            {"fpr": float(f), "tpr": float(t)} for f, t in zip(fpr_s.tolist(), tpr_s.tolist())
        ]
        curves_ovr.append(
            {
                "class_id": int(cid),
                "class_index": int(i),
                "auc": auc_val,
                "curve": curve_pts,
                "sklearn": "roc_curve + roc_auc_score (OvR)",
            }
        )

    macro_auc_ovr: float | None = None
    weighted_auc_ovr: float | None = None
    try:
        macro_auc_ovr = float(
            roc_auc_score(
                y_true,
                proba,
                multi_class="ovr",
                average="macro",
                labels=class_ids,
            )
        )
        weighted_auc_ovr = float(
            roc_auc_score(
                y_true,
                proba,
                multi_class="ovr",
                average="weighted",
                labels=class_ids,
            )
        )
    except ValueError:
        pass

    return {
        "ok": True,
        "model_key": model_key,
        "evaluation": ctx["metrics_evaluation"],
        "evaluation_description": ctx["metrics_evaluation_description"],
        "model_scope": "saved_joblib_classifier",
        "n_eval_epochs": int(len(y_true)),
        "class_labels": class_ids,
        "curves_ovr": curves_ovr,
        "macro_auc_ovr": macro_auc_ovr,
        "weighted_auc_ovr": weighted_auc_ovr,
        "sklearn_macro": "roc_auc_score(multi_class='ovr', average='macro')",
        "sklearn_weighted": "roc_auc_score(multi_class='ovr', average='weighted')",
    }


def _expected_calibration_error(y_bin: np.ndarray, y_prob: np.ndarray, n_bins: int = 10) -> float:
    """ECE binaire (moyenne |accuracy_bin - confidence_bin| pondérée)."""
    y_bin = np.asarray(y_bin, dtype=np.int64)
    y_prob = np.clip(np.asarray(y_prob, dtype=np.float64), 0.0, 1.0)
    if y_bin.size == 0:
        return 0.0
    edges = np.linspace(0.0, 1.0, n_bins + 1)
    ece = 0.0
    n = float(y_bin.size)
    for b in range(n_bins):
        lo, hi = float(edges[b]), float(edges[b + 1])
        if b == n_bins - 1:
            mask = (y_prob >= lo) & (y_prob <= hi)
        else:
            mask = (y_prob >= lo) & (y_prob < hi)
        if not np.any(mask):
            continue
        w = float(np.sum(mask)) / n
        ece += abs(float(np.mean(y_bin[mask])) - float(np.mean(y_prob[mask]))) * w
    return float(ece)


def _calibration_curve_points(y_bin: np.ndarray, y_prob: np.ndarray, n_bins: int) -> dict[str, Any]:
    from sklearn.calibration import calibration_curve
    from sklearn.metrics import brier_score_loss

    y_bin = np.asarray(y_bin, dtype=np.int64)
    y_prob = np.asarray(y_prob, dtype=np.float64)
    if len(np.unique(y_bin)) < 2:
        return {
            "points": [],
            "brier_score": None,
            "ece": None,
            "n_samples": int(y_bin.size),
        }
    frac_pos, mean_pred = calibration_curve(
        y_bin, y_prob, n_bins=n_bins, strategy="uniform"
    )
    points = [
        {
            "mean_predicted": float(mp),
            "fraction_positive": float(fp),
        }
        for fp, mp in zip(frac_pos, mean_pred)
    ]
    return {
        "points": points,
        "brier_score": float(brier_score_loss(y_bin, y_prob)),
        "ece": _expected_calibration_error(y_bin, y_prob, n_bins),
        "n_samples": int(y_bin.size),
        "sklearn": "sklearn.calibration.calibration_curve",
    }


def _calibration_viz(ctx: dict[str, Any]) -> dict[str, Any]:
    """
    Reliability diagram (OvR) : probabilités prédites vs fréquence réelle.
    sklearn.calibration.calibration_curve + brier_score_loss ;
    aperçu CalibratedClassifierCV(sigmoid) fit train split, évalué sur hold-out (train).
    """
    from sklearn.calibration import CalibratedClassifierCV

    if not ctx.get("ok"):
        return {"ok": False, "error": ctx.get("error", "Calibration evaluation failed.")}
    if ctx["proba_eval"] is None:
        return {"ok": False, "error": "Classifier has no predict_proba (required for calibration)."}

    model_key = str(ctx["model_key"])
    action = str(ctx["action"])
    X_train = ctx["X_train"]
    y_train = ctx["y_train"]
    y_true = np.asarray(ctx["y_eval"], dtype=np.int64)
    proba = np.asarray(ctx["proba_eval"], dtype=np.float64)
    class_ids: list[int] = list(ctx["class_ids"])
    n_bins = 10

    curves_ovr: list[dict[str, Any]] = []
    ece_uncal: list[float] = []
    brier_uncal: list[float] = []

    for i, cid in enumerate(class_ids):
        y_bin = (y_true == cid).astype(np.int64)
        scores = proba[:, i]
        uncal = _calibration_curve_points(y_bin, scores, n_bins)
        row: dict[str, Any] = {
            "class_id": int(cid),
            "class_index": int(i),
            "uncalibrated": uncal,
        }
        if uncal.get("ece") is not None:
            ece_uncal.append(float(uncal["ece"]))
        if uncal.get("brier_score") is not None:
            brier_uncal.append(float(uncal["brier_score"]))
        curves_ovr.append(row)

    calibrated_block: dict[str, Any] | None = None
    cal_error: str | None = None
    ece_cal: list[float] = []
    brier_cal: list[float] = []

    if action == "train" and len(y_train) >= 6:
        try:
            n_cv = int(min(3, len(np.unique(y_train)), len(y_train)))
            n_cv = max(2, n_cv)
            cal_clf = CalibratedClassifierCV(
                _make_classifier(model_key),
                method="sigmoid",
                cv=n_cv,
            )
            cal_clf.fit(X_train, y_train)
            X_eval = ctx["X_eval"]
            y_val = np.asarray(ctx["y_eval"], dtype=np.int64)
            cal_proba = cal_clf.predict_proba(X_eval)
            cal_class_ids = [int(c) for c in np.asarray(cal_clf.classes_)]
            cal_curves: list[dict[str, Any]] = []
            for i, cid in enumerate(cal_class_ids):
                col = i
                y_bin = (y_val == cid).astype(np.int64)
                cal_pts = _calibration_curve_points(y_bin, cal_proba[:, col], n_bins)
                cal_curves.append({"class_id": int(cid), "calibrated": cal_pts})
                if cal_pts.get("ece") is not None:
                    ece_cal.append(float(cal_pts["ece"]))
                if cal_pts.get("brier_score") is not None:
                    brier_cal.append(float(cal_pts["brier_score"]))
            for row in curves_ovr:
                cid = row["class_id"]
                match = next((c for c in cal_curves if c["class_id"] == cid), None)
                if match:
                    row["calibrated"] = match["calibrated"]
            calibrated_block = {
                "sklearn": "CalibratedClassifierCV(method='sigmoid')",
                "cv_folds": n_cv,
                "fit_data": "train split only (same hold-out as metrics)",
                "eval_data": "hold-out eval split",
                "not_persisted_in_joblib": True,
                "curves": cal_curves,
            }
        except Exception as ex:
            cal_error = str(ex)

    mean_ece_uncal = float(np.mean(ece_uncal)) if ece_uncal else None
    mean_ece_cal = float(np.mean(ece_cal)) if ece_cal else None
    mean_brier_uncal = float(np.mean(brier_uncal)) if brier_uncal else None
    mean_brier_cal = float(np.mean(brier_cal)) if brier_cal else None
    recommend = False
    if mean_ece_uncal is not None:
        recommend = mean_ece_uncal > 0.08
    if mean_brier_uncal is not None and mean_brier_cal is not None:
        recommend = recommend or (mean_brier_cal < mean_brier_uncal * 0.95)

    return {
        "ok": True,
        "model_key": model_key,
        "evaluation": ctx["metrics_evaluation"],
        "evaluation_description": ctx["metrics_evaluation_description"],
        "model_scope": "saved_joblib_classifier",
        "n_bins": n_bins,
        "n_eval_epochs": int(len(y_true)),
        "class_labels": class_ids,
        "curves_ovr": curves_ovr,
        "calibrated_classifier_cv": calibrated_block,
        "calibrated_error": cal_error,
        "mean_ece_uncalibrated": mean_ece_uncal,
        "mean_ece_calibrated": mean_ece_cal,
        "mean_brier_uncalibrated": mean_brier_uncal,
        "mean_brier_calibrated": mean_brier_cal,
        "recommend_calibrated_classifier_cv": bool(recommend),
        "note": (
            "GaussianNB is often poorly calibrated; consider CalibratedClassifierCV if ECE is high."
            if model_key == "gnb"
            else "Check reliability curves vs diagonal; CalibratedClassifierCV may help."
        ),
    }


def _feature_importance_viz(
    ctx: dict[str, Any],
    feature_names: list[str],
) -> dict[str, Any]:
    """
    Ratio signal/bruit par feature : mean_diff² / mean_class_variance.
    Référence sklearn : feature_selection.f_classif (ANOVA F).
    """
    from sklearn.feature_selection import f_classif

    if not ctx.get("ok"):
        return {"ok": False, "error": ctx.get("error", "Feature importance failed.")}

    model_key = str(ctx["model_key"])
    X = np.asarray(ctx["X_train"], dtype=np.float64)
    y = np.asarray(ctx["y_train"], dtype=np.int64)
    n_feat = int(X.shape[1])
    class_ids = [int(c) for c in np.unique(y)]
    names = list(feature_names)
    while len(names) < n_feat:
        names.append(f"feature_{len(names)}")

    f_scores = np.zeros(n_feat, dtype=np.float64)
    try:
        f_scores, _ = f_classif(X, y)
        f_scores = np.nan_to_num(f_scores, nan=0.0, posinf=0.0, neginf=0.0)
    except Exception:
        pass

    features_out: list[dict[str, Any]] = []
    for j in range(n_feat):
        means: list[float] = []
        vars_: list[float] = []
        for cid in class_ids:
            mask = y == cid
            col = X[mask, j].astype(np.float64)
            if col.size == 0:
                means.append(0.0)
                vars_.append(1e-18)
            else:
                means.append(float(np.mean(col)))
                vars_.append(float(np.var(col) + 1e-18))
        avg_var = float(np.mean(vars_))
        if len(class_ids) >= 2:
            if len(class_ids) == 2:
                mean_diff_sq = float((means[0] - means[1]) ** 2)
            else:
                acc = 0.0
                pairs = 0
                for i in range(len(class_ids)):
                    for k in range(i + 1, len(class_ids)):
                        acc += (means[i] - means[k]) ** 2
                        pairs += 1
                mean_diff_sq = float(acc / max(pairs, 1))
        else:
            mean_diff_sq = 0.0
        variance_ratio = float(mean_diff_sq / max(avg_var, 1e-18))

        per_class_stats: list[dict[str, float]] = []
        for i, cid in enumerate(class_ids):
            per_class_stats.append(
                {
                    "class_id": int(cid),
                    "mean": means[i],
                    "variance": vars_[i],
                }
            )

        features_out.append(
            {
                "index": int(j),
                "name": names[j],
                "variance_ratio": variance_ratio,
                "mean_diff_squared": mean_diff_sq,
                "mean_variance": avg_var,
                "per_class": per_class_stats,
                "f_classif": float(f_scores[j]),
            }
        )

    features_out.sort(key=lambda row: row["variance_ratio"], reverse=True)
    for rank, row in enumerate(features_out):
        row["rank"] = int(rank + 1)

    ratios = [row["variance_ratio"] for row in features_out]
    return {
        "ok": True,
        "model_key": model_key,
        "evaluation": "feature_ranking",
        "evaluation_description": ctx["feature_fit_description"],
        "data_scope": "train_split" if ctx["action"] == "train" else "all_labeled_epochs",
        "formula": "(mean_diff²) / mean_class_variance; mean_diff² = pairwise mean gaps² (multi-class)",
        "sklearn_reference": "feature_selection.f_classif (ANOVA F-statistic)",
        "n_features": n_feat,
        "n_classes": len(class_ids),
        "class_labels": class_ids,
        "ratio_max": float(max(ratios)) if ratios else 0.0,
        "features": features_out,
    }


def _log_proba_trials_viz(ctx: dict[str, Any]) -> dict[str, Any]:
    """
    Log-vraisemblance par trial/époque : sklearn predict_log_proba (par classe).
    Détection heuristique : marge log faible (ambigu), max log-proba bas (faible confiance).
    """
    if not ctx.get("ok"):
        return {"ok": False, "error": ctx.get("error", "Log-proba visualization failed.")}
    if ctx["log_proba_eval"] is None:
        return {"ok": False, "error": "Classifier has no predict_log_proba."}

    model_key = str(ctx["model_key"])
    y = np.asarray(ctx["y_eval"], dtype=np.int64)
    y_pred = np.asarray(ctx["y_pred_eval"], dtype=np.int64)
    log_proba = np.asarray(ctx["log_proba_eval"], dtype=np.float64)
    epoch_times = np.asarray(ctx["epoch_times_eval"], dtype=np.float64)
    eval_indices = np.asarray(ctx["eval_indices"], dtype=np.int64)
    class_ids: list[int] = list(ctx["class_ids"])
    n_trials = int(log_proba.shape[0])
    n_cls = int(log_proba.shape[1]) if log_proba.ndim == 2 else 0

    if n_trials == 0 or n_cls == 0:
        return {"ok": False, "error": "No trials for log-probability visualization."}

    margins: list[float] = []
    max_logs: list[float] = []
    for i in range(n_trials):
        row = log_proba[i]
        if n_cls > 1:
            top2 = np.partition(row, -2)[-2:]
            margins.append(float(np.max(top2) - np.min(top2)))
        else:
            margins.append(0.0)
        max_logs.append(float(np.max(row)))

    margins_arr = np.asarray(margins, dtype=np.float64)
    max_logs_arr = np.asarray(max_logs, dtype=np.float64)
    margin_thresh = float(np.percentile(margins_arr, 20.0)) if n_trials > 4 else 0.0
    if n_trials > 2 and float(np.std(max_logs_arr)) > 1e-12:
        max_thresh = float(np.mean(max_logs_arr) - 2.0 * np.std(max_logs_arr))
    else:
        max_thresh = float(np.min(max_logs_arr) - 1.0)

    trials_out: list[dict[str, Any]] = []
    n_mis, n_amb, n_low = 0, 0, 0
    for i in range(n_trials):
        lp_row = [float(log_proba[i, j]) for j in range(n_cls)]
        pred_idx = int(np.argmax(log_proba[i]))
        pred_cid = class_ids[pred_idx] if pred_idx < len(class_ids) else int(y_pred[i])
        mis = int(y[i]) != int(y_pred[i])
        amb = margins[i] <= margin_thresh
        low = max_logs[i] < max_thresh
        if mis:
            n_mis += 1
        if amb:
            n_amb += 1
        if low:
            n_low += 1
        orig_idx = int(eval_indices[i]) if i < len(eval_indices) else int(i)
        t_sec = float(epoch_times[i]) if i < len(epoch_times) else float(orig_idx)
        trials_out.append(
            {
                "trial_index": orig_idx,
                "eval_row_index": int(i),
                "time_sec": t_sec,
                "true_class_id": int(y[i]),
                "predicted_class_id": int(y_pred[i]),
                "predicted_class_index": pred_idx,
                "log_proba": lp_row,
                "margin_log": float(margins[i]),
                "max_log_proba": float(max_logs[i]),
                "is_misclassified": bool(mis),
                "is_ambiguous": bool(amb),
                "is_low_confidence": bool(low),
            }
        )

    return {
        "ok": True,
        "model_key": model_key,
        "sklearn": "predict_log_proba",
        "evaluation": ctx["metrics_evaluation"],
        "evaluation_description": ctx["metrics_evaluation_description"],
        "model_scope": "saved_joblib_classifier",
        "class_labels": class_ids,
        "n_trials": n_trials,
        "n_eval_epochs": n_trials,
        "eval_trial_indices": [int(i) for i in eval_indices.tolist()],
        "log_proba_min": float(np.min(log_proba)),
        "log_proba_max": float(np.max(log_proba)),
        "margin_threshold_ambiguous": margin_thresh,
        "max_log_proba_threshold_low": max_thresh,
        "trials": trials_out,
        "summary": {
            "n_misclassified": int(n_mis),
            "n_ambiguous": int(n_amb),
            "n_low_confidence": int(n_low),
            "mean_margin_log": float(np.mean(margins_arr)),
            "mean_max_log_proba": float(np.mean(max_logs_arr)),
        },
    }


def _confusion_matrix_viz(ctx: dict[str, Any]) -> dict[str, Any]:
    """
    Heatmap données : sklearn.metrics.confusion_matrix + precision_recall_fscore_support.
    Même jeu d'évaluation que ROC / calibration (_build_viz_context).
    """
    from sklearn.metrics import (
        accuracy_score,
        classification_report,
        confusion_matrix,
        precision_recall_fscore_support,
    )

    if not ctx.get("ok"):
        return {"ok": False, "error": ctx.get("error", "Confusion matrix evaluation failed.")}

    model_key = str(ctx["model_key"])
    class_ids: list[int] = list(ctx["class_ids"])
    if len(class_ids) < 2:
        return {"ok": False, "error": "Need at least 2 classes for confusion matrix."}

    y_true = np.asarray(ctx["y_eval"], dtype=np.int64)
    y_pred = np.asarray(ctx["y_pred_eval"], dtype=np.int64)

    cm = confusion_matrix(y_true, y_pred, labels=class_ids)
    row_sums = cm.sum(axis=1, keepdims=True).astype(np.float64)
    cm_row_norm = np.divide(
        cm.astype(np.float64),
        np.maximum(row_sums, 1.0),
        where=row_sums > 0,
    )

    prec, rec, f1, support = precision_recall_fscore_support(
        y_true, y_pred, labels=class_ids, zero_division=0
    )
    accuracy = float(accuracy_score(y_true, y_pred))
    macro_f1 = float(np.mean(f1)) if len(f1) else 0.0

    per_class: list[dict[str, Any]] = []
    for i, cid in enumerate(class_ids):
        tp = int(cm[i, i])
        fn = int(np.sum(cm[i, :]) - tp)
        fp = int(np.sum(cm[:, i]) - tp)
        tn = int(np.sum(cm) - tp - fn - fp)
        sup = int(support[i]) if i < len(support) else tp + fn
        tp_rate = float(rec[i]) if i < len(rec) else (float(tp / sup) if sup > 0 else 0.0)
        fn_rate = float(fn / sup) if sup > 0 else 0.0
        denom_fp = fp + tn
        fp_rate = float(fp / denom_fp) if denom_fp > 0 else 0.0

        per_class.append(
            {
                "class_id": int(cid),
                "class_index": int(i),
                "tp": tp,
                "fp": fp,
                "fn": fn,
                "tn": tn,
                "support": sup,
                "precision": float(prec[i]) if i < len(prec) else 0.0,
                "recall": float(rec[i]) if i < len(rec) else 0.0,
                "f1": float(f1[i]) if i < len(f1) else 0.0,
                "tp_rate": tp_rate,
                "fp_rate": fp_rate,
                "fn_rate": fn_rate,
            }
        )

    report_txt = classification_report(
        y_true, y_pred, labels=class_ids, zero_division=0, digits=3
    )

    return {
        "ok": True,
        "model_key": model_key,
        "evaluation": ctx["metrics_evaluation"],
        "evaluation_description": ctx["metrics_evaluation_description"],
        "model_scope": "saved_joblib_classifier",
        "n_eval_epochs": int(len(y_true)),
        "accuracy": accuracy,
        "accuracy_pct": float(accuracy * 100.0),
        "macro_f1": macro_f1,
        "class_labels": class_ids,
        "matrix_counts": cm.astype(int).tolist(),
        "matrix_row_normalized": cm_row_norm.tolist(),
        "per_class": per_class,
        "sklearn_classification_report": report_txt,
    }


def _covariance_scatter_viz(
    ctx: dict[str, Any],
    feature_names: list[str],
) -> dict[str, Any]:
    """
    2D scatter on top Fisher features; ellipses 1σ/2σ from sklearn μ, Σ du modèle persisté ;
    GNB/QDA boundaries fitted on train split 2D (train) or all epochs (predict).
    """
    if not ctx.get("ok"):
        return {"ok": False, "error": ctx.get("error", "Covariance scatter failed.")}

    main_clf = ctx["main_clf"]
    model_key = str(ctx["model_key"])
    X_train = np.asarray(ctx["X_train"], dtype=np.float64)
    y_train = np.asarray(ctx["y_train"], dtype=np.int64)
    X_eval = np.asarray(ctx["X_eval"], dtype=np.float64)
    y_eval = np.asarray(ctx["y_eval"], dtype=np.int64)
    y_pred_eval = np.asarray(ctx["y_pred_eval"], dtype=np.int64)

    n_feat = int(X_train.shape[1])
    if n_feat < 2:
        return {
            "ok": False,
            "error": "Need at least 2 features for 2D covariance scatter.",
        }

    idx = _top_discriminative_feature_indices(X_train, y_train, 2)
    f0, f1 = int(idx[0]), int(idx[1])
    names = list(feature_names)
    while len(names) < n_feat:
        names.append(f"feature_{len(names)}")

    X2_eval = X_eval[:, [f0, f1]].astype(np.float64)
    X2_train = X_train[:, [f0, f1]].astype(np.float64)
    class_ids = list(ctx["class_ids"])

    fisher_scores: list[dict[str, Any]] = []
    try:
        from sklearn.feature_selection import f_classif

        scores, _ = f_classif(X_train, y_train)
        scores = np.nan_to_num(scores, nan=0.0)
        for j in range(n_feat):
            fisher_scores.append({"index": int(j), "name": names[j], "score": float(scores[j])})
    except Exception:
        pass

    points: list[dict[str, Any]] = []
    for i in range(X_eval.shape[0]):
        points.append(
            {
                "x": float(X2_eval[i, 0]),
                "y": float(X2_eval[i, 1]),
                "class_id": int(y_eval[i]),
                "predicted": int(y_pred_eval[i]) if i < len(y_pred_eval) else int(y_eval[i]),
            }
        )

    classes_out: list[dict[str, Any]] = []
    for ki, cid in enumerate(class_ids):
        mean_m, cov_m = _class_mean_cov_2d(main_clf, model_key, ki, f0, f1)
        mask = y_eval == cid
        if np.any(mask):
            emp_pts = X2_eval[mask]
            emp_mean = np.mean(emp_pts, axis=0)
            emp_cov = np.cov(emp_pts.T) if emp_pts.shape[0] >= 2 else np.eye(2) * 1e-6
            if emp_cov.shape != (2, 2):
                emp_cov = np.eye(2) * 1e-6
            emp_cov.flat[::3] += 1e-9
        else:
            emp_mean = mean_m.copy()
            emp_cov = cov_m.copy()

        classes_out.append(
            {
                "class_id": int(cid),
                "class_index": int(ki),
                "mean": [float(mean_m[0]), float(mean_m[1])],
                "covariance": cov_m.tolist(),
                "ellipse_1sigma": _ellipse_polyline(mean_m, cov_m, 1.0),
                "ellipse_2sigma": _ellipse_polyline(mean_m, cov_m, 2.0),
                "empirical_mean": [float(emp_mean[0]), float(emp_mean[1])],
                "empirical_covariance": emp_cov.tolist(),
                "n_epochs": int(np.sum(mask)),
            }
        )

    x_min, x_max, y_min, y_max = _plot_limits_from_data(
        np.vstack([X2_eval, X2_train]) if X2_train.size else X2_eval
    )
    X2_fit = X2_train
    y_fit = y_train

    gnb_2d = _make_classifier("gnb")
    gnb_2d.fit(X2_fit, y_fit)

    qda_polylines: list[list[list[float]]] = []
    qda_error: str | None = None
    try:
        qda_2d = _make_classifier("qda")
        qda_2d.fit(X2_fit, y_fit)
        qda_polylines = _decision_boundary_polylines(qda_2d, x_min, x_max, y_min, y_max)
    except Exception as ex:
        qda_error = str(ex)

    gnb_polylines = _decision_boundary_polylines(gnb_2d, x_min, x_max, y_min, y_max)

    return {
        "ok": True,
        "model_key": model_key,
        "evaluation": ctx["metrics_evaluation"],
        "evaluation_description": ctx["metrics_evaluation_description"],
        "scatter_epochs": "eval_split" if ctx["action"] == "train" else "all_labeled_epochs",
        "ellipse_source": "saved_joblib_classifier (sklearn means_/covariances_ or theta_/var_)",
        "boundary_fit": ctx["feature_fit_description"],
        "feature_indices": [f0, f1],
        "feature_x": names[f0],
        "feature_y": names[f1],
        "fisher_scores": fisher_scores,
        "plot_limits": {"x_min": x_min, "x_max": x_max, "y_min": y_min, "y_max": y_max},
        "points": points,
        "classes": classes_out,
        "boundaries": {
            "gnb": {
                "label": "GNB (linear)",
                "polylines": gnb_polylines,
                "sklearn": "GaussianNB on 2D Fisher features (train split)",
            },
            "qda": {
                "label": "QDA (quadratic)",
                "polylines": qda_polylines,
                "sklearn": "QuadraticDiscriminantAnalysis on 2D Fisher features (train split)",
                "error": qda_error,
            },
        },
        "n_classes": len(class_ids),
        "n_epochs": int(X_eval.shape[0]),
        "n_epochs_scatter": int(X_eval.shape[0]),
    }


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: nbqda_run.py <work_directory>", file=sys.stderr)
        return 2

    work = Path(sys.argv[1]).resolve()
    result_path = work / "result.json"

    try:
        import joblib
        import mne
    except ImportError as e:
        _write_result(result_path, {"ok": False, "error": f"Missing Python package: {e}"})
        return 1

    try:
        meta_path = work / "meta.json"
        if not meta_path.is_file():
            _write_result(result_path, {"ok": False, "error": f"missing {meta_path}"})
            return 1

        meta = json.loads(meta_path.read_text(encoding="utf-8"))
        action = str(meta.get("action", "train")).lower()
        model_key = str(meta.get("model", "gnb")).lower()
        if model_key not in ("gnb", "qda"):
            model_key = "gnb"
        feature_mode = str(meta.get("feature_mode", "band_power")).lower()
        if feature_mode not in ("band_power", "channel_rms"):
            feature_mode = "band_power"
        label_mode = str(meta.get("label_mode", "time_segments")).lower()
        if label_mode not in ("time_segments", "markers"):
            label_mode = "time_segments"
        n_classes = int(meta.get("n_classes", 2))
        n_classes = max(2, min(8, n_classes))
        c = int(meta["n_channels"])
        t = int(meta["n_samples"])
        sfreq = float(meta["sfreq"])
        epoch_length_sec = float(meta.get("epoch_length_sec", 1.0))
        markers = meta.get("markers") or []
        if not isinstance(markers, list):
            markers = []

        eeg_path = work / "eeg.f32"
        if not eeg_path.is_file():
            _write_result(result_path, {"ok": False, "error": "missing eeg.f32"})
            return 1

        eeg_uv = np.fromfile(eeg_path, dtype=np.float32)
        if eeg_uv.size != c * t:
            _write_result(
                result_path,
                {"ok": False, "error": f"eeg.f32 size {eeg_uv.size} != C*T ({c}*{t})"},
            )
            return 1
        eeg_ct = eeg_uv.reshape(c, t)

        names = meta.get("channel_names")
        if isinstance(names, list) and len(names) >= c:
            ch_names = [str(names[i])[:32] for i in range(c)]
        else:
            ch_names = [f"CH{i + 1}" for i in range(c)]

        # MNE Raw (Volts)
        data_v = eeg_ct.astype(np.float64) * 1e-6
        info = mne.create_info(ch_names=ch_names, sfreq=sfreq, ch_types="eeg")
        raw = mne.io.RawArray(data_v, info, verbose=False)
        apply_safe_montage(raw)

        if label_mode == "markers" and not markers:
            label_mode = "time_segments"

        X, y, epoch_times, _starts = _extract_xy(
            eeg_ct, sfreq, feature_mode, label_mode, n_classes, markers, epoch_length_sec
        )
        n_epochs, n_feat = X.shape

        if n_epochs < n_classes * 2:
            _write_result(
                result_path,
                {
                    "ok": False,
                    "error": f"Too few epochs ({n_epochs}) for {n_classes} classes — shorten epoch or use longer recording.",
                },
            )
            return 1

        unique, counts = np.unique(y, return_counts=True)
        if len(unique) < 2:
            _write_result(
                result_path,
                {"ok": False, "error": "Need at least 2 classes with labeled epochs."},
            )
            return 1

        model_out = work / "model.joblib"
        meta_out = work / "model_meta.json"

        if action == "predict":
            model_path = Path(str(meta.get("model_path", model_out)))
            if not model_path.is_file():
                _write_result(
                    result_path,
                    {"ok": False, "error": f"No trained model at {model_path}. Run Train first."},
                )
                return 1
            clf = joblib.load(model_path)
            mm_path = model_path.parent / "model_meta.json"
            if mm_path.is_file():
                mm = json.loads(mm_path.read_text(encoding="utf-8"))
                feature_mode = str(mm.get("feature_mode", feature_mode))
                label_mode = str(mm.get("label_mode", label_mode))
                n_classes = int(mm.get("n_classes", n_classes))
        else:
            if model_key == "qda" and n_feat >= n_epochs:
                _write_result(
                    result_path,
                    {
                        "ok": False,
                        "error": f"QDA needs n_features ({n_feat}) < n_epochs ({n_epochs}). Use band_power or shorter epochs.",
                    },
                )
                return 1
            min_per_class = int(min(counts))
            if model_key == "qda" and n_feat >= min_per_class:
                _write_result(
                    result_path,
                    {
                        "ok": False,
                        "error": f"QDA needs n_features < min samples per class ({min_per_class}).",
                    },
                )
                return 1

            clf = _make_classifier(model_key)
            clf.fit(X, y)
            joblib.dump(clf, model_out)
            mm = {
                "model": model_key,
                "feature_mode": feature_mode,
                "label_mode": label_mode,
                "n_classes": n_classes,
                "n_features": int(n_feat),
                "feature_names": (
                    [b[0] for b in BANDS]
                    if feature_mode == "band_power"
                    else ch_names
                ),
            }
            meta_out.write_text(json.dumps(mm, ensure_ascii=False, indent=2), encoding="utf-8")

        y_pred = clf.predict(X)
        prob_list: list[list[float]] = []
        if hasattr(clf, "predict_proba"):
            proba = clf.predict_proba(X)
            prob_list = proba.tolist()

        train_acc = None
        if action == "train":
            train_acc = float(np.mean(y_pred == y))

        feature_names_out = (
            [b[0] for b in BANDS]
            if feature_mode == "band_power"
            else ch_names
        )
        viz_ctx = _build_viz_context(clf, model_key, X, y, epoch_times, action)
        gaussian_viz = _gaussian_params_from_classifier(
            clf, model_key, feature_names_out, X, y
        )
        if not viz_ctx.get("ok"):
            scatter_viz = {"ok": False, "error": viz_ctx.get("error", "Viz context failed.")}
            confusion_viz = scatter_viz
            roc_viz = scatter_viz
            log_proba_viz = scatter_viz
            feature_importance_viz = scatter_viz
            calibration_viz = scatter_viz
        else:
            scatter_viz = _covariance_scatter_viz(viz_ctx, feature_names_out)
            confusion_viz = _confusion_matrix_viz(viz_ctx)
            roc_viz = _roc_curve_viz(viz_ctx)
            log_proba_viz = _log_proba_trials_viz(viz_ctx)
            feature_importance_viz = _feature_importance_viz(viz_ctx, feature_names_out)
            calibration_viz = _calibration_viz(viz_ctx)
        viz_meta = _viz_meta_from_context(viz_ctx) if viz_ctx.get("ok") else {}

        summary_lines = [
            f"Model: {'Gaussian Naive Bayes' if model_key == 'gnb' else 'QDA'} (sklearn)",
            f"Action: {action}",
            f"Features: {feature_mode} ({n_feat} per epoch)",
            f"Labels: {label_mode}",
            f"Epochs: {n_epochs} × {epoch_length_sec:.2f} s",
            f"Classes: {n_classes}",
        ]
        if train_acc is not None:
            summary_lines.append(f"Training accuracy (resubstitution): {train_acc * 100:.1f}%")

        _write_result(
            result_path,
            {
                "ok": True,
                "error": None,
                "action": action,
                "model": model_key,
                "feature_mode": feature_mode,
                "label_mode": label_mode,
                "n_epochs": int(n_epochs),
                "n_features": int(n_feat),
                "n_classes": int(n_classes),
                "train_accuracy": train_acc,
                "summary": "\n".join(summary_lines),
                "epoch_times_sec": epoch_times.tolist(),
                "predictions": [int(p) for p in y_pred],
                "probabilities": prob_list,
                "class_counts": {int(u): int(c) for u, c in zip(unique, counts)},
                "model_path": str(model_out),
                "viz_meta": viz_meta,
                "gaussian_viz": gaussian_viz,
                "covariance_scatter_viz": scatter_viz,
                "confusion_matrix_viz": confusion_viz,
                "roc_curve_viz": roc_viz,
                "log_proba_trials_viz": log_proba_viz,
                "feature_importance_viz": feature_importance_viz,
                "calibration_viz": calibration_viz,
            },
        )
        return 0

    except Exception as e:
        _write_result(
            result_path,
            {"ok": False, "error": str(e), "traceback": traceback.format_exc()},
        )
        return 1


if __name__ == "__main__":
    sys.exit(main())
