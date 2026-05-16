from __future__ import annotations

from typing import Any

import numpy as np

from ica_menu_params import effective_ica_n_restarts_int

from .amica import run_amica_like
from .common import IcaContract
from .deep import run_flow_ica, run_ivae, run_tcl, run_vae_ica
from .group import run_group_ica_multi_recordings, run_group_ica_single_recording
from .source_sep import run_kica, run_rica, run_sica, run_slowica, run_tica


def _mean_abs_offdiag_corr(s_uv: np.ndarray) -> float:
    """Score plus bas = sources plus « décorrélées » (point de vue interférences croisées)."""
    k, t = int(s_uv.shape[0]), int(s_uv.shape[1])
    if k < 2 or t < 4:
        return 0.0
    sn = s_uv / (np.std(s_uv, axis=1, keepdims=True) + 1e-12)
    g = (sn @ sn.T) / float(t)
    np.fill_diagonal(g, 0.0)
    return float(np.mean(np.abs(g)))


def _run_research_once(
    key: str,
    xc_uv: np.ndarray,
    n_rank: int,
    group_inputs: list[np.ndarray] | None,
    m: dict[str, Any],
) -> tuple[np.ndarray, np.ndarray, np.ndarray, np.ndarray, str, str, dict[str, Any]]:
    family = "source-sep"
    fit_mode = "single"
    diagnostics: dict[str, Any] = {}

    if key == "rica":
        b_core, s_uv, pca_comp, p_eig = run_rica(xc_uv, n_rank, m)
    elif key == "sica":
        b_core, s_uv, pca_comp, p_eig = run_sica(xc_uv, n_rank, m)
    elif key == "kica":
        b_core, s_uv, pca_comp, p_eig = run_kica(xc_uv, n_rank, m)
    elif key == "tica":
        b_core, s_uv, pca_comp, p_eig = run_tica(xc_uv, n_rank, m)
    elif key == "slowica":
        b_core, s_uv, pca_comp, p_eig = run_slowica(xc_uv, n_rank, m)
    elif key == "vae-ica":
        family = "deep"
        b_core, s_uv, pca_comp, p_eig, diagnostics = run_vae_ica(xc_uv, n_rank, m)
    elif key == "ivae":
        family = "deep"
        b_core, s_uv, pca_comp, p_eig, diagnostics = run_ivae(xc_uv, n_rank, m)
    elif key == "flow-ica":
        family = "deep"
        b_core, s_uv, pca_comp, p_eig, diagnostics = run_flow_ica(xc_uv, n_rank, m)
    elif key == "tcl":
        family = "deep"
        b_core, s_uv, pca_comp, p_eig, diagnostics = run_tcl(xc_uv, n_rank, m)
    elif key == "amica":
        family = "amica"
        b_core, s_uv, pca_comp, p_eig, diagnostics = run_amica_like(xc_uv, n_rank, m)
    elif key == "group-ica":
        family = "group"
        fit_mode = "group"
        if group_inputs:
            b_core, s_uv, pca_comp, p_eig, diagnostics = run_group_ica_multi_recordings(group_inputs, n_rank, m)
        else:
            b_core, s_uv, pca_comp, p_eig, diagnostics = run_group_ica_single_recording(xc_uv, n_rank, m)
    else:
        raise RuntimeError(f"Research backend inconnu: {key}")

    return b_core, s_uv, pca_comp, p_eig, family, fit_mode, diagnostics


def dispatch_research_backend(
    algorithm_key: str,
    xc_uv: np.ndarray,
    n_rank: int,
    group_inputs: list[np.ndarray] | None = None,
    meta: dict[str, Any] | None = None,
) -> IcaContract:
    key = algorithm_key.strip().lower().replace("_", "-")
    m: dict[str, Any] = dict(meta) if meta else {}
    m["ica_algorithm"] = key

    n_r = int(effective_ica_n_restarts_int(m))
    if n_r <= 1:
        b_core, s_uv, pca_comp, p_eig, family, fit_mode, diagnostics = _run_research_once(
            key, xc_uv, n_rank, group_inputs, m
        )
    else:
        best_sc = float("inf")
        best_pack: tuple[np.ndarray, np.ndarray, np.ndarray, np.ndarray, str, str, dict[str, Any]] | None = None
        for r in range(n_r):
            mm = dict(m)
            mm["ica_multirun_trial_index"] = r
            pack = _run_research_once(key, xc_uv, n_rank, group_inputs, mm)
            sc = _mean_abs_offdiag_corr(pack[1])
            if sc < best_sc:
                best_sc = sc
                best_pack = pack
        assert best_pack is not None
        b_core, s_uv, pca_comp, p_eig, family, fit_mode, diagnostics = best_pack

    return IcaContract(
        ok=True,
        error=None,
        algorithm_id=key,
        backend_family=family,
        fit_mode=fit_mode,
        diagnostics=diagnostics,
        mean_uv=np.mean(xc_uv, axis=1),
        pca_comp=pca_comp,
        pca_eig=p_eig,
        b_core=b_core,
        s_uv=s_uv,
    )
