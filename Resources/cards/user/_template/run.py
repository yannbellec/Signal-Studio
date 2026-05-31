#!/usr/bin/env python3
"""Example third-party card — echoes a message to result.json."""
from signalstudio_sdk import CardContext


def main(ctx: CardContext) -> None:
    msg = str(ctx.params.get("message", "Hello"))
    ctx.succeed(f"Echo: {msg}")


if __name__ == "__main__":
    CardContext.run_main(main)
