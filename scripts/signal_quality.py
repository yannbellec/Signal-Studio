#!/usr/bin/env python3
"""
Signal Quality Index Module for EEG Analysis
Based on 1/f aperiodic signal slope analysis (Voytek et al., 2015)

This module calculates a Signal Quality Index (SQI) for EEG channels using
spectral parameterization to estimate electrode impedance and signal quality.
"""

import numpy as np
from scipy.signal import welch
from typing import Dict, List, Tuple, Optional, Union
import sys

# Try to import specparam (new name) or fooof (old name)
try:
    from specparam import SpectralGroupModel as SpectralGroup
    SPECPARAM_AVAILABLE = True
    SPECPARAM_NAME = "specparam"
except ImportError:
    try:
        from fooof import FOOOFGroup as SpectralGroup
        SPECPARAM_AVAILABLE = True
        SPECPARAM_NAME = "fooof"
    except ImportError:
        SPECPARAM_AVAILABLE = False
        SPECPARAM_NAME = None
        SpectralGroup = None

# Try to import pandas for structured output
try:
    import pandas as pd
    PANDAS_AVAILABLE = True
except ImportError:
    PANDAS_AVAILABLE = False


class SignalQualityAnalyzer:
    """
    Analyzes EEG signal quality using 1/f aperiodic slope analysis.
    
    Based on research by Dr. Bradley Voytek showing that the aperiodic
    exponent (1/f slope) correlates with electrode impedance and signal quality.
    """
    
    def __init__(self, 
                 sampling_rate: float,
                 freq_range: Tuple[float, float] = (2.0, 40.0),
                 good_exponent_min: float = 0.7,
                 good_exponent_max: float = 2.5,
                 bad_exponent_threshold_low: float = 0.5,
                 bad_exponent_threshold_high: float = 3.0,
                 verbose: bool = False):
        """
        Initialize the Signal Quality Analyzer.
        
        Args:
            sampling_rate: Sampling frequency in Hz
            freq_range: Frequency range for analysis (fmin, fmax) in Hz
            good_exponent_min: Minimum exponent for "Good" quality (default: 0.7)
            good_exponent_max: Maximum exponent for "Good" quality (default: 2.5)
            bad_exponent_threshold_low: Threshold below which signal is "Bad" (default: 0.5)
            bad_exponent_threshold_high: Threshold above which signal is "Bad" (default: 3.0)
            verbose: Whether to print progress messages
        """
        if not SPECPARAM_AVAILABLE:
            raise ImportError(
                "Neither 'specparam' nor 'fooof' library is installed. "
                "Please install with: pip install specparam"
            )
        
        self.sampling_rate = sampling_rate
        self.freq_range = freq_range
        self.good_exponent_min = good_exponent_min
        self.good_exponent_max = good_exponent_max
        self.bad_exponent_threshold_low = bad_exponent_threshold_low
        self.bad_exponent_threshold_high = bad_exponent_threshold_high
        self.verbose = verbose
        
        # Check if sampling rate is sufficient for requested frequency range
        nyquist_freq = sampling_rate / 2.0
        if freq_range[1] > nyquist_freq:
            adjusted_fmax = max(freq_range[0] + 1.0, nyquist_freq - 0.5)
            if self.verbose:
                print(f"WARNING: Sampling rate ({sampling_rate:.2f} Hz) is too low for "
                      f"requested fmax ({freq_range[1]} Hz). "
                      f"Adjusted fmax to {adjusted_fmax:.2f} Hz (Nyquist: {nyquist_freq:.2f} Hz).",
                      file=sys.stderr)
            self.freq_range = (freq_range[0], adjusted_fmax)
    
    def compute_psd(self, data: np.ndarray, channel_idx: Optional[int] = None) -> Tuple[np.ndarray, np.ndarray]:
        """
        Compute Power Spectral Density using Welch's method.
        
        Args:
            data: 1D array of EEG samples for a single channel
            channel_idx: Optional channel index for error messages
        
        Returns:
            Tuple of (frequencies, power_spectrum)
        """
        # Remove NaN and infinite values
        valid_data = data[~(np.isnan(data) | np.isinf(data))]
        
        if len(valid_data) < 32:
            if self.verbose and channel_idx is not None:
                print(f"WARNING: Channel {channel_idx} has insufficient data "
                      f"({len(valid_data)} samples)", file=sys.stderr)
            # Return empty arrays if insufficient data
            return np.array([]), np.array([])
        
        # Calculate optimal window size for Welch's method
        # Use larger windows for better frequency resolution
        nperseg = min(256, len(valid_data) // 2)
        if nperseg < 64:
            nperseg = 64  # Minimum window size
        
        # Use moderate overlap for better resolution
        noverlap = nperseg // 4  # 25% overlap
        
        # Compute PSD using Welch's method
        freqs, psd = welch(valid_data, 
                          fs=self.sampling_rate,
                          nperseg=nperseg,
                          noverlap=noverlap,
                          window='hann',
                          scaling='density')
        
        # Filter to desired frequency range
        freq_mask = (freqs >= self.freq_range[0]) & (freqs <= self.freq_range[1])
        freqs = freqs[freq_mask]
        psd = psd[freq_mask]
        
        return freqs, psd
    
    def analyze(self, 
                eeg_data: np.ndarray,
                channel_names: Optional[List[str]] = None,
                return_dataframe: bool = True) -> Union['pd.DataFrame', List[Dict]]:
        """
        Analyze signal quality for all channels.
        
        Args:
            eeg_data: 2D numpy array of shape (n_channels, n_samples)
            channel_names: Optional list of channel names (length must match n_channels)
            return_dataframe: If True, return pandas DataFrame; if False, return list of dicts
        
        Returns:
            DataFrame or list of dictionaries containing:
            - Channel index/name
            - Aperiodic exponent (1/f slope)
            - Quality status ("Good" or "Bad")
        """
        if eeg_data.ndim != 2:
            raise ValueError(f"Expected 2D array (channels x samples), got {eeg_data.ndim}D array")
        
        n_channels, n_samples = eeg_data.shape
        
        if channel_names is not None and len(channel_names) != n_channels:
            raise ValueError(f"Number of channel names ({len(channel_names)}) "
                           f"does not match number of channels ({n_channels})")
        
        if self.verbose:
            print(f"Computing PSD for {n_channels} channels...", file=sys.stderr)
            sys.stderr.flush()
        
        # Step 1: Compute PSD for all channels
        all_freqs = None
        all_psds = []
        
        for ch_idx in range(n_channels):
            channel_data = eeg_data[ch_idx, :]
            freqs, psd = self.compute_psd(channel_data, channel_idx=ch_idx)
            
            if len(freqs) == 0:
                # Insufficient data - use placeholder
                if all_freqs is None:
                    all_freqs = np.linspace(self.freq_range[0], self.freq_range[1], 15)
                all_psds.append(np.ones_like(all_freqs) * 1e-10)
                continue
            
            if all_freqs is None:
                all_freqs = freqs
            else:
                # Ensure all channels use the same frequency array
                if len(freqs) != len(all_freqs):
                    from scipy.interpolate import interp1d
                    interp_func = interp1d(freqs, psd, kind='linear',
                                          bounds_error=False, fill_value=1e-10)
                    psd = interp_func(all_freqs)
            
            all_psds.append(psd)
        
        all_psds = np.array(all_psds)
        
        if self.verbose:
            print(f"PSD computed. Shape: {all_psds.shape}, "
                  f"Frequency range: {all_freqs[0]:.2f}-{all_freqs[-1]:.2f} Hz",
                  file=sys.stderr)
            print(f"Fitting spectral parameterization model...", file=sys.stderr)
            sys.stderr.flush()
        
        # Step 2: Initialize and fit spectral parameterization model
        # Use lenient parameters to handle various signal qualities
        spectral_group = SpectralGroup(
            peak_width_limits=[1.5, 12],
            min_peak_height=0.05,
            peak_threshold=1.5,
            max_n_peaks=5,
            aperiodic_mode='fixed',  # Fixed mode: only offset and exponent
            verbose=False
        )
        
        # Fit model to all channels
        spectral_group.fit(all_freqs, all_psds, freq_range=self.freq_range)
        
        if self.verbose:
            print("Extracting aperiodic exponents...", file=sys.stderr)
            sys.stderr.flush()
        
        # Step 3: Extract aperiodic exponents
        try:
            # get_params('aperiodic_params') returns numpy array of shape (n_channels, 2)
            # Each row is [offset, exponent] for 'fixed' mode
            all_aperiodic_params = spectral_group.get_params('aperiodic_params')
            
            if all_aperiodic_params is None:
                raise ValueError("Failed to extract aperiodic parameters from model")
            
            # Convert to numpy array if not already
            all_aperiodic_params = np.array(all_aperiodic_params, dtype=float)
            
            # Extract exponents from second column (index 1)
            if all_aperiodic_params.ndim == 2 and all_aperiodic_params.shape[0] == n_channels:
                exponents = all_aperiodic_params[:, 1].tolist()
            elif all_aperiodic_params.ndim == 1 and len(all_aperiodic_params) == n_channels:
                exponents = all_aperiodic_params.tolist()
            else:
                # Fallback: extract channel by channel
                exponents = []
                for ch_idx in range(n_channels):
                    try:
                        params = spectral_group.get_params('aperiodic_params', ch_idx)
                        if params is not None:
                            params_array = np.array(params, dtype=float).flatten()
                            if len(params_array) >= 2:
                                exponents.append(float(params_array[1]))
                            elif len(params_array) == 1:
                                exponents.append(float(params_array[0]))
                            else:
                                exponents.append(np.nan)
                        else:
                            exponents.append(np.nan)
                    except:
                        exponents.append(np.nan)
        except Exception as e:
            if self.verbose:
                print(f"ERROR: Failed to extract exponents: {e}", file=sys.stderr)
                import traceback
                traceback.print_exc(file=sys.stderr)
            # Fallback: use NaN for all channels
            exponents = [np.nan] * n_channels
        
        # Step 4: Apply quality heuristic
        results = []
        for ch_idx in range(n_channels):
            exponent = exponents[ch_idx]
            
            # Handle NaN values (fitting errors)
            if np.isnan(exponent):
                quality_status = "Bad"
                exponent = np.nan
            # Check if exponent is in good range
            elif self.good_exponent_min <= exponent <= self.good_exponent_max:
                quality_status = "Good"
            # Check if exponent indicates bad signal
            elif exponent < self.bad_exponent_threshold_low or exponent > self.bad_exponent_threshold_high:
                quality_status = "Bad"
            else:
                # Borderline cases - could be considered "Good" or "Bad" depending on context
                # Default to "Bad" for safety
                quality_status = "Bad"
            
            # Create result entry
            result_entry = {
                'channel_index': ch_idx,
                'channel_name': channel_names[ch_idx] if channel_names else f"Channel_{ch_idx}",
                'aperiodic_exponent': exponent,
                'quality_status': quality_status
            }
            results.append(result_entry)
        
        # Step 5: Return structured output
        if return_dataframe and PANDAS_AVAILABLE:
            df = pd.DataFrame(results)
            return df
        else:
            if return_dataframe and not PANDAS_AVAILABLE:
                if self.verbose:
                    print("WARNING: pandas not available, returning list of dictionaries", file=sys.stderr)
            return results


def analyze_signal_quality(eeg_data: np.ndarray,
                          sampling_rate: float,
                          channel_names: Optional[List[str]] = None,
                          freq_range: Tuple[float, float] = (2.0, 40.0),
                          return_dataframe: bool = True,
                          verbose: bool = False) -> Union['pd.DataFrame', List[Dict]]:
    """
    Convenience function for signal quality analysis.
    
    Args:
        eeg_data: 2D numpy array of shape (n_channels, n_samples)
        sampling_rate: Sampling frequency in Hz
        channel_names: Optional list of channel names
        freq_range: Frequency range for analysis (fmin, fmax) in Hz
        return_dataframe: If True, return pandas DataFrame; if False, return list of dicts
        verbose: Whether to print progress messages
    
    Returns:
        DataFrame or list of dictionaries with analysis results
    """
    analyzer = SignalQualityAnalyzer(
        sampling_rate=sampling_rate,
        freq_range=freq_range,
        verbose=verbose
    )
    
    return analyzer.analyze(
        eeg_data=eeg_data,
        channel_names=channel_names,
        return_dataframe=return_dataframe
    )


# Example usage
if __name__ == "__main__":
    # Example: Create synthetic EEG data
    np.random.seed(42)
    n_channels = 64
    n_samples = 5000
    sampling_rate = 500.0
    
    # Generate synthetic data with different signal qualities
    eeg_data = np.random.randn(n_channels, n_samples)
    
    # Add some channels with good signal (realistic 1/f slope)
    for ch in range(0, n_channels, 4):
        # Add some structure to make it more realistic
        t = np.arange(n_samples) / sampling_rate
        eeg_data[ch, :] += 0.5 * np.sin(2 * np.pi * 10 * t)  # 10 Hz component
    
    # Create channel names
    channel_names = [f"Ch{i+1}" for i in range(n_channels)]
    
    # Analyze
    print("Analyzing signal quality...")
    results = analyze_signal_quality(
        eeg_data=eeg_data,
        sampling_rate=sampling_rate,
        channel_names=channel_names,
        verbose=True
    )
    
    # Display results
    if isinstance(results, list):
        print("\nResults:")
        for r in results[:10]:  # Show first 10
            print(f"  {r['channel_name']}: {r['quality_status']} (exponent: {r['aperiodic_exponent']:.3f})")
    else:
        print("\nResults DataFrame:")
        print(results.head(10))
        print(f"\nSummary:")
        print(f"  Good channels: {(results['quality_status'] == 'Good').sum()}")
        print(f"  Bad channels: {(results['quality_status'] == 'Bad').sum()}")

