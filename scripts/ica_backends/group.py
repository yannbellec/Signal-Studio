from __future__ import annotations

from concurrent.futures import ThreadPoolExecutor
from typing import Any

import numpy as np

from ica_menu_params import (
    effective_fastica_symmetric_rng_seed,
    effective_ica_n_workers,
    effective_logcosh_beta,
    effective_symmetric_nonlinearity,
)

from .common import fastica_symmetric, pca_whitening


def run_group_ica_single_recording(xc_uv: np.ndarray, n_rank: int, meta: dict[str, Any] | None = None):
    """
    Group-ICA mode for single recording by temporal cohorting.
    Produces group-level components and implicit subject slices (windows).
    """
    m = meta or {}
    mm = {**m, "ica_algorithm": "group-ica"}
    nl = effective_symmetric_nonlinearity(mm)
    lb = effective_logcosh_beta(mm)
    c, t = int(xc_uv.shape[0]), int(xc_uv.shape[1])
    n_groups = int(max(2, min(12, t // 2500 if t > 0 else 2)))
    edges = np.linspace(0, t, n_groups + 1, dtype=int)

    cohorts: list[tuple[int, int]] = []
    for gi in range(n_groups):
        a, b = int(edges[gi]), int(edges[gi + 1])
        if b - a >= 64:
            cohorts.append((a, b))

    nw = int(effective_ica_n_workers(mm))
    z_parts: list[np.ndarray] = []
    min_p: int | None = None

    def _whit_slice(ab: tuple[int, int]):
        a, b = ab
        return pca_whitening(xc_uv[:, a:b], n_rank)

    if nw <= 1 or len(cohorts) <= 1:
        for a, b in cohorts:
            z, pca_comp, p_eig, _ = _whit_slice((a, b))
            p = int(pca_comp.shape[0])
            min_p = p if min_p is None else min(min_p, p)
            z_parts.append(z)
    else:
        mx = min(nw, len(cohorts))
        with ThreadPoolExecutor(max_workers=mx) as ex:
            outs = list(ex.map(_whit_slice, cohorts))
        for z, pca_comp, p_eig, _ in outs:
            p = int(pca_comp.shape[0])
            min_p = p if min_p is None else min(min_p, p)
            z_parts.append(z)

    if not z_parts or min_p is None or min_p < 2:
        raise RuntimeError("Group ICA: cohorte temporelle insuffisante")

    y = np.concatenate([z[:min_p, :] for z in z_parts], axis=1)
    w_group, _ = fastica_symmetric(
        y,
        min(min_p, n_rank),
        max_iter=700,
        tol=1e-5,
        nonlinearity=nl,
        logcosh_beta=lb,
        rng_seed=effective_fastica_symmetric_rng_seed(mm),
    )

    z_global, pca_comp, p_eig, whitening = pca_whitening(xc_uv, min_p)
    _ = z_global
    b_core = w_group @ whitening
    s_uv = b_core @ xc_uv

    diagnostics = {
        "fit_mode": "group",
        "group_count": n_groups,
        "group_edges": [int(x) for x in edges.tolist()],
    }
    return b_core, s_uv, pca_comp, p_eig, diagnostics


def run_group_ica_multi_recordings(group_xc_uv: list[np.ndarray], n_rank: int, meta: dict[str, Any] | None = None):
    if not group_xc_uv:
        raise RuntimeError("Group ICA multi-recording: liste vide")
    m = meta or {}
    mm = {**m, "ica_algorithm": "group-ica"}
    nl = effective_symmetric_nonlinearity(mm)
    lb = effective_logcosh_beta(mm)
    c = int(group_xc_uv[0].shape[0])
    for g in group_xc_uv:
        if int(g.shape[0]) != c:
            raise RuntimeError("Group ICA multi-recording: nombre de canaux incohérent")

    z_parts: list[np.ndarray] = []
    min_p: int | None = None
    lengths: list[int] = []
    nw = int(effective_ica_n_workers(mm))

    def _whit_g(g: np.ndarray):
        return pca_whitening(g, n_rank)

    if nw <= 1 or len(group_xc_uv) <= 1:
        for g in group_xc_uv:
            lengths.append(int(g.shape[1]))
            z, pca_comp, p_eig, _ = _whit_g(g)
            p = int(pca_comp.shape[0])
            min_p = p if min_p is None else min(min_p, p)
            z_parts.append(z)
    else:
        mx = min(nw, len(group_xc_uv))
        with ThreadPoolExecutor(max_workers=mx) as ex:
            outs = list(ex.map(_whit_g, group_xc_uv))
        for g, (z, pca_comp, p_eig, _) in zip(group_xc_uv, outs):
            lengths.append(int(g.shape[1]))
            p = int(pca_comp.shape[0])
            min_p = p if min_p is None else min(min_p, p)
            z_parts.append(z)

    if min_p is None or min_p < 2:
        raise RuntimeError("Group ICA multi-recording: rang latent insuffisant")

    y = np.concatenate([z[:min_p, :] for z in z_parts], axis=1)
    w_group, _ = fastica_symmetric(
        y,
        min(min_p, n_rank),
        max_iter=700,
        tol=1e-5,
        nonlinearity=nl,
        logcosh_beta=lb,
        rng_seed=effective_fastica_symmetric_rng_seed(mm),
    )

    # Return components on first recording as primary output contract
    base = group_xc_uv[0]
    z_base, pca_comp, p_eig, whitening = pca_whitening(base, min_p)
    _ = z_base
    b_core = w_group @ whitening
    s_uv = b_core @ base

    diagnostics = {
        "fit_mode": "group",
        "group_count": len(group_xc_uv),
        "subject_lengths": lengths,
    }
    return b_core, s_uv, pca_comp, p_eig, diagnostics

