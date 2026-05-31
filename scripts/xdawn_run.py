#!/usr/bin/env python3
"""xDAWN / P300 classifier spec (BLDA or linear SVM) for Signal Studio BUILDER."""
from __future__ import annotations

import json
import sys
import traceback
from pathlib import Path

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

from reject_common import write_json  # noqa: E402
from xdawn_core import build_xdawn_classifier_spec  # noqa: E402


def main() -> int:
    work_dir = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".")
    try:
        meta = json.loads((work_dir / "meta.json").read_text(encoding="utf-8"))
        params = meta.get("params") or {}
        spec = build_xdawn_classifier_spec(str(params.get("classifier", "blda")))
        spec_path = work_dir / "model_spec.json"
        write_json(spec_path, spec)
        write_json(
            work_dir / "result.json",
            {
                "ok": True,
                "summary": f"xDAWN classifier spec ({spec['backend']})",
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
