#!/usr/bin/env python3
"""Roundtrip tests for card contract v1 (card_io.json / result.json / SDK)."""
from __future__ import annotations

import json
import sys
import tempfile
from pathlib import Path

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

from signalstudio_sdk import CardContext, CardExecutionError  # noqa: E402


def test_read_card_io() -> None:
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        io = {
            "contract_version": 1,
            "card_id": "signalstudio.label_extractor",
            "node_id": 4,
            "params": {"classes": ["T1", "T2"]},
            "recording": {"index": 0, "pooled": False, "pool_node_id": -1},
            "paths": {
                "pipeline_dir": str(work / "pipeline"),
                "work_dir": str(work),
                "epochs_dir": str(work / "pipeline"),
            },
            "upstream": {"data": {"manifest": None, "port": 0}},
        }
        (work / "card_io.json").write_text(json.dumps(io), encoding="utf-8")
        ctx = CardContext.from_argv(["run.py", str(work)])
        assert ctx.card_id == "signalstudio.label_extractor"
        assert ctx.params["classes"] == ["T1", "T2"]
        assert ctx.pipeline_dir == work / "pipeline"


def test_write_result() -> None:
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        ctx = CardContext(work, {"contract_version": 1, "card_id": "test", "node_id": 1})
        ctx.succeed("Labels OK", n_samples=10)
        result = json.loads((work / "result.json").read_text(encoding="utf-8"))
        assert result["ok"] is True
        assert result["summary"] == "Labels OK"
        assert result["counters"]["n_samples"] == 10


def test_fail_result() -> None:
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        ctx = CardContext(work, {"contract_version": 1})
        ctx.fail("Invalid Configuration")
        result = json.loads((work / "result.json").read_text(encoding="utf-8"))
        assert result["ok"] is False
        assert "Invalid Configuration" in result["error"]


def test_missing_card_io() -> None:
    with tempfile.TemporaryDirectory() as tmp:
        try:
            CardContext.from_argv(["run.py", tmp])
            raise AssertionError("expected CardExecutionError")
        except CardExecutionError:
            pass


def test_reject_bad_contract_version() -> None:
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        io = {"contract_version": 99, "card_id": "test", "node_id": 0, "params": {}}
        (work / "card_io.json").write_text(json.dumps(io), encoding="utf-8")
        try:
            CardContext.from_argv(["run.py", str(work)])
            raise AssertionError("expected CardExecutionError")
        except CardExecutionError as exc:
            assert "Unsupported contract_version 99" in str(exc)
            assert "expected 1" in str(exc)


def main() -> int:
    test_read_card_io()
    test_write_result()
    test_fail_result()
    test_missing_card_io()
    test_reject_bad_contract_version()
    print("test_card_contract_roundtrip: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
