#!/usr/bin/env python3
"""
ICLabel inference for Signal Studio (NEURICA).

Reads a payload directory written by ICLabelClassifier (meta.json + binary arrays),
rebuilds the official mne-icalabel feature pipeline (topo / PSD / autocorr) and runs
the bundled ICLabelNet ONNX model via mne_icalabel.

``apply_safe_montage`` (shared with ``compute_ica``) is applied to ``raw`` immediately after
``RawArray``. Topomaps / picks use ``raw.ch_names`` (MNE peut suffixer des doublons, ex. ``T8-P8-1``)
aussi bien que l’ordre C×T des tableaux, pour rester aligné sur ``_picks_to_idx``.

Requires: mne, mne-icalabel, numpy, and onnxruntime or torch (see scripts/setup_macos_iclabel_deps.sh).
"""
from __future__ import annotations

import json
import os
import sys
import traceback

# Quieter MNE before import (also helps environments with read-only ~/.mne)
os.environ.setdefault("MNE_LOGGING_LEVEL", "WARNING")
os.environ.setdefault("MNE_SKIP_NETWORKING_COMMANDS", "1")
from pathlib import Path
from types import SimpleNamespace
from typing import Any

import numpy as np

# --- output class order matches mne_icalabel / UI ---
CLASS_NAMES = ("Brain", "Muscle", "Eye", "Heart", "Line", "Channel", "Other")

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))
from mne_montage_resolve import apply_safe_montage


def _write_result(
    path: Path,
    ok: bool,
    labels: list[str] | None,
    error: str | None,
    *,
    diagnostics: dict | None = None,
    probabilities: list[list[float]] | None = None,
    reliability: str | None = None,
) -> None:
    out = {"ok": ok, "labels": labels or [], "error": error}
    if diagnostics is not None:
        out["diagnostics"] = diagnostics
    if probabilities is not None:
        out["probabilities"] = probabilities
    if reliability is not None:
        out["reliability"] = reliability
    path.write_text(json.dumps(out, ensure_ascii=False), encoding="utf-8")


def _iclabel_montage_diagnostics(C: int) -> dict[str, Any]:
    return {
        "n_channels": C,
        "n_from_3d": 0,
        "n_from_2d": 0,
        "n_from_builtin_montage": 0,
        "n_std1020_matched": 0,
        "n_unresolved": 0,
        "n_fallback_ring": 0,
        "unresolved_names": [],
        "primary_montage": "apply_safe_montage_1005",
        "montage_family": "standard_10xx",
        "method": "apply_safe_montage",
    }


def _signalstudio_features(
    raw,
    *,
    icawinv: np.ndarray,
    icaact: np.ndarray,
    ch_names: list[str],
    n_components: int,
):
    """Same sequencing as mne_icalabel.iclabel.features.get_iclabel_features (without ICA warnings).

    ``ch_names`` must match ``raw.ch_names`` (MNE may have deduplicated labels vs. external JSON).
    """
    from mne.io import BaseRaw

    from mne_icalabel.iclabel.features import (
        _eeg_autocorr,
        _eeg_autocorr_welch,
        _eeg_rpsd,
        _eeg_topoplot,
    )

    ica_stub = SimpleNamespace(n_components_=n_components, ch_names=ch_names)

    topo = _eeg_topoplot(raw, icawinv, ch_names)
    psd = _eeg_rpsd(raw, ica_stub, icaact)
    assert isinstance(raw, BaseRaw)
    if raw.times.size / raw.info["sfreq"] > 5.0:
        autocorr = _eeg_autocorr_welch(raw, ica_stub, icaact)
    else:
        autocorr = _eeg_autocorr(raw, ica_stub, icaact)

    topo *= 0.99
    psd *= 0.99
    autocorr *= 0.99

    return topo, psd, autocorr


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: iclabel_run.py <work_directory>", file=sys.stderr)
        return 2

    work = Path(sys.argv[1]).resolve()
    result_path = work / "result.json"

    try:
        import mne
        from mne_icalabel.iclabel.network import run_iclabel

        meta_path = work / "meta.json"
        if not meta_path.is_file():
            _write_result(result_path, False, None, f"missing {meta_path}")
            return 1

        meta = json.loads(meta_path.read_text(encoding="utf-8"))
        meta_ver = int(meta.get("version", 1))

        C = int(meta["n_channels"])
        T = int(meta["n_samples"])
        sfreq = float(meta["sfreq"])
        channels_meta: list[dict] = meta.get("channels", [])
        ch_names = [str(c["name"]) for c in channels_meta[:C]]

        eeg_path = work / "eeg.f32"
        mean_path = work / "ica_mean.f64"
        v_path = work / "pca_v.f64"
        eig_path = work / "pca_eigenvalues.f64"
        w_path = work / "w_whitened.f64"

        for p in (eeg_path, mean_path, v_path, eig_path, w_path):
            if not p.is_file():
                _write_result(result_path, False, None, f"missing data file {p.name}")
                return 1

        eeg_uv = np.fromfile(eeg_path, dtype=np.float32).reshape(C, T)
        mean = np.fromfile(mean_path, dtype=np.float64)
        if mean.size != C:
            _write_result(result_path, False, None, f"ica_mean length {mean.size} != n_channels {C}")
            return 1

        eig = np.fromfile(eig_path, dtype=np.float64)
        P = int(eig.size)
        V_flat = np.fromfile(v_path, dtype=np.float64)
        W_flat = np.fromfile(w_path, dtype=np.float64)

        if W_flat.size % C != 0:
            _write_result(result_path, False, None, f"w_whitened length {W_flat.size} pas multiple de C={C}")
            return 1
        K = W_flat.size // C

        if meta_ver >= 2:
            P_meta = int(meta.get("n_pca_components", P))
            if P_meta != P:
                _write_result(
                    result_path,
                    False,
                    None,
                    f"n_pca_components meta ({P_meta}) != fichier ({P})",
                )
                return 1
            K_meta = int(meta.get("n_ica_components", K))
            if K_meta != K:
                _write_result(
                    result_path,
                    False,
                    None,
                    f"n_ica_components meta ({K_meta}) != déduit des fichiers ({K})",
                )
                return 1
        else:
            # Ancien payload carré C×C
            K = C
            if P != C or V_flat.size != C * C or W_flat.size != C * C:
                _write_result(
                    result_path,
                    False,
                    None,
                    "meta version 1 attend des matrices carrées C×C ; relancez NEURICA.",
                )
                return 1

        if V_flat.size != P * C:
            _write_result(result_path, False, None, f"pca_v size {V_flat.size} != P*C ({P}*{C})")
            return 1
        if W_flat.size != K * C:
            _write_result(result_path, False, None, f"w_whitened size {W_flat.size} != K*C ({K}*{C})")
            return 1

        W = W_flat.reshape(K, C)

        mode = str(meta.get("ica_unmixing_mode", "legacy")).strip().lower()
        Xc = eeg_uv.astype(np.float64) - mean.reshape(C, 1)
        if mode == "direct":
            # B (K,C) : icaact = B @ Xc (NEURICA / MNE)
            B = W
        else:
            # Ancien pipeline sklearn carré uniquement
            if K != C or P != C:
                _write_result(
                    result_path,
                    False,
                    None,
                    "ica_unmixing_mode legacy requiert des matrices carrées C×C (ancien export).",
                )
                return 1
            scale = np.sqrt(np.maximum(eig, 1e-12))
            Dinv = np.diag(1.0 / scale)
            B = W @ Dinv @ V.T
        icawinv = np.linalg.pinv(B)
        icaact = (B @ Xc).astype(np.float64)

        data_volts = eeg_uv.astype(np.float64) * 1e-6
        info = mne.create_info(ch_names, sfreq, ch_types="eeg", verbose=False)
        raw = mne.io.RawArray(data_volts, info, verbose=False)
        raw = apply_safe_montage(raw)
        # MNE renomme les libellés en double (T8-P8, T8-P8 → T8-P8, T8-P8-1) : les picks doivent
        # utiliser la liste de ``raw``, pas celle lue du JSON, sinon _picks_to_idx échoue.
        ch_names_mne = [str(n) for n in raw.ch_names]
        if len(ch_names_mne) != C:
            _write_result(
                result_path,
                False,
                None,
                f"raw nchan {len(ch_names_mne)} != n_channels {C} après RawArray; pipeline incohérent.",
            )
            return 1

        diag = _iclabel_montage_diagnostics(C)
        mapped_ratio = 1.0
        diag["mapped_ratio"] = mapped_ratio
        diag["n_mapped"] = C
        diag["montage_scores_preview"] = [
            {
                "montage": "apply_safe_montage (mne_montage_resolve.apply_safe_montage)",
                "matched": C,
                "n_channels": C,
            }
        ]

        topo, psd, autocorr = _signalstudio_features(
            raw,
            icawinv=icawinv,
            icaact=icaact,
            ch_names=ch_names_mne,
            n_components=K,
        )

        try:
            probs = run_iclabel(topo, psd, autocorr, backend="onnx")
        except ImportError:
            probs = run_iclabel(topo, psd, autocorr, backend=None)
        probs = np.asarray(probs)
        if probs.ndim != 2 or probs.shape[1] != 7:
            _write_result(
                result_path,
                False,
                None,
                f"unexpected network output shape {probs.shape}, expected (N, 7)",
            )
            return 1

        labels_out: list[str] = []
        probs_out = probs.astype(np.float32).tolist()
        confidence = probs.max(axis=1).astype(np.float64)
        mean_conf = float(np.mean(confidence)) if confidence.size > 0 else 0.0
        p95_conf = float(np.percentile(confidence, 95)) if confidence.size > 0 else 0.0
        diag["mean_confidence"] = mean_conf
        diag["p95_confidence"] = p95_conf
        diag["n_components"] = int(K)
        reliability = "high" if (mapped_ratio >= 0.90 and mean_conf >= 0.65) else ("medium" if mapped_ratio >= 0.80 else "low")

        for row in range(probs.shape[0]):
            k = int(np.argmax(probs[row]))
            labels_out.append(CLASS_NAMES[k] if k < len(CLASS_NAMES) else f"class_{k}")

        _write_result(
            result_path,
            True,
            labels_out,
            None,
            diagnostics=diag,
            probabilities=probs_out,
            reliability=reliability,
        )
        return 0

    except Exception:
        tb = traceback.format_exc()
        try:
            _write_result(work / "result.json", False, None, tb, diagnostics={"exception": True})
        except OSError:
            pass
        print(tb, file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
