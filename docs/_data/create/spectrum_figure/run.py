import numpy as np
from scipy.signal import welch

from signalstudio_sdk import CardContext


def main(ctx: CardContext) -> None:
    fmax = ctx.float_param("fmax_hz", 45.0)
    data, meta = ctx.load_signal()                      # microvolts

    freqs, power = welch(data, fs=ctx.sfreq, nperseg=int(2 * ctx.sfreq), axis=1)
    keep = freqs <= fmax

    # Figure data for the plot cards: one value per (channel, frequency).
    ctx.write_fiche(
        power[:, keep],
        dims=[{"name": "channel", "label": "Channel", "labels": ctx.channel_names},
              {"name": "frequency", "label": "Frequency", "unit": "Hz", "values": freqs[keep].tolist()}],
        measure={"name": "power", "label": "Power", "unit": "uV²/Hz", "signed": False},
    )
    # No save_signal(): the signal goes on unchanged.
    ctx.succeed(f"spectrum of {data.shape[0]} channels up to {fmax:g} Hz")


if __name__ == "__main__":
    CardContext.run_main(main)
