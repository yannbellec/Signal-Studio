#!/usr/bin/env python3
"""Unit tests for BUILDER Run console normalization."""
from __future__ import annotations

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))

from normalize_builder_run_console import normalize_builder_run_console  # noqa: E402


def test_run_header_normalized() -> None:
    raw = "=== BUILDER Run May 29 2026 12:00:00 ===\n\n--- ML pipeline ---\n"
    out = normalize_builder_run_console(raw)
    assert "=== BUILDER Run <TIMESTAMP> ===" in out
    assert "May 29" not in out


def test_paths_normalized() -> None:
    raw = "dir: builder_reject/rec_0/epochs.fif\nwork: ml_node_42\n"
    out = normalize_builder_run_console(raw)
    assert "builder_reject/rec_<N>" in out
    assert "ml_node_<ID>" in out

    full = normalize_builder_run_console("epochs: /Users/dev/builder_reject/rec_0/epochs.fif\n")
    assert "<ABS_PATH>" in full
    assert "/Users/" not in full


def test_idempotent_on_placeholders() -> None:
    once = normalize_builder_run_console("=== BUILDER Run x ===\nml_node_1\n")
    twice = normalize_builder_run_console(once)
    assert once == twice


def main() -> int:
    test_run_header_normalized()
    test_paths_normalized()
    test_idempotent_on_placeholders()
    print("test_builder_run_golden_normalize: OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
