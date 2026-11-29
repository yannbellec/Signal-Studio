from signalstudio_sdk import CardContext


def main(ctx: CardContext) -> None:
    low = ctx.float_param("low_hz", 1.0)
    high = ctx.float_param("high_hz", 40.0)

    raw = ctx.load_raw()                 # an MNE Raw object (volts)
    raw.filter(l_freq=low, h_freq=high, verbose=False)
    ctx.save_raw(raw)                    # give it back

    ctx.succeed(f"kept {low:g} to {high:g} Hz")


if __name__ == "__main__":
    CardContext.run_main(main)
