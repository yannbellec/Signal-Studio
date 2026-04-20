#!/usr/bin/env python3
"""
FOOOF-based Signal Quality Analysis for 64-channel EEG
Uses the aperiodic signal analysis to evaluate electrode reliability.
"""

import sys
import json
import numpy as np
from scipy.signal import welch
from typing import Dict, List, Tuple, Any

# Try to import specparam first (recommended), fallback to fooof if specparam not available
# Note: fooof is deprecated, specparam is the replacement
FOOOF_AVAILABLE = False
FOOOF_IMPORT_ERROR = None
FOOOF_GROUP_CLASS = None

# Debug: Print Python version and paths (only to stderr, not stdout)
print(f"DEBUG: Python version: {sys.version}", file=sys.stderr)
print(f"DEBUG: Python executable: {sys.executable}", file=sys.stderr)
print(f"DEBUG: Python path: {sys.path}", file=sys.stderr)
sys.stderr.flush()

# Try specparam first (recommended replacement for deprecated fooof)
try:
    from specparam import SpectralGroupModel
    FOOOF_GROUP_CLASS = SpectralGroupModel
    FOOOF_AVAILABLE = True
    print("DEBUG: Successfully imported specparam (recommended)", file=sys.stderr)
    sys.stderr.flush()
except ImportError as e:
    FOOOF_IMPORT_ERROR = str(e)
    print(f"DEBUG: Failed to import specparam: {e}", file=sys.stderr)
    sys.stderr.flush()
    # Fallback to deprecated fooof
    try:
        import warnings
        warnings.filterwarnings('ignore', category=DeprecationWarning)  # Suppress deprecation warning
        from fooof import FOOOFGroup
        FOOOF_GROUP_CLASS = FOOOFGroup
        FOOOF_AVAILABLE = True
        print("DEBUG: Successfully imported fooof (deprecated, but functional)", file=sys.stderr)
        sys.stderr.flush()
    except ImportError as e2:
        FOOOF_AVAILABLE = False
        print(f"DEBUG: Failed to import fooof: {e2}", file=sys.stderr)
        print(f"ERROR: Neither 'specparam' nor 'fooof' library is installed. Please install with: pip install specparam", file=sys.stderr)
        print(f"ERROR: Import error details - specparam: {FOOOF_IMPORT_ERROR}, fooof: {e2}", file=sys.stderr)
        sys.stderr.flush()


def compute_psd_welch(data: np.ndarray, fs: float, fmin: float = 1.0, fmax: float = 50.0) -> Tuple[np.ndarray, np.ndarray]:
    """
    Compute Power Spectral Density using Welch's method.
    """
    nperseg = min(512, len(data) // 2)
    if nperseg < 128:
        nperseg = 128
    noverlap = nperseg // 2

    freqs, psd = welch(data, fs=fs, nperseg=nperseg, noverlap=noverlap,
                       window='hann', scaling='density')

    freq_mask = (freqs >= fmin) & (freqs <= fmax)
    freqs = freqs[freq_mask]
    psd = psd[freq_mask]

    return freqs, psd


def analyze_signal_quality_fast(eeg_data: np.ndarray, sampling_rate: float,
                                good_exponent_min: float = 0.7, good_exponent_max: float = 2.5) -> Dict[str, Any]:
    """
    Fast signal quality analysis using simple heuristics (no FOOOF).
    Uses variance and frequency domain characteristics for speed.
    """
    try:
        n_channels, _ = eeg_data.shape

        print(f"DEBUG: Fast analysis for {n_channels} channels...", file=sys.stderr)
        sys.stderr.flush()

        exponents = []
        quality_flags = []

        for ch_idx in range(n_channels):
            channel_data = eeg_data[ch_idx, :]

            valid_mask = ~(np.isnan(channel_data) | np.isinf(channel_data))
            if not np.any(valid_mask):
                exponents.append(0.0)
                quality_flags.append(False)
                continue

            channel_data = channel_data[valid_mask]

            if len(channel_data) < 32:
                exponents.append(1.0)
                quality_flags.append(False)
                continue

            variance = np.var(channel_data)

            subset_size = min(128, len(channel_data))
            subset = channel_data[:subset_size]
            subset = subset - np.mean(subset)

            fft_data = np.fft.rfft(subset, n=subset_size)
            power_spectrum = np.abs(fft_data) ** 2

            freqs = np.fft.rfftfreq(subset_size, 1.0 / max(sampling_rate, 1.0))
            freq_mask = (freqs >= 1.0) & (freqs <= min(30.0, sampling_rate / 2.0 - 1.0)) & (power_spectrum > 1e-10)

            valid_freqs = np.sum(freq_mask)
            if valid_freqs < 3:
                estimated_exponent = 1.5 if variance > 1e-6 else 0.5
            else:
                log_freqs = np.log10(freqs[freq_mask] + 1e-10)
                log_power = np.log10(power_spectrum[freq_mask] + 1e-10)
                try:
                    coeffs = np.polyfit(log_freqs, log_power, 1)
                    estimated_exponent = -coeffs[0]
                except Exception:
                    estimated_exponent = 1.0

            estimated_exponent = np.clip(estimated_exponent, 0.0, 5.0)
            exponents.append(float(estimated_exponent))

            is_good = (good_exponent_min <= estimated_exponent <= good_exponent_max)
            quality_flags.append(bool(is_good))

        print(f"DEBUG: Fast analysis complete. Good channels: {sum(quality_flags)}/{n_channels}", file=sys.stderr)
        sys.stderr.flush()

        return {
            'exponents': exponents,
            'quality_flags': quality_flags,
            'n_channels': n_channels,
            'freq_range': [1.0, 30.0],
            'method': 'fast'
        }

    except Exception as e:
        error_msg = f"An error occurred during fast analysis: {str(e)}"
        print(f"ERROR: {error_msg}", file=sys.stderr)
        sys.stderr.flush()
        import traceback
        traceback.print_exc(file=sys.stderr)
        return {'error': error_msg}


def analyze_signal_quality(eeg_data: np.ndarray, sampling_rate: float,
                          fmin: float = 1.0, fmax: float = 30.0,
                          good_exponent_min: float = 0.7, good_exponent_max: float = 2.5,
                          use_fast_mode: bool = True) -> Dict[str, Any]:
    """
    Analyze signal quality for all channels.
    """
    if use_fast_mode:
        return analyze_signal_quality_fast(eeg_data, sampling_rate, good_exponent_min, good_exponent_max)

    if not FOOOF_AVAILABLE:
        error_msg = (
            "FOOOF library not available and fast mode is disabled. Please install with: pip install fooof\n\n"
            f"Python Diagnostic Information:\n"
            f"  Python version: {sys.version}\n"
            f"  Python executable: {sys.executable}\n"
            f"  Python path (sys.path):\n"
        )
        for path in sys.path:
            error_msg += f"    - {path}\n"
        if FOOOF_IMPORT_ERROR:
            error_msg += f"\nImport error details:\n  fooof: {FOOOF_IMPORT_ERROR}\n"
        error_msg += f"\nTo install fooof, run:\n  {sys.executable} -m pip install fooof"
        return {'error': error_msg}

    adjusted_good_min = good_exponent_min
    adjusted_good_max = good_exponent_max
    if sampling_rate < 10.0:
        adjusted_good_min = 0.3
        adjusted_good_max = 3.0

    nyquist_freq = sampling_rate / 2.0
    warning_msg = None
    if fmax > nyquist_freq:
        old_fmax = fmax
        fmax = max(fmin + 1.0, nyquist_freq - 0.5)
        warning_msg = f"Sampling rate ({sampling_rate:.2f} Hz) is too low for requested fmax ({old_fmax} Hz). " \
                      f"Adjusted fmax to {fmax:.2f} Hz (Nyquist: {nyquist_freq:.2f} Hz)."

    if fmax <= fmin:
        return {'error': f'Invalid frequency range: fmin ({fmin} Hz) >= fmax ({fmax} Hz). Sampling rate too low ({sampling_rate:.2f} Hz).'}

    try:
        n_channels, _ = eeg_data.shape

        all_freqs = None
        all_psds = []

        for ch_idx in range(n_channels):
            channel_data = eeg_data[ch_idx, :]
            channel_data = channel_data[~np.isnan(channel_data)]
            channel_data = channel_data[~np.isinf(channel_data)]

            if len(channel_data) < 32:
                if all_freqs is None:
                    all_freqs = np.linspace(fmin, fmax, 15)
                all_psds.append(np.ones_like(all_freqs) * 1e-10)
                continue

            freqs, psd = compute_psd_welch(channel_data, sampling_rate, fmin, fmax)

            if all_freqs is None:
                all_freqs = freqs
            else:
                if len(freqs) != len(all_freqs):
                    from scipy.interpolate import interp1d
                    interp_func = interp1d(freqs, psd, kind='linear',
                                           bounds_error=False, fill_value=1e-10)
                    psd = interp_func(all_freqs)

            all_psds.append(psd)

        all_psds = np.array(all_psds)

        fg = FOOOF_GROUP_CLASS(peak_width_limits=[2, 6],
                               min_peak_height=0.15,
                               peak_threshold=2.5,
                               max_n_peaks=3,
                               aperiodic_mode='fixed',
                               verbose=False)

        fg.fit(all_freqs, all_psds, freq_range=[fmin, fmax])

        exponents = []
        quality_flags = []
        r_squared_values = []
        fit_errors = []

        try:
            if hasattr(fg, 'results') and hasattr(fg.results, 'group_results'):
                group_results = fg.results.group_results
                if group_results is not None and len(group_results) == n_channels:
                    for ch_idx in range(n_channels):
                        try:
                            result = group_results[ch_idx]

                            r_squared = None
                            fit_error = None
                            if hasattr(result, 'metrics') and result.metrics is not None:
                                metrics = result.metrics
                                if isinstance(metrics, dict):
                                    r_squared = float(metrics.get('gof_rsquared', np.nan))
                                    fit_error = float(metrics.get('error_mae', np.nan))

                            if hasattr(result, 'aperiodic_fit') and result.aperiodic_fit is not None:
                                aperiodic_fit = result.aperiodic_fit
                                if isinstance(aperiodic_fit, (list, tuple, np.ndarray)):
                                    aperiodic_array = np.array(aperiodic_fit, dtype=float).flatten()
                                    if len(aperiodic_array) >= 2:
                                        exponents.append(float(aperiodic_array[1]))
                                    elif len(aperiodic_array) == 1:
                                        exponents.append(float(aperiodic_array[0]))
                                    else:
                                        exponents.append(1.0)
                                else:
                                    exponents.append(1.0)
                            else:
                                exponents.append(1.0)

                            r_squared_values.append(r_squared if r_squared is not None else np.nan)
                            fit_errors.append(fit_error if fit_error is not None else np.nan)
                        except Exception:
                            exponents.append(1.0)
                            r_squared_values.append(np.nan)
                            fit_errors.append(np.nan)
                else:
                    all_aperiodic_params = fg.get_params('aperiodic_params')
                    if all_aperiodic_params is not None:
                        all_aperiodic_params = np.array(all_aperiodic_params, dtype=float)
                        if all_aperiodic_params.ndim == 2 and all_aperiodic_params.shape[0] == n_channels:
                            exponents = all_aperiodic_params[:, 1].tolist()
                        elif all_aperiodic_params.ndim == 1 and len(all_aperiodic_params) == n_channels:
                            exponents = all_aperiodic_params.tolist()
                        else:
                            exponents = [1.0] * n_channels
                    else:
                        exponents = [1.0] * n_channels
            else:
                all_aperiodic_params = fg.get_params('aperiodic_params')
                if all_aperiodic_params is not None:
                    all_aperiodic_params = np.array(all_aperiodic_params, dtype=float)
                    if all_aperiodic_params.ndim == 2 and all_aperiodic_params.shape[0] == n_channels:
                        exponents = all_aperiodic_params[:, 1].tolist()
                    elif all_aperiodic_params.ndim == 1 and len(all_aperiodic_params) == n_channels:
                        exponents = all_aperiodic_params.tolist()
                    else:
                        exponents = [1.0] * n_channels
                else:
                    exponents = [1.0] * n_channels

            if len(exponents) != n_channels:
                while len(exponents) < n_channels:
                    exponents.append(1.0)
                exponents = exponents[:n_channels]

            for ch_idx in range(n_channels):
                exponent = float(exponents[ch_idx])
                exponent = np.clip(exponent, 0.0, 5.0)
                is_good = (adjusted_good_min <= exponent <= adjusted_good_max)
                quality_flags.append(bool(is_good))

        except Exception as e:
            import traceback
            print(f"ERROR: Exception during FOOOF exponent extraction: {e}", file=sys.stderr)
            traceback.print_exc(file=sys.stderr)
            sys.stderr.flush()
            exponents = [1.0] * n_channels
            quality_flags = [True] * n_channels

        result = {
            'exponents': exponents,
            'quality_flags': quality_flags,
            'n_channels': n_channels,
            'freq_range': [float(fmin), float(fmax)]
        }

        if len(r_squared_values) == n_channels:
            r_squared_list = [None if np.isnan(x) else float(x) for x in r_squared_values]
            result['r_squared'] = r_squared_list
        if len(fit_errors) == n_channels:
            fit_errors_list = [None if np.isnan(x) else float(x) for x in fit_errors]
            result['fit_errors'] = fit_errors_list

        if warning_msg:
            result['warning'] = warning_msg

        return result

    except Exception as e:
        return {'error': f"An error occurred during FOOOF analysis: {str(e)}"}


def main():
    if len(sys.argv) < 2:
        result = {'error': 'Usage: python fooof_quality_analysis.py <input_json_file> [sampling_rate]'}
        print(json.dumps(result))
        sys.exit(1)

    input_file = sys.argv[1]
    sampling_rate = float(sys.argv[2]) if len(sys.argv) > 2 else 500.0

    try:
        with open(input_file, 'r') as f:
            input_data = json.load(f)

        eeg_data_array = input_data.get('eeg_data', [])
        channel_names = input_data.get('channel_names', [])
        if 'sampling_rate' in input_data:
            sampling_rate = float(input_data['sampling_rate'])

        if not eeg_data_array:
            print(json.dumps({'error': 'No EEG data found in input file'}))
            sys.exit(1)

        eeg_data = np.array(eeg_data_array)
        if eeg_data.ndim != 2:
            print(json.dumps({'error': f'Expected 2D array (channels x samples), got {eeg_data.ndim}D array'}))
            sys.exit(1)

        print(f"DEBUG: Input data shape: {eeg_data.shape}, Sampling rate: {sampling_rate} Hz", file=sys.stderr)
        sys.stderr.flush()

        result = analyze_signal_quality(eeg_data, sampling_rate, use_fast_mode=False)

        if channel_names and len(channel_names) == eeg_data.shape[0]:
            result['channel_names'] = channel_names

        print(json.dumps(result))
        sys.stdout.flush()

    except FileNotFoundError:
        print(json.dumps({'error': f'Input file not found: {input_file}'}))
        sys.exit(1)
    except json.JSONDecodeError as e:
        print(json.dumps({'error': f'Invalid JSON in input file: {str(e)}'}))
        sys.exit(1)
    except Exception as e:
        print(json.dumps({'error': f'Unexpected error: {str(e)}'}))
        import traceback
        traceback.print_exc(file=sys.stderr)
        sys.stderr.flush()
        sys.exit(1)


if __name__ == '__main__':
    main()

