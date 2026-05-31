#!/usr/bin/env python3
"""Capture a normalized BUILDER Run golden from a raw console dump."""
from __future__ import annotations

import argparse
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))

from normalize_builder_run_console import normalize_builder_run_console  # noqa: E402


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("raw_dump", type=Path, help="Raw console dump from SIGNALSTUDIO_RUN_GOLDEN_PATH")
    parser.add_argument(
        "golden_out",
        type=Path,
        nargs="?",
        help="Output golden path (default: tests/golden/builder/<scenario>.console.txt)",
    )
    parser.add_argument("--scenario", default="run", help="Scenario name when golden_out omitted")
    args = parser.parse_args()

    if not args.raw_dump.is_file():
        print(f"Raw dump not found: {args.raw_dump}", file=sys.stderr)
        return 2

    out = args.golden_out
    if out is None:
        out = ROOT / "tests" / "golden" / "builder" / f"{args.scenario}.console.txt"

    out.parent.mkdir(parents=True, exist_ok=True)
    raw = args.raw_dump.read_text(encoding="utf-8", errors="replace")
    out.write_text(normalize_builder_run_console(raw), encoding="utf-8")
    print(f"Wrote normalized golden: {out}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
