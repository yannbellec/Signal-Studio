"""
Post-ICA rejection / cleanup applied to exported sources and mixing (after stability + column normalize).
Reads keys from meta.json written by FastIca (ica_rejection_*).
"""

from __future__ import annotations

import math
from typing import Any, Dict, List, Tuple

import numpy as np

_STRATEGIES = (
    "subtract_wx",
    "zero_activation",
    "soft_threshold",
    "wavelet_shrink",
    "selective_frequency",
    "robust_subtract",
)


def _parse_manual_indices(s: str, k_ic: int) -> List[int]:
    out: List[int] = []
    for part in str(s).replace(";", ",").split(","):
        part = part.strip()
        if not part:
            continue
        try:
            v = int(part)
        except ValueError:
            continue
        if 0 <= v < k_ic:
            out.append(v)
    return sorted(set(out))


def _auto_reject_indices(s_uv: np.ndarray) -> List[int]:
    """Heuristic: highest |excess kurtosis| among IC rows, up to ~15% of K (min 1, max 5)."""
    k_ic, _t = s_uv.shape
    if k_ic <= 0:
        return []
    n_take = int(max(1, min(5, max(1, round(0.15 * k_ic)))))
    x = s_uv.astype(np.float64, copy=False)
    m = x.mean(axis=1, keepdims=True)
    xc = x - m
    v = np.clip(xc.var(axis=1), 1e-18, None)
    m4 = ((xc**4).mean(axis=1)) / (v**2)
    kurt = m4 - 3.0
    order = np.argsort(-np.abs(kurt))
    return sorted(order[:n_take].tolist())


def _bandstop_rows_fft(s: np.ndarray, sfreq: float, f_lo: float, f_hi: float) -> None:
    k, t = s.shape
    if t < 8 or sfreq <= 0:
        return
    spec = np.fft.rfft(s, axis=1)
    freqs = np.fft.rfftfreq(t, d=1.0 / sfreq)
    mask = (freqs >= f_lo) & (freqs <= f_hi)
    if not np.any(mask):
        return
    spec[:, mask] = 0.0
    s[:, :] = np.fft.irfft(spec, n=t, axis=1).astype(s.dtype, copy=False)


def _highpass_rows_fft(s: np.ndarray, sfreq: float, f_cut: float) -> None:
    if f_cut <= 0 or sfreq <= 0:
        return
    k, t = s.shape
    if t < 8:
        return
    spec = np.fft.rfft(s, axis=1)
    freqs = np.fft.rfftfreq(t, d=1.0 / sfreq)
    spec[:, freqs < f_cut] = 0.0
    s[:, :] = np.fft.irfft(spec, n=t, axis=1).astype(s.dtype, copy=False)


def _soft_threshold_sources(s: np.ndarray, alpha: float) -> None:
    alpha = float(np.clip(alpha, 0.0, 1.0))
    x = s.astype(np.float64, copy=False)
    med = np.median(np.abs(x), axis=1, keepdims=True)
    sigma = np.clip(med / 0.6745, 1e-12, None)
    thr = alpha * sigma
    y = np.sign(x) * np.maximum(np.abs(x) - thr, 0.0)
    s[:, :] = y.astype(s.dtype, copy=False)


def _wavelet_shrink_row_pywt(row: np.ndarray, level: int) -> np.ndarray:
    try:
        import pywt  # type: ignore
    except Exception:
        return row
    level = int(max(1, min(level, pywt.dwt_max_level(len(row), pywt.Wavelet("db4")))))
    w = pywt.Wavelet("db4")
    coeffs = pywt.wavedec(row, w, level=level)
    out: List[np.ndarray] = [coeffs[0]]
    for c in coeffs[1:]:
        t = float(np.median(np.abs(c)))
        if t < 1e-18:
            out.append(c)
        else:
            lam = t / 0.6745
            out.append(np.sign(c) * np.maximum(np.abs(c) - lam, 0.0))
    return pywt.waverec(out, w)[: len(row)]


def _wavelet_residual_denoise(xc: np.ndarray, mixing: np.ndarray, s: np.ndarray, level: int, notes: Dict[str, Any]) -> None:
    try:
        r = xc - mixing @ s
        r2 = np.zeros_like(r)
        for c in range(r.shape[0]):
            r2[c, :] = _wavelet_shrink_row_pywt(r[c, :].astype(np.float64), level)
        xc[:, :] = (xc - r + r2).astype(xc.dtype, copy=False)
        notes["wavelet_residual"] = "applied_pywt_or_identity"
    except Exception as ex:
        notes["wavelet_residual"] = f"skipped:{ex}"


def apply_neurica_rejection_postprocess(
    meta: Dict[str, Any],
    sfreq: float,
    xc_uv: np.ndarray,
    s_uv: np.ndarray,
    mixing: np.ndarray,
) -> Tuple[np.ndarray, np.ndarray, Dict[str, Any]]:
    """
    xc_uv: (C, T) centered µV; s_uv: (K, T); mixing: (C, K) after normalize_mixing_columns.
    Mutates s_uv, mixing, xc_uv in place where applicable.
    """
    notes: Dict[str, Any] = {"strategy": str(meta.get("ica_rejection_strategy", "subtract_wx"))}
    strat = str(meta.get("ica_rejection_strategy", "subtract_wx")).strip().lower()
    if strat not in _STRATEGIES:
        strat = "subtract_wx"
        notes["strategy_normalized"] = strat

    k_ic = int(s_uv.shape[0])
    auto = bool(meta.get("ica_rejection_components_auto", True))
    manual_raw = str(meta.get("ica_rejection_manual_indices", ""))
    rej: List[int] = _auto_reject_indices(s_uv) if auto else _parse_manual_indices(manual_raw, k_ic)
    notes["reject_indices"] = rej
    notes["components_auto"] = auto

    alpha = float(meta.get("ica_rejection_soft_alpha", 0.25))
    f_lo = float(meta.get("ica_rejection_band_fmin", 48.0))
    f_hi = float(meta.get("ica_rejection_band_fmax", 52.0))
    if f_hi < f_lo:
        f_lo, f_hi = f_hi, f_lo

    reref = str(meta.get("ica_rejection_rereference", "none")).strip().lower()
    interp = str(meta.get("ica_rejection_interpolation", "spherical_spline")).strip().lower()
    wav_on = bool(meta.get("ica_rejection_wavelet_on", False))
    wav_lvl = int(meta.get("ica_rejection_wavelet_level", 3))
    base_on = bool(meta.get("ica_rejection_baseline_on", False))
    hp_hz = float(meta.get("ica_rejection_post_highpass_hz", 0.5))

    if reref == "average":
        mixing -= np.mean(mixing, axis=1, keepdims=True)
        notes["rereference"] = "average_on_maps"
    elif reref == "rest":
        notes["rereference"] = "rest_not_implemented"
    else:
        notes["rereference"] = "none"

    if interp in ("spherical_spline", "laplacian", "nearest"):
        notes["interpolation"] = f"{interp}_not_implemented_no_montage"
    else:
        notes["interpolation"] = "unknown_skipped"

    if strat == "soft_threshold":
        _soft_threshold_sources(s_uv, alpha)
        notes["soft_threshold"] = f"alpha={alpha:g}_all_rows"
    elif rej:
        R = np.array(rej, dtype=int)
        if strat in ("subtract_wx", "zero_activation", "robust_subtract"):
            if strat == "robust_subtract":
                s_uv[R, :] *= 0.5
                notes["robust_subtract"] = "scaled_rejected_rows_0p5"
            else:
                s_uv[R, :] = 0.0
            notes["reject_activation"] = "zero_or_scale_rows"
        elif strat == "wavelet_shrink":
            for i in R:
                s_uv[i, :] = _wavelet_shrink_row_pywt(s_uv[i, :].astype(np.float64), wav_lvl).astype(s_uv.dtype)
            notes["wavelet_shrink"] = f"rows={len(R)}_level={wav_lvl}"
        elif strat == "selective_frequency":
            sub = s_uv[R, :].copy()
            _bandstop_rows_fft(sub, sfreq, f_lo, f_hi)
            s_uv[R, :] = sub
            notes["selective_frequency"] = f"band_hz={f_lo:g}-{f_hi:g}"
    else:
        notes["reject_activation"] = "no_indices_skipped"

    if wav_on:
        _wavelet_residual_denoise(xc_uv, mixing, s_uv, wav_lvl, notes)
    else:
        notes["wavelet_residual"] = "off"

    if base_on:
        s_uv -= np.mean(s_uv, axis=1, keepdims=True)
        notes["baseline"] = "per_component_mean_removed"
    else:
        notes["baseline"] = "off"

    if hp_hz > 0 and sfreq > 0:
        _highpass_rows_fft(s_uv, sfreq, hp_hz)
        notes["post_highpass_hz"] = hp_hz

    return s_uv, mixing, notes
