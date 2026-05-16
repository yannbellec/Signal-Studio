 from __future__ import annotations

from dataclasses import dataclass
from typing import Any

import numpy as np

from ica_symmetric_nl import symmetric_nl_g

CONTRACT_VERSION = 2


@dataclass
class IcaContract:
    ok: bool
    error: str | None
    algorithm_id: str
    backend_family: str
    fit_mode: str
    diagnostics: dict[str, Any]
    mean_uv: np.ndarray | None = None
    pca_comp: np.ndarray | None = None
    pca_eig: np.ndarray | None = None
    b_core: np.ndarray | None = None
    s_uv: np.ndarray | None = None


def sensor_rank(x_ct: np.ndarray) -> int:
    c, t = int(x_ct.shape[0]), int(x_ct.shape[1])
    xc = x_ct - np.mean(x_ct, axis=1, keepdims=True)
    m = max(c, t)
    if m < 2:
        return max(1, c)
    _, s, _ = np.linalg.svd(xc, full_matrices=False)
    smax = float(s[0]) if s.size > 0 else 0.0
    tol = max(smax * m * np.finfo(np.float64).eps * 1e4, 1e-30)
    r = int(np.sum(s > tol))
    r = max(1, min(r, c))
    if c <= 2:
        return r
    return max(2, min(r, c - 1))


def normalize_mixing_columns_l2_polarity(mixing_cc: np.ndarray, s_rows: np.ndarray) -> None:
    k = mixing_cc.shape[1]
    for j in range(k):
        col = mixing_cc[:, j].copy()
        nk = float(np.linalg.norm(col))
        if nk > 1e-20:
            mixing_cc[:, j] = col / nk
    for j in range(k):
        col = mixing_cc[:, j]
        idx = int(np.argmax(np.abs(col)))
        if float(col[idx]) < 0.0:
            mixing_cc[:, j] *= -1.0
            s_rows[j, :] *= -1.0


def pca_whitening(xc_uv: np.ndarray, n_rank: int):
    c, t = int(xc_uv.shape[0]), int(xc_uv.shape[1])
    cov = (xc_uv @ xc_uv.T) / max(1, t - 1)
    eigvals, eigvecs = np.linalg.eigh(cov)
    order = np.argsort(eigvals)[::-1]
    eigvals = eigvals[order]
    eigvecs = eigvecs[:, order]
    p = int(max(2, min(n_rank, c)))
    p_eig = np.maximum(eigvals[:p], 1e-12)
    pca_comp = eigvecs[:, :p].T
    whitening = np.diag(1.0 / np.sqrt(p_eig)) @ pca_comp
    z = whitening @ xc_uv
    return z, pca_comp, p_eig, whitening


def sym_decorrelation(w: np.ndarray) -> np.ndarray:
    s, u = np.linalg.eigh(w @ w.T)
    s = np.maximum(s, 1e-12)
    return (u @ np.diag(1.0 / np.sqrt(s)) @ u.T) @ w


def fastica_symmetric(
    z: np.ndarray,
    n_components: int,
    max_iter: int = 500,
    tol: float = 1e-6,
    nonlinearity: str = "tanh",
    logcosh_beta: float = 1.0,
    rng_seed: int | None = 97,
) -> tuple[np.ndarray, np.ndarray]:
    p, t = int(z.shape[0]), int(z.shape[1])
    k = int(max(2, min(n_components, p)))
    rng = np.random.default_rng() if rng_seed is None else np.random.default_rng(int(rng_seed))
    w = rng.normal(size=(k, p))
    w = sym_decorrelation(w)

    for _ in range(max_iter):
        wx = w @ z
        if str(nonlinearity or "tanh").strip().lower() == "tanh":
            gwx, gprime = symmetric_nl_g(wx, nonlinearity, logcosh_beta=logcosh_beta)
        else:
            gwx, gprime = symmetric_nl_g(wx, nonlinearity)
        w_new = (gwx @ z.T) / float(t) - np.diag(np.mean(gprime, axis=1)) @ w
        w_new = sym_decorrelation(w_new)
        lim = np.max(np.abs(np.abs(np.diag(w_new @ w.T)) - 1.0))
        w = w_new
        if lim < tol:
            break

    s = w @ z
    return w, s

