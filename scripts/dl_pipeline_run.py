#!/usr/bin/env python3
"""
Deep learning pipeline for Signal Studio BUILDER (EEGNet / PyTorch).

meta.json: step, work_dir, epochs_dir, upstream_* manifests, params
Writes result.json and artifact_manifest.json.
"""
from __future__ import annotations

import json
import math
import sys
import traceback
from pathlib import Path

import numpy as np

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

from reject_common import load_epochs_bundle, load_pooled_epochs_memmap, read_json, read_pool_storage, write_json  # noqa: E402
from ml_pipeline_run import (  # noqa: E402
    _binarize_labels,
    apply_binary_class_result_fields,
    binary_class_params_from_dict,
    resolve_binary_class_labels,
)
from eegnet_torch import build_model as build_eegnet, pick_device  # noqa: E402
from deepconvnet_torch import build_model as build_deepconvnet  # noqa: E402
from shallowconvnet_torch import build_model as build_shallowconvnet  # noqa: E402
from eeg_tcnet_torch import build_model as build_eeg_tcnet  # noqa: E402
from eeg_conformer_torch import build_model as build_eeg_conformer  # noqa: E402
from tsception_torch import build_model as build_tsception  # noqa: E402
from eeg_transformer_torch import build_model as build_eeg_transformer  # noqa: E402
from autoencoder_torch import build_autoencoder, add_denoising_noise, pick_device as ae_pick_device  # noqa: E402
from snn_torch import build_snn, pick_device as snn_pick_device  # noqa: E402
from domain_adaptation_torch import (  # noqa: E402
    build_domain_adaptation_model,
    coral_loss,
    pick_device as da_pick_device,
    procrustes_align_numpy,
)
from generative_torch import (  # noqa: E402
    build_generative_models,
    build_generator,
    gradient_penalty,
    pick_device as gen_pick_device,
    sample_generator,
    EegDiffusionModel,
)


def _lazy_import_gnn():
    from gnn_torch import build_model_from_spec as _build, HAS_PYG
    return _build, HAS_PYG


def build_model_from_spec(spec: dict):
    model_type = str(spec.get("model", "eegnet")).lower()
    n_classes = int(spec.get("n_classes", 2))
    n_ch = int(spec.get("n_channels", 32))
    if model_type == "autoencoder":
        return build_autoencoder(
            n_ch,
            int(spec.get("n_times", 256)),
            int(spec.get("latent_dim", 8)),
            backbone=str(spec.get("backbone", "cnn")),
            dropout=float(spec.get("dropout", 0.25)),
        )
    if model_type in ("transfer_learning", "domain_adapt"):
        return build_domain_adaptation_model(spec)
    if model_type in ("generative", "gan"):
        gen, _ = build_generative_models(spec)
        return gen
    if model_type == "snn":
        return build_snn(
            n_ch,
            int(spec.get("n_time_steps", spec.get("n_times", 256))),
            n_classes,
            n_hidden=int(spec.get("n_hidden", 64)),
            dynamics=str(spec.get("dynamics", "lif")),
            tau_ms=float(spec.get("tau_ms", 10.0)),
            time_step_ms=float(spec.get("time_step_ms", 1.0)),
            soft_reset=bool(spec.get("soft_reset", False)),
            threshold=float(spec.get("threshold", 1.0)),
        )
    if model_type == "eeg_transformer":
        return build_eeg_transformer(
            n_ch,
            int(spec.get("n_patches", 8)),
            int(spec.get("patch_len", 32)),
            n_classes,
            n_heads=int(spec.get("n_heads", 8)),
            n_layers=int(spec.get("n_layers", 4)),
            embed_dim=int(spec.get("embed_dim", 64)),
            dropout=float(spec.get("dropout", 0.25)),
            mlp_expansion=int(spec.get("mlp_expansion", 4)),
            use_positional_encoding=bool(spec.get("use_positional_encoding", True)),
        )
    if model_type == "deepconvnet":
        return build_deepconvnet(
            n_ch,
            int(spec.get("n_times", 256)),
            n_classes,
            temporal_kernel=int(spec.get("temporal_kernel", 25)),
            first_filters=int(spec.get("first_filters", 25)),
            n_deep_blocks=int(spec.get("n_deep_blocks", 3)),
            activation=str(spec.get("activation", "elu")),
            pooling=str(spec.get("pooling", "max")),
            dropout=float(spec.get("dropout", 0.5)),
        )
    if model_type in ("shallowconvnet", "shallow_fbcsp"):
        return build_shallowconvnet(
            n_ch,
            int(spec.get("n_times", 256)),
            n_classes,
            temporal_kernel=int(spec.get("temporal_kernel", 25)),
            n_filters=int(spec.get("n_filters", 40)),
            pool_window=int(spec.get("pool_window", 75)),
            pool_stride=int(spec.get("pool_stride", 15)),
            dropout=float(spec.get("dropout", 0.5)),
        )
    if model_type in ("eeg_tcnet", "tcnet"):
        return build_eeg_tcnet(
            n_ch,
            int(spec.get("n_times", 256)),
            n_classes,
            f1=int(spec.get("f1", 8)),
            d=int(spec.get("d", 2)),
            tcn_kernel=int(spec.get("tcn_kernel", 4)),
            n_tcn_blocks=int(spec.get("n_tcn_blocks", 2)),
            dilation_mult=int(spec.get("dilation_mult", 2)),
            causal=bool(spec.get("causal", True)),
            dropout=float(spec.get("dropout", 0.3)),
        )
    if model_type in ("eeg_conformer", "conformer"):
        return build_eeg_conformer(
            n_ch,
            int(spec.get("n_times", 256)),
            n_classes,
            temporal_kernel=int(spec.get("temporal_kernel", 25)),
            n_filters=int(spec.get("n_filters", 40)),
            embed_dim=int(spec.get("embed_dim", 40)),
            n_heads=int(spec.get("n_heads", 10)),
            n_layers=int(spec.get("n_layers", 6)),
            pool_kernel=int(spec.get("pool_kernel", 75)),
            pool_stride=int(spec.get("pool_stride", 15)),
            dropout=float(spec.get("dropout", 0.5)),
        )
    if model_type == "tsception":
        tk_raw = spec.get("temporal_kernels", [12, 25, 50])
        tk = [int(k) for k in tk_raw] if isinstance(tk_raw, list) else [12, 25, 50]
        return build_tsception(
            n_ch,
            int(spec.get("n_times", 256)),
            n_classes,
            temporal_kernels=tk,
            n_temporal_filters=int(spec.get("n_temporal_filters", 15)),
            asym_kernels=int(spec.get("asym_kernels", 4)),
            global_kernels=int(spec.get("global_kernels", 4)),
            dropout=float(spec.get("dropout", 0.5)),
        )
    return build_eegnet(
        n_ch,
        int(spec.get("n_times", 256)),
        n_classes,
        F1=int(spec.get("F1", 8)),
        D=int(spec.get("D", 2)),
        dropout=float(spec.get("dropout", 0.5)),
    )


def _write_result(path: Path, payload: dict) -> None:
    path.write_text(json.dumps(payload, ensure_ascii=False, indent=2), encoding="utf-8")


def _meta_from_card_io(io: dict) -> dict:
    legacy = io.get("legacy") or {}
    paths = io.get("paths") or {}
    upstream = io.get("upstream") or {}
    params = io.get("params") or {}

    def _manifest(port: str) -> str | None:
        block = upstream.get(port) or {}
        raw = block.get("manifest")
        return str(raw) if raw else None

    meta: dict = {
        "step": str(legacy.get("step") or params.get("_step") or ""),
        "params": params,
    }
    epochs_dir = paths.get("epochs_dir") or paths.get("pipeline_dir")
    if epochs_dir:
        meta["epochs_dir"] = epochs_dir
    for meta_key, port in (
        ("upstream_manifest", "data"),
        ("upstream_test_manifest", "test_data"),
        ("upstream_target_manifest", "target"),
        ("upstream_model_manifest", "model"),
        ("upstream_spikes_manifest", "spikes"),
        ("upstream_graph_manifest", "graph"),
        ("upstream_domain_target_manifest", "domain_target"),
        ("upstream_hist_manifest", "hist"),
    ):
        manifest = _manifest(port)
        if manifest:
            meta[meta_key] = manifest
    return meta


def _load_meta(work_dir: Path) -> dict:
    card_io_path = work_dir / "card_io.json"
    if card_io_path.exists():
        io = json.loads(card_io_path.read_text(encoding="utf-8"))
        meta = _meta_from_card_io(io)
        if meta.get("step"):
            return meta
    return json.loads((work_dir / "meta.json").read_text(encoding="utf-8"))


def _load_manifest(path: Path) -> dict:
    if not path.exists():
        raise FileNotFoundError(f"Missing upstream manifest: {path}")
    return json.loads(path.read_text(encoding="utf-8"))


def _save_manifest(work_dir: Path, manifest: dict) -> Path:
    out = work_dir / "artifact_manifest.json"
    write_json(out, manifest)
    return out


def _patch_eeg_with_overlap(data: np.ndarray, patch_len: int, overlap_pct: float) -> np.ndarray:
    """(n_ep, n_ch, n_t) -> (n_ep, n_ch, n_patches, patch_len)."""
    n_ep, n_ch, n_t = data.shape
    patch_len = max(1, int(patch_len))
    overlap_pct = float(np.clip(overlap_pct, 0.0, 90.0))
    stride = max(1, int(round(patch_len * (1.0 - overlap_pct / 100.0))))
    if n_t < patch_len:
        raise ValueError(f"Epoch length {n_t} shorter than patch {patch_len} samples")
    starts = list(range(0, n_t - patch_len + 1, stride))
    if not starts:
        starts = [0]
    patches = [data[:, :, s : s + patch_len] for s in starts]
    return np.stack(patches, axis=2).astype(np.float32)


def _propagate_subject_ids(
    epochs_dir: Path,
    work_dir: Path,
    manifest: dict,
    n_samples: int,
    *,
    epochs=None,
    keep_mask=None,
) -> dict:
    import numpy as np

    subject_ids = None
    if epochs is not None and epochs.metadata is not None and "subject_id" in epochs.metadata.columns:
        subject_ids = epochs.metadata["subject_id"].to_numpy(dtype=np.int32)
    if subject_ids is None:
        epochs_meta = epochs_dir / "epochs_meta.json"
        if epochs_meta.exists():
            em = read_json(epochs_meta)
            if isinstance(em.get("subject_ids"), list) and em["subject_ids"]:
                subject_ids = np.asarray(em["subject_ids"], dtype=np.int32)
    if subject_ids is None:
        return manifest
    if keep_mask is not None:
        keep = np.asarray(keep_mask, dtype=bool)
        if keep.shape[0] != subject_ids.shape[0]:
            raise ValueError("Label filter mask length must match subject_ids length")
        subject_ids = subject_ids[keep]
    if int(subject_ids.shape[0]) != int(n_samples):
        raise ValueError(
            f"subject_ids length ({subject_ids.shape[0]}) != tensor trials ({n_samples})"
        )
    sid_path = work_dir / "subject_ids.npy"
    np.save(sid_path, subject_ids)
    manifest["subject_ids"] = str(sid_path)
    manifest["n_subjects"] = int(len(np.unique(subject_ids)))
    return manifest


def _write_tensor_manifest_memmap(
    work_dir: Path,
    epochs_dir: Path,
    *,
    data,
    keep_mask,
    class0: str,
    class1: str,
    tensor_mode: str,
    patch_size_ms: float,
    patch_overlap_pct: float,
    positional_encoding: bool,
    sfreq: float,
    ch_names: list[str],
    epochs=None,
) -> dict:
    mode = str(tensor_mode).strip().lower()
    n_ep_total = int(data.shape[0])
    n_ch = int(data.shape[1])
    n_t = int(data.shape[2])

    if keep_mask is not None:
        idx = np.flatnonzero(np.asarray(keep_mask, dtype=bool))
        n_ep = int(idx.shape[0])
    else:
        idx = None
        n_ep = n_ep_total

    chunk = 64
    if mode in ("tokens", "patches", "token", "patch"):
        patch_len = max(1, int(round(float(patch_size_ms) * sfreq / 1000.0)))
        if n_t < patch_len:
            raise ValueError(f"Epoch length {n_t} shorter than patch {patch_len} samples")
        if idx is None:
            sample = _patch_eeg_with_overlap(np.asarray(data[0:1], dtype=np.float32), patch_len, patch_overlap_pct)
        else:
            sample = _patch_eeg_with_overlap(np.asarray(data[idx[0:1]], dtype=np.float32), patch_len, patch_overlap_pct)
        n_patches = int(sample.shape[2])
        x_path = work_dir / "X.npy"
        X_out = np.lib.format.open_memmap(
            x_path,
            mode="w+",
            dtype=np.float32,
            shape=(n_ep, n_ch, n_patches, patch_len),
        )
        write_at = 0
        if idx is None:
            for start in range(0, n_ep_total, chunk):
                end = min(start + chunk, n_ep_total)
                block = np.asarray(data[start:end], dtype=np.float32)
                X_out[write_at : write_at + (end - start)] = _patch_eeg_with_overlap(
                    block, patch_len, patch_overlap_pct
                )
                write_at += end - start
        else:
            for start in range(0, len(idx), chunk):
                sel = idx[start : start + chunk]
                block = np.asarray(data[sel], dtype=np.float32)
                X_out[write_at : write_at + len(sel)] = _patch_eeg_with_overlap(
                    block, patch_len, patch_overlap_pct
                )
                write_at += len(sel)
        manifest = {
            "kind": "tensor4d",
            "tensor_kind": "tensor4d",
            "X": str(x_path),
            "n_samples": int(n_ep),
            "n_channels": int(n_ch),
            "n_patches": int(n_patches),
            "patch_len": int(patch_len),
            "patch_size_ms": float(patch_size_ms),
            "patch_overlap_pct": float(patch_overlap_pct),
            "positional_encoding": bool(positional_encoding),
            "sfreq": sfreq,
            "ch_names": ch_names,
            "n_dims": 4,
        }
        summary = (
            f"Tokens {n_ep}x{n_ch}x{n_patches}x{patch_len} "
            f"({patch_size_ms:.0f}ms, overlap {patch_overlap_pct:.0f}%) [memmap stream]"
        )
        n_features = int(n_ch * n_patches * patch_len)
    else:
        x_path = work_dir / "X.npy"
        X_out = np.lib.format.open_memmap(
            x_path,
            mode="w+",
            dtype=np.float32,
            shape=(n_ep, n_ch, n_t),
        )
        write_at = 0
        if idx is None:
            for start in range(0, n_ep_total, chunk):
                end = min(start + chunk, n_ep_total)
                X_out[write_at : write_at + (end - start)] = np.asarray(data[start:end], dtype=np.float32)
                write_at += end - start
        else:
            for start in range(0, len(idx), chunk):
                sel = idx[start : start + chunk]
                X_out[write_at : write_at + len(sel)] = np.asarray(data[sel], dtype=np.float32)
                write_at += len(sel)
        manifest = {
            "kind": "tensor3d",
            "tensor_kind": "tensor3d",
            "X": str(x_path),
            "n_samples": int(n_ep),
            "n_channels": int(n_ch),
            "n_times": int(n_t),
            "sfreq": sfreq,
            "ch_names": ch_names,
            "n_dims": 3,
        }
        summary = f"Tensor {n_ep} x {n_ch} x {n_t} [memmap stream]"
        n_features = int(n_ch * n_t)

    if class0 and class1:
        manifest["class0"] = class0
        manifest["class1"] = class1
    manifest = _propagate_subject_ids(
        epochs_dir, work_dir, manifest, int(n_ep), epochs=epochs, keep_mask=keep_mask
    )
    _save_manifest(work_dir, manifest)
    return {
        "ok": True,
        "summary": summary,
        "n_samples": int(n_ep),
        "n_features": n_features,
    }


def step_epochs_tensorizer(
    work_dir: Path,
    epochs_dir: Path,
    class0: str = "",
    class1: str = "",
    cutoff_mode: str = "Drop other",
    auto_classes_from_file: bool = False,
    user_auto_enabled: bool = False,
    tensor_mode: str = "standard",
    patch_size_ms: float = 50.0,
    patch_overlap_pct: float = 25.0,
    positional_encoding: bool = True,
) -> dict:
    epochs = load_epochs_bundle(epochs_dir)
    resolution = resolve_binary_class_labels(
        epochs,
        epochs_dir,
        class0,
        class1,
        auto_classes_from_file,
        user_auto_enabled=user_auto_enabled,
    )
    class0, class1 = resolution.class0, resolution.class1
    if read_pool_storage(epochs_dir) is not None:
        data, storage = load_pooled_epochs_memmap(epochs_dir)
        keep = None
        if class0 and class1:
            _, keep = _binarize_labels(
                epochs, class0, class1, cutoff_mode=cutoff_mode, epochs_dir=epochs_dir
            )
        sfreq = float(storage.get("sfreq", epochs.info.get("sfreq", 256.0)))
        ch_names = [str(c) for c in storage.get("ch_names", epochs.ch_names)]
        result = _write_tensor_manifest_memmap(
            work_dir,
            epochs_dir,
            data=data,
            keep_mask=keep,
            class0=class0,
            class1=class1,
            tensor_mode=tensor_mode,
            patch_size_ms=patch_size_ms,
            patch_overlap_pct=patch_overlap_pct,
            positional_encoding=positional_encoding,
            sfreq=sfreq,
            ch_names=ch_names,
            epochs=epochs,
        )
        apply_binary_class_result_fields(result, resolution)
        return result

    epochs = load_epochs_bundle(epochs_dir)
    keep = None
    if class0 and class1:
        y, keep = _binarize_labels(
            epochs, class0, class1, cutoff_mode=cutoff_mode, epochs_dir=epochs_dir
        )
        data = epochs.get_data(copy=True)[keep]
    else:
        data = epochs.get_data(copy=True)
    X = np.asarray(data, dtype=np.float32)
    n_ep, n_ch, n_t = X.shape
    sfreq = float(epochs.info.get("sfreq", 256.0))
    ch_names = [str(c) for c in epochs.ch_names]
    mode = str(tensor_mode).strip().lower()
    if mode in ("tokens", "patches", "token", "patch"):
        patch_len = max(1, int(round(float(patch_size_ms) * sfreq / 1000.0)))
        X = _patch_eeg_with_overlap(X, patch_len, patch_overlap_pct)
        n_patches = int(X.shape[2])
        x_path = work_dir / "X.npy"
        np.save(x_path, X)
        manifest = {
            "kind": "tensor4d",
            "tensor_kind": "tensor4d",
            "X": str(x_path),
            "n_samples": int(n_ep),
            "n_channels": int(n_ch),
            "n_patches": int(n_patches),
            "patch_len": int(patch_len),
            "patch_size_ms": float(patch_size_ms),
            "patch_overlap_pct": float(patch_overlap_pct),
            "positional_encoding": bool(positional_encoding),
            "sfreq": sfreq,
            "ch_names": ch_names,
            "n_dims": 4,
        }
        summary = (
            f"Tokens {n_ep}x{n_ch}x{n_patches}x{patch_len} "
            f"({patch_size_ms:.0f}ms, overlap {patch_overlap_pct:.0f}%)"
        )
        n_features = int(n_ch * n_patches * patch_len)
    else:
        x_path = work_dir / "X.npy"
        np.save(x_path, X)
        manifest = {
            "kind": "tensor3d",
            "tensor_kind": "tensor3d",
            "X": str(x_path),
            "n_samples": int(n_ep),
            "n_channels": int(n_ch),
            "n_times": int(n_t),
            "sfreq": sfreq,
            "ch_names": ch_names,
            "n_dims": 3,
        }
        summary = f"Tensor {n_ep} x {n_ch} x {n_t}"
        n_features = int(n_ch * n_t)
    if class0 and class1:
        manifest["class0"] = class0
        manifest["class1"] = class1
    manifest = _propagate_subject_ids(
        epochs_dir, work_dir, manifest, int(n_ep), epochs=epochs, keep_mask=keep
    )
    _save_manifest(work_dir, manifest)
    result = {
        "ok": True,
        "summary": summary + (f" ({class0}/{class1})" if class0 and class1 else ""),
        "n_samples": int(n_ep),
        "n_features": n_features,
    }
    apply_binary_class_result_fields(result, resolution)
    return result


def step_eegnet_build_spec(
    work_dir: Path,
    n_channels: int,
    n_times: int,
    n_classes: int,
    F1: int,
    D: int,
    dropout: float,
) -> dict:
    import torch

    model = build_eegnet(n_channels, n_times, n_classes, F1=F1, D=D, dropout=dropout)
    spec = {
        "model": "eegnet",
        "F1": int(F1),
        "D": int(D),
        "dropout": float(dropout),
        "n_channels": int(n_channels),
        "n_times": int(n_times),
        "n_classes": int(n_classes),
        "trained": False,
    }
    spec_path = work_dir / "model_spec.json"
    write_json(spec_path, spec)
    model_path = work_dir / "model_untrained.pt"
    torch.save({"state_dict": model.state_dict(), "spec": spec}, model_path)
    manifest = {
        "kind": "model",
        "trained": False,
        "model_spec": str(spec_path),
        "model": str(model_path),
        "framework": "pytorch",
    }
    _save_manifest(work_dir, manifest)
    return {
        "ok": True,
        "summary": f"EEGNet spec F1={F1} D={D} dropout={dropout:.2f}",
        "model_spec_path": str(spec_path),
    }


def step_deepconvnet_build_spec(
    work_dir: Path,
    n_channels: int,
    n_times: int,
    n_classes: int,
    temporal_kernel: int,
    first_filters: int,
    n_deep_blocks: int,
    activation: str,
    pooling: str,
    dropout: float,
) -> dict:
    import torch

    model = build_deepconvnet(
        n_channels, n_times, n_classes,
        temporal_kernel=temporal_kernel,
        first_filters=first_filters,
        n_deep_blocks=n_deep_blocks,
        activation=activation,
        pooling=pooling,
        dropout=dropout,
    )
    spec = {
        "model": "deepconvnet",
        "temporal_kernel": int(temporal_kernel),
        "first_filters": int(first_filters),
        "n_deep_blocks": int(n_deep_blocks),
        "activation": str(activation),
        "pooling": str(pooling),
        "dropout": float(dropout),
        "n_channels": int(n_channels),
        "n_times": int(n_times),
        "n_classes": int(n_classes),
        "trained": False,
    }
    spec_path = work_dir / "model_spec.json"
    write_json(spec_path, spec)
    model_path = work_dir / "model_untrained.pt"
    torch.save({"state_dict": model.state_dict(), "spec": spec}, model_path)
    n_params = sum(p.numel() for p in model.parameters())
    manifest = {
        "kind": "model",
        "trained": False,
        "model_spec": str(spec_path),
        "model": str(model_path),
        "framework": "pytorch",
    }
    _save_manifest(work_dir, manifest)
    return {
        "ok": True,
        "summary": f"DeepConvNet spec k={temporal_kernel} f={first_filters} blocks={n_deep_blocks} ({n_params:,} params)",
        "model_spec_path": str(spec_path),
    }


def step_shallowconvnet_build_spec(
    work_dir: Path,
    n_channels: int,
    n_times: int,
    n_classes: int,
    temporal_kernel: int,
    n_filters: int,
    pool_window: int,
    pool_stride: int,
    dropout: float,
) -> dict:
    import torch

    model = build_shallowconvnet(
        n_channels, n_times, n_classes,
        temporal_kernel=temporal_kernel,
        n_filters=n_filters,
        pool_window=pool_window,
        pool_stride=pool_stride,
        dropout=dropout,
    )
    spec = {
        "model": "shallowconvnet",
        "temporal_kernel": int(temporal_kernel),
        "n_filters": int(n_filters),
        "pool_window": int(pool_window),
        "pool_stride": int(pool_stride),
        "dropout": float(dropout),
        "n_channels": int(n_channels),
        "n_times": int(n_times),
        "n_classes": int(n_classes),
        "trained": False,
    }
    spec_path = work_dir / "model_spec.json"
    write_json(spec_path, spec)
    model_path = work_dir / "model_untrained.pt"
    torch.save({"state_dict": model.state_dict(), "spec": spec}, model_path)
    n_params = sum(p.numel() for p in model.parameters())
    manifest = {
        "kind": "model",
        "trained": False,
        "model_spec": str(spec_path),
        "model": str(model_path),
        "framework": "pytorch",
    }
    _save_manifest(work_dir, manifest)
    return {
        "ok": True,
        "summary": f"ShallowConvNet spec k={temporal_kernel} f={n_filters} pool={pool_window} ({n_params:,} params)",
        "model_spec_path": str(spec_path),
    }


def step_eeg_tcnet_build_spec(
    work_dir: Path,
    n_channels: int,
    n_times: int,
    n_classes: int,
    f1: int,
    tcn_kernel: int,
    n_tcn_blocks: int,
    dilation_mult: int,
    causal: bool,
    dropout: float,
) -> dict:
    import torch

    model = build_eeg_tcnet(
        n_channels, n_times, n_classes,
        f1=f1,
        d=2,
        tcn_kernel=tcn_kernel,
        n_tcn_blocks=n_tcn_blocks,
        dilation_mult=dilation_mult,
        causal=causal,
        dropout=dropout,
    )
    rf = model.receptive_field(n_tcn_blocks, tcn_kernel, dilation_mult)
    spec = {
        "model": "eeg_tcnet",
        "f1": int(f1),
        "d": 2,
        "tcn_kernel": int(tcn_kernel),
        "n_tcn_blocks": int(n_tcn_blocks),
        "dilation_mult": int(dilation_mult),
        "causal": bool(causal),
        "dropout": float(dropout),
        "n_channels": int(n_channels),
        "n_times": int(n_times),
        "n_classes": int(n_classes),
        "receptive_field_samples": int(rf),
        "trained": False,
    }
    spec_path = work_dir / "model_spec.json"
    write_json(spec_path, spec)
    model_path = work_dir / "model_untrained.pt"
    torch.save({"state_dict": model.state_dict(), "spec": spec}, model_path)
    n_params = sum(p.numel() for p in model.parameters())
    manifest = {
        "kind": "model",
        "trained": False,
        "model_spec": str(spec_path),
        "model": str(model_path),
        "framework": "pytorch",
    }
    _save_manifest(work_dir, manifest)
    return {
        "ok": True,
        "summary": f"EEG-TCNet spec F1={f1} K={tcn_kernel} blocks={n_tcn_blocks} dil={dilation_mult} causal={causal} RF={rf} ({n_params:,} params)",
        "model_spec_path": str(spec_path),
    }


def step_tsception_build_spec(
    work_dir: Path,
    n_channels: int,
    n_times: int,
    n_classes: int,
    temporal_kernels: list[int],
    n_temporal_filters: int,
    asym_kernels: int,
    global_kernels: int,
    dropout: float,
) -> dict:
    import torch

    model = build_tsception(
        n_channels, n_times, n_classes,
        temporal_kernels=temporal_kernels,
        n_temporal_filters=n_temporal_filters,
        asym_kernels=asym_kernels,
        global_kernels=global_kernels,
        dropout=dropout,
    )
    spec = {
        "model": "tsception",
        "temporal_kernels": temporal_kernels,
        "n_temporal_filters": int(n_temporal_filters),
        "asym_kernels": int(asym_kernels),
        "global_kernels": int(global_kernels),
        "dropout": float(dropout),
        "n_channels": int(n_channels),
        "n_times": int(n_times),
        "n_classes": int(n_classes),
        "trained": False,
    }
    spec_path = work_dir / "model_spec.json"
    write_json(spec_path, spec)
    model_path = work_dir / "model_untrained.pt"
    torch.save({"state_dict": model.state_dict(), "spec": spec}, model_path)
    n_params = sum(p.numel() for p in model.parameters())
    manifest = {
        "kind": "model",
        "trained": False,
        "model_spec": str(spec_path),
        "model": str(model_path),
        "framework": "pytorch",
    }
    _save_manifest(work_dir, manifest)
    scales_str = "/".join(str(k) for k in temporal_kernels)
    return {
        "ok": True,
        "summary": f"TSCeption spec scales=[{scales_str}] asym={asym_kernels} global={global_kernels} ({n_params:,} params)",
        "model_spec_path": str(spec_path),
    }


def step_eeg_conformer_build_spec(
    work_dir: Path,
    n_channels: int,
    n_times: int,
    n_classes: int,
    temporal_kernel: int,
    n_filters: int,
    embed_dim: int,
    n_heads: int,
    n_layers: int,
    pool_kernel: int,
    pool_stride: int,
    dropout: float,
) -> dict:
    import torch

    model = build_eeg_conformer(
        n_channels, n_times, n_classes,
        temporal_kernel=temporal_kernel,
        n_filters=n_filters,
        embed_dim=embed_dim,
        n_heads=n_heads,
        n_layers=n_layers,
        pool_kernel=pool_kernel,
        pool_stride=pool_stride,
        dropout=dropout,
    )
    spec = {
        "model": "eeg_conformer",
        "temporal_kernel": int(temporal_kernel),
        "n_filters": int(n_filters),
        "embed_dim": int(embed_dim),
        "n_heads": int(n_heads),
        "n_layers": int(n_layers),
        "pool_kernel": int(pool_kernel),
        "pool_stride": int(pool_stride),
        "dropout": float(dropout),
        "n_channels": int(n_channels),
        "n_times": int(n_times),
        "n_classes": int(n_classes),
        "trained": False,
    }
    spec_path = work_dir / "model_spec.json"
    write_json(spec_path, spec)
    model_path = work_dir / "model_untrained.pt"
    torch.save({"state_dict": model.state_dict(), "spec": spec}, model_path)
    n_params = sum(p.numel() for p in model.parameters())
    manifest = {
        "kind": "model",
        "trained": False,
        "model_spec": str(spec_path),
        "model": str(model_path),
        "framework": "pytorch",
    }
    _save_manifest(work_dir, manifest)
    return {
        "ok": True,
        "summary": f"EEG-Conformer spec k={temporal_kernel} f={n_filters} d={embed_dim} heads={n_heads} layers={n_layers} ({n_params:,} params)",
        "model_spec_path": str(spec_path),
    }


def step_eeg_transformer_build_spec(
    work_dir: Path,
    n_channels: int,
    n_patches: int,
    patch_len: int,
    n_classes: int,
    n_heads: int,
    n_layers: int,
    embed_dim: int,
    dropout: float,
    mlp_expansion: int = 4,
    use_positional_encoding: bool = True,
) -> dict:
    import torch

    model = build_eeg_transformer(
        n_channels, n_patches, patch_len, n_classes,
        n_heads=n_heads, n_layers=n_layers, embed_dim=embed_dim, dropout=dropout,
        mlp_expansion=mlp_expansion, use_positional_encoding=use_positional_encoding,
    )
    spec = {
        "model": "eeg_transformer",
        "n_heads": int(n_heads),
        "n_layers": int(n_layers),
        "embed_dim": int(model.embed_dim),
        "dropout": float(dropout),
        "mlp_expansion": int(mlp_expansion),
        "use_positional_encoding": bool(use_positional_encoding),
        "n_channels": int(n_channels),
        "n_patches": int(n_patches),
        "patch_len": int(patch_len),
        "n_classes": int(n_classes),
        "tensor_kind": "tensor4d",
        "trained": False,
    }
    spec_path = work_dir / "model_spec.json"
    write_json(spec_path, spec)
    model_path = work_dir / "model_untrained.pt"
    torch.save({"state_dict": model.state_dict(), "spec": spec}, model_path)
    manifest = {
        "kind": "model",
        "trained": False,
        "model_spec": str(spec_path),
        "model": str(model_path),
        "framework": "pytorch",
    }
    _save_manifest(work_dir, manifest)
    return {
        "ok": True,
        "summary": (
            f"EEG-Transformer heads={n_heads} layers={n_layers} "
            f"embed={embed_dim} patches={n_patches}x{patch_len}"
        ),
        "model_spec_path": str(spec_path),
    }


def step_gnn_build_spec(
    work_dir: Path,
    layer_type: str,
    hidden_layers: int,
    global_pool: str,
    n_channels: int,
    n_features: int,
    n_classes: int,
    learnable_adjacency: bool = False,
    hidden_channels: int = 32,
) -> dict:
    import torch

    build_gnn_model, HAS_PYG = _lazy_import_gnn()
    if not HAS_PYG:
        raise RuntimeError("torch_geometric is required for GNN. pip install torch_geometric")

    spec = {
        "model": "gnn",
        "layer_type": layer_type,
        "hidden_layers": int(hidden_layers),
        "global_pool": global_pool,
        "n_channels": int(n_channels),
        "n_features": int(n_features),
        "in_channels": int(n_features),
        "hidden_channels": int(hidden_channels),
        "n_classes": int(n_classes),
        "learnable_adjacency": bool(learnable_adjacency),
        "trained": False,
    }
    spec_path = work_dir / "model_spec.json"
    write_json(spec_path, spec)
    edge_index = torch.zeros((2, 0), dtype=torch.long)
    model = build_gnn_model(spec, edge_index=edge_index)
    model_path = work_dir / "model_untrained.pt"
    torch.save({"state_dict": model.state_dict(), "spec": spec}, model_path)
    manifest = {
        "kind": "model",
        "trained": False,
        "model_spec": str(spec_path),
        "model": str(model_path),
        "framework": "pytorch",
        "backend": "pyg",
    }
    _save_manifest(work_dir, manifest)
    return {
        "ok": True,
        "summary": f"GNN spec {layer_type} layers={hidden_layers} pool={global_pool}",
        "model_spec_path": str(spec_path),
    }


def _load_split_xy(man_x: dict, man_y: dict, data_port: int, target_port: int):
    keys_x = ["X_train", "X_test"]
    keys_y = ["y_train", "y_test"]
    x_key = keys_x[min(data_port, 1)]
    y_key = keys_y[min(target_port, 1)]
    X = np.load(man_x[x_key])
    y = np.load(man_y[y_key])
    return X, y


def _load_X_tensor(man_x: dict, data_port: int = 0) -> np.ndarray:
    if "X_train" in man_x:
        key = ["X_train", "X_test"][min(data_port, 1)]
        return np.load(man_x[key])
    if "X" in man_x:
        return np.load(man_x["X"])
    raise KeyError("Data manifest has no X_train or X")


def _encode_spikes(
    X: np.ndarray,
    method: str,
    threshold: float,
    time_step_ms: float,
    sfreq: float,
) -> tuple[np.ndarray, int]:
    """Return spikes (trials, time_bins, channels) and n_time_bins."""
    if X.ndim != 3:
        raise ValueError(f"Spike encoder expects 3D tensor, got {X.shape}")
    n_trials, n_ch, n_t = X.shape
    bin_samples = max(1, int(round(sfreq * (time_step_ms / 1000.0))))
    n_bins = max(1, n_t // bin_samples)
    spikes = np.zeros((n_trials, n_bins, n_ch), dtype=np.float32)

    x_norm = X.astype(np.float32)
    per_trial_scale = np.abs(x_norm).reshape(n_trials, -1).max(axis=1, keepdims=True) + 1e-8
    x_norm = x_norm / per_trial_scale.reshape(n_trials, 1, 1)

    method_l = str(method).lower().replace(" ", "_")
    thr = float(threshold)

    if method_l in ("rate", "rate_coding"):
        for ti in range(n_trials):
            for bi in range(n_bins):
                seg = x_norm[ti, :, bi * bin_samples : (bi + 1) * bin_samples]
                amp = np.abs(seg).mean(axis=1)
                rate = np.clip(amp / max(thr, 1e-6), 0.0, 1.0)
                spikes[ti, bi, :] = (np.random.rand(n_ch) < rate).astype(np.float32)
    elif method_l in ("delta", "delta_modulation"):
        for ti in range(n_trials):
            prev = x_norm[ti, :, 0]
            for bi in range(n_bins):
                seg = x_norm[ti, :, bi * bin_samples : (bi + 1) * bin_samples]
                cur = seg[:, -1] if seg.shape[1] > 0 else prev
                delta = np.abs(cur - prev)
                spikes[ti, bi, :] = (delta >= thr).astype(np.float32)
                prev = cur
    elif method_l in ("latency", "latency_coding"):
        for ti in range(n_trials):
            for ci in range(n_ch):
                above = np.where(np.abs(x_norm[ti, ci, :]) >= thr)[0]
                if above.size > 0:
                    lat_bin = min(int(above[0] // bin_samples), n_bins - 1)
                    spikes[ti, lat_bin, ci] = 1.0
    else:
        raise ValueError(f"Unknown spike encoding method: {method}")
    return spikes, n_bins


def step_spike_encode(
    work_dir: Path,
    data_upstream: Path,
    encoding: str = "rate",
    time_step_ms: float = 1.0,
    firing_threshold: float = 0.5,
) -> dict:
    man_x = _load_manifest(data_upstream)
    X = _load_X_tensor(man_x, 0)
    if X.ndim != 3:
        raise ValueError(f"Spike encoder expects 3D EEG tensor, got {X.shape}")
    sfreq = float(man_x.get("sfreq", 256.0))
    spikes, n_bins = _encode_spikes(X, encoding, firing_threshold, time_step_ms, sfreq)
    spikes_path = work_dir / "spikes.npy"
    np.save(spikes_path, spikes)
    manifest = {
        "kind": "spikes",
        "spikes": str(spikes_path),
        "n_samples": int(spikes.shape[0]),
        "n_channels": int(spikes.shape[2]),
        "n_time_steps": int(n_bins),
        "n_times": int(n_bins),
        "encoding": str(encoding),
        "time_step_ms": float(time_step_ms),
        "firing_threshold": float(firing_threshold),
        "sfreq": sfreq,
        "ch_names": man_x.get("ch_names", []),
    }
    _save_manifest(work_dir, manifest)
    return {
        "ok": True,
        "summary": f"Spike train {encoding}: {spikes.shape[0]} trials x {n_bins} bins x {spikes.shape[2]} ch",
        "n_time_steps": int(n_bins),
    }


def step_snn_build_spec(
    work_dir: Path,
    n_channels: int,
    n_time_steps: int,
    n_classes: int = 2,
    dynamics: str = "lif",
    tau_ms: float = 10.0,
    time_step_ms: float = 1.0,
    soft_reset: bool = False,
    threshold: float = 1.0,
    n_hidden: int = 64,
) -> dict:
    import torch

    model = build_snn(
        n_channels,
        n_time_steps,
        n_classes,
        n_hidden=n_hidden,
        dynamics=dynamics,
        tau_ms=tau_ms,
        time_step_ms=time_step_ms,
        soft_reset=soft_reset,
        threshold=threshold,
    )
    spec = {
        "model": "snn",
        "dynamics": str(dynamics),
        "tau_ms": float(tau_ms),
        "time_step_ms": float(time_step_ms),
        "soft_reset": bool(soft_reset),
        "threshold": float(threshold),
        "n_hidden": int(n_hidden),
        "n_channels": int(n_channels),
        "n_time_steps": int(n_time_steps),
        "n_times": int(n_time_steps),
        "n_classes": int(n_classes),
        "trained": False,
        "surrogate_gradient": True,
    }
    spec_path = work_dir / "model_spec.json"
    write_json(spec_path, spec)
    model_path = work_dir / "model_untrained.pt"
    torch.save({"state_dict": model.state_dict(), "spec": spec}, model_path)
    manifest = {
        "kind": "model",
        "trained": False,
        "model_spec": str(spec_path),
        "model": str(model_path),
        "framework": "pytorch",
        "snn": True,
    }
    _save_manifest(work_dir, manifest)
    return {
        "ok": True,
        "summary": f"SNN {dynamics} tau={tau_ms}ms, {n_time_steps} time bins",
        "model_spec_path": str(spec_path),
    }


def step_snn_fit(
    work_dir: Path,
    model_upstream: Path,
    spikes_upstream: Path,
    target_upstream: Path,
    spikes_port: int,
    target_port: int,
    batch_size: int,
    max_epochs: int,
    learning_rate: float,
    val_fraction: float = 0.15,
    optimizer: str = "adam",
) -> dict:
    import torch
    import torch.nn as nn
    from torch.utils.data import DataLoader, TensorDataset

    man_m = _load_manifest(model_upstream)
    man_s = _load_manifest(spikes_upstream)
    man_y = _load_manifest(target_upstream)
    if str(man_s.get("kind", "")) != "spikes":
        raise ValueError("SNN Fit expects spikes upstream manifest (Spike Encoder)")
    spikes = np.load(man_s["spikes"])
    if spikes.ndim != 3:
        raise ValueError(f"Spikes tensor must be 3D, got {spikes.shape}")
    y_key = ["y_train", "y_test"][min(target_port, 1)]
    y = np.load(man_y[y_key])

    spec_path = Path(man_m.get("model_spec") or work_dir / "model_spec.json")
    spec = json.loads(spec_path.read_text(encoding="utf-8")) if spec_path.exists() else {}
    spec["n_channels"] = int(spec.get("n_channels", spikes.shape[2]))
    spec["n_time_steps"] = int(spec.get("n_time_steps", spikes.shape[1]))
    spec["n_times"] = spec["n_time_steps"]
    spec["n_classes"] = int(spec.get("n_classes", len(np.unique(y))))

    device = snn_pick_device()
    model = build_model_from_spec(spec).to(device)
    if Path(man_m.get("model", "")).exists():
        ckpt = torch.load(man_m["model"], map_location=device, weights_only=False)
        if "state_dict" in ckpt:
            model.load_state_dict(ckpt["state_dict"])

    X_t = torch.tensor(spikes, dtype=torch.float32)
    y_t = torch.tensor(y, dtype=torch.long)
    n = X_t.shape[0]
    n_val = max(1, int(n * val_fraction)) if n > 4 else 1
    perm = torch.randperm(n)
    val_idx = perm[:n_val]
    train_idx = perm[n_val:]
    if train_idx.numel() == 0:
        train_idx = perm[n_val:]

    train_loader = DataLoader(
        TensorDataset(X_t[train_idx], y_t[train_idx]),
        batch_size=min(batch_size, max(1, train_idx.numel())),
        shuffle=True,
    )
    val_X, val_y = X_t[val_idx], y_t[val_idx]

    opt_name = str(optimizer).strip().lower()
    opt = (
        torch.optim.AdamW(model.parameters(), lr=learning_rate, weight_decay=0.01)
        if opt_name in ("adamw", "adam_w")
        else torch.optim.Adam(model.parameters(), lr=learning_rate)
    )
    criterion = nn.CrossEntropyLoss()
    stop_file = work_dir / "stop.flag"
    history_path = work_dir / "history.json"
    history = {
        "epochs": [],
        "train_loss": [],
        "val_loss": [],
        "train_acc": [],
        "val_acc": [],
        "stopped": False,
        "device": str(device),
        "surrogate_gradient": True,
    }

    def _eval(xb: torch.Tensor, yb: torch.Tensor) -> tuple[float, float]:
        model.eval()
        total, correct, count = 0.0, 0, 0
        with torch.no_grad():
            for i in range(0, xb.shape[0], batch_size):
                batch_x = xb[i : i + batch_size].to(device)
                batch_y = yb[i : i + batch_size].to(device)
                logits = model(batch_x)
                loss = criterion(logits, batch_y)
                total += loss.item() * batch_x.size(0)
                correct += (logits.argmax(1) == batch_y).sum().item()
                count += batch_x.size(0)
        acc = correct / max(count, 1)
        return total / max(count, 1), acc

    for epoch in range(1, max_epochs + 1):
        if stop_file.exists():
            history["stopped"] = True
            write_json(history_path, history)
            break
        model.train()
        run_loss, n_seen = 0.0, 0
        for xb, yb in train_loader:
            xb, yb = xb.to(device), yb.to(device)
            opt.zero_grad()
            logits = model(xb)
            loss = criterion(logits, yb)
            loss.backward()
            opt.step()
            run_loss += loss.item() * xb.size(0)
            n_seen += xb.size(0)
        tr_loss = run_loss / max(n_seen, 1)
        va_loss, va_acc = _eval(val_X, val_y) if val_X.shape[0] > 0 else (tr_loss, 0.0)
        tr_loss_e, tr_acc = _eval(X_t[train_idx], y_t[train_idx])
        history["epochs"].append(epoch)
        history["train_loss"].append(tr_loss)
        history["val_loss"].append(va_loss)
        history["train_acc"].append(tr_acc)
        history["val_acc"].append(va_acc)
        write_json(history_path, history)

    model_path = work_dir / "model_trained.pt"
    spec["trained"] = True
    torch.save({"state_dict": model.state_dict(), "spec": spec}, model_path)
    write_json(spec_path, spec)
    manifest = {
        "kind": "model",
        "trained": True,
        "model": str(model_path),
        "model_spec": str(spec_path),
        "history": str(history_path),
        "framework": "pytorch",
        "snn": True,
        "n_samples": int(spikes.shape[0]),
    }
    _save_manifest(work_dir, manifest)
    return {
        "ok": True,
        "summary": f"SNN trained {len(history['epochs'])} epochs (surrogate grad) on {device}",
        "history_path": str(history_path),
        "manifest": str(work_dir / "artifact_manifest.json"),
    }


def step_snn_predict(
    work_dir: Path,
    model_upstream: Path,
    spikes_upstream: Path,
    spikes_port: int,
) -> dict:
    import torch

    man_m = _load_manifest(model_upstream)
    man_s = _load_manifest(spikes_upstream)
    if str(man_s.get("kind", "")) != "spikes":
        raise ValueError("SNN Predict expects spikes manifest")
    spikes = np.load(man_s["spikes"])
    ckpt = torch.load(man_m["model"], map_location="cpu", weights_only=False)
    spec = ckpt.get("spec", {})
    model = build_model_from_spec(spec)
    model.load_state_dict(ckpt["state_dict"])
    device = snn_pick_device()
    model = model.to(device).eval()

    with torch.no_grad():
        xt = torch.tensor(spikes, dtype=torch.float32, device=device)
        logits, trace = model(xt, return_trace=True)
        proba = torch.softmax(logits, dim=1).cpu().numpy()
        y_pred = proba.argmax(axis=1).astype(np.int32)
        hidden_spk = trace["hidden_spikes"].cpu().numpy()
        hidden_mem = trace["hidden_membrane"].cpu().numpy()
        input_spk = trace["input_spikes"].cpu().numpy()

    y_path = work_dir / "y_pred.npy"
    prob_path = work_dir / "y_prob.npy"
    h_spk_path = work_dir / "hidden_spikes.npy"
    h_mem_path = work_dir / "hidden_membrane.npy"
    in_spk_path = work_dir / "input_spikes.npy"
    np.save(y_path, y_pred)
    np.save(prob_path, proba)
    np.save(h_spk_path, hidden_spk.astype(np.float32))
    np.save(h_mem_path, hidden_mem.astype(np.float32))
    np.save(in_spk_path, input_spk.astype(np.float32))

    manifest = {
        "kind": "snn_trace",
        "y": str(y_path),
        "y_prob": str(prob_path),
        "has_proba": True,
        "n_samples": int(y_pred.shape[0]),
        "role": "predictions",
        "n_classes": int(proba.shape[1]),
        "hidden_spikes": str(h_spk_path),
        "hidden_membrane": str(h_mem_path),
        "input_spikes": str(in_spk_path),
        "n_hidden": int(hidden_spk.shape[2]),
        "n_time_steps": int(hidden_spk.shape[1]),
    }
    _save_manifest(work_dir, manifest)
    return {
        "ok": True,
        "summary": f"SNN predicted {len(y_pred)} trials (with spike traces)",
        "n_samples": int(y_pred.shape[0]),
    }


def step_domain_split(
    work_dir: Path,
    data_upstream: Path,
    label_upstream: Path | None = None,
    target_subject_id: int = 0,
    target_label_ratio: float = 0.0,
    n_subjects: int = 8,
) -> dict:
    man_x = _load_manifest(data_upstream)
    X = _load_X_tensor(man_x, 0)
    if X.ndim != 3:
        raise ValueError(f"Domain Split expects 3D tensor, got {X.shape}")

    n_samples = X.shape[0]
    subject_ids = None
    sid_path = man_x.get("subject_ids")
    used_manifest_subject_ids = bool(sid_path and Path(sid_path).exists())
    if used_manifest_subject_ids:
        subject_ids = np.load(sid_path).astype(np.int32)
        if subject_ids.shape[0] != n_samples:
            raise ValueError(
                f"subject_ids length ({subject_ids.shape[0]}) != tensor trials ({n_samples})"
            )
        n_subjects = int(len(np.unique(subject_ids)))
    else:
        n_subjects = max(2, min(int(n_subjects), max(2, n_samples // 8)))
        subject_ids = np.arange(n_samples, dtype=np.int32) % n_subjects
    if label_upstream and label_upstream.exists():
        man_y = _load_manifest(label_upstream)
        y = np.load(man_y["y"]).astype(np.int64)
        if y.shape[0] != n_samples:
            raise ValueError("Label count must match tensor trials for Domain Split")
    else:
        y = np.zeros(n_samples, dtype=np.int64)

    target_sid = int(target_subject_id) % n_subjects
    target_mask = subject_ids == target_sid
    source_mask = ~target_mask

    X_source = X[source_mask]
    y_source = y[source_mask]
    X_target = X[target_mask]
    y_target = y[target_mask].copy()
    ratio = float(np.clip(target_label_ratio, 0.0, 1.0))
    if ratio <= 0.0:
        y_target[:] = -1
    elif ratio < 1.0:
        n_labeled = int(round(ratio * y_target.shape[0]))
        unlabeled_idx = np.arange(y_target.shape[0])
        np.random.shuffle(unlabeled_idx)
        y_target[unlabeled_idx[n_labeled:]] = -1

    paths = {
        "X_source": work_dir / "X_source.npy",
        "y_source": work_dir / "y_source.npy",
        "X_target": work_dir / "X_target.npy",
        "y_target": work_dir / "y_target.npy",
        "subject_ids": work_dir / "subject_ids.npy",
    }
    np.save(paths["X_source"], X_source.astype(np.float32))
    np.save(paths["y_source"], y_source)
    np.save(paths["X_target"], X_target.astype(np.float32))
    np.save(paths["y_target"], y_target)
    np.save(paths["subject_ids"], subject_ids)

    source_manifest = {
        "kind": "domain_source",
        "role": "source",
        "X": str(paths["X_source"]),
        "y": str(paths["y_source"]),
        "X_train": str(paths["X_source"]),
        "y_train": str(paths["y_source"]),
        "n_samples": int(X_source.shape[0]),
        "n_channels": int(X.shape[1]),
        "n_times": int(X.shape[2]),
        "tensor_kind": "tensor3d",
        "n_subjects": n_subjects,
        "target_subject_id": target_sid,
    }
    target_manifest = {
        "kind": "domain_target",
        "role": "target",
        "X": str(paths["X_target"]),
        "y": str(paths["y_target"]),
        "n_samples": int(X_target.shape[0]),
        "n_channels": int(X.shape[1]),
        "n_times": int(X.shape[2]),
        "tensor_kind": "tensor3d",
        "target_label_ratio": ratio,
        "unsupervised_target": ratio <= 0.0,
    }
    write_json(work_dir / "source_manifest.json", source_manifest)
    write_json(work_dir / "target_manifest.json", target_manifest)
    combined = {
        "kind": "domain_split",
        "source_manifest": str(work_dir / "source_manifest.json"),
        "target_manifest": str(work_dir / "target_manifest.json"),
        "n_source": int(X_source.shape[0]),
        "n_target": int(X_target.shape[0]),
        "used_manifest_subject_ids": used_manifest_subject_ids,
    }
    _save_manifest(work_dir, combined)
    split_note = "manifest subject_ids" if used_manifest_subject_ids else "legacy trial-index split (no subject_ids upstream)"
    return {
        "ok": True,
        "summary": f"Domain split: source={X_source.shape[0]} target={X_target.shape[0]} (subject {target_sid}, {split_note})",
        "n_subjects": n_subjects,
        "used_manifest_subject_ids": used_manifest_subject_ids,
    }


def step_transfer_learning_build_spec(
    work_dir: Path,
    n_channels: int,
    n_times: int,
    n_classes: int = 2,
    alignment: str = "dann",
    backbone: str = "eegnet",
    dropout: float = 0.5,
) -> dict:
    import torch

    spec = {
        "model": "transfer_learning",
        "alignment": str(alignment).lower(),
        "backbone": str(backbone).lower(),
        "dropout": float(dropout),
        "n_channels": int(n_channels),
        "n_times": int(n_times),
        "n_classes": int(n_classes),
        "trained": False,
    }
    model = build_domain_adaptation_model(spec)
    spec_path = work_dir / "model_spec.json"
    write_json(spec_path, spec)
    model_path = work_dir / "model_untrained.pt"
    torch.save({"state_dict": model.state_dict(), "spec": spec}, model_path)
    manifest = {
        "kind": "model",
        "trained": False,
        "model_spec": str(spec_path),
        "model": str(model_path),
        "framework": "pytorch",
        "domain_adaptation": True,
        "alignment": spec["alignment"],
    }
    _save_manifest(work_dir, manifest)
    return {
        "ok": True,
        "summary": f"Transfer Learning {alignment} + {backbone}",
        "model_spec_path": str(spec_path),
    }


def step_transfer_learning_fit(
    work_dir: Path,
    model_upstream: Path,
    source_upstream: Path,
    target_upstream: Path,
    label_upstream: Path | None,
    batch_size: int,
    max_epochs: int,
    learning_rate: float,
    val_fraction: float = 0.15,
    optimizer: str = "adam",
    domain_loss_weight: float = 0.5,
) -> dict:
    import torch
    import torch.nn as nn
    from torch.utils.data import DataLoader, TensorDataset

    man_m = _load_manifest(model_upstream)
    man_src = _load_manifest(source_upstream)
    man_tgt = _load_manifest(target_upstream)

    Xs = np.load(man_src.get("X_train", man_src["X"]))
    ys = np.load(man_src.get("y_train", man_src["y"]))
    Xt = np.load(man_tgt["X"])
    if Xt.ndim != 3 or Xs.ndim != 3:
        raise ValueError("Transfer Learning Fit expects 3D source/target tensors")

    spec_path = Path(man_m.get("model_spec") or work_dir / "model_spec.json")
    spec = json.loads(spec_path.read_text(encoding="utf-8")) if spec_path.exists() else {}
    spec["n_channels"] = int(spec.get("n_channels", Xs.shape[1]))
    spec["n_times"] = int(spec.get("n_times", Xs.shape[2]))
    n_classes = int(spec.get("n_classes", len(np.unique(ys[ys >= 0]))))
    spec["n_classes"] = max(2, n_classes)
    alignment = str(spec.get("alignment", "dann")).lower()

    device = da_pick_device()
    model = build_domain_adaptation_model(spec).to(device)
    if Path(man_m.get("model", "")).exists():
        ckpt = torch.load(man_m["model"], map_location=device, weights_only=False)
        if "state_dict" in ckpt:
            model.load_state_dict(ckpt["state_dict"], strict=False)

    Xs_t = torch.tensor(Xs, dtype=torch.float32)
    ys_t = torch.tensor(ys, dtype=torch.long)
    Xt_t = torch.tensor(Xt, dtype=torch.float32)
    valid = ys_t >= 0
    if valid.sum() < 2:
        raise ValueError("Source domain needs labeled trials for task loss")
    Xs_t, ys_t = Xs_t[valid], ys_t[valid]

    opt_name = str(optimizer).strip().lower()
    opt = (
        torch.optim.AdamW(model.parameters(), lr=learning_rate, weight_decay=0.01)
        if opt_name in ("adamw", "adam_w")
        else torch.optim.Adam(model.parameters(), lr=learning_rate)
    )
    clf_loss_fn = nn.CrossEntropyLoss()
    domain_loss_fn = nn.CrossEntropyLoss()
    stop_file = work_dir / "stop.flag"
    history_path = work_dir / "history.json"
    history = {
        "epochs": [],
        "train_loss": [],
        "val_loss": [],
        "train_acc": [],
        "val_acc": [],
        "train_domain_loss": [],
        "stopped": False,
        "device": str(device),
        "domain_adaptation": True,
    }

    n = Xs_t.shape[0]
    n_val = max(1, int(n * val_fraction)) if n > 4 else 1
    perm = torch.randperm(n)
    val_idx = perm[:n_val]
    train_idx = perm[n_val:]
    if train_idx.numel() == 0:
        train_idx = perm[n_val:]

    src_loader = DataLoader(
        TensorDataset(Xs_t[train_idx], ys_t[train_idx]),
        batch_size=min(batch_size, max(1, train_idx.numel())),
        shuffle=True,
    )

    for epoch in range(1, max_epochs + 1):
        if stop_file.exists():
            history["stopped"] = True
            write_json(history_path, history)
            break
        model.train()
        p = float(epoch) / float(max_epochs)
        alpha = 2.0 / (1.0 + math.exp(-10 * p)) - 1.0
        run_loss, dom_loss_acc, n_seen = 0.0, 0.0, 0
        for xb, yb in src_loader:
            xb, yb = xb.to(device), yb.to(device)
            bs = xb.size(0)
            xt_batch = Xt_t[torch.randint(0, Xt_t.size(0), (bs,), device=device)]
            opt.zero_grad()
            cls_s, dom_s, feat_s = model(xb, alpha=alpha)
            cls_t, dom_t, feat_t = model(xt_batch, alpha=alpha)
            loss_cls = clf_loss_fn(cls_s, yb)
            loss_dom = domain_loss_fn(
                torch.cat([dom_s, dom_t], dim=0),
                torch.cat([torch.zeros(bs, dtype=torch.long, device=device), torch.ones(bs, dtype=torch.long, device=device)]),
            )
            extra = torch.tensor(0.0, device=device)
            if alignment == "coral":
                extra = coral_loss(feat_s, feat_t)
            elif alignment == "procrustes":
                ft_np = feat_t.detach().cpu().numpy()
                fs_np = feat_s.detach().cpu().numpy()
                ft_aligned = procrustes_align_numpy(fs_np, ft_np)
                extra = torch.tensor(
                    np.mean((feat_t.detach().cpu().numpy() - ft_aligned) ** 2),
                    device=device,
                    dtype=torch.float32,
                )
            loss = loss_cls + float(domain_loss_weight) * loss_dom + 0.1 * extra
            loss.backward()
            opt.step()
            run_loss += loss_cls.item() * bs
            dom_loss_acc += loss_dom.item() * bs
            n_seen += bs
        tr_loss = run_loss / max(n_seen, 1)
        tr_dom = dom_loss_acc / max(n_seen, 1)
        history["epochs"].append(epoch)
        history["train_loss"].append(tr_loss)
        history["val_loss"].append(tr_loss)
        history["train_domain_loss"].append(tr_dom)
        write_json(history_path, history)

    model_path = work_dir / "model_trained.pt"
    spec["trained"] = True
    torch.save({"state_dict": model.state_dict(), "spec": spec}, model_path)
    write_json(spec_path, spec)
    manifest = {
        "kind": "model",
        "trained": True,
        "model": str(model_path),
        "model_spec": str(spec_path),
        "history": str(history_path),
        "framework": "pytorch",
        "domain_adaptation": True,
    }
    _save_manifest(work_dir, manifest)
    return {
        "ok": True,
        "summary": f"Transfer Learning ({alignment}) {len(history['epochs'])} epochs on {device}",
        "history_path": str(history_path),
        "manifest": str(work_dir / "artifact_manifest.json"),
    }


def step_generative_build_spec(
    work_dir: Path,
    n_channels: int,
    n_times: int,
    algorithm: str = "wgan_gp",
    backbone: str = "cnn",
    latent_dim: int = 64,
    conditioning: bool = False,
    n_classes: int = 2,
) -> dict:
    import torch

    spec = {
        "model": "generative",
        "algorithm": str(algorithm).lower(),
        "backbone": str(backbone).lower(),
        "latent_dim": int(latent_dim),
        "conditioning": bool(conditioning),
        "n_channels": int(n_channels),
        "n_times": int(n_times),
        "n_classes": int(n_classes),
        "trained": False,
    }
    gen, disc = build_generative_models(spec)
    spec_path = work_dir / "model_spec.json"
    write_json(spec_path, spec)
    ckpt: dict = {"spec": spec, "generator": gen.state_dict()}
    if disc is not None:
        ckpt["discriminator"] = disc.state_dict()
    model_path = work_dir / "model_untrained.pt"
    torch.save(ckpt, model_path)
    manifest = {
        "kind": "model",
        "role": "generator",
        "trained": False,
        "model_spec": str(spec_path),
        "model": str(model_path),
        "framework": "pytorch",
        "generative": True,
    }
    _save_manifest(work_dir, manifest)
    return {
        "ok": True,
        "summary": f"Generative {algorithm} ({backbone}) latent={latent_dim}",
        "model_spec_path": str(spec_path),
    }


def step_adversarial_fit(
    work_dir: Path,
    model_upstream: Path,
    data_upstream: Path,
    batch_size: int,
    max_epochs: int,
    learning_rate: float,
    n_critic: int = 5,
    gradient_penalty_weight: float = 10.0,
    val_fraction: float = 0.1,
) -> dict:
    import torch
    import torch.nn.functional as F
    from torch.utils.data import DataLoader, TensorDataset

    man_m = _load_manifest(model_upstream)
    man_x = _load_manifest(data_upstream)
    X = _load_X_tensor(man_x, 0)
    if X.ndim != 3:
        raise ValueError("Adversarial Fit expects 3D EEG tensor")
    y = None
    if "y_train" in man_x or "y" in man_x:
        y = np.load(man_x.get("y_train", man_x["y"])).astype(np.int64)
        if y.shape[0] != X.shape[0]:
            y = None

    spec_path = Path(man_m.get("model_spec") or work_dir / "model_spec.json")
    spec = json.loads(spec_path.read_text(encoding="utf-8")) if spec_path.exists() else {}
    spec["n_channels"] = int(spec.get("n_channels", X.shape[1]))
    spec["n_times"] = int(spec.get("n_times", X.shape[2]))
    algo = str(spec.get("algorithm", "wgan_gp")).lower()

    device = gen_pick_device()
    gen, disc = build_generative_models(spec)
    ckpt_path = Path(man_m.get("model", ""))
    if ckpt_path.exists():
        ckpt = torch.load(ckpt_path, map_location=device, weights_only=False)
        if "generator" in ckpt:
            gen.load_state_dict(ckpt["generator"], strict=False)
        elif "state_dict" in ckpt:
            gen.load_state_dict(ckpt["state_dict"], strict=False)
        if disc is not None and "discriminator" in ckpt:
            disc.load_state_dict(ckpt["discriminator"], strict=False)

    gen = gen.to(device)
    if disc is not None:
        disc = disc.to(device)

    X_t = torch.tensor(X, dtype=torch.float32)
    dataset = TensorDataset(X_t)
    loader = DataLoader(dataset, batch_size=min(batch_size, max(1, X.shape[0] // 2)), shuffle=True)

    opt_g = torch.optim.Adam(gen.parameters(), lr=learning_rate, betas=(0.5, 0.999))
    opt_d = torch.optim.Adam(disc.parameters(), lr=learning_rate, betas=(0.5, 0.999)) if disc is not None else None

    history = {"epochs": [], "g_loss": [], "d_loss": [], "device": str(device), "generative": True}
    history_path = work_dir / "history.json"
    stop_file = work_dir / "stop.flag"

    for epoch in range(1, max_epochs + 1):
        if stop_file.exists():
            history["stopped"] = True
            break
        g_losses, d_losses = [], []

        if algo == "diffusion" or disc is None:
            gen.train()
            for (xb,) in loader:
                xb = xb.to(device)
                opt_g.zero_grad()
                loss = gen(xb) if isinstance(gen, EegDiffusionModel) else torch.tensor(0.0)
                if not isinstance(gen, EegDiffusionModel):
                    z = torch.randn(xb.size(0), int(spec.get("latent_dim", 64)), device=device)
                    fake = gen(z)
                    loss = F.mse_loss(fake, xb)
                loss.backward()
                opt_g.step()
                g_losses.append(float(loss.item()))
            history["epochs"].append(epoch)
            history["g_loss"].append(float(np.mean(g_losses)) if g_losses else 0.0)
            history["d_loss"].append(0.0)
            write_json(history_path, history)
            continue

        for (real,) in loader:
            real = real.to(device)
            bs = real.size(0)
            # Train critic
            for _ in range(max(1, n_critic)):
                z = torch.randn(bs, int(spec.get("latent_dim", 64)), device=device)
                fake = gen(z).detach()
                opt_d.zero_grad()
                d_real = disc(real).mean()
                d_fake = disc(fake).mean()
                gp = gradient_penalty(disc, real, fake, device)
                d_loss = d_fake - d_real + float(gradient_penalty_weight) * gp
                d_loss.backward()
                opt_d.step()
                d_losses.append(float(d_loss.item()))
            z = torch.randn(bs, int(spec.get("latent_dim", 64)), device=device)
            opt_g.zero_grad()
            g_loss = -disc(gen(z)).mean()
            g_loss.backward()
            opt_g.step()
            g_losses.append(float(g_loss.item()))

        history["epochs"].append(epoch)
        history["g_loss"].append(float(np.mean(g_losses)) if g_losses else 0.0)
        history["d_loss"].append(float(np.mean(d_losses)) if d_losses else 0.0)
        write_json(history_path, history)

    model_path = work_dir / "model_trained.pt"
    spec["trained"] = True
    save_ckpt = {"spec": spec, "generator": gen.state_dict()}
    if disc is not None:
        save_ckpt["discriminator"] = disc.state_dict()
    torch.save(save_ckpt, model_path)
    write_json(spec_path, spec)
    manifest = {
        "kind": "model",
        "role": "generator",
        "trained": True,
        "model": str(model_path),
        "model_spec": str(spec_path),
        "history": str(history_path),
        "framework": "pytorch",
        "generative": True,
    }
    _save_manifest(work_dir, manifest)
    return {
        "ok": True,
        "summary": f"Adversarial Fit ({algo}) {len(history['epochs'])} epochs",
        "history_path": str(history_path),
    }


def step_synthetic_inject(
    work_dir: Path,
    model_upstream: Path,
    data_upstream: Path | None,
    target_trial_count: int = 1000,
    synthetic_to_real_ratio: float = 3.0,
    class_balancing: bool = False,
) -> dict:
    import torch

    man_m = _load_manifest(model_upstream)
    spec_path = Path(man_m.get("model_spec", work_dir / "model_spec.json"))
    spec = json.loads(spec_path.read_text(encoding="utf-8"))
    device = gen_pick_device()
    gen, _ = build_generative_models(spec)
    ckpt = torch.load(man_m["model"], map_location=device, weights_only=False)
    gen.load_state_dict(ckpt.get("generator", ckpt.get("state_dict", {})), strict=False)
    gen = gen.to(device).eval()

    X_real = None
    y_real = None
    if data_upstream and data_upstream.exists():
        man_x = _load_manifest(data_upstream)
        X_real = _load_X_tensor(man_x, 0)
        if "y_train" in man_x or "y" in man_x:
            y_real = np.load(man_x.get("y_train", man_x["y"])).astype(np.int64)

    n_synth = max(1, int(target_trial_count))
    labels_synth = None
    if class_balancing and y_real is not None and y_real.size > 0:
        classes = np.unique(y_real[y_real >= 0])
        labels_synth = np.random.choice(classes, size=n_synth)
    elif y_real is not None:
        labels_synth = np.random.choice(y_real, size=n_synth)

    X_synth = sample_generator(gen, n_synth, spec, device, labels_synth)

    if X_real is not None and X_real.ndim == 3:
        ratio = float(max(0.0, synthetic_to_real_ratio))
        n_keep_real = max(1, int(round(X_real.shape[0] / (1.0 + ratio)))) if ratio > 0 else X_real.shape[0]
        idx = np.random.choice(X_real.shape[0], size=min(n_keep_real, X_real.shape[0]), replace=False)
        Xr = X_real[idx]
        yr = y_real[idx] if y_real is not None else np.zeros(Xr.shape[0], dtype=np.int64)
        X_aug = np.concatenate([Xr, X_synth], axis=0)
        y_aug = np.concatenate([yr, labels_synth if labels_synth is not None else np.zeros(n_synth, dtype=np.int64)])
    else:
        X_aug = X_synth
        y_aug = labels_synth if labels_synth is not None else np.zeros(n_synth, dtype=np.int64)

    paths = {
        "X_synthetic": work_dir / "X_synthetic.npy",
        "y_synthetic": work_dir / "y_synthetic.npy",
        "X_augmented": work_dir / "X_augmented.npy",
        "y_augmented": work_dir / "y_augmented.npy",
    }
    np.save(paths["X_synthetic"], X_synth.astype(np.float32))
    np.save(paths["y_synthetic"], y_aug[-n_synth:] if y_aug.shape[0] >= n_synth else y_aug)
    np.save(paths["X_augmented"], X_aug.astype(np.float32))
    np.save(paths["y_augmented"], y_aug)

    synth_manifest = {
        "kind": "domain_synthetic",
        "role": "synthetic",
        "X": str(paths["X_synthetic"]),
        "y": str(paths["y_synthetic"]),
        "X_train": str(paths["X_synthetic"]),
        "y_train": str(paths["y_synthetic"]),
        "n_samples": int(X_synth.shape[0]),
        "n_channels": int(X_synth.shape[1]),
        "n_times": int(X_synth.shape[2]),
        "tensor_kind": "tensor3d",
    }
    aug_manifest = {
        "kind": "domain_augmented",
        "role": "augmented",
        "X": str(paths["X_augmented"]),
        "y": str(paths["y_augmented"]),
        "X_train": str(paths["X_augmented"]),
        "y_train": str(paths["y_augmented"]),
        "n_samples": int(X_aug.shape[0]),
        "n_channels": int(X_aug.shape[1]),
        "n_times": int(X_aug.shape[2]),
        "tensor_kind": "tensor3d",
    }
    write_json(work_dir / "synthetic_manifest.json", synth_manifest)
    write_json(work_dir / "augmented_manifest.json", aug_manifest)
    combined = {
        "kind": "synthetic_inject",
        "synthetic_manifest": str(work_dir / "synthetic_manifest.json"),
        "augmented_manifest": str(work_dir / "augmented_manifest.json"),
        "n_synthetic": int(X_synth.shape[0]),
        "n_augmented": int(X_aug.shape[0]),
    }
    _save_manifest(work_dir, combined)
    return {
        "ok": True,
        "summary": f"Synthetic inject: {X_synth.shape[0]} fake + {X_aug.shape[0]} augmented trials",
        "n_samples": int(X_aug.shape[0]),
    }


def step_autoencoder_build_spec(
    work_dir: Path,
    n_channels: int,
    n_times: int,
    backbone: str = "cnn",
    latent_dim: int = 8,
    denoising: bool = False,
    dropout: float = 0.25,
) -> dict:
    import torch

    model = build_autoencoder(n_channels, n_times, latent_dim, backbone=backbone, dropout=dropout)
    spec = {
        "model": "autoencoder",
        "backbone": str(backbone),
        "latent_dim": int(latent_dim),
        "denoising": bool(denoising),
        "dropout": float(dropout),
        "n_channels": int(n_channels),
        "n_times": int(n_times),
        "trained": False,
    }
    spec_path = work_dir / "model_spec.json"
    write_json(spec_path, spec)
    model_path = work_dir / "model_untrained.pt"
    torch.save({"state_dict": model.state_dict(), "spec": spec}, model_path)
    manifest = {
        "kind": "model",
        "trained": False,
        "model_spec": str(spec_path),
        "model": str(model_path),
        "framework": "pytorch",
        "unsupervised": True,
    }
    _save_manifest(work_dir, manifest)
    return {
        "ok": True,
        "summary": f"Autoencoder {backbone} latent={latent_dim}" + (" denoising" if denoising else ""),
        "model_spec_path": str(spec_path),
    }


def step_autoencoder_fit(
    work_dir: Path,
    model_upstream: Path,
    data_upstream: Path,
    batch_size: int,
    max_epochs: int,
    learning_rate: float,
    val_fraction: float = 0.15,
    optimizer: str = "adam",
) -> dict:
    import torch
    import torch.nn as nn
    from torch.utils.data import DataLoader, TensorDataset

    man_m = _load_manifest(model_upstream)
    man_x = _load_manifest(data_upstream)
    X = _load_X_tensor(man_x, 0)
    if X.ndim != 3:
        raise ValueError(f"Autoencoder Fit expects 3D tensor (epochs x channels x time), got {X.shape}")

    spec_path = Path(man_m.get("model_spec") or work_dir / "model_spec.json")
    spec = json.loads(spec_path.read_text(encoding="utf-8")) if spec_path.exists() else {}
    spec["n_channels"] = int(spec.get("n_channels", X.shape[1]))
    spec["n_times"] = int(spec.get("n_times", X.shape[2]))
    denoising = bool(spec.get("denoising", False))

    device = ae_pick_device()
    model = build_model_from_spec(spec).to(device)
    if Path(man_m.get("model", "")).exists():
        ckpt = torch.load(man_m["model"], map_location=device, weights_only=False)
        if "state_dict" in ckpt:
            model.load_state_dict(ckpt["state_dict"])

    X_t = torch.tensor(X, dtype=torch.float32)
    n = X_t.shape[0]
    n_val = max(1, int(n * val_fraction)) if n > 4 else 1
    perm = torch.randperm(n)
    val_idx = perm[:n_val]
    train_idx = perm[n_val:]
    if train_idx.numel() == 0:
        train_idx = perm[n_val:]

    train_loader = DataLoader(
        TensorDataset(X_t[train_idx]),
        batch_size=min(batch_size, max(1, train_idx.numel())),
        shuffle=True,
    )
    val_X = X_t[val_idx] if val_idx.numel() > 0 else X_t[:0]

    opt_name = str(optimizer).strip().lower()
    opt = (
        torch.optim.AdamW(model.parameters(), lr=learning_rate, weight_decay=0.01)
        if opt_name in ("adamw", "adam_w")
        else torch.optim.Adam(model.parameters(), lr=learning_rate)
    )
    criterion = nn.MSELoss()
    stop_file = work_dir / "stop.flag"
    history_path = work_dir / "history.json"
    history = {
        "epochs": [],
        "train_loss": [],
        "val_loss": [],
        "train_mse": [],
        "val_mse": [],
        "unsupervised": True,
        "stopped": False,
        "device": str(device),
    }

    def _mse_eval(xb: torch.Tensor) -> float:
        model.eval()
        total, count = 0.0, 0
        with torch.no_grad():
            for i in range(0, xb.shape[0], batch_size):
                batch = xb[i : i + batch_size].to(device)
                recon = model(batch)
                total += criterion(recon, batch).item() * batch.size(0)
                count += batch.size(0)
        return total / max(count, 1)

    for epoch in range(1, max_epochs + 1):
        if stop_file.exists():
            history["stopped"] = True
            write_json(history_path, history)
            break
        model.train()
        run_loss, n_seen = 0.0, 0
        for (xb,) in train_loader:
            xb = xb.to(device)
            target = xb
            inp = add_denoising_noise(xb) if denoising else xb
            opt.zero_grad()
            recon = model(inp)
            loss = criterion(recon, target)
            loss.backward()
            opt.step()
            run_loss += loss.item() * xb.size(0)
            n_seen += xb.size(0)
        tr_loss = run_loss / max(n_seen, 1)
        va_loss = _mse_eval(val_X) if val_X.shape[0] > 0 else tr_loss
        history["epochs"].append(epoch)
        history["train_loss"].append(tr_loss)
        history["val_loss"].append(va_loss)
        history["train_mse"].append(tr_loss)
        history["val_mse"].append(va_loss)
        write_json(history_path, history)

    model_path = work_dir / "model_trained.pt"
    spec["trained"] = True
    torch.save({"state_dict": model.state_dict(), "spec": spec}, model_path)
    write_json(spec_path, spec)
    manifest = {
        "kind": "model",
        "trained": True,
        "model": str(model_path),
        "model_spec": str(spec_path),
        "history": str(history_path),
        "framework": "pytorch",
        "unsupervised": True,
        "n_samples": int(X.shape[0]),
    }
    _save_manifest(work_dir, manifest)
    return {
        "ok": True,
        "summary": f"Autoencoder trained {len(history['epochs'])} epochs (MSE) on {device}",
        "history_path": str(history_path),
        "manifest": str(work_dir / "artifact_manifest.json"),
    }


def step_autoencoder_predict(work_dir: Path, model_upstream: Path, data_upstream: Path, data_port: int) -> dict:
    import torch

    man_m = _load_manifest(model_upstream)
    man_x = _load_manifest(data_upstream)
    X = _load_X_tensor(man_x, data_port)
    if X.ndim != 3:
        raise ValueError(f"Autoencoder Predict expects 3D tensor, got {X.shape}")

    ckpt = torch.load(man_m["model"], map_location="cpu", weights_only=False)
    spec = ckpt.get("spec", {})
    model = build_model_from_spec(spec)
    model.load_state_dict(ckpt["state_dict"])
    device = ae_pick_device()
    model = model.to(device).eval()

    with torch.no_grad():
        xt = torch.tensor(X, dtype=torch.float32, device=device)
        X_recon = model(xt).cpu().numpy()
        latent = model.encode(xt).cpu().numpy()

    orig_path = work_dir / "X_original.npy"
    recon_path = work_dir / "X_recon.npy"
    latent_path = work_dir / "latent.npy"
    np.save(orig_path, X.astype(np.float32))
    np.save(recon_path, X_recon.astype(np.float32))
    np.save(latent_path, latent.astype(np.float32))

    ch_names = man_x.get("ch_names", [])
    manifest = {
        "kind": "tensor_reconstruction",
        "X_original": str(orig_path),
        "X_recon": str(recon_path),
        "latent": str(latent_path),
        "n_samples": int(X.shape[0]),
        "n_channels": int(X.shape[1]),
        "n_times": int(X.shape[2]),
        "ch_names": ch_names,
        "sfreq": float(man_x.get("sfreq", 256.0)),
        "role": "reconstruction",
    }
    _save_manifest(work_dir, manifest)
    return {
        "ok": True,
        "summary": f"Reconstructed {X.shape[0]} trials",
        "n_samples": int(X.shape[0]),
    }


def step_gnn_fit(
    work_dir: Path,
    model_upstream: Path,
    data_upstream: Path,
    target_upstream: Path,
    graph_upstream: Path,
    data_port: int,
    target_port: int,
    batch_size: int,
    max_epochs: int,
    learning_rate: float,
    val_fraction: float = 0.15,
    optimizer: str = "adam",
) -> dict:
    import torch
    import torch.nn as nn

    build_gnn_model, HAS_PYG = _lazy_import_gnn()
    if not HAS_PYG:
        raise RuntimeError("torch_geometric is required for GNN training. pip install torch_geometric")
    from torch_geometric.loader import DataLoader as PyGDataLoader

    man_m = _load_manifest(model_upstream)
    man_x = _load_manifest(data_upstream)
    man_y = _load_manifest(target_upstream)
    man_g = _load_manifest(graph_upstream)
    X, y = _load_split_xy(man_x, man_y, data_port, target_port)
    if X.ndim != 3:
        raise ValueError(f"GNN Fit expects 3D tensor (trials x channels x time), got {X.shape}")

    spec_path = Path(man_m.get("model_spec") or work_dir / "model_spec.json")
    spec = json.loads(spec_path.read_text(encoding="utf-8")) if spec_path.exists() else {}
    if not spec and Path(man_m.get("model", "")).exists():
        ckpt = torch.load(man_m["model"], map_location="cpu", weights_only=False)
        spec = ckpt.get("spec", {})

    edge_index = torch.tensor(np.load(man_g["edge_index"]), dtype=torch.long)
    edge_weight_path = man_g.get("edge_weight")
    edge_weight = None
    if edge_weight_path and Path(edge_weight_path).exists():
        edge_weight = torch.tensor(np.load(edge_weight_path), dtype=torch.float32)

    n_feat = int(X.shape[2])
    spec["n_features"] = n_feat
    spec["in_channels"] = n_feat
    spec["n_channels"] = int(X.shape[1])
    n_classes = int(spec.get("n_classes", len(np.unique(y))))

    device = pick_device()
    model = build_gnn_model(spec, edge_index=edge_index).to(device)
    if Path(man_m.get("model", "")).exists():
        ckpt = torch.load(man_m["model"], map_location=device, weights_only=False)
        if "state_dict" in ckpt:
            model.load_state_dict(ckpt["state_dict"], strict=False)

    graphs = []
    for i in range(X.shape[0]):
        xt = torch.tensor(X[i], dtype=torch.float32)
        if xt.dim() == 2 and xt.shape[0] != edge_index.max().item() + 1:
            xt = xt.T
        from gnn_torch import trial_to_data

        graphs.append(trial_to_data(xt, edge_index, edge_weight, int(y[i])))

    n = len(graphs)
    n_val = max(1, int(n * val_fraction)) if n > 4 else 1
    perm = torch.randperm(n).tolist()
    val_idx = set(perm[:n_val])
    train_graphs = [graphs[i] for i in range(n) if i not in val_idx]
    val_graphs = [graphs[i] for i in val_idx] if val_idx else []

    train_loader = PyGDataLoader(train_graphs, batch_size=min(batch_size, max(1, len(train_graphs))), shuffle=True)
    val_loader = (
        PyGDataLoader(val_graphs, batch_size=min(batch_size, max(1, len(val_graphs))), shuffle=False)
        if val_graphs
        else None
    )

    opt_name = str(optimizer).strip().lower()
    if opt_name in ("adamw", "adam_w"):
        opt = torch.optim.AdamW(model.parameters(), lr=learning_rate, weight_decay=0.01)
    else:
        opt = torch.optim.Adam(model.parameters(), lr=learning_rate)
    criterion = nn.CrossEntropyLoss()
    stop_file = work_dir / "stop.flag"
    history_path = work_dir / "history.json"
    history = {"epochs": [], "train_loss": [], "val_loss": [], "train_acc": [], "val_acc": [], "stopped": False, "device": str(device)}

    def _run_epoch(loader, train: bool):
        model.train(train)
        total, correct, count = 0.0, 0, 0
        for batch in loader:
            batch = batch.to(device)
            if train:
                opt.zero_grad()
            logits = model(batch)
            loss = criterion(logits, batch.y)
            if train:
                loss.backward()
                opt.step()
            total += loss.item() * batch.num_graphs
            pred = logits.argmax(dim=1)
            correct += int((pred == batch.y).sum().item())
            count += batch.num_graphs
        return total / max(count, 1), correct / max(count, 1)

    for epoch in range(1, max_epochs + 1):
        if stop_file.exists():
            history["stopped"] = True
            write_json(history_path, history)
            break
        tr_loss, tr_acc = _run_epoch(train_loader, True)
        if val_loader:
            va_loss, va_acc = _run_epoch(val_loader, False)
        else:
            va_loss, va_acc = tr_loss, tr_acc
        history["epochs"].append(epoch)
        history["train_loss"].append(tr_loss)
        history["val_loss"].append(va_loss)
        history["train_acc"].append(tr_acc)
        history["val_acc"].append(va_acc)
        write_json(history_path, history)

    model_path = work_dir / "model_trained.pt"
    spec["trained"] = True
    torch.save({"state_dict": model.state_dict(), "spec": spec}, model_path)
    write_json(spec_path, spec)
    manifest = {
        "kind": "model",
        "trained": True,
        "model": str(model_path),
        "model_spec": str(spec_path),
        "history": str(history_path),
        "framework": "pytorch",
        "backend": "pyg",
        "graph_manifest": str(graph_upstream),
        "n_samples": int(X.shape[0]),
    }
    _save_manifest(work_dir, manifest)
    return {
        "ok": True,
        "summary": f"GNN trained {len(history['epochs'])} epochs on {device}",
        "history_path": str(history_path),
        "manifest": str(work_dir / "artifact_manifest.json"),
    }


def step_neural_net_fit(
    work_dir: Path,
    model_upstream: Path,
    data_upstream: Path,
    target_upstream: Path,
    data_port: int,
    target_port: int,
    batch_size: int,
    max_epochs: int,
    learning_rate: float,
    val_fraction: float = 0.15,
    optimizer: str = "adam",
    lr_scheduler: str = "fixed",
    graph_upstream: Path | None = None,
) -> dict:
    import torch
    import torch.nn as nn
    from torch.utils.data import DataLoader, TensorDataset
    from eeg_transformer_torch import cosine_warmup_lr_lambda

    man_m = _load_manifest(model_upstream)
    man_x = _load_manifest(data_upstream)
    spec_path = Path(man_m.get("model_spec") or work_dir / "model_spec.json")
    if spec_path.exists():
        spec = json.loads(spec_path.read_text(encoding="utf-8"))
    else:
        ckpt = torch.load(Path(man_m["model"]), map_location="cpu", weights_only=False)
        spec = ckpt.get("spec", {})

    model_type = str(spec.get("model", "eegnet")).lower()
    if model_type == "autoencoder":
        return step_autoencoder_fit(
            work_dir,
            model_upstream,
            data_upstream,
            batch_size,
            max_epochs,
            learning_rate,
            val_fraction,
            optimizer,
        )

    if model_type == "snn":
        if target_upstream is None:
            raise ValueError("SNN Fit requires TARGET IN (labels from Train/Test Split)")
        return step_snn_fit(
            work_dir,
            model_upstream,
            data_upstream,
            target_upstream,
            data_port,
            target_port,
            batch_size,
            max_epochs,
            learning_rate,
            val_fraction,
            optimizer,
        )

    man_y = _load_manifest(target_upstream)
    X, y = _load_split_xy(man_x, man_y, data_port, target_port)
    if X.ndim not in (3, 4):
        raise ValueError(f"Neural Net Fit expects 3D/4D tensor, got shape {X.shape}")

    if model_type == "gnn":
        if graph_upstream is None:
            raise ValueError("GNN Fit requires GRAPH IN (wire Graph Adjacency Builder)")
        return step_gnn_fit(
            work_dir, model_upstream, data_upstream, target_upstream, graph_upstream,
            data_port, target_port, batch_size, max_epochs, learning_rate, val_fraction, optimizer,
        )
    n_ch = int(spec.get("n_channels", X.shape[1]))
    n_classes = int(spec.get("n_classes", len(np.unique(y))))
    if model_type == "eeg_transformer":
        if X.ndim == 3:
            patch_len = int(spec.get("patch_len", 32))
            n_p = X.shape[2] // patch_len
            X = X[..., : n_p * patch_len].reshape(X.shape[0], n_ch, n_p, patch_len)
        spec["n_patches"] = int(spec.get("n_patches", X.shape[2]))
        spec["patch_len"] = int(spec.get("patch_len", X.shape[3]))
    else:
        if X.ndim == 4:
            raise ValueError("EEGNet expects 3D tensor; use Tokens tensorizer only with EEG-Transformer.")
        spec["n_times"] = int(spec.get("n_times", X.shape[2]))

    device = pick_device()
    model = build_model_from_spec(spec).to(device)
    if Path(man_m.get("model", "")).exists():
        ckpt = torch.load(man_m["model"], map_location=device, weights_only=False)
        if "state_dict" in ckpt:
            model.load_state_dict(ckpt["state_dict"])

    X_t = torch.tensor(X, dtype=torch.float32)
    y_t = torch.tensor(y, dtype=torch.long)
    n = X_t.shape[0]
    n_val = max(1, int(n * val_fraction)) if n > 4 else 1
    perm = torch.randperm(n)
    val_idx = perm[:n_val]
    train_idx = perm[n_val:]
    if train_idx.numel() == 0:
        train_idx = perm[n_val:]
        val_idx = perm[:0]

    X_train, y_train = X_t[train_idx], y_t[train_idx]
    X_val, y_val = X_t[val_idx], y_t[val_idx]

    train_loader = DataLoader(
        TensorDataset(X_train, y_train),
        batch_size=min(batch_size, max(1, X_train.shape[0])),
        shuffle=True,
    )
    val_loader = DataLoader(
        TensorDataset(X_val, y_val),
        batch_size=min(batch_size, max(1, X_val.shape[0])),
        shuffle=False,
    ) if X_val.shape[0] > 0 else None

    opt_name = str(optimizer).strip().lower()
    sched_name = str(lr_scheduler).strip().lower()
    if opt_name in ("adamw", "adam_w"):
        opt = torch.optim.AdamW(model.parameters(), lr=learning_rate, weight_decay=0.01)
    else:
        opt = torch.optim.Adam(model.parameters(), lr=learning_rate)
    scheduler = None
    if sched_name in ("warmup_cosine", "warmup+cosine", "cosine"):
        warmup = max(5, max_epochs // 10)
        lam = cosine_warmup_lr_lambda(warmup, max_epochs, learning_rate)
        scheduler = torch.optim.lr_scheduler.LambdaLR(opt, lr_lambda=lam)
    criterion = nn.CrossEntropyLoss()
    stop_file = work_dir / "stop.flag"
    history_path = work_dir / "history.json"
    history = {
        "epochs": [],
        "train_loss": [],
        "val_loss": [],
        "train_acc": [],
        "val_acc": [],
        "stopped": False,
        "device": str(device),
    }

    def _acc(logits, labels):
        pred = logits.argmax(dim=1)
        return float((pred == labels).float().mean().item())

    def _epoch_loss(loader):
        model.eval()
        total, count = 0.0, 0
        with torch.no_grad():
            for xb, yb in loader:
                xb, yb = xb.to(device), yb.to(device)
                logits = model(xb)
                total += criterion(logits, yb).item() * xb.size(0)
                count += xb.size(0)
        return total / max(count, 1)

    for epoch in range(1, max_epochs + 1):
        if stop_file.exists():
            history["stopped"] = True
            write_json(history_path, history)
            break
        model.train()
        run_loss, run_acc, n_seen = 0.0, 0.0, 0
        for xb, yb in train_loader:
            xb, yb = xb.to(device), yb.to(device)
            opt.zero_grad()
            logits = model(xb)
            loss = criterion(logits, yb)
            loss.backward()
            opt.step()
            run_loss += loss.item() * xb.size(0)
            run_acc += _acc(logits, yb) * xb.size(0)
            n_seen += xb.size(0)
        tr_loss = run_loss / max(n_seen, 1)
        tr_acc = run_acc / max(n_seen, 1)
        if val_loader is not None:
            va_loss = _epoch_loss(val_loader)
            model.eval()
            va_acc_sum, va_n = 0.0, 0
            with torch.no_grad():
                for xb, yb in val_loader:
                    xb, yb = xb.to(device), yb.to(device)
                    logits = model(xb)
                    va_acc_sum += _acc(logits, yb) * xb.size(0)
                    va_n += xb.size(0)
            va_acc = va_acc_sum / max(va_n, 1)
        else:
            va_loss, va_acc = tr_loss, tr_acc

        history["epochs"].append(epoch)
        history["train_loss"].append(tr_loss)
        history["val_loss"].append(va_loss)
        history["train_acc"].append(tr_acc)
        history["val_acc"].append(va_acc)
        write_json(history_path, history)
        if scheduler is not None:
            scheduler.step()

    model_path = work_dir / "model_trained.pt"
    spec["trained"] = True
    torch.save({"state_dict": model.state_dict(), "spec": spec}, model_path)
    write_json(spec_path, spec)

    manifest = {
        "kind": "model",
        "trained": True,
        "model": str(model_path),
        "model_spec": str(spec_path),
        "history": str(history_path),
        "framework": "pytorch",
        "n_samples": int(X.shape[0]),
    }
    _save_manifest(work_dir, manifest)
    stopped = history.get("stopped", False)
    return {
        "ok": True,
        "summary": f"Trained {len(history['epochs'])} epochs on {device}" + (" (stopped)" if stopped else ""),
        "history_path": str(history_path),
        "manifest": str(work_dir / "artifact_manifest.json"),
    }


def step_neural_net_predict(work_dir: Path, model_upstream: Path, data_upstream: Path, data_port: int) -> dict:
    import torch

    man_m = _load_manifest(model_upstream)
    man_x = _load_manifest(data_upstream)
    keys = ["X_train", "X_test"]
    x_key = keys[min(data_port, 1)]
    X = np.load(man_x[x_key])
    if X.ndim not in (3, 4):
        raise ValueError(f"Neural Net Predict expects 3D/4D tensor, got {X.shape}")

    ckpt = torch.load(man_m["model"], map_location="cpu", weights_only=False)
    spec = ckpt.get("spec", {})
    model_type = str(spec.get("model", "eegnet")).lower()
    if model_type == "autoencoder":
        return step_autoencoder_predict(work_dir, model_upstream, data_upstream, data_port)
    if model_type == "snn":
        return step_snn_predict(work_dir, model_upstream, data_upstream, data_port)
    n_ch = int(spec.get("n_channels", X.shape[1]))
    if model_type == "eeg_transformer" and X.ndim == 3:
        patch_len = int(spec.get("patch_len", 32))
        n_p = X.shape[2] // patch_len
        X = X[..., : n_p * patch_len].reshape(X.shape[0], n_ch, n_p, patch_len)
    elif model_type != "eeg_transformer" and X.ndim == 4:
        raise ValueError("EEGNet Predict expects 3D tensor.")
    model = build_model_from_spec(spec)
    model.load_state_dict(ckpt["state_dict"])
    device = pick_device()
    model = model.to(device)
    model.eval()

    with torch.no_grad():
        xt = torch.tensor(X, dtype=torch.float32, device=device)
        logits = model(xt)
        proba = torch.softmax(logits, dim=1).cpu().numpy()
        y_pred = proba.argmax(axis=1).astype(np.int32)

    y_path = work_dir / "y_pred.npy"
    prob_path = work_dir / "y_prob.npy"
    np.save(y_path, y_pred)
    np.save(prob_path, proba)
    manifest = {
        "kind": "target_vector",
        "y": str(y_path),
        "y_prob": str(prob_path),
        "has_proba": True,
        "n_samples": int(y_pred.shape[0]),
        "role": "predictions",
        "n_classes": int(proba.shape[1]),
    }
    _save_manifest(work_dir, manifest)
    return {
        "ok": True,
        "summary": f"Predicted {len(y_pred)} labels",
        "n_samples": int(y_pred.shape[0]),
    }


def main() -> int:
    work_dir = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".")
    try:
        meta = _load_meta(work_dir)
        step = meta.get("step", "")
        params = meta.get("params") or {}
        epochs_dir = Path(meta["epochs_dir"]) if meta.get("epochs_dir") else None
        upstream = Path(meta["upstream_manifest"]) if meta.get("upstream_manifest") else None
        upstream_target = Path(meta["upstream_target_manifest"]) if meta.get("upstream_target_manifest") else None
        upstream_model = Path(meta["upstream_model_manifest"]) if meta.get("upstream_model_manifest") else None

        if step == "epochs_tensorizer":
            if epochs_dir is None:
                raise ValueError("epochs_dir required")
            c0, c1, auto, user_auto, cutoff = binary_class_params_from_dict(params)
            result = step_epochs_tensorizer(
                work_dir,
                epochs_dir,
                c0,
                c1,
                cutoff,
                auto,
                user_auto,
                str(params.get("tensor_mode", "standard")),
                float(params.get("patch_size_ms", 50.0)),
                float(params.get("patch_overlap_pct", 25.0)),
                bool(params.get("positional_encoding", True)),
            )
        elif step == "eeg_transformer_build_spec":
            n_ch = int(params.get("n_channels", 0))
            n_patches = int(params.get("n_patches", 0))
            patch_len = int(params.get("patch_len", 0))
            if n_ch <= 0 or n_patches <= 0 or patch_len <= 0:
                raise ValueError("eeg_transformer_build_spec requires n_channels, n_patches, patch_len")
            result = step_eeg_transformer_build_spec(
                work_dir,
                n_ch,
                n_patches,
                patch_len,
                int(params.get("n_classes", 2)),
                int(params.get("n_heads", 8)),
                int(params.get("n_layers", 4)),
                int(params.get("embed_dim", 64)),
                float(params.get("dropout", 0.25)),
                int(params.get("mlp_expansion", 4)),
                bool(params.get("use_positional_encoding", True)),
            )
        elif step == "gnn_build_spec":
            result = step_gnn_build_spec(
                work_dir,
                str(params.get("layer_type", "gcn")),
                int(params.get("hidden_layers", 3)),
                str(params.get("global_pool", "mean")),
                int(params.get("n_channels", 32)),
                int(params.get("n_features", 1)),
                int(params.get("n_classes", 2)),
                bool(params.get("learnable_adjacency", False)),
                int(params.get("hidden_channels", 32)),
            )
        elif step == "eegnet_build_spec":
            n_ch = int(params.get("n_channels", 0))
            n_t = int(params.get("n_times", 0))
            if n_ch <= 0 or n_t <= 0:
                raise ValueError("eegnet_build_spec requires n_channels and n_times in params")
            result = step_eegnet_build_spec(
                work_dir,
                n_ch,
                n_t,
                int(params.get("n_classes", 2)),
                int(params.get("F1", 8)),
                int(params.get("D", 2)),
                float(params.get("dropout", 0.5)),
            )
        elif step == "deepconvnet_build_spec":
            n_ch = int(params.get("n_channels", 0))
            n_t = int(params.get("n_times", 0))
            if n_ch <= 0 or n_t <= 0:
                raise ValueError("deepconvnet_build_spec requires n_channels and n_times in params")
            result = step_deepconvnet_build_spec(
                work_dir,
                n_ch,
                n_t,
                int(params.get("n_classes", 2)),
                int(params.get("temporal_kernel", 25)),
                int(params.get("first_filters", 25)),
                int(params.get("n_deep_blocks", 3)),
                str(params.get("activation", "elu")),
                str(params.get("pooling", "max")),
                float(params.get("dropout", 0.5)),
            )
        elif step == "shallowconvnet_build_spec":
            n_ch = int(params.get("n_channels", 0))
            n_t = int(params.get("n_times", 0))
            if n_ch <= 0 or n_t <= 0:
                raise ValueError("shallowconvnet_build_spec requires n_channels and n_times in params")
            result = step_shallowconvnet_build_spec(
                work_dir,
                n_ch,
                n_t,
                int(params.get("n_classes", 2)),
                int(params.get("temporal_kernel", 25)),
                int(params.get("n_filters", 40)),
                int(params.get("pool_window", 75)),
                int(params.get("pool_stride", 15)),
                float(params.get("dropout", 0.5)),
            )
        elif step == "eeg_tcnet_build_spec":
            n_ch = int(params.get("n_channels", 0))
            n_t = int(params.get("n_times", 0))
            if n_ch <= 0 or n_t <= 0:
                raise ValueError("eeg_tcnet_build_spec requires n_channels and n_times in params")
            result = step_eeg_tcnet_build_spec(
                work_dir,
                n_ch,
                n_t,
                int(params.get("n_classes", 2)),
                int(params.get("f1", 8)),
                int(params.get("tcn_kernel", 4)),
                int(params.get("n_tcn_blocks", 2)),
                int(params.get("dilation_mult", 2)),
                bool(params.get("causal", True)),
                float(params.get("dropout", 0.3)),
            )
        elif step == "tsception_build_spec":
            n_ch = int(params.get("n_channels", 0))
            n_t = int(params.get("n_times", 0))
            if n_ch <= 0 or n_t <= 0:
                raise ValueError("tsception_build_spec requires n_channels and n_times in params")
            tk_raw = params.get("temporal_kernels", [12, 25, 50])
            tk = [int(k) for k in tk_raw] if isinstance(tk_raw, list) else [12, 25, 50]
            result = step_tsception_build_spec(
                work_dir,
                n_ch,
                n_t,
                int(params.get("n_classes", 2)),
                tk,
                int(params.get("n_temporal_filters", 15)),
                int(params.get("asym_kernels", 4)),
                int(params.get("global_kernels", 4)),
                float(params.get("dropout", 0.5)),
            )
        elif step == "eeg_conformer_build_spec":
            n_ch = int(params.get("n_channels", 0))
            n_t = int(params.get("n_times", 0))
            if n_ch <= 0 or n_t <= 0:
                raise ValueError("eeg_conformer_build_spec requires n_channels and n_times in params")
            result = step_eeg_conformer_build_spec(
                work_dir,
                n_ch,
                n_t,
                int(params.get("n_classes", 2)),
                int(params.get("temporal_kernel", 25)),
                int(params.get("n_filters", 40)),
                int(params.get("embed_dim", 40)),
                int(params.get("n_heads", 10)),
                int(params.get("n_layers", 6)),
                int(params.get("pool_kernel", 75)),
                int(params.get("pool_stride", 15)),
                float(params.get("dropout", 0.5)),
            )
        elif step == "spike_encode":
            if upstream is None:
                raise ValueError("data upstream required for spike_encode")
            result = step_spike_encode(
                work_dir,
                upstream,
                str(params.get("encoding", "rate")),
                float(params.get("time_step_ms", 1.0)),
                float(params.get("firing_threshold", 0.5)),
            )
        elif step == "snn_build_spec":
            n_ch = int(params.get("n_channels", 0))
            n_t = int(params.get("n_time_steps", params.get("n_times", 0)))
            if n_ch <= 0 or n_t <= 0:
                raise ValueError("snn_build_spec requires n_channels and n_time_steps")
            result = step_snn_build_spec(
                work_dir,
                n_ch,
                n_t,
                int(params.get("n_classes", 2)),
                str(params.get("dynamics", "lif")),
                float(params.get("tau_ms", 10.0)),
                float(params.get("time_step_ms", 1.0)),
                bool(params.get("soft_reset", False)),
                float(params.get("threshold", 1.0)),
                int(params.get("n_hidden", 64)),
            )
        elif step == "domain_split":
            if upstream is None:
                raise ValueError("data upstream required for domain_split")
            label_up = Path(meta["upstream_target_manifest"]) if meta.get("upstream_target_manifest") else None
            result = step_domain_split(
                work_dir,
                upstream,
                label_upstream=label_up,
                target_subject_id=int(params.get("target_subject_id", 0)),
                target_label_ratio=float(params.get("target_label_ratio", 0.0)),
                n_subjects=int(params.get("n_subjects", 8)),
            )
        elif step == "transfer_learning_build_spec":
            n_ch = int(params.get("n_channels", 0))
            n_t = int(params.get("n_times", 0))
            if n_ch <= 0 or n_t <= 0:
                raise ValueError("transfer_learning_build_spec requires n_channels and n_times")
            result = step_transfer_learning_build_spec(
                work_dir,
                n_ch,
                n_t,
                int(params.get("n_classes", 2)),
                str(params.get("alignment", "dann")),
                str(params.get("backbone", "eegnet")),
                float(params.get("dropout", 0.5)),
            )
        elif step == "generative_build_spec":
            n_ch = int(params.get("n_channels", 0))
            n_t = int(params.get("n_times", 0))
            if n_ch <= 0 or n_t <= 0:
                raise ValueError("generative_build_spec requires n_channels and n_times")
            result = step_generative_build_spec(
                work_dir,
                n_ch,
                n_t,
                str(params.get("algorithm", "wgan_gp")),
                str(params.get("backbone", "cnn")),
                int(params.get("latent_dim", 64)),
                bool(params.get("conditioning", False)),
                int(params.get("n_classes", 2)),
            )
        elif step == "adversarial_fit":
            if upstream is None or upstream_model is None:
                raise ValueError("data and generator model upstream required for adversarial_fit")
            result = step_adversarial_fit(
                work_dir,
                upstream_model,
                upstream,
                int(params.get("batch_size", 16)),
                int(params.get("max_epochs", 100)),
                float(params.get("learning_rate", 0.0002)),
                int(params.get("n_critic", params.get("discriminator_steps", 5))),
                float(params.get("gradient_penalty_weight", 10.0)),
            )
        elif step == "synthetic_inject":
            if upstream_model is None:
                raise ValueError("generator model upstream required for synthetic_inject")
            data_up = upstream if upstream is not None and upstream.exists() else None
            result = step_synthetic_inject(
                work_dir,
                upstream_model,
                data_up,
                int(params.get("target_trial_count", 1000)),
                float(params.get("synthetic_to_real_ratio", 3.0)),
                bool(params.get("class_balancing", False)),
            )
        elif step == "autoencoder_build_spec":
            n_ch = int(params.get("n_channels", 0))
            n_t = int(params.get("n_times", 0))
            if n_ch <= 0 or n_t <= 0:
                raise ValueError("autoencoder_build_spec requires n_channels and n_times")
            result = step_autoencoder_build_spec(
                work_dir,
                n_ch,
                n_t,
                str(params.get("backbone", "cnn")),
                int(params.get("latent_dim", 8)),
                bool(params.get("denoising", False)),
                float(params.get("dropout", 0.25)),
            )
        elif step == "neural_net_fit":
            if upstream_model is None or upstream is None:
                raise ValueError("model and data upstream required")
            upstream_graph = Path(meta["upstream_graph_manifest"]) if meta.get("upstream_graph_manifest") else None
            upstream_target = Path(meta["upstream_target_manifest"]) if meta.get("upstream_target_manifest") else None
            upstream_spikes = Path(meta["upstream_spikes_manifest"]) if meta.get("upstream_spikes_manifest") else None
            man_m_pre = _load_manifest(upstream_model) if upstream_model.exists() else {}
            spec_pre = {}
            sp_pre = Path(man_m_pre.get("model_spec", work_dir / "model_spec.json"))
            if sp_pre.exists():
                spec_pre = json.loads(sp_pre.read_text(encoding="utf-8"))
            model_kind = str(spec_pre.get("model", "")).lower()
            if model_kind in ("transfer_learning", "domain_adapt"):
                domain_tgt = Path(meta["upstream_domain_target_manifest"]) if meta.get("upstream_domain_target_manifest") else None
                if domain_tgt is None or not domain_tgt.exists():
                    raise ValueError("Transfer Learning Fit requires TARGET DATA IN (Domain Splitter port 1)")
                if upstream_target is None or not upstream_target.exists():
                    raise ValueError("Transfer Learning Fit requires TARGET IN (labels on source domain)")
                result = step_transfer_learning_fit(
                    work_dir,
                    upstream_model,
                    upstream,
                    domain_tgt,
                    upstream_target,
                    int(params.get("batch_size", 16)),
                    int(params.get("max_epochs", 100)),
                    float(params.get("learning_rate", 0.001)),
                    val_fraction=float(params.get("val_fraction", 0.15)),
                    optimizer=str(params.get("optimizer", "adam")),
                    domain_loss_weight=float(params.get("domain_loss_weight", 0.5)),
                )
            elif model_kind == "snn":
                if upstream_spikes is None or not upstream_spikes.exists():
                    raise ValueError("SNN Fit requires SPIKES IN (Spike Encoder)")
                if upstream_target is None or not upstream_target.exists():
                    raise ValueError("SNN Fit requires TARGET IN (Train/Test Split labels)")
                result = step_snn_fit(
                    work_dir,
                    upstream_model,
                    upstream_spikes,
                    upstream_target,
                    int(params.get("data_port", 0)),
                    int(params.get("target_port", 0)),
                    int(params.get("batch_size", 16)),
                    int(params.get("max_epochs", 100)),
                    float(params.get("learning_rate", 0.001)),
                    val_fraction=float(params.get("val_fraction", 0.15)),
                    optimizer=str(params.get("optimizer", "adam")),
                )
            elif upstream_target is None or not upstream_target.exists():
                if model_kind != "autoencoder":
                    raise ValueError("target upstream required for supervised Fit")
                upstream_target = upstream
                result = step_neural_net_fit(
                    work_dir,
                    upstream_model,
                    upstream,
                    upstream_target,
                    int(params.get("data_port", 0)),
                    int(params.get("target_port", 0)),
                    int(params.get("batch_size", 16)),
                    int(params.get("max_epochs", 100)),
                    float(params.get("learning_rate", 0.001)),
                    val_fraction=float(params.get("val_fraction", 0.15)),
                    optimizer=str(params.get("optimizer", "adam")),
                    lr_scheduler=str(params.get("lr_scheduler", "fixed")),
                    graph_upstream=upstream_graph,
                )
            else:
                result = step_neural_net_fit(
                    work_dir,
                    upstream_model,
                    upstream,
                    upstream_target,
                    int(params.get("data_port", 0)),
                    int(params.get("target_port", 0)),
                    int(params.get("batch_size", 16)),
                    int(params.get("max_epochs", 100)),
                    float(params.get("learning_rate", 0.001)),
                    val_fraction=float(params.get("val_fraction", 0.15)),
                    optimizer=str(params.get("optimizer", "adam")),
                    lr_scheduler=str(params.get("lr_scheduler", "fixed")),
                    graph_upstream=upstream_graph,
                )
        elif step == "neural_net_predict":
            if upstream_model is None:
                raise ValueError("model upstream required")
            upstream_spikes = Path(meta["upstream_spikes_manifest"]) if meta.get("upstream_spikes_manifest") else None
            data_upstream = upstream_spikes if upstream_spikes is not None and upstream_spikes.exists() else upstream
            if data_upstream is None:
                raise ValueError("data/spikes upstream required")
            result = step_neural_net_predict(
                work_dir,
                upstream_model,
                data_upstream,
                int(params.get("data_port", 1)),
            )
        else:
            raise ValueError(f"Unknown DL step: {step}")

        result["ok"] = True
        manifest_path = work_dir / "artifact_manifest.json"
        if manifest_path.exists() and "manifest" not in result:
            result["manifest"] = str(manifest_path)
        _write_result(work_dir / "result.json", result)
        return 0
    except Exception as e:
        _write_result(
            work_dir / "result.json",
            {"ok": False, "error": str(e), "trace": traceback.format_exc()},
        )
        return 1


if __name__ == "__main__":
    sys.exit(main())
