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
    
    Args:
        data: 1D array of EEG samples for a single channel
        fs: Sampling frequency in Hz
        fmin: Minimum frequency (default: 1 Hz)
        fmax: Maximum frequency (default: 50 Hz)
    
    Returns:
        Tuple of (frequencies, power_spectrum)
    """
    # Use Welch's method with standard parameters for EEG
    # Standard practice: use 2-4 seconds of data per window, 50% overlap
    # This provides good balance between frequency resolution and statistical reliability
    nperseg = min(512, len(data) // 2)  # Larger windows for better frequency resolution
    if nperseg < 128:
        nperseg = 128  # Minimum: at least 2-3 seconds at typical sampling rates
    
    # Standard overlap: 50% for Welch's method (recommended)
    noverlap = nperseg // 2  # 50% overlap (standard for Welch)
    
    freqs, psd = welch(data, fs=fs, nperseg=nperseg, noverlap=noverlap, 
                       window='hann', scaling='density')
    
    # Filter to desired frequency range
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
        n_channels, n_samples = eeg_data.shape
        
        print(f"DEBUG: Fast analysis for {n_channels} channels...", file=sys.stderr)
        sys.stderr.flush()
        
        exponents = []
        quality_flags = []
        
        for ch_idx in range(n_channels):
            channel_data = eeg_data[ch_idx, :]
            
            # Remove NaN and infinite values (fast vectorized operation)
            valid_mask = ~(np.isnan(channel_data) | np.isinf(channel_data))
            if not np.any(valid_mask):
                exponents.append(0.0)
                quality_flags.append(False)
                continue
            
            channel_data = channel_data[valid_mask]
            
            if len(channel_data) < 32:
                # Not enough data
                exponents.append(1.0)  # Default exponent
                quality_flags.append(False)
                continue
            
            # Simple heuristic: estimate exponent from variance and frequency characteristics
            # Higher variance typically indicates better signal (not flat/noise)
            variance = np.var(channel_data)
            
            # Quick frequency domain check: compute FFT on small subset
            # Use even smaller subset for maximum speed (128 samples max)
            subset_size = min(128, len(channel_data))
            subset = channel_data[:subset_size]
            
            # Remove DC component (mean)
            subset = subset - np.mean(subset)
            
            # Compute FFT
            fft_data = np.fft.rfft(subset, n=subset_size)
            power_spectrum = np.abs(fft_data) ** 2
            
            # Estimate 1/f slope from power spectrum
            # Simple linear fit in log-log space for low frequencies
            freqs = np.fft.rfftfreq(subset_size, 1.0 / max(sampling_rate, 1.0))
            
            # Use frequencies between 1-30 Hz, avoid DC and very low frequencies
            freq_mask = (freqs >= 1.0) & (freqs <= min(30.0, sampling_rate / 2.0 - 1.0)) & (power_spectrum > 1e-10)
            
            valid_freqs = np.sum(freq_mask)
            if valid_freqs < 3:  # Need at least 3 points for fit
                # Not enough frequency points - use variance-based heuristic
                if variance > 1e-6:  # Reasonable signal variance
                    estimated_exponent = 1.5  # Default good exponent
                else:
                    estimated_exponent = 0.5  # Low variance = likely noise
            else:
                log_freqs = np.log10(freqs[freq_mask] + 1e-10)  # Avoid log(0)
                log_power = np.log10(power_spectrum[freq_mask] + 1e-10)
                
                # Simple linear fit for slope estimation
                try:
                    coeffs = np.polyfit(log_freqs, log_power, 1)
                    estimated_exponent = -coeffs[0]  # Negative of slope
                except:
                    # Fallback if polyfit fails
                    estimated_exponent = 1.0
            
            # Clamp exponent to reasonable range
            estimated_exponent = np.clip(estimated_exponent, 0.0, 5.0)
            
            exponents.append(float(estimated_exponent))
            
            # Quality metric: exponent between good_exponent_min and good_exponent_max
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
        return {
            'error': error_msg
        }


def analyze_signal_quality(eeg_data: np.ndarray, sampling_rate: float, 
                          fmin: float = 1.0, fmax: float = 30.0,  # Reduced from 50 to 30 Hz for speed
                          good_exponent_min: float = 0.7, good_exponent_max: float = 2.5,
                          use_fast_mode: bool = True) -> Dict[str, Any]:
    """
    Analyze signal quality for all channels.
    
    Note: For very low sampling rates (< 10 Hz), the thresholds are automatically
    adjusted to be more lenient, as FOOOF cannot reliably extract exponents at such low rates.
    """
    """
    Analyze signal quality for all channels.
    
    Args:
        eeg_data: 2D numpy array of shape (n_channels, n_samples)
        sampling_rate: Sampling frequency in Hz
        fmin: Minimum frequency for PSD calculation (default: 1 Hz)
        fmax: Maximum frequency for PSD calculation (default: 30 Hz)
        good_exponent_min: Minimum exponent value for "Good" quality (default: 0.7)
        good_exponent_max: Maximum exponent value for "Good" quality (default: 2.5)
        use_fast_mode: If True, use fast heuristic method instead of FOOOF (default: True)
    
    Returns:
        Dictionary containing analysis results
    """
    # Use fast mode by default for speed (much faster than FOOOF)
    if use_fast_mode:
        # Silent - no output to stdout
        return analyze_signal_quality_fast(eeg_data, sampling_rate, good_exponent_min, good_exponent_max)
    
    # Fall back to FOOOF if available and fast mode is disabled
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
        return {
            'error': error_msg
        }
    
    # Continue with FOOOF analysis (original code) - only if fast mode is disabled
    # Adjust thresholds for very low sampling rates
    # With sampling rate < 10 Hz, FOOOF cannot reliably extract exponents
    # Use more lenient thresholds to avoid false negatives
    adjusted_good_min = good_exponent_min
    adjusted_good_max = good_exponent_max
    if sampling_rate < 10.0:
        # For very low sampling rates, be more lenient
        # Accept lower exponents as they may be due to sampling rate limitations
        adjusted_good_min = 0.3  # Lower threshold
        adjusted_good_max = 3.0  # Higher threshold
        # Silent - no output to stdout
    
    # Check if sampling rate is too low for requested frequency range
    nyquist_freq = sampling_rate / 2.0
    warning_msg = None
    
    if fmax > nyquist_freq:
        # Adjust fmax to be below Nyquist frequency with safety margin
        old_fmax = fmax
        fmax = max(fmin + 1.0, nyquist_freq - 0.5)  # Keep at least 1 Hz range, stay 0.5 Hz below Nyquist
        warning_msg = f"Sampling rate ({sampling_rate:.2f} Hz) is too low for requested fmax ({old_fmax} Hz). " \
                     f"Adjusted fmax to {fmax:.2f} Hz (Nyquist: {nyquist_freq:.2f} Hz)."
        # Silent - no output to stdout
    
    if fmax <= fmin:
        return {
            'error': f'Invalid frequency range: fmin ({fmin} Hz) >= fmax ({fmax} Hz). Sampling rate too low ({sampling_rate:.2f} Hz).'
        }
    
    try:
        n_channels, n_samples = eeg_data.shape
        
        # Compute PSD for all channels
        # Silent - no output to stdout
        
        all_freqs = None
        all_psds = []
        
        for ch_idx in range(n_channels):
            # Silent - no output to stdout
            channel_data = eeg_data[ch_idx, :]
            
            # Remove NaN and infinite values
            channel_data = channel_data[~np.isnan(channel_data)]
            channel_data = channel_data[~np.isinf(channel_data)]
            
            if len(channel_data) < 32:
                # Not enough data, use dummy values (extremely reduced threshold from 64 to 32)
                # Silent - no output to stdout
                if all_freqs is None:
                    # Create dummy frequency array with fewer points for speed
                    all_freqs = np.linspace(fmin, fmax, 15)  # Extremely reduced from 25 to 15
                all_psds.append(np.ones_like(all_freqs) * 1e-10)  # Very low power
                continue
            
            freqs, psd = compute_psd_welch(channel_data, sampling_rate, fmin, fmax)
            
            if all_freqs is None:
                all_freqs = freqs
            else:
                # Ensure all channels use the same frequency array
                if len(freqs) != len(all_freqs):
                    # Interpolate to match
                    from scipy.interpolate import interp1d
                    interp_func = interp1d(freqs, psd, kind='linear', 
                                          bounds_error=False, fill_value=1e-10)
                    psd = interp_func(all_freqs)
            
            all_psds.append(psd)
        
        all_psds = np.array(all_psds)
        
        # Silent - no output to stdout
        
        # Initialize FOOOFGroup
        # Silent - no output to stdout
        
        # FOOOF parameters - stricter settings to avoid overfitting noise as peaks
        # When FOOOF captures too many noise peaks, it inflates the exponent
        # Use stricter parameters to only capture real oscillations
        # peak_width_limits: narrower range to avoid capturing noise (2-6 Hz is better)
        # min_peak_height: higher threshold to avoid noise (0.15 instead of 0.1)
        # peak_threshold: higher threshold for peak detection (2.5 instead of 2.0)
        # max_n_peaks: fewer peaks to avoid overfitting (3 instead of 4)
        # aperiodic_mode: 'fixed' for speed and reliability
        fg = FOOOF_GROUP_CLASS(peak_width_limits=[2, 6],  # Narrower range to avoid noise
                               min_peak_height=0.15,  # Higher threshold to avoid noise
                               peak_threshold=2.5,  # Higher threshold for peak detection
                               max_n_peaks=3,  # Fewer peaks to avoid overfitting
                               aperiodic_mode='fixed',  # Fixed mode for speed and reliability
                               verbose=False)
        
        # Fit FOOOF model to all channels
        # Silent - no output to stdout
        
        fg.fit(all_freqs, all_psds, freq_range=[fmin, fmax])
        
        # Silent - no output to stdout
        
        # Check for overfitting: if many channels have very high exponents (> 3.0), 
        # FOOOF may be capturing noise as peaks, which inflates the exponent
        # Silent - no output to stdout
        try:
            aperiodic_params = fg.get_params('aperiodic_params')
            if aperiodic_params is not None and len(aperiodic_params) > 0:
                exponents = aperiodic_params[:, 1]  # Extract exponents
                high_exponent_count = np.sum(exponents > 3.0)
                # Silent - no output to stdout
        except Exception:
            pass
        
        # Verify that FOOOF actually fitted and check results structure
        # Silent - no output to stdout
        
        # Extract aperiodic exponents using get_params (returns numpy array directly)
        # Silent - no output to stdout
        
        exponents = []
        quality_flags = []
        r_squared_values = []  # R² (goodness of fit) for each channel
        fit_errors = []  # Mean Absolute Error for each channel
        
        try:
            # In specparam 2.0, results are in fg.results.group_results
            # Each result has aperiodic_fit which is a tuple/list [offset, exponent] for 'fixed' mode
            if hasattr(fg, 'results') and hasattr(fg.results, 'group_results'):
                group_results = fg.results.group_results
                if group_results is not None and len(group_results) == n_channels:
                    for ch_idx in range(n_channels):
                        try:
                            result = group_results[ch_idx]
                            
                            # Extract fit quality metrics
                            r_squared = None
                            fit_error = None
                            if hasattr(result, 'metrics') and result.metrics is not None:
                                metrics = result.metrics
                                if isinstance(metrics, dict):
                                    r_squared = float(metrics.get('gof_rsquared', np.nan))
                                    fit_error = float(metrics.get('error_mae', np.nan))
                            
                            if hasattr(result, 'aperiodic_fit') and result.aperiodic_fit is not None:
                                aperiodic_fit = result.aperiodic_fit
                                # aperiodic_fit is typically [offset, exponent] for 'fixed' mode
                                if isinstance(aperiodic_fit, (list, tuple, np.ndarray)):
                                    aperiodic_array = np.array(aperiodic_fit, dtype=float).flatten()
                                    if len(aperiodic_array) >= 2:
                                        exponents.append(float(aperiodic_array[1]))  # Exponent is second element
                                    elif len(aperiodic_array) == 1:
                                        exponents.append(float(aperiodic_array[0]))
                                    else:
                                        exponents.append(1.0)
                                else:
                                    exponents.append(1.0)
                            else:
                                exponents.append(1.0)
                            
                            # Store fit quality metrics
                            r_squared_values.append(r_squared if r_squared is not None else np.nan)
                            fit_errors.append(fit_error if fit_error is not None else np.nan)
                        except Exception:
                            exponents.append(1.0)
                            r_squared_values.append(np.nan)
                            fit_errors.append(np.nan)
                else:
                    # Fallback: try get_params method (may work for some versions)
                    try:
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
                    except Exception:
                        exponents = [1.0] * n_channels
            else:
                # Fallback: try get_params method
                try:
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
                except Exception:
                    exponents = [1.0] * n_channels
            
            # Ensure we have the right number of exponents
            if len(exponents) != n_channels:
                # Silent - no output to stdout
                while len(exponents) < n_channels:
                    exponents.append(1.0)
                exponents = exponents[:n_channels]
            
            # Process each exponent
            for ch_idx in range(n_channels):
                # Silent - no output to stdout
                
                exponent = float(exponents[ch_idx])
                
                # Clamp to reasonable range
                exponent = np.clip(exponent, 0.0, 5.0)
                
                # Quality metric - use adjusted thresholds for low sampling rates
                is_good = (adjusted_good_min <= exponent <= adjusted_good_max)
                quality_flags.append(bool(is_good))
                
        except Exception as e:
            # Log error to stderr for debugging
            import traceback
            print(f"ERROR: Exception during FOOOF exponent extraction: {e}", file=sys.stderr)
            print(f"ERROR: Traceback:", file=sys.stderr)
            traceback.print_exc(file=sys.stderr)
            sys.stderr.flush()
            # Fallback: use default values
            exponents = [1.0] * n_channels
            quality_flags = [True] * n_channels
        
        # Silent - no output to stdout
        
        result = {
            'exponents': exponents,
            'quality_flags': quality_flags,
            'n_channels': n_channels,
            'freq_range': [float(fmin), float(fmax)]
        }
        
        # Add fit quality metrics if available
        # Convert NaN to None for JSON serialization (None becomes null in JSON)
        if len(r_squared_values) == n_channels:
            r_squared_list = []
            for x in r_squared_values:
                if np.isnan(x):
                    r_squared_list.append(None)
                else:
                    r_squared_list.append(float(x))
            result['r_squared'] = r_squared_list
        if len(fit_errors) == n_channels:
            fit_errors_list = []
            for x in fit_errors:
                if np.isnan(x):
                    fit_errors_list.append(None)
                else:
                    fit_errors_list.append(float(x))
            result['fit_errors'] = fit_errors_list
        
        if warning_msg:
            result['warning'] = warning_msg
        
        return result
        
    except Exception as e:
        error_msg = f"An error occurred during FOOOF analysis: {str(e)}"
        # Silent - no output to stdout (error returned in dict)
        return {
            'error': error_msg
        }


def main():
    """
    Main entry point for command-line usage.
    Reads EEG data from JSON input and outputs quality analysis results.
    """
    if len(sys.argv) < 2:
        result = {
            'error': 'Usage: python fooof_quality_analysis.py <input_json_file> [sampling_rate]'
        }
        print(json.dumps(result))
        sys.exit(1)
    
    input_file = sys.argv[1]
    sampling_rate = float(sys.argv[2]) if len(sys.argv) > 2 else 500.0
    
    try:
        # Read input JSON file
        with open(input_file, 'r') as f:
            input_data = json.load(f)
        
        # Extract EEG data and channel names
        eeg_data_array = input_data.get('eeg_data', [])
        channel_names = input_data.get('channel_names', [])
        if 'sampling_rate' in input_data:
            sampling_rate = float(input_data['sampling_rate'])
        
        if not eeg_data_array:
            result = {
                'error': 'No EEG data found in input file'
            }
            print(json.dumps(result))
            sys.exit(1)
        
        # Convert to numpy array
        # eeg_data is expected to be channels x samples
        eeg_data = np.array(eeg_data_array)
        
        if eeg_data.ndim != 2:
            result = {
                'error': f'Expected 2D array (channels x samples), got {eeg_data.ndim}D array'
            }
            print(json.dumps(result))
            sys.exit(1)
        
        print(f"DEBUG: Input data shape: {eeg_data.shape}, Sampling rate: {sampling_rate} Hz", file=sys.stderr)
        sys.stderr.flush()
        
        # Perform analysis - use FOOOF (user requested, regardless of time)
        result = analyze_signal_quality(eeg_data, sampling_rate, use_fast_mode=False)
        
        # Add channel names if available
        if channel_names and len(channel_names) == eeg_data.shape[0]:
            result['channel_names'] = channel_names
        
        # Output JSON result (only JSON to stdout, debug to stderr)
        print(json.dumps(result))
        sys.stdout.flush()
        
    except FileNotFoundError:
        result = {
            'error': f'Input file not found: {input_file}'
        }
        print(json.dumps(result))
        sys.exit(1)
    except json.JSONDecodeError as e:
        result = {
            'error': f'Invalid JSON in input file: {str(e)}'
        }
        print(json.dumps(result))
        sys.exit(1)
    except Exception as e:
        result = {
            'error': f'Unexpected error: {str(e)}'
        }
        print(json.dumps(result))
        import traceback
        traceback.print_exc(file=sys.stderr)
        sys.stderr.flush()
        sys.exit(1)


if __name__ == '__main__':
    main()

