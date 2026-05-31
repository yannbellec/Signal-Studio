#!/usr/bin/env python3
"""Domain Alignment Monitor — PCA / t-SNE / UMAP on transfer-learning features (source vs target)."""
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
from domain_adaptation_torch import build_domain_adaptation_model, pick_device  # noqa: E402


def _load_X(manifest: Path) -> np.ndarray:
    man = read_json(manifest)
    key = "X_train" if "X_train" in man else "X"
    return np.load(man[key]).astype(np.float32)


def _load_y(manifest: Path | None) -> np.ndarray | None:
    if manifest is None or not manifest.exists():
        return None
    man = read_json(manifest)
    for key in ("y_train", "y"):
        if key in man:
            y = np.load(man[key])
            return y.astype(np.int64)
    return None


def _extract_features(model_manifest: Path, data_manifest: Path, max_trials: int = 400) -> np.ndarray:
    import torch

    man_m = read_json(model_manifest)
    spec_path = Path(man_m.get("model_spec", ""))
    spec = read_json(spec_path) if spec_path.exists() else {}
    ckpt_path = Path(man_m.get("model", ""))
    if not ckpt_path.exists():
        raise ValueError("Trained model checkpoint missing — run Neural Net Fit first.")

    X = _load_X(data_manifest)
    if X.shape[0] > max_trials:
        idx = np.linspace(0, X.shape[0] - 1, max_trials, dtype=int)
        X = X[idx]

    device = pick_device()
    model = build_domain_adaptation_model(spec).to(device)
    ckpt = torch.load(ckpt_path, map_location=device, weights_only=False)
    if "state_dict" in ckpt:
        model.load_state_dict(ckpt["state_dict"], strict=False)
    model.eval()

    feats = []
    bs = 32
    with torch.no_grad():
        for i in range(0, X.shape[0], bs):
            xb = torch.tensor(X[i : i + bs], dtype=torch.float32, device=device)
            _, _, f = model(xb, alpha=0.0)
            feats.append(f.cpu().numpy())
    return np.concatenate(feats, axis=0)


def _project(Z: np.ndarray, method: str) -> tuple[np.ndarray, str]:
    method_l = method.strip().lower()
    if "umap" in method_l:
        try:
            import umap

            emb = umap.UMAP(n_components=2, random_state=42).fit_transform(Z)
            return emb.astype(np.float64), "UMAP"
        except ImportError:
            pass
    if "tsne" in method_l or "t-sne" in method_l:
        from sklearn.manifold import TSNE

        emb = TSNE(
            n_components=2,
            random_state=42,
            perplexity=min(30, max(5, Z.shape[0] // 4)),
        ).fit_transform(Z)
        return emb.astype(np.float64), "t-SNE"
    from sklearn.decomposition import PCA

    emb = PCA(n_components=min(2, Z.shape[1])).fit_transform(Z)
    return emb.astype(np.float64), "PCA"


def build_payload(
    model_manifest: Path,
    source_manifest: Path,
    target_manifest: Path,
    labels_manifest: Path | None,
    projection: str,
    colorize_by_domain: bool,
) -> dict:
    Fs = _extract_features(model_manifest, source_manifest)
    Ft = _extract_features(model_manifest, target_manifest)
    Z = np.concatenate([Fs, Ft], axis=0)
    domains = np.concatenate([np.zeros(Fs.shape[0], dtype=np.int32), np.ones(Ft.shape[0], dtype=np.int32)])
    labels = None
    if not colorize_by_domain and labels_manifest is not None:
        ys = _load_y(labels_manifest)
        if ys is not None:
            ys_s = ys[: Fs.shape[0]] if ys.shape[0] >= Fs.shape[0] else np.pad(ys, (0, Fs.shape[0] - ys.shape[0]), constant_values=-1)
            labels = np.concatenate([ys_s[: Fs.shape[0]], np.full(Ft.shape[0], -1, dtype=np.int64)])
    emb, proj_name = _project(Z, projection)
    points = [[float(emb[i, 0]), float(emb[i, 1])] for i in range(emb.shape[0])]
    return {
        "valid": True,
        "title": "Domain Alignment Monitor",
        "projection": proj_name,
        "colorize_by_domain": bool(colorize_by_domain),
        "n_source": int(Fs.shape[0]),
        "n_target": int(Ft.shape[0]),
        "points": points,
        "domains": domains.tolist(),
        "labels": labels.tolist() if labels is not None else [],
        "has_labels": labels is not None,
    }


def main() -> int:
    work_dir = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".")
    try:
        meta = read_json(work_dir / "meta.json")
        model_m = Path(meta["model_manifest"])
        source_m = Path(meta["source_manifest"])
        target_m = Path(meta["target_manifest"])
        labels_m = Path(meta["labels_manifest"]) if meta.get("labels_manifest") else None
        params = meta.get("params") or {}
        payload = build_payload(
            model_m,
            source_m,
            target_m,
            labels_m,
            str(params.get("projection", "pca")),
            bool(params.get("colorize_by_domain", True)),
        )
        write_json(work_dir / "domain_alignment.json", payload)
        write_json(work_dir / "result.json", {"ok": True, "summary": payload["projection"] + " projection ready"})
        return 0
    except Exception as e:
        write_json(
            work_dir / "result.json",
            {"ok": False, "error": str(e), "trace": traceback.format_exc()},
        )
        return 1


if __name__ == "__main__":
    sys.exit(main())
