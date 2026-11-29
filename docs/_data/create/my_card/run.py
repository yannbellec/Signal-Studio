#!/usr/bin/env python3
"""My Card: a signal card. The signal comes in, you change it, it goes out.

It runs when you press Run, at its place on the signal line.
  - card.json lists the settings ("params"). The app draws them on the card for you.
  - This file reads the settings, changes the signal, and gives it back.
Change the 3 marked lines below, save, and press Run again. No restart needed.
"""
import numpy as np

from signalstudio_sdk import CardContext


def main(ctx: CardContext) -> None:
    # 1. Read the settings (same "key" as in card.json).
    gain = ctx.float_param("gain", 1.0)
    remove_offset = ctx.bool_param("remove_offset", True)

    # 2. Get the signal: one row per channel, values in microvolts (uV).
    data, meta = ctx.load_signal()          # data.shape = (channels, samples)

    # 3. Change it.                              <-- your code goes here
    if remove_offset:
        data = data - data.mean(axis=1, keepdims=True)
    data = data * gain

    # 4. Give it back (same number of channels and samples).
    ctx.save_signal(data)
    ctx.succeed(f"gain x{gain:g} on {data.shape[0]} channels")


if __name__ == "__main__":
    CardContext.run_main(main)
