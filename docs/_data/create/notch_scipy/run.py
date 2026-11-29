from scipy.signal import filtfilt, iirnotch

from signalstudio_sdk import CardContext


def main(ctx: CardContext) -> None:
    freq = 50.0 if ctx.text_param("mains", "50 Hz") == "50 Hz" else 60.0
    q = ctx.float_param("quality", 30.0)

    data, meta = ctx.load_signal()
    b, a = iirnotch(freq, q, fs=ctx.sfreq)
    data = filtfilt(b, a, data, axis=1)   # axis=1 = along time

    ctx.save_signal(data)
    ctx.succeed(f"notch at {freq:g} Hz")


if __name__ == "__main__":
    CardContext.run_main(main)
