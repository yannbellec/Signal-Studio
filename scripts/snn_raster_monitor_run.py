#!/usr/bin/env python3
"""Raster Plot & Membrane Viewer for SNN BUILDER cards."""
from __future__ import annotations

import json
import sys
from pathlib import Path

import numpy as np

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

from reject_common import write_json  # noqa: E402


def main() -> int:
    work_dir = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".")
    try:
        meta = json.loads((work_dir / "meta.json").read_text(encoding="utf-8"))
        params = meta.get("params") or {}
        model_man = json.loads(Path(meta["model_manifest"]).read_text(encoding="utf-8"))
        spikes_man = json.loads(Path(meta["spikes_manifest"]).read_text(encoding="utf-8"))

        layer = str(params.get("layer", "hidden"))
        view_mode = str(params.get("view_mode", "raster"))
        trial_index = int(params.get("trial_index", 0))

        trace_man_path = meta.get("trace_manifest")
        hidden_spk = hidden_mem = input_spk = None
        if trace_man_path and Path(trace_man_path).exists():
            trace_man = json.loads(Path(trace_man_path).read_text(encoding="utf-8"))
            if trace_man.get("hidden_spikes"):
                hidden_spk = np.load(trace_man["hidden_spikes"])
            if trace_man.get("hidden_membrane"):
                hidden_mem = np.load(trace_man["hidden_membrane"])
            if trace_man.get("input_spikes"):
                input_spk = np.load(trace_man["input_spikes"])

        if input_spk is None and spikes_man.get("spikes"):
            input_spk = np.load(spikes_man["spikes"])

        n_trials = int(input_spk.shape[0]) if input_spk is not None else 0
        trial_index = max(0, min(trial_index, max(0, n_trials - 1)))

        if layer in ("input", "input_spikes") and input_spk is not None:
            raster = input_spk[trial_index]
            membrane = raster.mean(axis=1) if view_mode == "membrane" else None
            layer_label = "Input Spikes"
        elif layer in ("output", "output_layer") and hidden_spk is not None:
            raster = hidden_spk[trial_index]
            membrane = hidden_mem[trial_index, :, 0] if hidden_mem is not None else raster.mean(axis=1)
            layer_label = "Output Layer"
        else:
            if hidden_spk is None:
                raise ValueError("Hidden layer trace missing — run Neural Net Predict first.")
            raster = hidden_spk[trial_index]
            membrane = hidden_mem[trial_index, :, 0] if hidden_mem is not None else raster.mean(axis=1)
            layer_label = "Hidden Layer 1"

        if view_mode == "membrane" and membrane is not None:
            series = membrane.astype(float).tolist()
            plot_kind = "membrane"
        else:
            series = raster.astype(float).tolist()
            plot_kind = "raster"

        out = {
            "ok": True,
            "plot_kind": plot_kind,
            "view_mode": view_mode,
            "layer": layer,
            "layer_label": layer_label,
            "trial_index": trial_index,
            "n_neurons": int(raster.shape[1]) if raster.ndim == 2 else int(raster.shape[0]),
            "n_time_bins": int(raster.shape[0]) if raster.ndim == 2 else len(series),
            "raster": series if plot_kind == "raster" else None,
            "membrane": series if plot_kind == "membrane" else None,
            "spike_times": np.argwhere(np.array(raster) > 0.5).tolist() if plot_kind == "raster" else [],
        }
        write_json(work_dir / "snn_raster.json", out)
        write_json(work_dir / "result.json", {"ok": True, "summary": f"{layer_label} {plot_kind} trial {trial_index}"})
        return 0
    except Exception as e:
        write_json(work_dir / "result.json", {"ok": False, "error": str(e)})
        return 1


if __name__ == "__main__":
    sys.exit(main())
