#!/usr/bin/env python3
"""Riemannian classifier spec builder for Signal Studio BUILDER (pyriemann + sklearn)."""
from __future__ import annotations

import json
import sys
import traceback
from pathlib import Path

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

from reject_common import write_json  # noqa: E402

ESTIMATOR_MAP = {
    "scm": "scm",
    "ledoit-wolf": "lwf",
    "oas": "oas",
    "mcd": "mcd",
}
METRIC_MAP = {
    "riemann": "riemann",
    "log-euclidean": "logeuclid",
    "kullback-leibler": "kullback",
}
ALGORITHM_CHOICES = ("mdm", "tangent_lr", "tangent_svm")


def _write_result(path: Path, payload: dict) -> None:
    path.write_text(json.dumps(payload, ensure_ascii=False, indent=2), encoding="utf-8")


def _load_meta(work_dir: Path) -> dict:
    return json.loads((work_dir / "meta.json").read_text(encoding="utf-8"))


def build_spec(work_dir: Path, algorithm: str, metric: str) -> dict:
    algorithm = str(algorithm).lower().replace(" ", "_")
    if algorithm not in ALGORITHM_CHOICES:
        algorithm = "tangent_lr"
    metric_key = METRIC_MAP.get(str(metric).lower().replace(" ", "-"), "riemann")
    spec = {
        "backend": "pyriemann",
        "algorithm": algorithm,
        "metric": metric_key,
        "trained": False,
    }
    spec_path = work_dir / "model_spec.json"
    write_json(spec_path, spec)
    import joblib

    untrained = work_dir / "model_untrained.joblib"
    joblib.dump({"spec": spec, "fitted": False}, untrained)
    manifest = {
        "kind": "model",
        "trained": False,
        "model_spec": str(spec_path),
        "model": str(untrained),
    }
    write_json(work_dir / "artifact_manifest.json", manifest)
    return {
        "ok": True,
        "summary": f"Riemannian {algorithm} ({metric_key})",
        "model_spec_path": str(spec_path),
    }


def main() -> int:
    work_dir = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".")
    try:
        meta = _load_meta(work_dir)
        action = str(meta.get("action", "build_spec")).lower()
        params = meta.get("params") or {}
        if action == "build_spec":
            result = build_spec(
                work_dir,
                str(params.get("algorithm", "tangent_lr")),
                str(params.get("metric", "riemann")),
            )
        else:
            raise ValueError(f"Unknown action: {action}")
        result["manifest"] = str(work_dir / "artifact_manifest.json")
        _write_result(work_dir / "result.json", result)
        return 0
    except Exception as exc:
        _write_result(
            work_dir / "result.json",
            {"ok": False, "error": str(exc), "trace": traceback.format_exc()},
        )
        return 1


if __name__ == "__main__":
    sys.exit(main())
