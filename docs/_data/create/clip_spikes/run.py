import numpy as np

from signalstudio_sdk import CardContext


def main(ctx: CardContext) -> None:
    limit = ctx.float_param("limit_uv", 150.0)
    data, meta = ctx.load_signal()       # microvolts, channels x samples

    n_cut = int(np.sum(np.abs(data) > limit))
    data = np.clip(data, -limit, limit)

    ctx.save_signal(data)
    ctx.succeed(f"{n_cut} samples clipped at {limit:g} uV")


if __name__ == "__main__":
    CardContext.run_main(main)
