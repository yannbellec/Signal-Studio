from __future__ import annotations

import numpy as np

from .common import fastica_symmetric, pca_whitening


def run_amica_like(xc_uv: np.ndarray, n_rank: int, n_models: int = 2, n_iter: int = 6):
    """
    Python-only AMICA-like surrogate:
    mixture of ICA models with soft responsibilities (EM-style).
    """
    z, pca_comp, p_eig, whitening = pca_whitening(xc_uv, n_rank)
    k = min(n_rank, z.shape[0])
    models = []
    for mi in range(n_models):
        nonlin = "gauss" if mi % 2 == 0 else "tanh"
        w, _ = fastica_symmetric(z, k, nonlinearity=nonlin, tol=1e-5, max_iter=500)
        models.append(w)

    t = z.shape[1]
    resp = np.ones((n_models, t), dtype=np.float64) / float(n_models)
    for _ in range(n_iter):
        energies = []
        for w in models:
            s = w @ z
            e = np.sum(s**2, axis=0)
            energies.append(e)
        en = np.asarray(energies)
        logits = -0.5 * en
        logits -= np.max(logits, axis=0, keepdims=True)
        p = np.exp(logits)
        resp = p / np.maximum(np.sum(p, axis=0, keepdims=True), 1e-12)

        # M-step: weighted covariance update via weighted data then ICA refresh
        for mi in range(n_models):
            rw = np.sqrt(np.maximum(resp[mi, :], 1e-9))[np.newaxis, :]
            z_w = z * rw
            w, _ = fastica_symmetric(z_w, k, nonlinearity="tanh", tol=1e-5, max_iter=300)
            models[mi] = w

    # Compose final sources as responsibility-weighted mixture
    src_all = [w @ z for w in models]
    s_uv = np.zeros_like(src_all[0])
    for mi in range(n_models):
        s_uv += src_all[mi] * resp[mi, :][np.newaxis, :]

    b_core = s_uv @ np.linalg.pinv(xc_uv, rcond=1e-12)
    diagnostics = {
        "models": n_models,
        "em_iterations": n_iter,
        "mean_resp_entropy": float(-np.mean(np.sum(resp * np.log(np.maximum(resp, 1e-12)), axis=0))),
    }
    return b_core, s_uv, pca_comp, p_eig, diagnostics

