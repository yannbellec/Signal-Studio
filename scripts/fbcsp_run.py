#!/usr/bin/env python3
"""FBCSP Classifier spec builder for Signal Studio BUILDER."""
from __future__ import annotations

import json
import sys
import traceback
from pathlib import Path

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

from reject_common import write_json  # noqa: E402


def build_spec(
    m_components: int = 4,
    selection_method: str = "mibif",
    k_features: int = 10,
    final_classifier: str = "svm",
) -> dict:
    sel_map = {"mibif": "mibif", "mutual": "mibif", "anova": "anova", "fvalue": "anova", "lasso": "lasso"}
    clf_map = {"svm": "svm", "linear": "svm", "lda": "lda", "xgboost": "xgboost", "xgb": "xgboost"}
    spec = {
        "backend": "fbcsp",
        "m_components": int(m_components),
        "selection_method": sel_map.get(selection_method.lower().replace(" ", ""), "mibif"),
        "k_features": int(k_features),
        "final_classifier": clf_map.get(final_classifier.lower().replace(" ", ""), "svm"),
        "trained": False,
    }
    return spec


def main() -> int:
    work_dir = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".")
    try:
        meta = json.loads((work_dir / "meta.json").read_text(encoding="utf-8"))
        params = meta.get("params") or {}
        spec = build_spec(
            int(params.get("m_components", 4)),
            str(params.get("selection_method", "mibif")),
            int(params.get("k_features", 10)),
            str(params.get("final_classifier", "svm")),
        )
        spec_path = work_dir / "model_spec.json"
        write_json(spec_path, spec)
        write_json(
            work_dir / "result.json",
            {
                "ok": True,
                "summary": (
                    f"FBCSP spec m={spec['m_components']} "
                    f"{spec['selection_method']} k={spec['k_features']} "
                    f"clf={spec['final_classifier']}"
                ),
                "model_spec_path": str(spec_path),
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
