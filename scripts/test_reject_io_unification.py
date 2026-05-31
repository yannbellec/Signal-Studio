#!/usr/bin/env python3
"""Tests for D2 reject/DL card_io unification."""
from __future__ import annotations

import json
import sys
import tempfile
from pathlib import Path

_REPO = Path(__file__).resolve().parents[1]
if str(_REPO / "scripts") not in sys.path:
    sys.path.insert(0, str(_REPO / "scripts"))

from signalstudio_sdk.reject_io import load_run_params


def test_card_io_primary() -> None:
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        (work / "card_io.json").write_text(
            json.dumps({"contract_version": 1, "params": {"tmin": -0.2, "tmax": 0.8}}),
            encoding="utf-8",
        )
        (work / "params.json").write_text(json.dumps({"tmin": 0.0}), encoding="utf-8")
        params = load_run_params(work)
        assert params["tmin"] == -0.2
        assert params["tmax"] == 0.8


def test_params_json_fallback() -> None:
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        (work / "params.json").write_text(json.dumps({"shuffle": True}), encoding="utf-8")
        params = load_run_params(work)
        assert params["shuffle"] is True


def test_dl_meta_from_card_io() -> None:
    from dl_pipeline_run import _load_meta, _meta_from_card_io

    io = {
        "contract_version": 1,
        "params": {"batch_size": 8},
        "paths": {"epochs_dir": "/tmp/ep", "pipeline_dir": "/tmp/p", "work_dir": "/tmp/w"},
        "upstream": {
            "data": {"manifest": "/tmp/X.json", "port": 0},
            "target": {"manifest": "/tmp/y.json", "port": 0},
            "model": {"manifest": "/tmp/model.json", "port": 0},
            "spikes": {"manifest": "/tmp/spikes.json", "port": 0},
        },
        "legacy": {"step": "neural_net_fit"},
    }
    meta = _meta_from_card_io(io)
    assert meta["step"] == "neural_net_fit"
    assert meta["params"]["batch_size"] == 8
    assert meta["upstream_manifest"] == "/tmp/X.json"
    assert meta["upstream_spikes_manifest"] == "/tmp/spikes.json"

    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        (work / "card_io.json").write_text(json.dumps(io), encoding="utf-8")
        loaded = _load_meta(work)
        assert loaded["step"] == "neural_net_fit"
        assert "meta.json" not in [p.name for p in work.iterdir()]


def main() -> int:
    test_card_io_primary()
    test_params_json_fallback()
    test_dl_meta_from_card_io()
    print("test_reject_io_unification: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
