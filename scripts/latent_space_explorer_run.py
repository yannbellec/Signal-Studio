#!/usr/bin/env python3
"""Latent Space Explorer — PCA / UMAP / t-SNE on autoencoder embeddings."""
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


def _load_latent(model_manifest: Path, data_manifest: Path | None) -> tuple[np.ndarray, np.ndarray | None, list]:
    man_m = read_json(model_manifest)
    if man_m.get("latent"):
        Z = np.load(man_m["latent"])
    elif data_manifest and data_manifest.exists():
        import torch
        from autoencoder_torch import build_autoencoder, pick_device

        ckpt = torch.load(man_m["model"], map_location="cpu", weights_only=False)
        spec = ckpt.get("spec", {})
        man_x = read_json(data_manifest)
        X = np.load(man_x.get("X_train", man_x.get("X_recon", man_x["X"])))
        model = build_autoencoder(
            int(spec["n_channels"]),
            int(spec["n_times"]),
            int(spec.get("latent_dim", 8)),
            backbone=str(spec.get("backbone", "cnn")),
        )
        model.load_state_dict(ckpt["state_dict"])
        device = pick_device()
        model = model.to(device).eval()
        with torch.no_grad():
            Z = model.encode(torch.tensor(X, dtype=torch.float32, device=device)).cpu().numpy()
    else:
        raise ValueError("No latent vectors — run Neural Net Predict first.")

    labels = None
    label_names: list[str] = []
    if data_manifest and data_manifest.exists():
        man_y = read_json(data_manifest)
        if "y_train" in man_y:
            labels = np.load(man_y["y_train"])
        elif "y" in man_y:
            labels = np.load(man_y["y"])
        if labels is not None and labels.shape[0] != Z.shape[0]:
            labels = labels[: Z.shape[0]]
    return Z, labels, label_names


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

        emb = TSNE(n_components=2, random_state=42, perplexity=min(30, max(5, Z.shape[0] // 4))).fit_transform(Z)
        return emb.astype(np.float64), "t-SNE"
    from sklearn.decomposition import PCA

    emb = PCA(n_components=min(2, Z.shape[1])).fit_transform(Z)
    return emb.astype(np.float64), "PCA"


def build_payload(
    model_manifest: Path,
    data_manifest: Path | None,
    labels_manifest: Path | None,
    projection: str,
) -> dict:
    Z, labels_from_data, _ = _load_latent(model_manifest, data_manifest)
    if labels_manifest and labels_manifest.exists():
        man_l = read_json(labels_manifest)
        if "y_train" in man_l:
            labels = np.load(man_l["y_train"])
        elif "y" in man_l:
            labels = np.load(man_l["y"])
        else:
            labels = labels_from_data
    else:
        labels = labels_from_data

    if labels is not None and labels.shape[0] != Z.shape[0]:
        labels = labels[: Z.shape[0]]

    emb, proj_name = _project(Z, projection)
    points = emb.tolist()
    colors = []
    if labels is not None:
        for lab in labels[: emb.shape[0]]:
            colors.append(int(lab))
    else:
        colors = [0] * emb.shape[0]

    return {
        "valid": True,
        "title": f"{Z.shape[0]} trials · {Z.shape[1]}D latent → {proj_name}",
        "projection": proj_name,
        "n_points": int(emb.shape[0]),
        "latent_dim": int(Z.shape[1]),
        "points": points,
        "labels": colors,
        "has_labels": labels is not None,
    }


def main() -> int:
    work_dir = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".")
    try:
        meta = read_json(work_dir / "meta.json")
        params = meta.get("params") or {}
        data_man = Path(meta["data_manifest"]) if meta.get("data_manifest") else None
        labels_man = Path(meta["labels_manifest"]) if meta.get("labels_manifest") else None
        payload = build_payload(
            Path(meta["model_manifest"]),
            data_man,
            labels_man,
            str(params.get("projection", "pca")),
        )
        out = work_dir / "latent_space.json"
        write_json(out, payload)
        write_json(work_dir / "result.json", {"ok": True, "json_path": str(out)})
        return 0
    except Exception as exc:
        write_json(
            work_dir / "result.json",
            {"ok": False, "error": str(exc), "trace": traceback.format_exc()},
        )
        return 1


if __name__ == "__main__":
    sys.exit(main())
