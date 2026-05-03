"""
EEGLAB .set loader for Signal Studio. Prefers MNE-Python (full chanlocs / labels,
all MATLAB variants including v7.3 HDF5); falls back to scipy.io.loadmat.

JSON shape matches xdf_loader / loadCsvFileFromJson (no channel_positions — C++ MontageResolver).
"""
import sys
import os
import time
import datetime
import json
import numpy as np
from typing import Dict, Any, List, Tuple, Optional

_SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if _SCRIPT_DIR not in sys.path:
    sys.path.insert(0, _SCRIPT_DIR)


def _safe_scalar(value: Any, default: float = 0.0) -> float:
    if value is None:
        return default
    try:
        arr = np.asarray(value)
        if arr.size == 0:
            return default
        return float(arr.flat[0])
    except (TypeError, ValueError):
        return default


def _safe_string(value: Any) -> str:
    if value is None:
        return ""
    try:
        arr = np.asarray(value)
        if arr.size == 0:
            return ""
        item = arr.flat[0]
        if isinstance(item, (str, np.str_)):
            return str(item).strip()
        if isinstance(item, np.ndarray):
            return str(item.tobytes().decode("utf-8", errors="ignore")).strip()
        return str(item).strip()
    except Exception:
        return ""


def load_eeglab_set_mne(set_file_path: str) -> Tuple[List[List[float]], List[str], float, List[float], float]:
    """MNE: robust EEGLAB import (chanlocs labels, .fdt sibling, HDF5 .set)."""
    import mne  # noqa: WPS433 — optional heavy dep

    if not os.path.isfile(set_file_path):
        raise FileNotFoundError(f"EEGLAB .set file not found: {set_file_path}")

    raw = mne.io.read_raw_eeglab(set_file_path, preload=True, verbose="ERROR")
    data = raw.get_data()  # (n_channels, n_samples)
    if data.ndim != 2:
        raise ValueError("Expected 2D data from MNE.")
    n_channels, n_samples = data.shape
    if n_channels == 0 or n_samples == 0:
        raise ValueError("Empty EEG data.")

    sfreq = float(raw.info["sfreq"])
    if sfreq <= 0:
        sfreq = 250.0

    channel_names = [str(raw.ch_names[i]).strip() for i in range(n_channels)]
    for i, name in enumerate(channel_names):
        if not name:
            channel_names[i] = f"EEG {i + 1}"

    timestamps = [i / sfreq for i in range(n_samples)]
    original_total_duration = n_samples / sfreq if sfreq > 0 else 0.0

    eeg_data = [data[c, :].astype(np.float64, copy=False).tolist() for c in range(n_channels)]
    return eeg_data, channel_names, sfreq, timestamps, original_total_duration


def load_eeglab_set_scipy(set_file_path: str) -> Tuple[List[List[float]], List[str], float, List[float], float]:
    """Fallback: scipy.io.loadmat (may fail on v7.3 HDF5-only .set)."""
    from scipy.io import loadmat

    if not os.path.isfile(set_file_path):
        raise FileNotFoundError(f"EEGLAB .set file not found: {set_file_path}")

    mat = loadmat(set_file_path, struct_as_record=False, squeeze_me=False, mat_dtype=True)

    eeg_var = None
    for key in ("EEG", "eeg", "EEGSTRUCT"):
        if key in mat and not key.startswith("__"):
            eeg_var = mat[key]
            break
    if eeg_var is None:
        for key in mat:
            if not key.startswith("__") and np.issubdtype(type(mat[key]), np.generic):
                eeg_var = mat[key]
                break
    if eeg_var is None:
        raise ValueError("No EEG structure found in .set file.")

    eeg = eeg_var
    while isinstance(eeg, np.ndarray) and eeg.size == 1:
        eeg = eeg.flat[0]

    data = eeg["data"] if hasattr(eeg, "__getitem__") else getattr(eeg, "data", None)
    if data is None:
        raise ValueError("EEG.data not found in .set file.")
    data = np.asarray(data)
    if data.ndim == 1:
        data = data.reshape(1, -1)
    elif data.ndim == 3:
        data = data.reshape(data.shape[0], -1)
    if data.ndim != 2:
        raise ValueError("EEG.data must be 2D (channels × samples) or 3D.")
    n_channels, n_samples = data.shape
    if n_channels == 0 or n_samples == 0:
        raise ValueError("EEG.data has zero channels or samples.")

    srate = _safe_scalar(
        eeg["srate"] if hasattr(eeg, "__getitem__") else getattr(eeg, "srate", None), 250.0
    )
    if srate <= 0:
        srate = 250.0

    chanlocs = eeg["chanlocs"] if hasattr(eeg, "__getitem__") else getattr(eeg, "chanlocs", None)
    channel_names = []
    if chanlocs is not None:
        try:
            chanlocs = np.asarray(chanlocs)
            n_loc = chanlocs.size
            for i in range(min(n_loc, n_channels)):
                loc = chanlocs.flat[i]
                label = ""
                names = getattr(loc.dtype, "names", None) if hasattr(loc, "dtype") else None
                if names:
                    for f in ("labels", "label", "Labels", "Label"):
                        if f in names:
                            label = _safe_string(loc[f])
                            break
                if not label and hasattr(loc, "labels"):
                    label = _safe_string(loc.labels)
                if not label and hasattr(loc, "label"):
                    label = _safe_string(loc.label)
                channel_names.append(label if label else f"EEG {i + 1}")
            while len(channel_names) < n_channels:
                channel_names.append(f"EEG {len(channel_names) + 1}")
        except Exception:
            channel_names = [f"EEG {i + 1}" for i in range(n_channels)]
    else:
        channel_names = [f"EEG {i + 1}" for i in range(n_channels)]

    channel_names = channel_names[:n_channels]
    while len(channel_names) < n_channels:
        channel_names.append(f"EEG {len(channel_names) + 1}")

    timestamps = [i / srate for i in range(n_samples)]
    original_total_duration = n_samples / srate if srate > 0 else 0.0

    if np.issubdtype(data.dtype, np.floating):
        eeg_data = [data[c, :].tolist() for c in range(n_channels)]
    else:
        eeg_data = [[float(data[c, i]) for i in range(n_samples)] for c in range(n_channels)]

    return eeg_data, channel_names, float(srate), timestamps, original_total_duration


def load_eeglab_set(set_file_path: str) -> Tuple[List[List[float]], List[str], float, List[float], float]:
    """Try MNE first (recommended), then scipy."""
    try:
        return load_eeglab_set_mne(set_file_path)
    except ImportError:
        print("WARNING: mne not installed; using scipy fallback. pip install mne", file=sys.stderr)
        sys.stderr.flush()
        return load_eeglab_set_scipy(set_file_path)
    except Exception as e_mne:
        print(f"WARNING: MNE load failed ({e_mne}); trying scipy fallback.", file=sys.stderr)
        sys.stderr.flush()
        try:
            return load_eeglab_set_scipy(set_file_path)
        except Exception as e_sci:
            raise RuntimeError(f"MNE error: {e_mne}; scipy error: {e_sci}") from e_sci


if __name__ == "__main__":
    log_filename = f"eeglab_loader_error_{datetime.datetime.now().strftime('%Y%m%d_%H%M%S')}.log"
    script_dir = os.path.dirname(os.path.abspath(__file__))
    log_filepath = os.path.join(script_dir, log_filename)

    try:
        sys.stderr = open(log_filepath, "w")
        print(f"PYTHON_ERROR_LOG_PATH: {log_filepath}")
        sys.stdout.flush()
    except Exception as e:
        print(f"ERROR: Could not open Python error log file: {log_filepath} - {e}", file=sys.stderr)
        sys.stderr.flush()

    overall_start_time = time.time()
    if len(sys.argv) < 2:
        output = {"error": "No EEGLAB .set file path provided."}
        print(json.dumps(output))
        sys.stdout.flush()
        sys.stderr.write("ERROR: No EEGLAB .set file path provided.\n")
        sys.stderr.flush()
        sys.exit(1)

    set_file_path = sys.argv[1]

    try:
        print("DEBUG: Starting EEGLAB .set loading (MNE preferred)...", file=sys.stderr)
        sys.stderr.flush()
        eeg_data, channel_names, sampling_rate, timestamps, original_total_duration = load_eeglab_set(
            set_file_path
        )
        print(
            f"DEBUG: Loaded {len(channel_names)} channels, {len(timestamps)} samples, {sampling_rate} Hz",
            file=sys.stderr,
        )
        sys.stderr.flush()

        output = {
            "eeg_data": eeg_data,
            "channel_names": channel_names,
            "sampling_rate": sampling_rate,
            "timestamps": timestamps,
            "original_total_duration": original_total_duration,
            "fooof_quality_analysis": None,
            "error": None,
        }
        json_output = json.dumps(output)
        print(f"DEBUG: JSON length: {len(json_output)}", file=sys.stderr)
        sys.stderr.flush()
        print(json_output)
        sys.stdout.flush()

    except FileNotFoundError as e:
        output = {"error": str(e)}
        print(json.dumps(output))
        sys.stdout.flush()
        sys.stderr.write(f"ERROR: {str(e)}\n")
        sys.stderr.flush()
        sys.exit(1)
    except ValueError as e:
        output = {"error": str(e)}
        print(json.dumps(output))
        sys.stdout.flush()
        sys.stderr.write(f"ERROR: {str(e)}\n")
        sys.stderr.flush()
        sys.exit(1)
    except Exception as e:
        output = {"error": f"An unexpected error occurred: {str(e)}"}
        print(json.dumps(output))
        sys.stdout.flush()
        sys.stderr.write(f"ERROR: An unexpected error occurred: {str(e)}\n")
        sys.stderr.flush()
        sys.exit(1)
    finally:
        sys.stderr.write(
            f"DEBUG: Overall Python script execution took {time.time() - overall_start_time:.2f} seconds.\n"
        )
        sys.stderr.flush()
        try:
            sys.stderr.close()
        except Exception:
            pass
