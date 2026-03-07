#!/usr/bin/env python3
"""
Example usage of signal_quality.py module
"""

import numpy as np
from signal_quality import SignalQualityAnalyzer, analyze_signal_quality

# Example 1: Using the convenience function
print("=" * 60)
print("Example 1: Using convenience function")
print("=" * 60)

# Create synthetic EEG data
np.random.seed(42)
n_channels = 64
n_samples = 10000
sampling_rate = 500.0

# Generate data with varying signal quality
eeg_data = np.random.randn(n_channels, n_samples) * 10

# Add realistic 1/f structure to some channels (good quality)
for ch in range(0, n_channels, 8):  # Every 8th channel
    t = np.arange(n_samples) / sampling_rate
    # Add alpha band activity (8-12 Hz)
    eeg_data[ch, :] += 5 * np.sin(2 * np.pi * 10 * t)
    # Add some low-frequency drift
    eeg_data[ch, :] += 2 * np.sin(2 * np.pi * 0.5 * t)

# Create standard EEG channel names
channel_names = [
    'Fp1', 'Fp2', 'F7', 'F3', 'Fz', 'F4', 'F8', 'T7',
    'C3', 'Cz', 'C4', 'T8', 'P7', 'P3', 'Pz', 'P4', 'P8',
    'O1', 'Oz', 'O2'
] * 3 + ['Ch' + str(i) for i in range(60, 64)]  # Pad to 64 channels

# Analyze using convenience function
results = analyze_signal_quality(
    eeg_data=eeg_data,
    sampling_rate=sampling_rate,
    channel_names=channel_names,
    freq_range=(2.0, 40.0),
    return_dataframe=True,
    verbose=True
)

print("\nResults:")
print(results.head(20))
print(f"\nSummary:")
print(f"  Total channels: {len(results)}")
print(f"  Good channels: {(results['quality_status'] == 'Good').sum()}")
print(f"  Bad channels: {(results['quality_status'] == 'Bad').sum()}")

# Example 2: Using the class directly with custom parameters
print("\n" + "=" * 60)
print("Example 2: Using SignalQualityAnalyzer class with custom parameters")
print("=" * 60)

analyzer = SignalQualityAnalyzer(
    sampling_rate=sampling_rate,
    freq_range=(1.0, 30.0),  # Custom frequency range
    good_exponent_min=0.5,   # More lenient thresholds
    good_exponent_max=3.0,
    bad_exponent_threshold_low=0.3,
    bad_exponent_threshold_high=4.0,
    verbose=True
)

results2 = analyzer.analyze(
    eeg_data=eeg_data,
    channel_names=channel_names,
    return_dataframe=True
)

print(f"\nResults with custom parameters:")
print(f"  Good channels: {(results2['quality_status'] == 'Good').sum()}")
print(f"  Bad channels: {(results2['quality_status'] == 'Bad').sum()}")

# Example 3: Return as list of dictionaries
print("\n" + "=" * 60)
print("Example 3: Returning list of dictionaries (no pandas)")
print("=" * 60)

results3 = analyze_signal_quality(
    eeg_data=eeg_data[:, :5000],  # Use subset of data
    sampling_rate=sampling_rate,
    channel_names=channel_names[:10],  # First 10 channels
    return_dataframe=False,  # Return list instead
    verbose=False
)

print(f"\nFirst 5 results (as dictionaries):")
for r in results3[:5]:
    print(f"  {r['channel_name']}: {r['quality_status']} "
          f"(exponent: {r['aperiodic_exponent']:.3f})")

