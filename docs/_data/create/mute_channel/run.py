from signalstudio_sdk import CardContext


def main(ctx: CardContext) -> None:
    name = ctx.text_param("channel", "Fp1").strip()
    names = ctx.channel_names
    if name not in names:
        raise ValueError(f"No channel called {name!r}. Channels are: {', '.join(names)}")

    data, meta = ctx.load_signal()
    data[names.index(name), :] = 0.0

    ctx.save_signal(data)
    ctx.succeed(f"{name} muted")


if __name__ == "__main__":
    CardContext.run_main(main)
