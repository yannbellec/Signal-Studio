#!/usr/bin/env python3
"""Build electrode graph adjacency for GNN pipeline (Signal Studio BUILDER)."""
from __future__ import annotations

import json
import sys
from pathlib import Path

import numpy as np

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

from reject_common import load_epochs_bundle, write_json  # noqa: E402


def _eeg_montage_positions(epochs) -> np.ndarray:
    import mne

    picks = mne.pick_types(epochs.info, meg=False, eeg=True, exclude="bads")
    if len(picks) == 0:
        picks = np.arange(len(epochs.ch_names))
    pos = []
    try:
        montage = epochs.get_montage()
        if montage is None:
            montage = mne.channels.make_standard_montage("standard_1020")
            epochs.set_montage(montage, on_missing="ignore")
            montage = epochs.get_montage()
        if montage is not None:
            layout = mne.channels.find_layout(epochs.info, exclude="bads")
            xy = layout.pos[:, :2]
            for i in range(len(picks)):
                pos.append([float(xy[i, 0]), float(xy[i, 1]), 0.0])
    except Exception:
        pass
    if len(pos) != len(picks):
        n = len(picks)
        angles = np.linspace(0, 2 * np.pi, n, endpoint=False)
        pos = [[float(np.cos(a)), float(np.sin(a)), 0.0] for a in angles]
    return np.asarray(pos, dtype=np.float64)


def _physical_edges(pos: np.ndarray, radius_cm: float) -> tuple[np.ndarray, np.ndarray]:
    n = pos.shape[0]
    scale = 0.1
    dist = np.linalg.norm(pos[:, None, :] - pos[None, :, :], axis=2) * scale
    mask = (dist > 0) & (dist <= radius_cm)
    src, dst = np.where(mask)
    weights = 1.0 - dist[src, dst] / max(radius_cm, 1e-6)
    return np.stack([src, dst], axis=0).astype(np.int64), weights.astype(np.float32)


def _correlation_edges(epochs, fmin: float, fmax: float, threshold: float) -> tuple[np.ndarray, np.ndarray]:
    from mne.filter import filter_data

    data = epochs.get_data()
    sfreq = float(epochs.info["sfreq"])
    filt = filter_data(data, sfreq, l_freq=fmin, h_freq=fmax, method="fir", verbose=False)
    n_ep, n_ch, _ = filt.shape
    mats = []
    for i in range(n_ep):
        c = np.corrcoef(filt[i])
        if c.ndim == 2:
            mats.append(np.abs(c))
    mat = np.nanmean(np.stack(mats, axis=0), axis=0) if mats else np.eye(n_ch)
    np.fill_diagonal(mat, 0.0)
    src, dst = np.where(mat >= threshold)
    weights = mat[src, dst].astype(np.float32)
    return np.stack([src, dst], axis=0).astype(np.int64), weights


def build_graph(
    epochs_dir: Path,
    edge_method: str,
    radius_cm: float,
    learnable: bool,
    work_dir: Path,
) -> dict:
    epochs = load_epochs_bundle(epochs_dir)
    epochs = epochs.copy().pick([c for c in epochs.ch_names if c])
    n_ch = len(epochs.ch_names)
    pos = _eeg_montage_positions(epochs)

    method_key = edge_method.strip().lower()
    if "physical" in method_key or "distance" in method_key:
        edge_index, edge_weight = _physical_edges(pos, radius_cm)
        method_used = "physical_distance"
    elif "functional" in method_key or "correlation" in method_key:
        edge_index, edge_weight = _correlation_edges(epochs, 4.0, 30.0, 0.35)
        method_used = "functional_correlation"
    else:
        edge_index, edge_weight = _physical_edges(pos, radius_cm * 1.5)
        method_used = "learnable_adjacency"

    if edge_index.shape[1] == 0:
        for i in range(n_ch - 1):
            extra = np.array([[i], [i + 1]], dtype=np.int64)
            edge_index = np.hstack([edge_index, extra]) if edge_index.size else extra
            edge_weight = np.append(edge_weight, [1.0])

    edge_index_path = work_dir / "edge_index.npy"
    edge_weight_path = work_dir / "edge_weight.npy"
    pos_path = work_dir / "node_pos.npy"
    np.save(edge_index_path, edge_index)
    np.save(edge_weight_path, edge_weight)
    np.save(pos_path, pos)

    manifest = {
        "kind": "graph",
        "edge_index": str(edge_index_path),
        "edge_weight": str(edge_weight_path),
        "node_pos": str(pos_path),
        "n_nodes": int(n_ch),
        "n_edges": int(edge_index.shape[1]),
        "ch_names": list(epochs.ch_names),
        "edge_method": method_used,
        "sparsity_radius_cm": float(radius_cm),
        "learnable_adjacency": bool(learnable),
        "epochs_dir": str(epochs_dir),
    }
    manifest_path = work_dir / "graph_manifest.json"
    write_json(manifest_path, manifest)
    return {
        "ok": True,
        "summary": f"Graph {n_ch} nodes, {edge_index.shape[1]} edges ({method_used})",
        "manifest": str(manifest_path),
        "n_nodes": int(n_ch),
        "n_edges": int(edge_index.shape[1]),
    }


def main() -> int:
    if len(sys.argv) < 2:
        print("Usage: gnn_graph_adjacency.py <work_dir>", file=sys.stderr)
        return 1
    work_dir = Path(sys.argv[1])
    meta = json.loads((work_dir / "meta.json").read_text(encoding="utf-8"))
    epochs_dir = Path(meta["epochs_dir"])
    params = meta.get("params", {})
    edge_method = str(params.get("edge_method", "Physical Distance"))
    radius_cm = float(params.get("sparsity_radius_cm", 3.0))
    learnable = bool(params.get("learnable_adjacency", False))
    result = build_graph(epochs_dir, edge_method, radius_cm, learnable, work_dir)
    write_json(work_dir / "result.json", result)
    write_json(work_dir / "artifact_manifest.json", json.loads((Path(result["manifest"])).read_text()))
    return 0


if __name__ == "__main__":
    sys.exit(main())
