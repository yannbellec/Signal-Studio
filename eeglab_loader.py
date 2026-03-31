"""
EEGLAB .set file loader. Reads .set with scipy.io.loadmat(), extracts EEG data,
channel names, sampling rate, and builds timestamps. Outputs the same JSON
structure as xdf_loader.py for use by Signal Studio (loadCsvFileFromJson).
"""
import sys
import os
import time
import datetime
import json
import numpy as np
from typing import Dict, Any, List, Tuple, Optional

from channel_positions import resolve_channel_positions

# Keep stderr for debug logs; stdout only contains JSON for C++ parsing.

try:
    from scipy.io import loadmat
except ImportError:
    loadmat = None
    print("ERROR: scipy.io.loadmat not available. Install scipy.", file=sys.stderr)
    sys.stderr.flush()


def _safe_scalar(value: Any, default: float = 0.0) -> float:
    """Extract a scalar from numpy array or return default."""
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
    """Extract a string from numpy/cell array."""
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


def load_eeglab_set(set_file_path: str) -> Tuple[List[List[float]], List[str], float, List[float], float]:
    """
    Load an EEGLAB .set file with scipy.io.loadmat() and return data in the
    same format as xdf_loader (eeg_data, channel_names, sampling_rate, timestamps, original_total_duration).

    Args:
        set_file_path: Path to the .set file.

    Returns:
        eeg_data: List of channel arrays (channels × samples), each channel a list of floats.
        channel_names: List of channel label strings.
        sampling_rate: Sampling rate in Hz.
        timestamps: Time in seconds for each sample (0, 1/srate, 2/srate, ...).
        original_total_duration: Total duration in seconds (pnts / srate).

    Raises:
        FileNotFoundError: If the file does not exist.
        ValueError: If the file cannot be parsed or required fields are missing.
    """
    if loadmat is None:
        raise ValueError("scipy.io.loadmat not available.")

    if not os.path.isfile(set_file_path):
        raise FileNotFoundError(f"EEGLAB .set file not found: {set_file_path}")

    # loadmat with struct_as_record=False gives nested numpy arrays; squeeze_me=False keeps (1,1) structs
    mat = loadmat(set_file_path, struct_as_record=False, squeeze_me=False, mat_dtype=True)

    # Find EEG variable (common names)
    eeg_var = None
    for key in ("EEG", "eeg", "EEGSTRUCT"):
        if key in mat and not key.startswith("__"):
            eeg_var = mat[key]
            break
    if eeg_var is None:
        # Try first non-private key that looks like struct
        for key in mat:
            if not key.startswith("__") and np.issubdtype(type(mat[key]), np.generic):
                eeg_var = mat[key]
                break
    if eeg_var is None:
        raise ValueError("No EEG structure found in .set file.")

    # Unwrap (1,1) struct array to single struct
    eeg = eeg_var
    while isinstance(eeg, np.ndarray) and eeg.size == 1:
        eeg = eeg.flat[0]

    # EEG.data: channels × samples (EEGLAB convention)
    data = eeg["data"] if hasattr(eeg, "__getitem__") else getattr(eeg, "data", None)
    if data is None:
        raise ValueError("EEG.data not found in .set file.")
    data = np.asarray(data)
    if data.ndim == 1:
        data = data.reshape(1, -1)
    elif data.ndim == 3:
        # channels × samples × trials: concatenate trials along time axis
        data = data.reshape(data.shape[0], -1)
    if data.ndim != 2:
        raise ValueError("EEG.data must be 2D (channels × samples) or 3D (channels × samples × trials).")
    n_channels, n_samples = data.shape
    if n_channels == 0 or n_samples == 0:
        raise ValueError("EEG.data has zero channels or samples.")

    # EEG.srate
    srate = _safe_scalar(eeg["srate"] if hasattr(eeg, "__getitem__") else getattr(eeg, "srate", None), 250.0)
    if srate <= 0:
        srate = 250.0

    # EEG.chanlocs for channel names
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

    # Ensure correct length
    channel_names = channel_names[:n_channels]
    while len(channel_names) < n_channels:
        channel_names.append(f"EEG {len(channel_names) + 1}")

    # Timestamps: 0, 1/srate, 2/srate, ...
    timestamps = [i / srate for i in range(n_samples)]
    original_total_duration = n_samples / srate if srate > 0 else 0.0

    # Convert data to list of lists (channels × samples) for JSON
    if np.issubdtype(data.dtype, np.floating):
        eeg_data = [data[c, :].tolist() for c in range(n_channels)]
    else:
        eeg_data = [[float(data[c, i]) for i in range(n_samples)] for c in range(n_channels)]

    return eeg_data, channel_names, float(srate), timestamps, original_total_duration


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
        print("DEBUG: Starting EEGLAB .set loading...", file=sys.stderr)
        sys.stderr.flush()
        eeg_data, channel_names, sampling_rate, timestamps, original_total_duration = load_eeglab_set(set_file_path)
        print(f"DEBUG: Loaded {len(channel_names)} channels, {len(timestamps)} samples, {sampling_rate} Hz", file=sys.stderr)
        sys.stderr.flush()

        # Resolve 10-20 positions for all channels (normalized head coordinates)
        channel_positions = resolve_channel_positions(channel_names)

        output = {
            "eeg_data": eeg_data,
            "channel_names": channel_names,
            "sampling_rate": sampling_rate,
            "timestamps": timestamps,
            "original_total_duration": original_total_duration,
            "fooof_quality_analysis": None,
            "channel_positions": channel_positions,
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
        sys.stderr.write(f"DEBUG: Overall Python script execution took {time.time() - overall_start_time:.2f} seconds.\n")
        sys.stderr.flush()
        try:
            sys.stderr.close()
        except Exception:
            pass
