#!/usr/bin/env python3
"""Graph Structure Viewer — adjacency inspector (Signal Studio BUILDER)."""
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


def _load_graph(manifest_path: Path) -> dict:
    man = read_json(manifest_path)
    edge_index = np.load(man["edge_index"])
    edge_weight = np.load(man["edge_weight"]) if man.get("edge_weight") else None
    pos3d = np.load(man["node_pos"])
    ch_names = list(man.get("ch_names", []))
    return {
        "edge_index": edge_index,
        "edge_weight": edge_weight,
        "pos3d": pos3d,
        "ch_names": ch_names,
        "n_nodes": int(pos3d.shape[0]),
    }


def _layout_3d_cap(pos3d: np.ndarray) -> np.ndarray:
    xy = pos3d[:, :2].astype(np.float64)
    if xy.shape[0] < 2:
        return xy
    c = xy.mean(axis=0)
    v = xy - c
    r = np.linalg.norm(v, axis=1, keepdims=True)
    r = np.maximum(r, 1e-6)
    return c + v / r * 0.45


def _layout_2d_topo(pos3d: np.ndarray) -> np.ndarray:
    return pos3d[:, :2].astype(np.float64)


def _layout_force_directed(
    n: int,
    edge_index: np.ndarray,
    edge_weight: np.ndarray | None,
    seed: int = 42,
) -> np.ndarray:
    rng = np.random.default_rng(seed)
    pos = rng.standard_normal((n, 2)) * 0.1
    if edge_index.shape[1] == 0:
        return pos
    src, dst = edge_index
    for _ in range(80):
        disp = np.zeros((n, 2))
        for k in range(edge_index.shape[1]):
            i, j = int(src[k]), int(dst[k])
            if i == j or i >= n or j >= n:
                continue
            delta = pos[i] - pos[j]
            dist = np.linalg.norm(delta) + 1e-6
            w = float(edge_weight[k]) if edge_weight is not None else 1.0
            force = (delta / dist) * (dist - 0.12) * w
            disp[i] += force
            disp[j] -= force
        for i in range(n):
            for j in range(i + 1, n):
                delta = pos[i] - pos[j]
                dist2 = np.dot(delta, delta) + 1e-6
                rep = delta / dist2 * 0.002
                disp[i] += rep
                disp[j] -= rep
        pos += np.clip(disp, -0.08, 0.08)
    return pos


def build_payload(graph_manifest: Path, layout: str, edge_threshold: float, show_labels: bool) -> dict:
    g = _load_graph(graph_manifest)
    n = g["n_nodes"]
    edge_index = g["edge_index"]
    edge_weight = g["edge_weight"]
    if edge_weight is None:
        edge_weight = np.ones(edge_index.shape[1], dtype=np.float32)

    layout_key = layout.strip().lower()
    if "force" in layout_key:
        screen = _layout_force_directed(n, edge_index, edge_weight)
        layout_name = "Force-Directed"
    elif "2d" in layout_key or "topo" in layout_key:
        screen = _layout_2d_topo(g["pos3d"])
        layout_name = "2D Topo"
    else:
        screen = _layout_3d_cap(g["pos3d"])
        layout_name = "3D Cap"

    thr = float(np.clip(edge_threshold, 0.0, 1.0))
    src, dst = edge_index
    edges_out = []
    weights_out = []
    for k in range(edge_index.shape[1]):
        w = float(edge_weight[k])
        if w >= thr:
            edges_out.append([int(src[k]), int(dst[k])])
            weights_out.append(w)

    if not edges_out and edge_index.shape[1] > 0:
        for k in range(min(5, edge_index.shape[1])):
            edges_out.append([int(src[k]), int(dst[k])])
            weights_out.append(float(edge_weight[k]))

    return {
        "valid": True,
        "title": f"{n} electrodes, {len(edges_out)} edges",
        "layout": layout_name,
        "screen_pos": screen.tolist(),
        "edges": edges_out,
        "edge_weights": weights_out,
        "activation": [],
        "ch_names": g["ch_names"],
        "show_labels": bool(show_labels),
        "edge_threshold": thr,
    }


def main() -> int:
    work_dir = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".")
    try:
        meta = read_json(work_dir / "meta.json")
        params = meta.get("params") or {}
        payload = build_payload(
            Path(meta["graph_manifest"]),
            str(params.get("layout", "3d_cap")),
            float(params.get("edge_threshold", 0.0)),
            bool(params.get("show_labels", True)),
        )
        out = work_dir / "graph_structure.json"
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
