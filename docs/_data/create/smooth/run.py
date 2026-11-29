import numpy as np

from signalstudio_sdk import CardContext


def main(ctx: CardContext) -> None:
    window_ms = ctx.int_param("window_ms", 20)
    n = max(1, round(window_ms / 1000 * ctx.sfreq))   # window in samples

    data, meta = ctx.load_signal()
    kernel = np.ones(n) / n
    for ch in range(data.shape[0]):
        data[ch] = np.convolve(data[ch], kernel, mode="same")

    ctx.save_signal(data)
    ctx.succeed(f"moving average over {n} samples")


if __name__ == "__main__":
    CardContext.run_main(main)
