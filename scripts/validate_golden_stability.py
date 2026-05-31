#!/usr/bin/env python3
"""Verify two consecutive Run dumps normalize to the same text (HEAD-vs-HEAD stability)."""
from __future__ import annotations

import argparse
import difflib
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))

from normalize_builder_run_console import normalize_builder_run_console  # noqa: E402


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Compare two raw console dumps after normalization (must match before committing golden)."
    )
    parser.add_argument("run_a", type=Path, help="First raw dump (e.g. /tmp/run1.txt)")
    parser.add_argument("run_b", type=Path, help="Second raw dump (same scenario, HEAD unchanged)")
    args = parser.parse_args()

    for path in (args.run_a, args.run_b):
        if not path.is_file():
            print(f"Missing dump: {path}", file=sys.stderr)
            return 2

    norm_a = normalize_builder_run_console(args.run_a.read_text(encoding="utf-8", errors="replace"))
    norm_b = normalize_builder_run_console(args.run_b.read_text(encoding="utf-8", errors="replace"))

    if norm_a == norm_b:
        print("OK: HEAD-vs-HEAD stable (normalized dumps identical)")
        return 0

    diff = difflib.unified_diff(
        norm_a.splitlines(keepends=True),
        norm_b.splitlines(keepends=True),
        fromfile=str(args.run_a),
        tofile=str(args.run_b),
    )
    sys.stdout.writelines(diff)
    print(
        "\nFAIL: consecutive runs differ after normalization. "
        "Fix non-determinism or normalization before committing golden.",
        file=sys.stderr,
    )
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
