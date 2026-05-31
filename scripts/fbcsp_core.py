"""FBCSP core — filter bank, per-band CSP, feature selection, final classifier."""
from __future__ import annotations

import re
from typing import Any

import numpy as np


def parse_frequency_bands(text: str) -> list[tuple[float, float]]:
    """Parse '4-8, 8-12, 12-16' into [(4,8), (8,12), ...]."""
    bands: list[tuple[float, float]] = []
    for part in re.split(r"[,;\s]+", str(text).strip()):
        if not part:
            continue
        m = re.match(r"^([\d.]+)\s*[-–]\s*([\d.]+)$", part)
        if m:
            f0, f1 = float(m.group(1)), float(m.group(2))
            if f1 > f0:
                bands.append((f0, f1))
        else:
            m2 = re.match(r"^([\d.]+)\s+([\d.]+)$", part)
            if m2:
                f0, f1 = float(m2.group(1)), float(m2.group(2))
                if f1 > f0:
                    bands.append((f0, f1))
    if not bands:
        bands = [(4, 8), (8, 12), (12, 16), (16, 20), (20, 24), (24, 28), (28, 32)]
    return bands


def default_bands_text() -> str:
    return "4-8, 8-12, 12-16, 16-20, 20-24, 24-28, 28-32"


def apply_filter_bank(
    data: np.ndarray,
    sfreq: float,
    bands: list[tuple[float, float]],
    design: str = "butterworth",
    order: int = 4,
) -> tuple[np.ndarray, list[str]]:
    """Band-pass each band -> (n_trials, n_bands, n_channels, n_times)."""
    from scipy.signal import butter, cheby1, sosfiltfilt, firwin, filtfilt

    if data.ndim != 3:
        raise ValueError(f"Expected 3D epochs (trials, ch, time), got {data.shape}")
    n_trials, n_ch, n_times = data.shape
    design_key = str(design).lower().replace(" ", "")
    order = int(max(1, min(12, order)))
    stacks: list[np.ndarray] = []
    labels: list[str] = []

    for f0, f1 in bands:
        if f1 >= sfreq / 2.0 - 0.5:
            continue
        label = f"{f0:g}-{f1:g}"
        if design_key.startswith("fir"):
            nyq = sfreq / 2.0
            taps = firwin(
                numtaps=min(255, n_times - 1),
                pass_zero=False,
                fs=sfreq,
                cutoff=[f0, f1],
                width=0.5,
            )
            filt = np.empty_like(data)
            for tr in range(n_trials):
                for ch in range(n_ch):
                    filt[tr, ch] = filtfilt(taps, [1.0], data[tr, ch])
        elif design_key.startswith("cheby"):
            sos = cheby1(order, 0.5, [f0, f1], btype="band", fs=sfreq, output="sos")
            filt = sosfiltfilt(sos, data, axis=-1)
        else:
            sos = butter(order, [f0, f1], btype="band", fs=sfreq, output="sos")
            filt = sosfiltfilt(sos, data, axis=-1)
        stacks.append(filt.astype(np.float64))
        labels.append(label)

    if not stacks:
        sos = butter(order, [8.0, 30.0], btype="band", fs=sfreq, output="sos")
        filt = sosfiltfilt(sos, data, axis=-1)
        return filt[:, np.newaxis, :, :].astype(np.float32), ["8-30"]
    out = np.stack(stacks, axis=1).astype(np.float32)
    return out, labels


def _csp_features_one_band(X: np.ndarray, y: np.ndarray, m: int) -> tuple[np.ndarray, Any]:
    from mne.decoding import CSP

    m_use = int(max(1, min(m, X.shape[1] - 1)))
    csp = CSP(n_components=m_use, reg=None, log=True, norm_trace=False)
    feat = csp.fit_transform(X, y)
    return feat.astype(np.float64), csp


def extract_fbcsp_features(
    X: np.ndarray,
    y: np.ndarray,
    m_components: int = 4,
    band_labels: list[str] | None = None,
) -> tuple[np.ndarray, list[Any], list[str]]:
    """X: (n, bands, ch, time) -> (n, bands*m) features + fitted CSP list."""
    if X.ndim != 4:
        raise ValueError(f"FBCSP expects 4D filter-bank tensor, got {X.shape}")
    n_bands = X.shape[1]
    if band_labels is None or len(band_labels) != n_bands:
        band_labels = [f"band{b}" for b in range(n_bands)]
    parts: list[np.ndarray] = []
    csps: list[Any] = []
    for b in range(n_bands):
        feat, csp = _csp_features_one_band(X[:, b], y, m_components)
        parts.append(feat)
        csps.append(csp)
    F = np.hstack(parts)
    return F, csps, band_labels


def select_features(
    F: np.ndarray,
    y: np.ndarray,
    method: str,
    k: int,
) -> tuple[np.ndarray, np.ndarray, Any]:
    """Return F_selected, feature_indices, selector object."""
    k = int(max(1, min(k, F.shape[1])))
    method_key = str(method).lower().replace(" ", "").replace("_", "")
    if "lasso" in method_key:
        from sklearn.linear_model import LogisticRegression

        clf = LogisticRegression(penalty="l1", solver="saga", C=0.1, max_iter=4000, random_state=42)
        clf.fit(F, y)
        coef = np.abs(clf.coef_).sum(axis=0)
        idx = np.argsort(coef)[-k:]
        idx = np.sort(idx)
        return F[:, idx], idx, {"method": "lasso", "coef": coef, "model": clf}
    if "anova" in method_key or "fvalue" in method_key:
        from sklearn.feature_selection import SelectKBest, f_classif

        sel = SelectKBest(f_classif, k=k)
        F_sel = sel.fit_transform(F, y)
        return F_sel, sel.get_support(indices=True), sel
    from sklearn.feature_selection import mutual_info_classif

    mi = mutual_info_classif(F, y, random_state=42)
    idx = np.argsort(mi)[-k:]
    idx = np.sort(idx)
    return F[:, idx], idx, {"method": "mibif", "scores": mi}


def build_final_classifier(name: str):
    key = str(name).lower()
    if "lda" in key:
        from sklearn.discriminant_analysis import LinearDiscriminantAnalysis

        return LinearDiscriminantAnalysis()
    if "xgb" in key or "boost" in key:
        try:
            from xgboost import XGBClassifier

            return XGBClassifier(
                n_estimators=64,
                max_depth=4,
                learning_rate=0.1,
                use_label_encoder=False,
                eval_metric="logloss",
                random_state=42,
            )
        except ImportError:
            pass
    from sklearn.svm import SVC

    return SVC(kernel="linear", probability=True, C=1.0, random_state=42)


def band_importance_from_selector(
    feature_indices: np.ndarray,
    m_components: int,
    n_bands: int,
    selector_scores: np.ndarray | None = None,
) -> np.ndarray:
    """Aggregate per-band importance from selected feature indices."""
    scores = np.zeros(n_bands, dtype=np.float64)
    for j, fi in enumerate(feature_indices):
        band_i = int(fi // m_components)
        if 0 <= band_i < n_bands:
            w = 1.0
            if selector_scores is not None and int(fi) < len(selector_scores):
                w = float(selector_scores[int(fi)])
            scores[band_i] += w
    if scores.sum() <= 0:
        counts = np.zeros(n_bands)
        for fi in feature_indices:
            counts[int(fi // m_components)] += 1
        scores = counts.astype(np.float64)
    if scores.max() > 0:
        scores /= scores.max()
    return scores


def fit_fbcsp_pipeline(
    X: np.ndarray,
    y: np.ndarray,
    *,
    m_components: int = 4,
    selection_method: str = "mibif",
    k_features: int = 10,
    final_classifier: str = "svm",
    band_labels: list[str] | None = None,
) -> dict[str, Any]:
    F, csps, labels = extract_fbcsp_features(X, y, m_components, band_labels)
    F_sel, idx, sel = select_features(F, y, selection_method, k_features)
    clf = build_final_classifier(final_classifier)
    clf.fit(F_sel, y)
    mi_scores = None
    if isinstance(sel, dict) and "scores" in sel:
        mi_scores = sel["scores"]
    band_scores = band_importance_from_selector(idx, m_components, X.shape[1], mi_scores)
    return {
        "csps": csps,
        "band_labels": labels,
        "feature_indices": idx,
        "selector": sel,
        "classifier": clf,
        "m_components": m_components,
        "band_scores": band_scores,
        "n_bands": int(X.shape[1]),
        "n_channels": int(X.shape[2]),
    }


def transform_fbcsp(X: np.ndarray, state: dict[str, Any]) -> np.ndarray:
    m = int(state["m_components"])
    parts = []
    for b, csp in enumerate(state["csps"]):
        parts.append(csp.transform(X[:, b]))
    F = np.hstack(parts)
    return F[:, state["feature_indices"]]


def predict_fbcsp(X: np.ndarray, state: dict[str, Any]) -> np.ndarray:
    F = transform_fbcsp(X, state)
    return state["classifier"].predict(F)
