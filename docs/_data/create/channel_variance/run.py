import numpy as np

from signalstudio_sdk import CardContext
from signalstudio_sdk.context import ARTIFACT_MANIFEST


def main(ctx: CardContext) -> None:
    log_scale = ctx.bool_param("log_scale", True)

    epochs = ctx.load_epochs()            # MNE Epochs from the Epoching card
    x = epochs.get_data().var(axis=2)     # (epochs, channels, time) -> (epochs, channels)
    if log_scale:
        x = np.log10(x + 1e-30)

    x_path = ctx.work_dir / "X.npy"
    np.save(x_path, x)
    ctx.write_artifact_manifest({
        "kind": "data_matrix",
        "X": str(x_path),
        "n_samples": int(x.shape[0]),
        "n_features": int(x.shape[1]),
        "feature_type": "channel_variance",
    })
    ctx.write_result(True, summary=f"variance {x.shape[0]} x {x.shape[1]}",
                     manifest=ARTIFACT_MANIFEST)


if __name__ == "__main__":
    CardContext.run_main(main)
