#!/usr/bin/env python3
"""
ICA pour Signal Studio (NEURICA) via mne.preprocessing.ICA.

- Rang capteur (réf moyenne, etc.) : n_components ICA ≤ rang SVD ; évite le blanchiment pathologique.
- Échelle : eeg.f32 est en µV (export C++) ; si l’amplitude max absolue est < 1e-3, on traite comme des Volts et on ×1e6.
- MNE travaille en Volts en interne ; les activités exportées sont en µV (alignement iclabel / UI).
- Matrices PCA réelles (plus de V=I / λ=1) ; w_whitened = B (K×C) en mode « direct » pour icaact = B @ Xc.
- Montage : ``mne_montage_resolve.apply_safe_montage`` (Safe Montage : types ``eeg``, atlas
  ``standard_1005``, noms d’origine intacts, inconnus = position discrète au cou). **Aucun**
  ``drop_channels`` / ``rename_channels`` : C exporté = C d’entrée (alignement C++ / identique
  à ``iclabel_run``). Appel **juste après** ``RawArray``, avant filtre / ICA.
- Passe-haut 1 Hz sur ``raw`` avant ``ica.fit`` : supprime les dérives lentes indispensables à une ICA stable.
- Longs enregistrements (T > MAX_T_FIT) : réduction temporelle via ``Raw.resample`` MNE (FIR / anti-repliement),
  jamais de décimation « un échantillon sur N » sur le brut (évite le repliement spectral fatal à ICLabel).

Entrées :
  meta.json version 1 : n_channels, n_samples, sfreq, channel_names (optionnel)
  eeg.f32 : float32, C×T (canal-major)

Sorties :
  result.json (ok, n_ica_components, n_pca_components, ica_unmixing_mode=direct, …),
  ica_mean.f64 (C), pca_v.f64 (P×C), pca_eigenvalues.f64 (P),
  w_whitened.f64 (K×C), ica_sources.f32 (K×T_fit), ica_topo.f64 (K×C)
"""
from __future__ import annotations

import inspect
import json
import os
import sys
import warnings
from pathlib import Path
from typing import Callable

os.environ.setdefault("MNE_LOGGING_LEVEL", "ERROR")
os.environ.setdefault("MNE_SKIP_CONFIG", "1")

try:
    import numpy as np
except ImportError as _e:
    print(f"compute_ica: numpy requis ({_e})", file=sys.stderr)
    sys.exit(1)

VERSION = 1
MAX_T_FIT = 100_000

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))
from mne_montage_resolve import apply_safe_montage
from ica_backends import CONTRACT_VERSION, dispatch_research_backend
from ica_backends.common import fastica_symmetric

from ica_rejection_post import apply_neurica_rejection_postprocess
from ica_stability_post import (
    apply_fastica_symmetric_decorrelation_prefit,
    apply_neurica_stability_postprocess,
)
from ica_menu_params import (
    effective_ica_initialization,
    effective_ica_n_workers,
    effective_ica_n_restarts_int,
    effective_ica_init_amplitude_scale_float,
    effective_ica_random_seed_int,
    effective_fastica_symmetric_rng_seed,
    effective_logcosh_beta,
    effective_menu_deflation,
    effective_menu_extended_subgaussian,
    effective_symmetric_nonlinearity,
    normalize_ica_algorithm_key,
    sklearn_fun_for_fastica,
)

def _write_result(path: Path, payload: dict) -> None:
    path.write_text(json.dumps(payload, ensure_ascii=False, indent=0), encoding="utf-8")


def _sensor_rank(x_ct: np.ndarray) -> int:
    """Rang effectif du signal centré (C, T), échelle quelconque (SVD invariant)."""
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


def _mne_channel_names(meta: dict, c: int) -> list[str]:
    out: list[str] = []
    raw = meta.get("channel_names")
    if isinstance(raw, list):
        for i in range(c):
            name = str(raw[i]).strip() if i < len(raw) else f"CH{i + 1}"
            if not name:
                name = f"CH{i + 1}"
            out.append(name[:15])
    else:
        for i in range(c):
            out.append(f"CH{i + 1}")
    return out


def _normalize_mixing_columns_l2_polarity(mixing_cc: np.ndarray, s_rows: np.ndarray) -> None:
    """mixing (C, K), colonnes L2=1 ; polarité : pic |topo| positif ; signe des sources aligné."""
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


def _maybe_attach_fastica_w_init(fit_params: dict, meta: dict, _xc_uv: np.ndarray, n_ic: int) -> None:
    """Sklearn FastICA ``parallel`` : ``w_init`` (n_ic × n_ic). Espace blanchi interne MNE : amorce orthogonale."""
    if str(fit_params.get("algorithm", "")) != "parallel":
        return
    ini = effective_ica_initialization(meta)
    c = int(_xc_uv.shape[0])
    n = int(max(1, min(n_ic, c)))
    if ini == "identity":
        fit_params["w_init"] = np.eye(n, dtype=np.float64)
        return
    seeds = ("random_gaussian", "pca_warm_start", "svd", "sobi")
    if ini not in seeds:
        return
    rs = effective_ica_random_seed_int(meta)
    if rs is None:
        rng = np.random.default_rng()
    else:
        off = {"random_gaussian": 0, "pca_warm_start": 11, "svd": 17, "sobi": 23}.get(ini, 0)
        rng = np.random.default_rng(int(rs) + int(off))
    a = rng.standard_normal((n, n))
    q, _ = np.linalg.qr(a)
    fit_params["w_init"] = q.astype(np.float64)


def _resolve_ica_method(meta: dict) -> tuple[str, dict, str]:
    """Branche ``fit_params`` MNE/sklearn/picard ; hors support = ignoré (voir ``ica_menu_params``)."""
    raw_key = str(meta.get("ica_algorithm", "fastica")).strip().lower()
    key = normalize_ica_algorithm_key(raw_key)
    use_deflation = effective_menu_deflation(meta)
    use_ext_sub = effective_menu_extended_subgaussian(meta)
    if key in ("fastica",):
        # sklearn FastICA : ``fun`` = menu « Fonction de contraste » (sklearn : logcosh, exp, cube).
        fp: dict = {
            "tol": 1e-2,
            "max_iter": 500,
            "algorithm": "deflation" if use_deflation else "parallel",
            "fun": sklearn_fun_for_fastica(meta),
        }
        if sklearn_fun_for_fastica(meta) == "logcosh":
            fp["fun_args"] = {"alpha": effective_logcosh_beta(meta)}
        return "fastica", fp, "FastICA"
    if key in ("infomax", "extended-infomax", "extendedinfomax"):
        # Infomax MNE : « Extended » du menu -> extended (le preset liste reste la clé meta ; le toggle fixe le flag).
        lbl = "Extended Infomax" if use_ext_sub else "Infomax"
        return "infomax", {"extended": use_ext_sub}, lbl
    if key in ("picard",):
        return "picard", {"extended": use_ext_sub, "ortho": False}, "Picard"
    if key in ("picard-o", "picard-ortho", "picardortho"):
        return "picard", {"extended": use_ext_sub, "ortho": True}, "Picard-O"
    if key in ("sobi",):
        return "sobi", {}, "SOBI"
    if key in ("jade",):
        return "jade", {}, "JADE"
    if key in ("robustica", "robust-ica"):
        return "robustica", {}, "RobustICA"
    if key in ("complex-ica", "complexica", "cica"):
        return "complex-ica", {}, "Complex ICA"
    if key in ("group-ica", "groupica", "gica"):
        return "group-ica", {}, "Group ICA"
    if key in ("rica",):
        return "rica", {}, "RICA"
    if key in ("sica",):
        return "sica", {}, "SICA"
    if key in ("kica",):
        return "kica", {}, "kICA"
    if key in ("tica",):
        return "tica", {}, "TICA"
    if key in ("slowica",):
        return "slowica", {}, "SlowICA"
    if key in ("vae-ica", "vaeica"):
        return "vae-ica", {}, "VAE-ICA"
    if key in ("ivae",):
        return "ivae", {}, "iVAE"
    if key in ("flow-ica", "flowica"):
        return "flow-ica", {}, "Flow-ICA"
    if key in ("tcl",):
        return "tcl", {}, "TCL"
    if key in ("amica",):
        return "amica", {}, "AMICA"
    fp_fb: dict = {
        "tol": 1e-2,
        "max_iter": 500,
        "algorithm": "deflation" if use_deflation else "parallel",
        "fun": sklearn_fun_for_fastica(meta),
    }
    if sklearn_fun_for_fastica(meta) == "logcosh":
        fp_fb["fun_args"] = {"alpha": effective_logcosh_beta(meta)}
    return ("fastica", fp_fb, "FastICA")


def _run_ajd(mats: np.ndarray, prefer: str):
    try:
        from pyriemann.utils import ajd
    except ImportError as e:
        raise RuntimeError(f"backend externe requis manquant: pyriemann ({e})")

    fns = []
    if prefer == "rjd":
        if hasattr(ajd, "rjd"):
            fns.append(getattr(ajd, "rjd"))
        if hasattr(ajd, "ajd_pham"):
            fns.append(getattr(ajd, "ajd_pham"))
    else:
        if hasattr(ajd, "ajd_pham"):
            fns.append(getattr(ajd, "ajd_pham"))
        if hasattr(ajd, "rjd"):
            fns.append(getattr(ajd, "rjd"))

    if not fns:
        raise RuntimeError("pyriemann.utils.ajd introuvable (rjd/ajd_pham absents)")

    last_err = None
    for fn in fns:
        try:
            out = fn(mats)
            U = out[0] if isinstance(out, tuple) else out
            U = np.asarray(U, dtype=np.float64)
            if U.ndim == 2 and U.shape[0] == U.shape[1]:
                return U
        except Exception as e:  # pragma: no cover
            last_err = e
    raise RuntimeError(f"échec AJD ({prefer}): {last_err}")


def _external_sobi_or_jade(xc_uv: np.ndarray, n_rank: int, algo: str):
    c, t = int(xc_uv.shape[0]), int(xc_uv.shape[1])
    cov = (xc_uv @ xc_uv.T) / max(1, t - 1)
    eigvals, eigvecs = np.linalg.eigh(cov)
    order = np.argsort(eigvals)[::-1]
    eigvals = eigvals[order]
    eigvecs = eigvecs[:, order]
    p = int(max(2, min(n_rank, c)))
    p_eig = np.maximum(eigvals[:p], 1e-12)
    pca_comp = eigvecs[:, :p].T  # P x C

    d_inv_sqrt = np.diag(1.0 / np.sqrt(p_eig))
    whitening = d_inv_sqrt @ pca_comp  # P x C
    z = whitening @ xc_uv  # P x T (approximativement blanchi)

    mats = []
    if algo == "sobi":
        max_lag = min(100, max(8, t // 20))
        for lag in range(1, max_lag + 1):
            if t - lag < 4:
                break
            r = (z[:, lag:] @ z[:, :-lag].T) / float(t - lag)
            mats.append(0.5 * (r + r.T))
        if len(mats) < 2:
            raise RuntimeError("SOBI: signal trop court pour covariances décalées")
        U = _run_ajd(np.asarray(mats, dtype=np.float64), "pham")
    else:  # JADE-like via cumulants + RJD
        eye_p = np.eye(p, dtype=np.float64)
        for i in range(p):
            w = z[i, :] ** 2 - 1.0
            q = (z * w[np.newaxis, :]) @ z.T / float(t)
            q = 0.5 * (q + q.T) - (2.0 * eye_p if i == 0 else 0.0 * eye_p)
            mats.append(q)
        if len(mats) < 2:
            raise RuntimeError("JADE: cumulants insuffisants")
        U = _run_ajd(np.asarray(mats, dtype=np.float64), "rjd")

    b_core = U @ whitening  # K x C
    s_uv = b_core @ xc_uv  # K x T
    return b_core, s_uv, pca_comp, p_eig


def _pca_whitening(xc_uv: np.ndarray, n_rank: int):
    c, t = int(xc_uv.shape[0]), int(xc_uv.shape[1])
    cov = (xc_uv @ xc_uv.T) / max(1, t - 1)
    eigvals, eigvecs = np.linalg.eigh(cov)
    order = np.argsort(eigvals)[::-1]
    eigvals = eigvals[order]
    eigvecs = eigvecs[:, order]
    p = int(max(2, min(n_rank, c)))
    p_eig = np.maximum(eigvals[:p], 1e-12)
    pca_comp = eigvecs[:, :p].T  # P x C
    whitening = np.diag(1.0 / np.sqrt(p_eig)) @ pca_comp  # P x C
    z = whitening @ xc_uv  # P x T
    return z, pca_comp, p_eig, whitening


def _external_robustica(xc_uv: np.ndarray, n_rank: int, meta: dict | None = None):
    meta = meta or {}
    z, pca_comp, p_eig, whitening = _pca_whitening(xc_uv, n_rank)
    try:
        # Optional true RobustICA backend if present.
        import robustica as rb  # type: ignore
        if hasattr(rb, "robustica"):
            out = rb.robustica(z.T)  # typical API: samples x features
            if isinstance(out, tuple) and len(out) >= 2:
                s = np.asarray(out[0], dtype=np.float64).T
                w = np.asarray(out[1], dtype=np.float64)
                if w.shape[0] != s.shape[0]:
                    w = w.T
                b_core = w @ whitening
                return b_core, s, pca_comp, p_eig
    except Exception:
        pass

    nl = effective_symmetric_nonlinearity(meta)
    lb = effective_logcosh_beta(meta)
    n_r = effective_ica_n_restarts_int(meta)

    def _offdiag_score(suv: np.ndarray) -> float:
        k, t = int(suv.shape[0]), int(suv.shape[1])
        if k < 2 or t < 4:
            return 0.0
        sn = suv / (np.std(suv, axis=1, keepdims=True) + 1e-12)
        g = (sn @ sn.T) / float(t)
        np.fill_diagonal(g, 0.0)
        return float(np.mean(np.abs(g)))

    best_b: np.ndarray | None = None
    best_s: np.ndarray | None = None
    best_sc = float("inf")
    for r in range(n_r):
        mm = dict(meta)
        mm["ica_multirun_trial_index"] = r
        w, s = fastica_symmetric(
            z,
            int(z.shape[0]),
            max_iter=700,
            tol=1e-5,
            nonlinearity=nl,
            logcosh_beta=lb,
            rng_seed=effective_fastica_symmetric_rng_seed(mm),
        )
        b_core = w @ whitening
        sc = _offdiag_score(s)
        if sc < best_sc:
            best_sc = sc
            best_b, best_s = b_core, s
    assert best_b is not None and best_s is not None
    return best_b, best_s, pca_comp, p_eig


def _external_complex_ica(xc_uv: np.ndarray, n_rank: int, meta: dict | None = None):
    meta = meta or {}
    try:
        from scipy.signal import hilbert
    except Exception as e:
        raise RuntimeError(f"Complex ICA nécessite scipy.signal.hilbert ({e})")

    zc = hilbert(xc_uv, axis=1)
    x_aug = np.vstack([np.real(zc), np.imag(zc)])
    z, pca_comp_aug, p_eig_aug, whitening_aug = _pca_whitening(x_aug, max(2, min(2 * n_rank, x_aug.shape[0])))
    nl = effective_symmetric_nonlinearity(meta)
    lb = effective_logcosh_beta(meta)
    rs = effective_ica_random_seed_int(meta)
    w, s_aug = fastica_symmetric(
        z,
        min(n_rank, z.shape[0]),
        max_iter=700,
        tol=1e-5,
        nonlinearity=nl,
        logcosh_beta=lb,
        rng_seed=rs,
    )
    # Reproject demixing on original real sensor space by least-squares fit over centered EEG.
    s_uv = s_aug
    b_core = s_uv @ np.linalg.pinv(xc_uv, rcond=1e-12)

    # Keep PCA outputs aligned to original C channels (compat payload C++).
    z_real, pca_comp_real, p_eig_real, _ = _pca_whitening(xc_uv, min(n_rank, xc_uv.shape[0]))
    _ = z_real
    return b_core, s_uv, pca_comp_real, p_eig_real


def _external_group_ica(xc_uv: np.ndarray, n_rank: int, meta: dict | None = None):
    meta = meta or {}
    c, t = int(xc_uv.shape[0]), int(xc_uv.shape[1])
    n_groups = int(max(2, min(8, t // 3000 if t > 0 else 2)))
    edges = np.linspace(0, t, n_groups + 1, dtype=int)
    group_proj = []
    min_p = None
    for gi in range(n_groups):
        a, b = int(edges[gi]), int(edges[gi + 1])
        if b - a < 32:
            continue
        xg = xc_uv[:, a:b]
        zg, pca_g, eig_g, _ = _pca_whitening(xg, n_rank)
        pg = int(pca_g.shape[0])
        min_p = pg if min_p is None else min(min_p, pg)
        group_proj.append((zg, pca_g, eig_g))

    if not group_proj or min_p is None or min_p < 2:
        raise RuntimeError("Group ICA: signal insuffisant pour former des groupes")

    # Align all groups to common latent dimensionality.
    y = np.concatenate([g[0][:min_p, :] for g in group_proj], axis=1)
    nl = effective_symmetric_nonlinearity(meta)
    lb = effective_logcosh_beta(meta)
    rs = effective_ica_random_seed_int(meta)
    w_group, s_group = fastica_symmetric(
        y,
        min(min_p, n_rank),
        max_iter=700,
        tol=1e-5,
        nonlinearity=nl,
        logcosh_beta=lb,
        rng_seed=rs,
    )

    # Global sensor whitening for backprojection to C channels.
    z_global, pca_comp, p_eig, whitening = _pca_whitening(xc_uv, min_p)
    _ = z_global
    b_core = w_group @ whitening
    s_uv = b_core @ xc_uv
    return b_core, s_uv, pca_comp, p_eig


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: compute_ica.py <work_directory>", file=sys.stderr)
        return 2

    work = Path(sys.argv[1]).resolve()
    result_path = work / "result.json"

    try:
        import mne  # noqa: F401
    except ImportError as e:
        _write_result(
            result_path,
            {
                "ok": False,
                "error": f"mne requis: {e}",
                "n_channels": 0,
                "n_samples_full": 0,
                "n_samples_fit": 0,
                "stride": 1,
            },
        )
        return 1

    meta_path = work / "meta.json"
    eeg_path = work / "eeg.f32"
    if not meta_path.is_file():
        _write_result(
            result_path,
            {
                "ok": False,
                "error": f"missing {meta_path}",
                "n_channels": 0,
                "n_samples_full": 0,
                "n_samples_fit": 0,
                "stride": 1,
            },
        )
        return 1
    if not eeg_path.is_file():
        _write_result(
            result_path,
            {
                "ok": False,
                "error": f"missing {eeg_path}",
                "n_channels": 0,
                "n_samples_full": 0,
                "n_samples_fit": 0,
                "stride": 1,
            },
        )
        return 1

    meta = json.loads(meta_path.read_text(encoding="utf-8"))
    if int(meta.get("version", 0)) != VERSION:
        _write_result(
            result_path,
            {
                "ok": False,
                "error": "unsupported meta.json version",
                "n_channels": 0,
                "n_samples_full": 0,
                "n_samples_fit": 0,
                "stride": 1,
            },
        )
        return 1

    c = int(meta["n_channels"])
    t_full = int(meta["n_samples"])
    if c < 2 or t_full < 16:
        _write_result(
            result_path,
            {
                "ok": False,
                "error": "n_channels < 2 or n_samples < 16",
                "n_channels": c,
                "n_samples_full": t_full,
                "n_samples_fit": 0,
                "stride": 1,
            },
        )
        return 1

    raw_f32 = np.fromfile(eeg_path, dtype=np.float32)
    if raw_f32.size != c * t_full:
        _write_result(
            result_path,
            {
                "ok": False,
                "error": f"eeg.f32 size {raw_f32.size} != C*T ({c}*{t_full})",
                "n_channels": c,
                "n_samples_full": t_full,
                "n_samples_fit": 0,
                "stride": 1,
            },
        )
        return 1

    eeg_ct = raw_f32.reshape(c, t_full)

    try:
        import mne

        # µV pour stockage cohérent avec l’app ; détection Volts sur le segment complet
        eeg_uV_full = eeg_ct.astype(np.float64)
        if float(np.nanmax(np.abs(eeg_uV_full))) < 1e-3:
            eeg_uV_full *= 1e6

        volts = eeg_uV_full * 1e-6
        sfreq_orig = float(meta.get("sfreq", 256.0))
        if not (sfreq_orig > 0.0) or not np.isfinite(sfreq_orig):
            raise RuntimeError("sfreq invalide dans meta.json")
        ch_names = _mne_channel_names(meta, c)

        info = mne.create_info(ch_names, sfreq_orig, ch_types="eeg", verbose=False)
        raw = mne.io.RawArray(volts.copy(), info, verbose=False)
        raw = apply_safe_montage(raw)

        c_input = int(c)
        if int(raw.info["nchan"]) != c_input:
            raise RuntimeError(
                f"invariant canaux: nchan {raw.info['nchan']} != meta n_channels {c_input}"
            )

        raw.load_data()
        # Dérives lentes / continu : l’ICA (mélange instantané + blanchiment) suppose un signal sans offset lent dominant.
        with warnings.catch_warnings():
            warnings.simplefilter("ignore")
            raw.filter(l_freq=1.0, h_freq=None, picks="eeg", verbose=False)

        fit_sfreq = float(raw.info["sfreq"])
        fit_preprocess = "none"
        if int(raw.n_times) > MAX_T_FIT:
            # Fréquence cible ≈ garde ~MAX_T_FIT points ; resample MNE = filtre anti-repliement puis sous-échantillonnage.
            fit_sfreq = (sfreq_orig * float(MAX_T_FIT)) / float(t_full)
            fit_sfreq = min(fit_sfreq, sfreq_orig * (1.0 - 1e-6))
            fit_sfreq = max(fit_sfreq, 1e-3)
            raw.resample(fit_sfreq, npad="auto", verbose=False)
            fit_preprocess = "mne_resample"

        volts_fit = np.asarray(raw.get_data(), dtype=np.float64)
        t_fit = int(volts_fit.shape[1])
        eeg_uV = volts_fit * 1e6
        mean_uv = np.mean(eeg_uV, axis=1)
        xc_uv = eeg_uV - mean_uv[:, np.newaxis]
        amp_scale = float(effective_ica_init_amplitude_scale_float(meta))
        if abs(amp_scale - 1.0) > 1e-18:
            xc_uv = xc_uv * amp_scale

        n_rank = _sensor_rank(volts_fit)
        method, fit_params, method_label = _resolve_ica_method(meta)
        if method == "fastica":
            apply_fastica_symmetric_decorrelation_prefit(meta, fit_params)
        n_restart_runs = int(effective_ica_n_restarts_int(meta))
        if method == "fastica" and n_restart_runs > 1:
            fit_params["n_init"] = n_restart_runs
        if method == "fastica":
            _maybe_attach_fastica_w_init(fit_params, meta, xc_uv, n_rank)

        ica = None
        backend_family = "classic"
        fit_mode = "single"
        diagnostics: dict = {}
        algorithm_id = method
        if method in ("rica", "sica", "kica", "tica", "slowica", "vae-ica", "ivae", "flow-ica", "tcl", "amica", "group-ica"):
            group_inputs = None
            if method == "group-ica":
                raw_list = meta.get("group_inputs")
                if isinstance(raw_list, list) and raw_list:
                    loaded = []
                    for rel in raw_list:
                        p = (work / str(rel)).resolve()
                        if p.is_file():
                            arr = np.fromfile(p, dtype=np.float32)
                            if arr.size % c == 0 and arr.size >= c * 16:
                                loaded.append(arr.reshape(c, arr.size // c).astype(np.float64))
                    if loaded:
                        group_inputs = loaded
            contract = dispatch_research_backend(method, xc_uv, n_rank, group_inputs=group_inputs, meta=meta)
            b_core = contract.b_core
            s_uv = contract.s_uv
            pca_comp = contract.pca_comp
            p_eig = contract.pca_eig
            k_ic = int(b_core.shape[0])
            p_pca = int(pca_comp.shape[0])
            method_label = {
                "rica": "RICA",
                "sica": "SICA",
                "kica": "kICA",
                "tica": "TICA",
                "slowica": "SlowICA",
                "vae-ica": "VAE-ICA",
                "ivae": "iVAE",
                "flow-ica": "Flow-ICA",
                "tcl": "TCL",
                "amica": "AMICA-like",
                "group-ica": "Group ICA",
            }.get(method, method_label)
            backend_family = contract.backend_family
            fit_mode = contract.fit_mode
            diagnostics = contract.diagnostics
        elif method in ("sobi", "jade", "robustica", "complex-ica"):
            if method in ("sobi", "jade"):
                b_core, s_uv, pca_comp, p_eig = _external_sobi_or_jade(xc_uv, n_rank, method)
            elif method == "robustica":
                b_core, s_uv, pca_comp, p_eig = _external_robustica(xc_uv, n_rank, meta)
            elif method == "complex-ica":
                b_core, s_uv, pca_comp, p_eig = _external_complex_ica(xc_uv, n_rank, meta)
            else:
                b_core, s_uv, pca_comp, p_eig = _external_group_ica(xc_uv, n_rank, meta)
            k_ic = int(b_core.shape[0])
            p_pca = int(pca_comp.shape[0])
            backend_family = "external"
            if method == "group-ica":
                fit_mode = "group"
                diagnostics["fit_mode"] = "group"
        else:
            if method == "picard":
                try:
                    import picard  # noqa: F401
                except ImportError as e:
                    raise RuntimeError(
                        f"Algorithme {method_label} indisponible: python-picard manquant ({e})."
                    )
            with warnings.catch_warnings():
                warnings.simplefilter("ignore")
                rs_mne = effective_ica_random_seed_int(meta)
                ica_kw: dict = {
                    "n_components": n_rank,
                    "method": method,
                    "random_state": rs_mne,
                    "max_iter": 500,
                    "fit_params": fit_params,
                }
                try:
                    sig = inspect.signature(mne.preprocessing.ICA.__init__)
                except (TypeError, ValueError):
                    sig = None
                nj = int(effective_ica_n_workers(meta))
                if sig is not None and "n_jobs" in sig.parameters:
                    ica_kw["n_jobs"] = nj
                ica = mne.preprocessing.ICA(**ica_kw)
                ica.fit(raw, verbose=False)

            # Sources (Volts → µV), shape (K, T_fit)
            # Use Raw-based API (stable across MNE versions) instead of ndarray transform.
            s_v = ica.get_sources(raw).get_data()
            k_ic = int(s_v.shape[0])
            s_uv = s_v.astype(np.float64) * 1e6

            # B (K,C) tel que S_uv ≈ B @ Xc_uv (µV centré) ; même matrice qu’en Volts sur Xc_v.
            b_core = s_uv @ np.linalg.pinv(xc_uv, rcond=1e-12)

            # Si MNE fournit W@PCA cohérent avec le même centrage µV, préférer (stabilité numérique).
            if hasattr(ica, "pca_components_") and ica.pca_components_ is not None:
                um = np.asarray(ica.unmixing_matrix_, dtype=np.float64)
                pc = np.asarray(ica.pca_components_, dtype=np.float64)
                if um.ndim == 2 and pc.ndim == 2 and um.shape[1] == pc.shape[0]:
                    try:
                        unmix_analytic = um @ pc
                        if unmix_analytic.shape == (k_ic, c):
                            scale_x = max(1e-12, float(np.max(np.abs(xc_uv))))
                            resid_a = float(np.max(np.abs(s_uv - unmix_analytic @ xc_uv)))
                            if resid_a <= 5e-3 * scale_x:
                                b_core = unmix_analytic
                    except Exception:
                        pass

            # PCA MNE export (réel)
            pca_comp = np.asarray(ica.pca_components_, dtype=np.float64)
            p_eig = np.asarray(ica.pca_explained_variance_, dtype=np.float64)
            if pca_comp.ndim != 2:
                raise RuntimeError("ICA: pca_components_ forme inattendue")
            p_pca = int(pca_comp.shape[0])
            if p_eig.shape[0] != p_pca:
                # fallback taille — rare selon version MNE
                if p_eig.size >= p_pca:
                    p_eig = p_eig.reshape(-1)[:p_pca].copy()
                else:
                    raise RuntimeError("ICA: pca_explained_variance_ incompatible avec pca_components_")
            backend_family = "classic"

        s_uv, b_core, stability_notes = apply_neurica_stability_postprocess(
            meta, xc_uv, s_uv, b_core, float(raw.info["sfreq"])
        )
        diagnostics["stability_post"] = stability_notes

        scale_x = max(1e-12, float(np.max(np.abs(xc_uv))))
        resid = float(np.max(np.abs(s_uv - b_core @ xc_uv)))
        resid_ratio = resid / scale_x
        # Small mismatch is expected across MNE/FastICA internals and numerical paths.
        # Keep a hard-stop only for clearly broken decompositions.
        if resid_ratio > 0.20:
            raise RuntimeError(
                f"ICA sources vs B@Xc mismatch: max_abs={resid:g} (scale_X={scale_x:g})"
            )

        # Topographie : pseudo-inverse de B, colonnes normalisées (C, K)
        mixing = np.linalg.pinv(b_core, rcond=1e-12)
        _normalize_mixing_columns_l2_polarity(mixing, s_uv)

        s_uv, mixing, rejection_notes = apply_neurica_rejection_postprocess(
            meta, float(raw.info["sfreq"]), xc_uv, s_uv, mixing
        )
        diagnostics["rejection_post"] = rejection_notes

        topo_kc = np.zeros((k_ic, c), dtype=np.float64)
        for ic in range(k_ic):
            topo_kc[ic, :] = mixing[:, ic]

        mean_uv.astype(np.float64).tofile(work / "ica_mean.f64")
        pca_comp.reshape(-1).tofile(work / "pca_v.f64")
        p_eig.tofile(work / "pca_eigenvalues.f64")
        b_core.reshape(-1).tofile(work / "w_whitened.f64")
        s_uv.astype(np.float32).reshape(-1).tofile(work / "ica_sources.f32")
        topo_kc.reshape(-1).tofile(work / "ica_topo.f64")

        _write_result(
            result_path,
            {
                "ok": True,
                "error": None,
                "n_channels": c,
                "n_channels_input": c_input,
                "channel_names": [str(x) for x in raw.ch_names],
                "ica_montage": "apply_safe_montage_1005",
                "n_samples_full": t_full,
                "n_samples_fit": t_fit,
                "stride": 1,
                "fit_temporal_preprocess": fit_preprocess,
                "original_sfreq": sfreq_orig,
                "fit_sfreq": float(raw.info["sfreq"]),
                "ica_unmixing_mode": "direct",
                "contract_version": CONTRACT_VERSION,
                "ica_engine": "mne" if method in ("fastica", "infomax", "picard") else "external",
                "backend_family": backend_family,
                "algorithm_id": algorithm_id,
                "fit_mode": fit_mode,
                "diagnostics": diagnostics,
                "ica_algorithm_requested": str(meta.get("ica_algorithm", "fastica")),
                "ica_algorithm_used": method_label,
                "n_ica_components": k_ic,
                "n_pca_components": p_pca,
                "n_sensor_rank": n_rank,
                "sources_residual_max_abs": resid,
                "sources_residual_ratio": resid_ratio,
            },
        )
        return 0
    except Exception as e:
        _write_result(
            result_path,
            {
                "ok": False,
                "error": f"ICA backend: {e}",
                "n_channels": c,
                "n_samples_full": t_full,
                "n_samples_fit": 0,
                "stride": 1,
            },
        )
        return 1


if __name__ == "__main__":
    sys.exit(main())
