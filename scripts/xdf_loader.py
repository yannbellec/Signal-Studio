#!/usr/bin/env python3
"""
Wrapper entrypoint.

This repo is being reorganized so that helper scripts live under `scripts/`.
For now, we forward execution to the canonical implementation at the repo root.
"""

from __future__ import annotations

import os
import runpy
import sys

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
# Make sure local sibling imports (channel_positions, fooof_quality_analysis, etc.) resolve.
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

IMPL = os.path.join(SCRIPT_DIR, "xdf_loader_impl.py")
if not os.path.isfile(IMPL):
    raise FileNotFoundError(f"Expected implementation not found: {IMPL}")

runpy.run_path(IMPL, run_name="__main__")

