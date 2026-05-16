from __future__ import annotations

from typing import Any

import numpy as np

from ica_menu_params import (
    effective_fastica_symmetric_rng_seed,
    effective_logcosh_beta,
    effective_symmetric_nonlinearity,
)

from .common import fastica_symmetric, pca_whitening


def run_rica(xc_uv: np.ndarray, n_rank: int, meta: dict[str, Any] | None = None):
    m = meta or {}
    nl = effective_symmetric_nonlinearity(m)
    lb = effective_logcosh_beta(m)
    z, pca_comp, p_eig, whitening = pca_whitening(xc_uv, n_rank)
    w, s = fastica_symmetric(
        z,
        min(n_rank, z.shape[0]),
        nonlinearity=nl,
        tol=1e-5,
        max_iter=700,
        logcosh_beta=lb,
        rng_seed=effective_fastica_symmetric_rng_seed(m),
    )
    # Simple RICA-like shrinkage regularization
    s = np.sign(s) * np.maximum(np.abs(s) - 0.05 * np.std(s), 0.0)
    b_core = s @ np.linalg.pinv(xc_uv, rcond=1e-12)
    return b_core, s, pca_comp, p_eig


def run_sica(xc_uv: np.ndarray, n_rank: int, meta: dict[str, Any] | None = None):
    m = meta or {}
    nl = effective_symmetric_nonlinearity(m)
    lb = effective_logcosh_beta(m)
    z, pca_comp, p_eig, whitening = pca_whitening(xc_uv, n_rank)
    w, s = fastica_symmetric(
        z,
        min(n_rank, z.shape[0]),
        nonlinearity=nl,
        tol=1e-5,
        max_iter=700,
        logcosh_beta=lb,
        rng_seed=effective_fastica_symmetric_rng_seed(m),
    )
    # Sparse thresholding for SICA behavior
    thr = 0.10 * np.std(s)
    s = np.where(np.abs(s) >= thr, s, 0.0)
    b_core = s @ np.linalg.pinv(xc_uv, rcond=1e-12)
    return b_core, s, pca_comp, p_eig


def run_kica(xc_uv: np.ndarray, n_rank: int, meta: dict[str, Any] | None = None):
    m = meta or {}
    nl = effective_symmetric_nonlinearity(m)
    lb = effective_logcosh_beta(m)
    # RBF-kernel expansion surrogate followed by ICA in feature space.
    c, t = xc_uv.shape
    idx = np.linspace(0, t - 1, min(256, t), dtype=int)
    centers = xc_uv[:, idx]
    d2 = np.sum((xc_uv[:, :, None] - centers[:, None, :]) ** 2, axis=0)
    gamma = 1.0 / max(np.median(d2), 1e-12)
    phi = np.exp(-gamma * d2)  # T x M
    x_feat = phi.T  # M x T
    z, pca_comp, p_eig, _ = pca_whitening(x_feat, min(n_rank, x_feat.shape[0]))
    w, s = fastica_symmetric(
        z,
        min(n_rank, z.shape[0]),
        nonlinearity=nl,
        tol=1e-5,
        max_iter=700,
        logcosh_beta=lb,
        rng_seed=effective_fastica_symmetric_rng_seed(m),
    )
    b_core = s @ np.linalg.pinv(xc_uv, rcond=1e-12)
    # keep PCA fields aligned to original channel dimension
    zc, pca_c, eig_c, _ = pca_whitening(xc_uv, min(n_rank, xc_uv.shape[0]))
    _ = zc
    return b_core, s, pca_c, eig_c


def run_tica(xc_uv: np.ndarray, n_rank: int, meta: dict[str, Any] | None = None):
    m = meta or {}
    nl = effective_symmetric_nonlinearity(m)
    lb = effective_logcosh_beta(m)
    # Temporal ICA surrogate: stack short lags then ICA.
    c, t = xc_uv.shape
    lags = [0, 1, 2, 4]
    lagged = []
    for lag in lags:
        if lag == 0:
            lagged.append(xc_uv)
        else:
            pad = np.zeros((c, lag), dtype=xc_uv.dtype)
            lagged.append(np.concatenate([pad, xc_uv[:, :-lag]], axis=1))
    x_aug = np.concatenate(lagged, axis=0)
    z, pca_comp_aug, p_eig_aug, _ = pca_whitening(x_aug, min(2 * n_rank, x_aug.shape[0]))
    w, s = fastica_symmetric(
        z,
        min(n_rank, z.shape[0]),
        nonlinearity=nl,
        tol=1e-5,
        max_iter=700,
        logcosh_beta=lb,
        rng_seed=effective_fastica_symmetric_rng_seed(m),
    )
    b_core = s @ np.linalg.pinv(xc_uv, rcond=1e-12)
    zc, pca_c, eig_c, _ = pca_whitening(xc_uv, min(n_rank, xc_uv.shape[0]))
    _ = zc
    return b_core, s, pca_c, eig_c


def run_slowica(xc_uv: np.ndarray, n_rank: int, meta: dict[str, Any] | None = None):
    m = meta or {}
    nl = effective_symmetric_nonlinearity(m)
    lb = effective_logcosh_beta(m)
    # Slow-feature surrogate: emphasize low temporal derivatives then ICA.
    dx = np.diff(xc_uv, axis=1, prepend=xc_uv[:, :1])
    slow_x = xc_uv - 0.5 * dx
    z, pca_comp, p_eig, _ = pca_whitening(slow_x, n_rank)
    w, s = fastica_symmetric(
        z,
        min(n_rank, z.shape[0]),
        nonlinearity=nl,
        tol=1e-5,
        max_iter=700,
        logcosh_beta=lb,
        rng_seed=effective_fastica_symmetric_rng_seed(m),
    )
    b_core = s @ np.linalg.pinv(xc_uv, rcond=1e-12)
    return b_core, s, pca_comp, p_eig
