#!/usr/bin/env python3
"""FBCSP Selection Viewer — band importance bars + CSP spatial patterns."""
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


def _load_trained_state(model_manifest: Path) -> dict:
    import joblib

    man = read_json(model_manifest)
    model_path = Path(man.get("model", ""))
    if not model_path.exists():
        raise FileNotFoundError(f"Trained model missing: {model_path}")
    blob = joblib.load(model_path)
    if isinstance(blob, dict) and "fbcsp_state" in blob:
        return blob["fbcsp_state"]
    if isinstance(blob, dict) and "pipeline" in blob:
        raise ValueError("Model is not an FBCSP trained artifact.")
    raise ValueError("Invalid FBCSP model blob.")


def build_payload(state: dict, sort_by: str = "importance") -> dict:
    band_labels = list(state.get("band_labels", []))
    band_scores = np.asarray(state.get("band_scores", []), dtype=np.float64)
    m = int(state.get("m_components", 4))
    n_bands = int(state.get("n_bands", len(band_labels)))
    n_ch = int(state.get("n_channels", 0))
    csps = state.get("csps", [])

    if len(band_scores) != n_bands:
        band_scores = np.ones(n_bands, dtype=np.float64)

    order = list(range(n_bands))
    if "importance" in sort_by.lower():
        order = list(np.argsort(-band_scores))
    top_band = int(order[0]) if order else 0

    patterns = []
    if csps and 0 <= top_band < len(csps):
        csp = csps[top_band]
        if hasattr(csp, "patterns_"):
            pat = np.asarray(csp.patterns_, dtype=np.float64)
            n_comp = min(4, pat.shape[0])
            for i in range(n_comp):
                w = pat[i]
                patterns.append(
                    {
                        "component": i,
                        "weights": w.tolist(),
                        "n_channels": int(w.shape[0]),
                    }
                )

    return {
        "valid": True,
        "title": "FBCSP Selection Viewer",
        "sort_by": sort_by,
        "m_components": m,
        "k_features": int(len(state.get("feature_indices", []))),
        "selection_method": str(
            state.get("selector", {}).get("method", "mibif")
            if isinstance(state.get("selector"), dict)
            else "mibif"
        ),
        "final_classifier": str(state.get("final_classifier_name", "svm")),
        "band_labels": band_labels,
        "band_scores": band_scores.tolist(),
        "top_band_index": top_band,
        "top_band_label": band_labels[top_band] if top_band < len(band_labels) else "",
        "patterns": patterns,
        "n_channels": n_ch,
    }


def main() -> int:
    work_dir = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".")
    try:
        meta = read_json(work_dir / "meta.json")
        model_m = Path(meta["model_manifest"])
        params = meta.get("params") or {}
        state = _load_trained_state(model_m)
        payload = build_payload(state, str(params.get("sort_by", "importance")))
        write_json(work_dir / "fbcsp_selection.json", payload)
        write_json(
            work_dir / "result.json",
            {
                "ok": True,
                "summary": f"FBCSP viewer top band {payload.get('top_band_label', '')}",
            },
        )
        return 0
    except Exception as e:
        write_json(
            work_dir / "result.json",
            {"ok": False, "error": str(e), "trace": traceback.format_exc()},
        )
        return 1


if __name__ == "__main__":
    sys.exit(main())
