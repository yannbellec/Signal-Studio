"""NEURICA stability options applied after ICA fit (see meta.json keys from FastIca)."""
from __future__ import annotations

from typing import Any

import numpy as np


def _dtype_for(meta: dict[str, Any]) -> type[np.floating]:
    s = str(meta.get("ica_stability_precision", "float32")).lower()
    return np.float32 if "32" in s else np.float64


def _as_floating_dtype(x: np.ndarray, dtype: type[np.floating]) -> np.ndarray:
    return np.asarray(x, dtype=dtype)


def _tikhonov_b(xc_uv: np.ndarray, s_uv: np.ndarray, lam: float) -> np.ndarray:
    c, t = int(xc_uv.shape[0]), int(xc_uv.shape[1])
    cov = (xc_uv @ xc_uv.T) / max(1, t - 1)
    r = np.asarray(cov, dtype=np.float64) + float(lam) * np.eye(c, dtype=np.float64)
    return (np.asarray(s_uv, dtype=np.float64) @ np.asarray(xc_uv, dtype=np.float64).T) @ np.linalg.inv(r)


def _gram_schmidt_rows(b: np.ndarray) -> np.ndarray:
    b = np.asarray(b, dtype=np.float64).copy()
    k = int(b.shape[0])
    for i in range(k):
        for j in range(i):
            d = float(np.dot(b[j], b[j])) + 1e-30
            b[i] -= (float(np.dot(b[i], b[j])) / d) * b[j]
        n = float(np.linalg.norm(b[i]))
        if n > 1e-30:
            b[i] /= n
    return b


def _symmetric_rows(b: np.ndarray) -> np.ndarray:
    b = np.asarray(b, dtype=np.float64)
    g = b @ b.T
    try:
        w, v = np.linalg.eigh(g + np.eye(g.shape[0], dtype=np.float64) * 1e-18)
        w = np.maximum(w, 1e-30)
        gmh = (v * (w ** (-0.5))) @ v.T
        return gmh @ b
    except Exception:
        return b


def _orthogonalize_rows(b: np.ndarray, mode: str) -> np.ndarray:
    m = str(mode or "none").strip().lower()
    if m in ("none", "off", ""):
        return b
    if m in ("gram", "gram-schmidt", "gram_schmidt", "gs", "gramschmidt"):
        return _gram_schmidt_rows(b)
    if m in ("symmetric", "sym", "symmetric_rows"):
        return _symmetric_rows(b)
    if m in ("qr",):
        # Row-wise orthonormal basis in R^C (same row count as B); numerically close to a QR viewpoint.
        return _gram_schmidt_rows(b)
    return b


def _maybe_condition_note(b_core: np.ndarray, meta: dict, out: dict[str, Any]) -> None:
    if not bool(meta.get("ica_stability_cond_monitor", False)):
        return
    thr = float(meta.get("ica_stability_cond_threshold", 1.0e12))
    b = np.asarray(b_core, dtype=np.float64)
    try:
        c = float(np.linalg.cond(b)) if b.size else 1.0
    except Exception:
        c = float("nan")
    out["condition_number_est"] = c
    out["condition_number_threshold"] = thr
    if np.isfinite(c) and c > thr:
        out["condition_number_warn"] = True


def _sign_flip(s_uv: np.ndarray, b_core: np.ndarray, mode: str) -> tuple[np.ndarray, np.ndarray]:
    m = str(mode or "none").strip().lower()
    s = np.asarray(s_uv, dtype=np.float64).copy()
    b = np.asarray(b_core, dtype=np.float64).copy()
    k = int(s.shape[0])
    if m in ("none", "off", ""):
        return s, b
    if m in ("max_abs", "maxabs", "absmax"):
        for i in range(k):
            row = s[i]
            j = int(np.argmax(np.abs(row)))
            if float(row[j]) < 0.0:
                s[i] *= -1.0
                b[i] *= -1.0
        return s, b
    if m in ("pos_kurtosis", "positive_kurtosis", "kurtosis_pos"):
        t = max(4, int(s.shape[1]))
        m2 = np.mean(s * s, axis=1) + 1e-12
        m4 = np.mean(s**4, axis=1)
        kurt = m4 / (m2 * m2) - 3.0
        for i in range(k):
            if float(kurt[i]) < 0.0:
                s[i] *= -1.0
                b[i] *= -1.0
        return s, b
    return s, b


def _dominant_freq_score(s_row: np.ndarray, sfreq: float) -> float:
    x = np.asarray(s_row, dtype=np.float64) - float(np.mean(s_row))
    t = int(x.size)
    if t < 8:
        return 0.0
    spec = np.abs(np.fft.rfft(x))
    if spec.size < 2:
        return 0.0
    freqs = np.fft.rfftfreq(t, d=1.0 / max(float(sfreq), 1e-6))
    j = int(1 + np.argmax(spec[1:]))
    return float(freqs[j]) if j < freqs.size else 0.0


def _sort_perm(s_uv: np.ndarray, mode: str, sfreq: float) -> np.ndarray:
    m = str(mode or "user").strip().lower()
    s = np.asarray(s_uv, dtype=np.float64)
    k = int(s.shape[0])
    if k < 2:
        return np.arange(k, dtype=int)
    if m in ("user", "as_fitted", "none", "identity"):
        return np.arange(k, dtype=int)
    if m in ("kurtosis",):
        m2 = np.mean(s * s, axis=1) + 1e-12
        m4 = np.mean(s**4, axis=1)
        kurt = np.abs(m4 / (m2 * m2) - 3.0)
        return np.argsort(-kurt)
    if m in ("variance", "var"):
        v = np.var(s, axis=1)
        return np.argsort(-v)
    if m in ("neg_entropy", "negentropy", "neg-entropy", "entropy"):
        m2 = np.mean(s * s, axis=1) + 1e-12
        m4 = np.mean(s**4, axis=1)
        ne = -(m4 / (m2 * m2))
        return np.argsort(ne)
    if m in ("dominant_frequency", "dom_freq", "frequency", "peakfreq"):
        scores = np.array([_dominant_freq_score(s[i], sfreq) for i in range(k)], dtype=np.float64)
        return np.argsort(-scores)
    return np.arange(k, dtype=int)


def apply_neurica_stability_postprocess(
    meta: dict[str, Any],
    xc_uv: np.ndarray,
    s_uv: np.ndarray,
    b_core: np.ndarray,
    sfreq: float,
) -> tuple[np.ndarray, np.ndarray, dict[str, Any]]:
    """Return possibly updated (s_uv, b_core) and a small diagnostics dict."""
    out: dict[str, Any] = {}
    want = _dtype_for(meta)
    s = _as_floating_dtype(s_uv, np.float64)
    b = _as_floating_dtype(b_core, np.float64)
    xc = _as_floating_dtype(xc_uv, np.float64)

    wreg = str(meta.get("ica_stability_w_reg", "none")).strip().lower()
    if wreg in ("tikhonov", "ridge", "on", "yes"):
        lam = float(meta.get("ica_stability_w_tikhonov_lambda", 1e-6))
        lam = max(1e-18, min(1e-2, lam))
        b = _tikhonov_b(xc, s, lam)
        s = b @ xc
        out["w_regularization"] = "tikhonov"
        out["w_tikhonov_lambda"] = lam
    else:
        out["w_regularization"] = "none"

    ortho = str(meta.get("ica_stability_orthogonalization", "none")).strip().lower()
    if ortho not in ("none", "off", ""):
        b = _orthogonalize_rows(b, ortho)
        s = b @ xc
        out["orthogonalization"] = ortho

    _maybe_condition_note(b, meta, out)

    s, b = _sign_flip(s, b, str(meta.get("ica_stability_sign_flip", "none")))

    perm = _sort_perm(s, str(meta.get("ica_stability_sort", "user")), sfreq)
    if perm.size and (not np.array_equal(perm, np.arange(int(s.shape[0])))):
        s = s[perm, :]
        b = b[perm, :]
        out["component_sort"] = str(meta.get("ica_stability_sort", "user"))
        out["component_sort_perm"] = [int(x) for x in perm.tolist()]

    out["precision_compute"] = "float32" if want == np.float32 else "float64"

    return s.astype(np.float64), b.astype(np.float64), out


def apply_fastica_symmetric_decorrelation_prefit(meta: dict[str, Any], fit_params: dict[str, Any]) -> None:
    """If enabled, force sklearn FastICA parallel path (symmetric decorrelation) regardless of menu deflation."""
    if not bool(meta.get("ica_stability_symmetric_decorrelation", False)):
        return
    if str(fit_params.get("algorithm", "")) in ("deflation", "parallel"):
        fit_params["algorithm"] = "parallel"
