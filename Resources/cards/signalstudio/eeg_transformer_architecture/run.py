#!/usr/bin/env python3
"""Built-in DL card — delegates to dl_pipeline_run.py via card_io.json."""
from signalstudio_sdk import CardContext
from signalstudio_sdk.legacy_dl import dispatch_legacy_dl


def main(ctx: CardContext) -> None:
    dispatch_legacy_dl(ctx)


if __name__ == "__main__":
    CardContext.run_main(main)
