#!/usr/bin/env python3
"""Normalize BUILDER Run console output for golden-file comparison."""
from __future__ import annotations

import re
import sys
from pathlib import Path


def normalize_builder_run_console(text: str) -> str:
    out = text.replace("\r\n", "\n").replace("\r", "\n")

    # Run header timestamp
    out = re.sub(
        r"=== BUILDER Run .+ ===",
        "=== BUILDER Run <TIMESTAMP> ===",
        out,
    )

    # Pipeline work dirs (before generic abs-path pass)
    out = re.sub(r"builder_reject/rec_\d+", "builder_reject/rec_<N>", out)
    out = re.sub(r"ml_node_\d+", "ml_node_<ID>", out)
    out = re.sub(r"dl_node_\d+", "dl_node_<ID>", out)

    # Absolute paths (Unix + Windows)
    out = re.sub(
        r"(?<![A-Za-z0-9_./-])/(?:Users|home|var|tmp|Volumes)/[^\s\"']+",
        "<ABS_PATH>",
        out,
    )
    out = re.sub(
        r"[A-Za-z]:\\(?:Users|Temp|Program Files)[^\s\"']*",
        "<ABS_PATH>",
        out,
    )

    # Log file references embedded in errors
    out = re.sub(r"\(log: <ABS_PATH>\)", "(log: <LOG_PATH>)", out)
    out = re.sub(r"Log: <ABS_PATH>", "Log: <LOG_PATH>", out)

    # Collapse trailing whitespace on lines; ensure single trailing newline
    lines = [line.rstrip() for line in out.split("\n")]
    while lines and lines[-1] == "":
        lines.pop()
    return "\n".join(lines) + "\n"


def main() -> int:
    if len(sys.argv) != 3:
        print("Usage: normalize_builder_run_console.py <input> <output>", file=sys.stderr)
        return 2
    raw = Path(sys.argv[1]).read_text(encoding="utf-8", errors="replace")
    normalized = normalize_builder_run_console(raw)
    Path(sys.argv[2]).write_text(normalized, encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
