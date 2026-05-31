#!/usr/bin/env python3
"""Built-in ML card — delegates to ml_pipeline_run.py via card_io.json."""
from signalstudio_sdk import CardContext
from signalstudio_sdk.legacy_ml import dispatch_legacy_ml


def main(ctx: CardContext) -> None:
    dispatch_legacy_ml(ctx)


if __name__ == "__main__":
    CardContext.run_main(main)
