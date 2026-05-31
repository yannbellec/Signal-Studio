#!/usr/bin/env python3
"""Reject/DL run I/O — card_io.json v1 primary, params.json deprecated shim."""
from __future__ import annotations

import json
from pathlib import Path
from typing import Any

CARD_IO_FILENAME = "card_io.json"
DEPRECATED_PARAMS_FILENAME = "params.json"


def load_run_params(work_dir: Path) -> dict[str, Any]:
    """Load card params from card_io.json (v1); fall back to deprecated params.json."""
    work_dir = work_dir.resolve()
    card_io_path = work_dir / CARD_IO_FILENAME
    if card_io_path.exists():
        io = json.loads(card_io_path.read_text(encoding="utf-8"))
        params = io.get("params")
        if isinstance(params, dict):
            return params
        return {}
    params_path = work_dir / DEPRECATED_PARAMS_FILENAME
    if params_path.exists():
        data = json.loads(params_path.read_text(encoding="utf-8"))
        return data if isinstance(data, dict) else {}
    return {}
