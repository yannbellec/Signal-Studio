#!/usr/bin/env python3
"""Signal Reconstruction Monitor — compare original vs autoencoder output."""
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


def build_payload(
    pred_manifest: Path,
    target_manifest: Path,
    channel_index: int,
    overlay_mode: str,
    trial_index: int = 0,
) -> dict:
    man_p = read_json(pred_manifest)
    man_t = read_json(target_manifest)
    X_recon = np.load(man_p.get("X_recon", man_p.get("X")))
    X_orig = np.load(man_t.get("X_original", man_t.get("X_recon", man_t.get("X"))))
    if X_orig.shape != X_recon.shape:
        n = min(X_orig.shape[0], X_recon.shape[0])
        X_orig = X_orig[:n]
        X_recon = X_recon[:n]

    ti = int(np.clip(trial_index, 0, X_orig.shape[0] - 1))
    ch = int(np.clip(channel_index, 0, X_orig.shape[1] - 1))
    orig = X_orig[ti, ch].astype(np.float64)
    recon = X_recon[ti, ch].astype(np.float64)
    residual = orig - recon

    ch_names = list(man_p.get("ch_names", man_t.get("ch_names", [])))
    ch_label = ch_names[ch] if ch < len(ch_names) else f"Ch{ch}"

    mode = str(overlay_mode).strip().lower()
    if "residual" in mode or "error" in mode:
        plot_y = residual.tolist()
        mode_name = "Residual Error"
    elif "side" in mode:
        plot_y = orig.tolist()
        plot_y2 = recon.tolist()
        mode_name = "Side-by-Side"
    else:
        plot_y = orig.tolist()
        plot_y2 = recon.tolist()
        mode_name = "Superposed"

    sfreq = float(man_p.get("sfreq", man_t.get("sfreq", 256.0)))
    times = (np.arange(len(orig), dtype=np.float64) / sfreq).tolist()

    payload = {
        "valid": True,
        "title": f"Trial {ti + 1} · {ch_label}",
        "overlay_mode": mode_name,
        "channel": ch_label,
        "trial_index": ti,
        "times_sec": times,
        "original": orig.tolist(),
        "reconstructed": recon.tolist(),
        "residual": residual.tolist(),
        "rmse": float(np.sqrt(np.mean(residual ** 2))),
        "correlation": float(np.corrcoef(orig, recon)[0, 1]) if orig.std() > 0 and recon.std() > 0 else 0.0,
    }
    if mode_name == "Side-by-Side":
        payload["side_by_side"] = True
    return payload


def main() -> int:
    work_dir = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".")
    try:
        meta = read_json(work_dir / "meta.json")
        params = meta.get("params") or {}
        payload = build_payload(
            Path(meta["pred_manifest"]),
            Path(meta["target_manifest"]),
            int(params.get("channel_index", 0)),
            str(params.get("overlay_mode", "superposed")),
            int(params.get("trial_index", 0)),
        )
        out = work_dir / "signal_reconstruction.json"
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
