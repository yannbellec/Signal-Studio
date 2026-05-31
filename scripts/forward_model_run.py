#!/usr/bin/env python3
"""
BUILDER Forward Model (Head Model) — MNE make_forward_solution.

Reads eeg.f32 + meta.json (EEG with 3D sensor positions via montage).
Writes forward.fif, forward_meta.json, forward_model_monitor.json, optional summary PNG.
"""
from __future__ import annotations

import sys
from pathlib import Path

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

import numpy as np

from signalstudio_sdk.reject_io import load_run_params
from reject_common import (
    build_raw_from_workdir,
    read_json,
    render_forward_model_summary_plot,
    write_forward_model_monitor_json,
    write_json,
)

_TEMPLATE_PRESETS = ("fsaverage",)
_MODEL_BEM = "bem"
_MODEL_SPHERE = "sphere"


def _channel_positions_m(raw) -> tuple[np.ndarray, list[str], int]:
    """Return (n, 3) positions in meters for EEG channels with known layout."""
    montage = raw.get_montage()
    if montage is None:
        raise RuntimeError(
            "No 3D sensor montage on EEG. Forward model requires channel positions "
            "(standard 10-20 montage is applied automatically when names match)."
        )
    pos = montage.get_positions().get("ch_pos") or {}
    picks = [i for i, name in enumerate(raw.ch_names) if name in pos]
    if len(picks) < 3:
        raise RuntimeError(
            f"Only {len(picks)} channels have 3D positions; need at least 3 EEG sensors."
        )
    xyz = np.array([pos[raw.ch_names[i]] for i in picks], dtype=np.float64)
    names = [raw.ch_names[i] for i in picks]
    return xyz, names, len(picks)


def _fetch_fsaverage_paths():
    import mne

    fs_dir = Path(mne.datasets.fetch_fsaverage(verbose=False))
    subjects_dir = fs_dir.parent
    src_pre = fs_dir / "bem" / "fsaverage-ico-5-src.fif"
    bem_pre = fs_dir / "bem" / "fsaverage-5120-5120-5120-bem-sol.fif"
    return fs_dir, subjects_dir, src_pre, bem_pre


def _make_source_space(template: str, spacing: str, subjects_dir: Path):
    import mne

    if template != "fsaverage":
        raise RuntimeError(f"Unsupported template anatomy: {template}")
    sp = spacing if spacing in ("ico3", "ico4", "ico5", "ico6", "oct4", "oct5", "oct6") else "ico5"
    return mne.setup_source_space(
        "fsaverage",
        spacing=sp,
        subjects_dir=str(subjects_dir),
        add_dist=False,
        verbose=False,
    )


def _make_head_model(model_type: str, raw, subjects_dir: Path, bem_pre: Path):
    import mne

    if model_type == _MODEL_SPHERE:
        return mne.make_sphere_model(
            r0="auto",
            head_radius="auto",
            info=raw.info,
            verbose=False,
        )
    if bem_pre.exists():
        return str(bem_pre)
    conductivity = (0.3, 0.006, 0.3)
    model = mne.bem.make_bem_model(
        subject="fsaverage",
        ico=4,
        conductivity=conductivity,
        subjects_dir=str(subjects_dir),
        verbose=False,
    )
    return mne.bem.make_bem_solution(model, verbose=False)


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: forward_model_run.py <work_dir>", file=sys.stderr)
        return 2

    work_dir = Path(sys.argv[1])
    result_path = work_dir / "result.json"
    try:
        params = load_run_params(work_dir)
        template = (params.get("templateAnatomy") or "fsaverage").strip().lower()
        if template not in _TEMPLATE_PRESETS:
            template = "fsaverage"
        model_type = (params.get("modelType") or _MODEL_BEM).strip().lower()
        if model_type not in (_MODEL_BEM, _MODEL_SPHERE):
            model_type = _MODEL_BEM
        spacing = (params.get("sourceSpacing") or "ico5").strip().lower()
        plot_summary = bool(params.get("plotSummary", True))

        import mne

        raw, _, ch_names = build_raw_from_workdir(work_dir)
        n_ch_total = len(ch_names)
        xyz_m, pos_names, n_ch_pos = _channel_positions_m(raw)

        fs_dir, subjects_dir, src_pre, bem_pre = _fetch_fsaverage_paths()
        if src_pre.exists() and model_type == _MODEL_BEM:
            src = mne.read_source_spaces(str(src_pre), verbose=False)
            used_precomputed_src = True
        else:
            src = _make_source_space(template, spacing, subjects_dir)
            used_precomputed_src = False

        bem = _make_head_model(model_type, raw, subjects_dir, bem_pre)
        used_precomputed_bem = model_type == _MODEL_BEM and isinstance(bem, str)

        trans = "fsaverage" if template == "fsaverage" else "fsaverage"
        fwd = mne.make_forward_solution(
            raw.info,
            trans=trans,
            src=src,
            bem=bem,
            meg=False,
            eeg=True,
            mindist=5.0,
            n_jobs=1,
            verbose=False,
        )

        fwd_path = work_dir / "forward.fif"
        fwd.save(str(fwd_path), overwrite=True)

        sol = fwd["sol"]["data"]
        n_sources = int(fwd["nsource"])
        n_channels = int(fwd["nchan"])
        nnz = int(np.count_nonzero(np.abs(sol) > 1e-30)) if sol.size else 0

        meta = {
            "template": template,
            "model_type": model_type,
            "source_spacing": spacing,
            "n_sources": n_sources,
            "n_channels": n_channels,
            "n_channels_input": n_ch_total,
            "n_channels_positioned": n_ch_pos,
            "coord_frame": str(fwd["coord_frame"]),
            "sol_shape": list(sol.shape) if hasattr(sol, "shape") else [],
            "nnz": nnz,
            "precomputed_src": used_precomputed_src,
            "precomputed_bem": used_precomputed_bem,
            "forward_file": fwd_path.name,
        }
        write_json(work_dir / "forward_meta.json", meta)

        ch_xy = [
            {
                "name": name,
                "x_m": float(p[0]),
                "y_m": float(p[1]),
                "z_m": float(p[2]),
            }
            for name, p in zip(pos_names, xyz_m)
        ]

        plot_ok = False
        plot_name = ""
        if plot_summary:
            png_path = work_dir / "forward_model_summary.png"
            plot_ok = render_forward_model_summary_plot(
                work_dir,
                ch_positions=ch_xy,
                n_sources=n_sources,
                n_channels=n_channels,
                template=template,
                model_type=model_type,
                out_png=png_path,
            )
            if plot_ok:
                plot_name = png_path.name

        write_forward_model_monitor_json(
            work_dir,
            template=template,
            model_type=model_type,
            source_spacing=spacing,
            n_sources=n_sources,
            n_channels=n_channels,
            n_channels_positioned=n_ch_pos,
            nnz=nnz,
            ch_positions=ch_xy,
            precomputed_src=used_precomputed_src,
            precomputed_bem=used_precomputed_bem,
            plot_png=plot_name,
            plot_ok=plot_ok,
        )

        model_label = "BEM" if model_type == _MODEL_BEM else "Sphere"
        msg = (
            f"Forward ({template}, {model_label}): {n_sources} sources × {n_channels} ch "
            f"({n_ch_pos}/{n_ch_total} positioned)"
        )
        write_json(
            result_path,
            {
                "ok": True,
                "n_channels_before": n_ch_total,
                "n_channels_after": n_channels,
                "n_sources": n_sources,
                "message": msg,
            },
        )
        return 0
    except Exception as exc:
        write_json(result_path, {"ok": False, "error": str(exc)})
        print(f"forward_model_run: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())