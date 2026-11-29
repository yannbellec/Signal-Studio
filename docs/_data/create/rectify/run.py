import numpy as np

from signalstudio_sdk import CardContext


def main(ctx: CardContext) -> None:
    mode = ctx.text_param("mode", "absolute")
    keep_sign = ctx.bool_param("keep_sign", False)

    data, meta = ctx.load_signal()
    if mode == "absolute":
        data = np.abs(data)
    else:
        data = data ** 2 * (np.sign(data) if keep_sign else 1.0)

    ctx.save_signal(data)
    ctx.succeed(f"rectified ({mode})")


if __name__ == "__main__":
    CardContext.run_main(main)
