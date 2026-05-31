#!/usr/bin/env python3
"""ERP / xDAWN Enhancer Viewer — target vs non-target P300 curves (-100..600 ms)."""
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
from xdawn_core import compute_erp_curves, times_ms_from_epoch_window  # noqa: E402


def _load_xdawn_state(model_manifest: Path) -> tuple[dict | None, dict]:
    import joblib

    man = read_json(model_manifest)
    if man.get("xdawn_state"):
        return read_json(Path(man["xdawn_state"])) if Path(str(man["xdawn_state"])).suffix == ".json" else None, man
    model_path = Path(man.get("model", man.get("xdawn_state_path", "")))
    if model_path.suffix == ".json" and model_path.exists():
        return json.loads(model_path.read_text(encoding="utf-8")), man
    if model_path.exists():
        blob = joblib.load(model_path)
        if isinstance(blob, dict) and "xdawn_state" in blob:
            return blob["xdawn_state"], man
        if isinstance(blob, dict) and "transformer" in blob:
            return blob, man
    state_path = model_manifest.parent / "xdawn_state.joblib"
    if state_path.exists():
        blob = joblib.load(state_path)
        return blob if isinstance(blob, dict) else {"transformer": blob}, man
    return None, man


def _load_epochs_matrix(data_manifest: Path) -> tuple[np.ndarray, np.ndarray, dict]:
    man = read_json(data_manifest)
    if man.get("kind") == "xdawn_epochs":
        X = np.load(man["X"])
        y = np.load(man["y"]) if man.get("y") else None
        return X, y, man
    if man.get("kind") in ("split", "scaled_split"):
        X = np.load(man.get("X_train", man["X"]))
        y = np.load(man["y_train"]) if man.get("y_train") else None
        return X, y, man
    X = np.load(man["X"])
    y = np.load(man["y"]) if man.get("y") else None
    return X, y, man


def main() -> int:
    work_dir = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".")
    try:
        meta = json.loads((work_dir / "meta.json").read_text(encoding="utf-8"))
        params = meta.get("params") or {}
        model_man = Path(meta["model_manifest"])
        data_man = Path(meta["data_manifest"])
        X, y, dman = _load_epochs_matrix(data_man)
        if y is None:
            raise ValueError("DATA manifest must include trial labels (y).")
        xdawn_state, mman = _load_xdawn_state(model_man)

        tmin = float(dman.get("tmin", mman.get("tmin", -0.1)))
        sfreq = float(dman.get("sfreq", mman.get("sfreq", 250.0)))
        n_times = int(X.shape[-1])
        times_ms = times_ms_from_epoch_window(tmin, n_times, sfreq)

        display = str(params.get("display_channel", "xdawn_filter_1"))
        show_baseline = bool(params.get("show_baseline", True))
        raw_ch = int(params.get("raw_channel", 0))

        erp = compute_erp_curves(
            X,
            y,
            times_ms,
            display_mode=display,
            xdawn_state=xdawn_state,
            raw_channel=raw_ch,
            show_baseline=show_baseline,
        )
        payload = {
            "valid": True,
            "title": "ERP / xDAWN Enhancer Viewer",
            "show_baseline": show_baseline,
            **erp,
        }
        out = work_dir / "xdawn_erp.json"
        write_json(out, payload)
        write_json(
            work_dir / "result.json",
            {"ok": True, "summary": "ERP curves ready", "json_path": str(out)},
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
