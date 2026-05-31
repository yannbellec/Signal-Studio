#!/usr/bin/env python3
"""Compare a BUILDER Run console dump against a normalized golden file."""
from __future__ import annotations

import argparse
import difflib
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))

from normalize_builder_run_console import normalize_builder_run_console  # noqa: E402


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("golden", type=Path, help="Normalized golden console file")
    parser.add_argument("actual", type=Path, help="Raw or normalized console dump")
    parser.add_argument(
        "--no-normalize-actual",
        action="store_true",
        help="Compare actual file as-is (expects pre-normalized dump)",
    )
    args = parser.parse_args()

    if not args.golden.is_file():
        print(f"Golden file missing: {args.golden}", file=sys.stderr)
        return 2

    if not args.actual.is_file():
        print(f"Actual dump missing: {args.actual}", file=sys.stderr)
        return 2

    golden_text = args.golden.read_text(encoding="utf-8", errors="replace")
    actual_raw = args.actual.read_text(encoding="utf-8", errors="replace")
    actual_text = (
        actual_raw
        if args.no_normalize_actual
        else normalize_builder_run_console(actual_raw)
    )

    if golden_text == actual_text:
        print(f"OK: matches golden {args.golden.name}")
        return 0

    diff = difflib.unified_diff(
        golden_text.splitlines(keepends=True),
        actual_text.splitlines(keepends=True),
        fromfile=str(args.golden),
        tofile=str(args.actual),
    )
    sys.stdout.writelines(diff)
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
