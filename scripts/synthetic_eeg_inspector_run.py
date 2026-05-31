#!/usr/bin/env python3
"""Synthetic EEG Inspector — time/PSD/UMAP views + FID score."""
from __future__ import annotations

import json
import sys
import traceback
from pathlib import Path

import numpy as np

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

from reject_common import read_json, write_json  # noqa: E402


def _load_X(manifest: Path, max_n: int = 500) -> np.ndarray:
    man = read_json(manifest)
    key = "X_train" if "X_train" in man else "X"
    X = np.load(man[key]).astype(np.float32)
    if X.shape[0] > max_n:
        idx = np.linspace(0, X.shape[0] - 1, max_n, dtype=int)
        X = X[idx]
    return X


def _trial_psd(x: np.ndarray, sfreq: float = 250.0) -> tuple[np.ndarray, np.ndarray]:
    """Mean PSD across channels for one trial (n_ch, n_t)."""
    from scipy.signal import welch

    psds = []
    for ch in range(x.shape[0]):
        f, p = welch(x[ch], fs=sfreq, nperseg=min(256, x.shape[1]))
        psds.append(p)
    p_mean = np.mean(np.stack(psds, axis=0), axis=0)
    return f.astype(np.float64), p_mean.astype(np.float64)


def _features_for_fid(X: np.ndarray) -> np.ndarray:
    """Simple feature vector: per-trial mean, std, band powers."""
    feats = []
    for i in range(X.shape[0]):
        trial = X[i]
        row = [
            float(trial.mean()),
            float(trial.std()),
            float(np.abs(trial).mean()),
            float(trial.max() - trial.min()),
        ]
        try:
            _, psd = _trial_psd(trial)
            row.extend([float(psd.mean()), float(psd.std()), float(psd.max())])
        except Exception:
            row.extend([0.0, 0.0, 0.0])
        feats.append(row)
    return np.array(feats, dtype=np.float64)


def frechet_distance(mu1: np.ndarray, sigma1: np.ndarray, mu2: np.ndarray, sigma2: np.ndarray) -> float:
    diff = mu1 - mu2
    covmean, _ = np.linalg.eig(sigma1 @ sigma2)
    covmean = np.sqrt(np.maximum(covmean, 0)).sum()
    return float(diff.dot(diff) + np.trace(sigma1) + np.trace(sigma2) - 2.0 * covmean)


def compute_fid(X_real: np.ndarray, X_fake: np.ndarray) -> float:
    fr = _features_for_fid(X_real)
    ff = _features_for_fid(X_fake)
    mu_r, mu_f = fr.mean(axis=0), ff.mean(axis=0)
    sig_r = np.cov(fr.T) + np.eye(fr.shape[1]) * 1e-6
    sig_f = np.cov(ff.T) + np.eye(ff.shape[1]) * 1e-6
    return frechet_distance(mu_r, sig_r, mu_f, sig_f)


def _project_2d(Z: np.ndarray, method: str) -> tuple[np.ndarray, str]:
    m = method.strip().lower()
    if "umap" in m:
        try:
            import umap

            emb = umap.UMAP(n_components=2, random_state=42).fit_transform(Z)
            return emb.astype(np.float64), "UMAP"
        except ImportError:
            pass
    if "tsne" in m:
        from sklearn.manifold import TSNE

        emb = TSNE(n_components=2, random_state=42, perplexity=min(30, max(5, Z.shape[0] // 4))).fit_transform(Z)
        return emb.astype(np.float64), "t-SNE"
    from sklearn.decomposition import PCA

    emb = PCA(n_components=2).fit_transform(Z)
    return emb.astype(np.float64), "PCA"


def build_payload(
    real_manifest: Path,
    synthetic_manifest: Path,
    view_mode: str,
    compute_fid_flag: bool,
) -> dict:
    Xr = _load_X(real_manifest)
    Xf = _load_X(synthetic_manifest)
    n_show = min(3, Xr.shape[0], Xf.shape[0])
    trial_idx = 0

    payload: dict = {
        "valid": True,
        "title": "Synthetic EEG Inspector",
        "view_mode": view_mode,
        "n_real": int(Xr.shape[0]),
        "n_synthetic": int(Xf.shape[0]),
    }

    if view_mode in ("time", "time_domain", "waves"):
        ch = 0
        payload["time_domain"] = {
            "channel": ch,
            "trial": trial_idx,
            "real": Xr[trial_idx, ch].tolist(),
            "synthetic": Xf[trial_idx, ch].tolist(),
            "n_times": int(Xr.shape[2]),
        }
    elif view_mode in ("psd", "frequency", "frequency_domain"):
        fr, pr = _trial_psd(Xr[trial_idx])
        ff, pf = _trial_psd(Xf[trial_idx])
        payload["psd"] = {
            "freqs": fr.tolist(),
            "real": pr.tolist(),
            "synthetic": pf.tolist(),
        }
    else:
        Z = np.concatenate([_features_for_fid(Xr), _features_for_fid(Xf)], axis=0)
        emb, proj_name = _project_2d(Z, view_mode)
        domains = [0] * Xr.shape[0] + [1] * Xf.shape[0]
        payload["projection"] = {
            "name": proj_name,
            "points": [[float(emb[i, 0]), float(emb[i, 1])] for i in range(emb.shape[0])],
            "domains": domains,
        }

    if compute_fid_flag:
        payload["fid"] = compute_fid(Xr, Xf)
        payload["fid_computed"] = True
    else:
        payload["fid_computed"] = False

    return payload


def main() -> int:
    work_dir = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".")
    try:
        meta = read_json(work_dir / "meta.json")
        real_m = Path(meta["real_manifest"])
        synth_m = Path(meta["synthetic_manifest"])
        params = meta.get("params") or {}
        payload = build_payload(
            real_m,
            synth_m,
            str(params.get("view_mode", "time")),
            bool(params.get("compute_fid", False)),
        )
        write_json(work_dir / "synthetic_inspector.json", payload)
        fid_msg = f" FID={payload['fid']:.3f}" if payload.get("fid_computed") else ""
        write_json(work_dir / "result.json", {"ok": True, "summary": payload.get("view_mode", "") + fid_msg})
        return 0
    except Exception as e:
        write_json(work_dir / "result.json", {"ok": False, "error": str(e), "trace": traceback.format_exc()})
        return 1


if __name__ == "__main__":
    sys.exit(main())
