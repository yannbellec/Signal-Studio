#!/usr/bin/env python3
"""CardContext — unified I/O for all BUILDER card scripts (contract v1)."""
from __future__ import annotations

import json
import sys
import traceback
from pathlib import Path
from typing import Any

CONTRACT_VERSION = 1
CARD_IO_FILENAME = "card_io.json"
RESULT_FILENAME = "result.json"
ARTIFACT_MANIFEST = "artifact_manifest.json"


class CardExecutionError(Exception):
    """Raised when a card cannot complete; written to result.json."""


class CardContext:
    """Runtime context for a single card execution."""

    def __init__(self, work_dir: Path, io: dict[str, Any]):
        self.work_dir = work_dir.resolve()
        self.io = io
        self.contract_version = int(io.get("contract_version", 1))
        self.card_id = str(io.get("card_id", ""))
        self.node_id = int(io.get("node_id", -1))
        self.params: dict[str, Any] = dict(io.get("params") or {})
        self.recording: dict[str, Any] = dict(io.get("recording") or {})
        self.paths: dict[str, str] = dict(io.get("paths") or {})
        self.upstream: dict[str, Any] = dict(io.get("upstream") or {})
        self.legacy: dict[str, Any] = dict(io.get("legacy") or {})

    @classmethod
    def from_argv(cls, argv: list[str] | None = None) -> CardContext:
        args = argv if argv is not None else sys.argv
        if len(args) < 2:
            raise CardExecutionError("Usage: python run.py <work_dir>")
        work_dir = Path(args[1]).resolve()
        io_path = work_dir / CARD_IO_FILENAME
        if not io_path.exists():
            raise CardExecutionError(f"Missing {CARD_IO_FILENAME} in {work_dir}")
        io = json.loads(io_path.read_text(encoding="utf-8"))
        version = int(io.get("contract_version", -1))
        if version != CONTRACT_VERSION:
            raise CardExecutionError(
                f"Unsupported contract_version {version} (expected {CONTRACT_VERSION})"
            )
        return cls(work_dir, io)

    @property
    def pipeline_dir(self) -> Path:
        p = self.paths.get("pipeline_dir") or self.paths.get("epochs_dir") or str(self.work_dir)
        return Path(p)

    @property
    def epochs_dir(self) -> Path | None:
        raw = self.paths.get("epochs_dir")
        return Path(raw) if raw else None

    def upstream_manifest_path(self, port: str) -> Path | None:
        block = self.upstream.get(port) or {}
        raw = block.get("manifest")
        return Path(raw) if raw else None

    def load_epochs(self):
        from reject_common import load_epochs_bundle

        epochs_dir = self.epochs_dir or self.pipeline_dir
        return load_epochs_bundle(epochs_dir)

    def load_upstream_manifest(self, port: str) -> dict[str, Any]:
        path = self.upstream_manifest_path(port)
        if path is None or not path.exists():
            raise CardExecutionError(f"Upstream {port} manifest not found")
        return json.loads(path.read_text(encoding="utf-8"))

    def write_json(self, name: str, payload: dict[str, Any]) -> Path:
        out = self.work_dir / name
        out.write_text(json.dumps(payload, ensure_ascii=False, indent=2), encoding="utf-8")
        return out

    def write_artifact_manifest(self, payload: dict[str, Any]) -> Path:
        return self.write_json(ARTIFACT_MANIFEST, payload)

    def write_result(
        self,
        ok: bool,
        *,
        summary: str = "",
        error: str = "",
        counters: dict[str, Any] | None = None,
        manifest: str | None = None,
        warning: str | None = None,
        trace: str | None = None,
        extra: dict[str, Any] | None = None,
    ) -> Path:
        payload: dict[str, Any] = {"ok": bool(ok)}
        if summary:
            payload["summary"] = summary
        if error:
            payload["error"] = error
        if trace:
            payload["trace"] = trace
        if counters:
            payload["counters"] = counters
        if manifest:
            payload["manifest"] = manifest
        if warning:
            payload["warning"] = warning
        if extra:
            payload.update(extra)
        return self.write_json(RESULT_FILENAME, payload)

    def succeed(self, summary: str, **counters: Any) -> None:
        manifest = ARTIFACT_MANIFEST if (self.work_dir / ARTIFACT_MANIFEST).exists() else None
        self.write_result(True, summary=summary, counters=counters or None, manifest=manifest)

    def fail(self, message: str) -> None:
        self.write_result(False, error=message, trace=traceback.format_exc())

    def subset_epochs_for_binary_classes(self, epochs):
        """Keep the same epoch rows as Label Extractor when class params were injected at run time."""
        import os
        import sys

        params = self.params
        has_class_params = bool(
            params.get("class0")
            or params.get("class1")
            or params.get("classes")
            or params.get("auto_classes_from_file")
            or params.get("requested_class0")
            or params.get("requested_class1")
        )
        if not has_class_params:
            return epochs, None, None

        scripts_dir = os.environ.get("SIGNALSTUDIO_SCRIPTS_DIR")
        if scripts_dir:
            scripts = Path(scripts_dir)
        else:
            scripts = Path(__file__).resolve().parent.parent
        if str(scripts) not in sys.path:
            sys.path.insert(0, str(scripts))

        from ml_pipeline_run import (
            _epochs_with_binary_labels,
            binary_class_params_from_dict,
            resolve_binary_class_labels,
        )

        class0, class1, auto, user_auto, cutoff = binary_class_params_from_dict(params)
        resolution = resolve_binary_class_labels(
            epochs,
            self.epochs_dir,
            class0,
            class1,
            auto,
            user_auto_enabled=user_auto,
        )
        resolved0, resolved1 = resolution.class0, resolution.class1
        if not (resolved0 and resolved1):
            return epochs, None, resolution
        filtered, _, _ = _epochs_with_binary_labels(
            epochs,
            resolved0,
            resolved1,
            epochs_dir=self.epochs_dir,
            cutoff_mode=cutoff,
        )
        return filtered, (resolved0, resolved1), resolution

    @staticmethod
    def run_main(main_fn) -> int:
        """Entry helper for run.py: `if __name__ == '__main__': CardContext.run_main(main)`"""
        try:
            ctx = CardContext.from_argv()
            main_fn(ctx)
            result_path = ctx.work_dir / RESULT_FILENAME
            if not result_path.exists():
                ctx.succeed("OK")
            data = json.loads(result_path.read_text(encoding="utf-8"))
            return 0 if data.get("ok") else 1
        except CardExecutionError as exc:
            try:
                work_dir = Path(sys.argv[1])
                CardContext(work_dir, {}).write_result(False, error=str(exc))
            except Exception:
                pass
            return 1
        except Exception as exc:
            try:
                work_dir = Path(sys.argv[1])
                ctx = CardContext(work_dir, {"contract_version": 1})
                ctx.fail(str(exc))
            except Exception:
                pass
            return 1
