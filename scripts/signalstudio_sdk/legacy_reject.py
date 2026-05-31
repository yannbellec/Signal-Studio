#!/usr/bin/env python3
"""Bridge card_io.json v1 to legacy reject *_run.py scripts."""
from __future__ import annotations

import subprocess
import sys
from pathlib import Path

from signalstudio_sdk.context import CardContext


def _scripts_dir() -> Path:
    env = __import__("os").environ.get("SIGNALSTUDIO_SCRIPTS_DIR")
    if env:
        return Path(env)
    return Path(__file__).resolve().parent.parent


def dispatch_legacy_reject(ctx: CardContext) -> None:
    script_name = str(ctx.legacy.get("script") or "").strip()
    if not script_name:
        raise RuntimeError("legacy reject script missing in card_io.json")

    io_path = ctx.work_dir / "card_io.json"
    if not io_path.exists():
        raise RuntimeError(f"Missing {io_path.name} for legacy reject shim")

    script = _scripts_dir() / script_name
    if not script.exists():
        script = Path(script_name)
    if not script.exists():
        raise FileNotFoundError(f"Reject script not found: {script_name}")

    py = sys.executable
    proc = subprocess.run(
        [py, "-u", str(script), str(ctx.work_dir)],
        capture_output=True,
        text=True,
    )
    if proc.returncode != 0 and not (ctx.work_dir / "result.json").exists():
        err = proc.stderr.strip() or proc.stdout.strip() or f"exit {proc.returncode}"
        ctx.fail(err)
        return
    if not (ctx.work_dir / "result.json").exists():
        ctx.succeed(f"Reject step {script_name} completed")
