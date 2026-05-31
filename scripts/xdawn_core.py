"""xDAWN core — spatial SSNR filters, enhanced epochs, ERP curves, BLDA classifier."""
from __future__ import annotations

from typing import Any

import numpy as np


def _align_epochs_with_labels(
    X: np.ndarray, epochs_keep_indices: np.ndarray | None, y: np.ndarray
) -> tuple[np.ndarray, np.ndarray]:
    """Subset epoch rows to match label vector."""
    if epochs_keep_indices is not None:
        idx = np.asarray(epochs_keep_indices, dtype=np.int64)
        X = X[idx]
    if X.shape[0] != y.shape[0]:
        n = min(X.shape[0], y.shape[0])
        X = X[:n]
        y = y[:n]
    keep = y >= 0
    return X[keep], y[keep].astype(np.int64)


def _fit_xdawn_mne(
    X: np.ndarray,
    y: np.ndarray,
    n_components: int,
    signal_estimator: str,
) -> tuple[Any, np.ndarray, dict]:
    from mne.decoding import XdawnTransformer

    est = str(signal_estimator).lower().replace(" ", "")
    reg = "oas" if est in ("lmmse", "lmms", "mmse") else None
    kwargs: dict[str, Any] = {"n_components": int(n_components)}
    if reg is not None:
        kwargs["reg"] = reg
    xt = XdawnTransformer(**kwargs)
    xt.fit(X, y)
    Xf = xt.transform(X)
    state = {
        "backend": "mne_xdawn_transformer",
        "n_components": int(n_components),
        "signal_estimator": signal_estimator,
        "transformer": xt,
        "filters_": np.asarray(getattr(xt, "filters_", [])),
        "n_classes": int(len(np.unique(y))),
    }
    return xt, Xf.astype(np.float32), state


def _fit_xdawn_fallback(
    X: np.ndarray,
    y: np.ndarray,
    n_components: int,
) -> tuple[dict, np.ndarray, dict]:
    """GED-style spatial filters: maximize target ERP energy vs non-target."""
    n_epochs, n_ch, n_t = X.shape
    m = int(max(1, min(n_components, n_ch)))
    y = y.astype(np.int64)
    erp_tgt = X[y == 1].mean(axis=0) if np.any(y == 1) else X.mean(axis=0)
    erp_nt = X[y == 0].mean(axis=0) if np.any(y == 0) else X.mean(axis=0)
    sig = erp_tgt - erp_nt
    cov_sig = np.cov(sig.reshape(n_ch, -1))
    cov_noise = np.cov((X - X.mean(axis=0, keepdims=True)).reshape(n_epochs, n_ch * n_t).T)
    cov_noise += 1e-6 * np.eye(n_ch)
    try:
        w, _ = np.linalg.eig(np.linalg.pinv(cov_noise) @ cov_sig)
        order = np.argsort(-np.real(w))
        filters = np.real(w[:, order[:m]]).T  # (m, n_ch)
    except np.linalg.LinAlgError:
        filters = np.eye(m, n_ch, dtype=np.float64)[:, :n_ch]

    Xf = np.empty((n_epochs, m, n_t), dtype=np.float32)
    for tr in range(n_epochs):
        for fi in range(m):
            Xf[tr, fi] = (filters[fi] @ X[tr]).astype(np.float32)

    state = {
        "backend": "fallback_ged",
        "n_components": m,
        "signal_estimator": "averaging",
        "filters": filters.astype(np.float64),
        "erp_target": erp_tgt.astype(np.float64),
        "erp_nontarget": erp_nt.astype(np.float64),
        "n_classes": 2,
    }
    return state, Xf, state


def apply_xdawn_state(X: np.ndarray, state: dict) -> np.ndarray:
    if state.get("backend") == "mne_xdawn_transformer":
        xt = state["transformer"]
        return xt.transform(X).astype(np.float32)
    filters = np.asarray(state["filters"], dtype=np.float64)
    n_epochs, n_ch, n_t = X.shape
    m = filters.shape[0]
    out = np.empty((n_epochs, m, n_t), dtype=np.float32)
    for tr in range(n_epochs):
        for fi in range(m):
            out[tr, fi] = (filters[fi] @ X[tr]).astype(np.float32)
    return out


def fit_transform_xdawn(
    X: np.ndarray,
    y: np.ndarray,
    n_components: int = 4,
    signal_estimator: str = "averaging",
    keep_indices: np.ndarray | None = None,
) -> tuple[dict, np.ndarray]:
    X, y = _align_epochs_with_labels(X, keep_indices, y)
    if X.shape[0] < 4 or len(np.unique(y)) < 2:
        raise ValueError("xDAWN needs at least 4 epochs and 2 classes (target / non-target).")
    m = int(max(1, min(n_components, X.shape[1])))
    try:
        xt, Xf, state = _fit_xdawn_mne(X, y, m, signal_estimator)
        state["transformer"] = xt
        return state, Xf
    except Exception:
        _, Xf, state = _fit_xdawn_fallback(X, y, m)
        return state, Xf


def times_ms_from_epoch_window(tmin: float, n_times: int, sfreq: float) -> np.ndarray:
    return (float(tmin) + np.arange(n_times) / float(sfreq)) * 1000.0


def compute_erp_curves(
    X: np.ndarray,
    y: np.ndarray,
    times_ms: np.ndarray,
    display_mode: str = "xdawn_filter_1",
    xdawn_state: dict | None = None,
    raw_channel: int = 0,
    show_baseline: bool = True,
) -> dict:
    """Average target (green) vs non-target (red) ERP traces."""
    y = y.astype(np.int64)
    if xdawn_state is not None and str(display_mode).lower().startswith("xdawn"):
        idx = 0
        if "filter" in display_mode.lower():
            parts = display_mode.lower().replace("xdawn", "").replace("spatial", "").replace("filter", "")
            digits = "".join(c for c in parts if c.isdigit())
            if digits:
                idx = max(0, int(digits) - 1)
        if X.ndim == 3 and X.shape[1] > idx:
            trace_src = X
            ch_idx = idx
        else:
            trace_src = apply_xdawn_state(X, xdawn_state)
            ch_idx = min(idx, trace_src.shape[1] - 1)
    else:
        mode = str(display_mode).lower()
        if "cz" in mode or "raw" in mode:
            ch_idx = raw_channel
        else:
            ch_idx = raw_channel
        trace_src = X

    tgt = trace_src[y == 1]
    nt = trace_src[y == 0]
    if tgt.size == 0 or nt.size == 0:
        raise ValueError("Need both target and non-target trials for ERP curves.")

    curve_target = tgt[:, ch_idx].mean(axis=0)
    curve_nontarget = nt[:, ch_idx].mean(axis=0)
    if show_baseline:
        mask = times_ms < 0.0
        if np.any(mask):
            b0 = float(np.mean(curve_target[mask]))
            b1 = float(np.mean(curve_nontarget[mask]))
            curve_target = curve_target - b0
            curve_nontarget = curve_nontarget - b1

    return {
        "times_ms": times_ms.astype(np.float64).tolist(),
        "curve_target": curve_target.astype(np.float64).tolist(),
        "curve_nontarget": curve_nontarget.astype(np.float64).tolist(),
        "display_mode": display_mode,
        "channel_index": int(ch_idx),
        "n_target": int(tgt.shape[0]),
        "n_nontarget": int(nt.shape[0]),
        "p300_ms": 300.0,
    }


def fit_blda(X: np.ndarray, y: np.ndarray) -> dict:
    """Bayesian-style LDA via sklearn shrinkage."""
    from sklearn.discriminant_analysis import LinearDiscriminantAnalysis

    clf = LinearDiscriminantAnalysis(solver="lsqr", shrinkage="auto")
    clf.fit(X, y)
    return {"classifier": clf, "backend": "blda"}


def predict_blda(X: np.ndarray, state: dict) -> np.ndarray:
    return state["classifier"].predict(X)


def build_xdawn_classifier_spec(classifier: str = "blda") -> dict:
    key = str(classifier).lower().replace(" ", "")
    if key in ("svm", "linear", "svm_linear"):
        return {"backend": "svm", "kernel": "linear", "C": 1.0, "trained": False}
    return {"backend": "blda", "trained": False}


def fit_xdawn_classifier_pipeline(
    X: np.ndarray,
    y: np.ndarray,
    spec: dict,
    xdawn_state: dict | None = None,
) -> dict:
    """Fit BLDA or linear SVM on vectorized xDAWN-enhanced features."""
    spec = dict(spec)
    backend = str(spec.get("backend", "blda")).lower()
    if xdawn_state is not None and X.ndim == 3:
        X = apply_xdawn_state(X, xdawn_state)
    if X.ndim == 3:
        X = X.reshape(X.shape[0], -1)

    if backend == "blda":
        clf_state = fit_blda(X, y)
        blob = {"xdawn_classifier": clf_state, "spec": spec, "xdawn_state": xdawn_state}
    else:
        from sklearn.svm import SVC

        clf = SVC(kernel="linear", C=float(spec.get("C", 1.0)), probability=True, random_state=42)
        clf.fit(X, y)
        blob = {"xdawn_classifier": {"classifier": clf, "backend": "svm"}, "spec": spec, "xdawn_state": xdawn_state}

    return blob


def predict_xdawn_classifier(X: np.ndarray, blob: dict) -> np.ndarray:
    spec = blob.get("spec", {})
    state = blob.get("xdawn_state")
    xd = blob.get("xdawn_classifier", {})
    if state is not None and X.ndim == 3:
        X = apply_xdawn_state(X, state)
    if X.ndim == 3:
        X = X.reshape(X.shape[0], -1)
    if xd.get("backend") == "blda":
        return predict_blda(X, xd)
    return xd["classifier"].predict(X)
