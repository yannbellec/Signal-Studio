#!/usr/bin/env python3
"""Built-in reject card — delegates to legacy *_run.py via card_io.json."""
from signalstudio_sdk import CardContext
from signalstudio_sdk.legacy_reject import dispatch_legacy_reject


def main(ctx: CardContext) -> None:
    dispatch_legacy_reject(ctx)


if __name__ == "__main__":
    CardContext.run_main(main)
