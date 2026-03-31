#!/usr/bin/env python3
"""
CSV EEG Data Loader with FOOOF Signal Quality Analysis

This script loads CSV files containing EEG data, performs FOOOF analysis,
and outputs the results as JSON for the C++ application.
"""

import sys
import json
import csv
import numpy as np
import time

from channel_positions import resolve_channel_positions

# Try to import FOOOF analysis module
FOOOF_AVAILABLE = False
FOOOF_IMPORT_ERROR = None

try:
    from fooof_quality_analysis import analyze_signal_quality
    FOOOF_AVAILABLE = True
except ImportError as e:
    FOOOF_IMPORT_ERROR = str(e)
    print(f"DEBUG: Failed to import fooof_quality_analysis: {e}", file=sys.stderr)
    sys.stderr.flush()

def load_csv_eeg_data(csv_file_path: str, expected_sampling_rate: float = None):
    """
    Load EEG data from a CSV file.
    
    Args:
        csv_file_path: Path to the CSV file
        expected_sampling_rate: Expected sampling rate in Hz (optional, will be estimated if not provided)
    
    Returns:
        Tuple of (eeg_data, channel_names, sampling_rate, timestamps, total_duration, fooof_results)
        - eeg_data: 2D numpy array (n_samples x n_channels)
        - channel_names: List of channel names
        - sampling_rate: Sampling rate in Hz
        - timestamps: Array of timestamps
        - total_duration: Total duration in seconds
        - fooof_results: Dictionary with FOOOF analysis results (or None)
    """
    print(f"DEBUG: Loading CSV file: {csv_file_path}", file=sys.stderr)
    sys.stderr.flush()
    
    eeg_data_list = []
    channel_names = []
    timestamps = []
    
    try:
        with open(csv_file_path, 'r', encoding='utf-8') as f:
            reader = csv.reader(f)
            
            # Read header
            header = next(reader)
            header = [h.strip() for h in header]
            
            # Identify columns
            time_column_idx = -1
            marker_column_idx = -1
            eeg_column_indices = []
            
            for i, col_name in enumerate(header):
                col_lower = col_name.lower()
                if col_lower in ['time', 'timestamp', 'sec', 'seconds', 't']:
                    time_column_idx = i
                elif col_lower in ['marker', 'trigger', 'event', 'status']:
                    marker_column_idx = i
                else:
                    # Assume it's an EEG channel
                    eeg_column_indices.append(i)
                    channel_names.append(col_name)
                    eeg_data_list.append([])
            
            if len(eeg_column_indices) == 0:
                raise ValueError("No EEG channels found in CSV file")
            
            print(f"DEBUG: Found {len(eeg_column_indices)} EEG channels", file=sys.stderr)
            sys.stderr.flush()
            
            # Read data rows
            row_count = 0
            for row in reader:
                if len(row) < len(header):
                    continue
                
                # Read timestamp if available
                if time_column_idx >= 0:
                    try:
                        timestamp = float(row[time_column_idx])
                        timestamps.append(timestamp)
                    except (ValueError, IndexError):
                        # If timestamp parsing fails, use row index
                        timestamps.append(row_count)
                else:
                    timestamps.append(row_count)
                
                # Read EEG data
                for ch_idx, col_idx in enumerate(eeg_column_indices):
                    try:
                        value = float(row[col_idx])
                        eeg_data_list[ch_idx].append(value)
                    except (ValueError, IndexError):
                        eeg_data_list[ch_idx].append(0.0)
                
                row_count += 1
            
            print(f"DEBUG: Loaded {row_count} samples", file=sys.stderr)
            sys.stderr.flush()
        
        # Convert to numpy arrays
        eeg_data_array = np.array(eeg_data_list, dtype=np.float32)  # Shape: (n_channels, n_samples)
        
        # Calculate sampling rate
        if len(timestamps) > 1:
            time_diff = timestamps[-1] - timestamps[0]
            if time_diff > 0:
                sampling_rate = (len(timestamps) - 1) / time_diff
            else:
                # Fallback: assume 250 Hz if we can't determine from timestamps
                sampling_rate = expected_sampling_rate if expected_sampling_rate else 250.0
                print(f"WARNING: Could not determine sampling rate from timestamps, using {sampling_rate} Hz", file=sys.stderr)
        else:
            sampling_rate = expected_sampling_rate if expected_sampling_rate else 250.0
            print(f"WARNING: Not enough samples to determine sampling rate, using {sampling_rate} Hz", file=sys.stderr)
        
        sys.stderr.flush()
        
        total_duration = len(timestamps) / sampling_rate if sampling_rate > 0 else 0.0
        
        # Keep as (n_channels, n_samples) for JSON serialization (same format as xdf_loader.py)
        # This matches the JUCE Recording structure where eeg_data is channels x samples
        eeg_data_for_json = eeg_data_array.tolist()
        
        # Convert timestamps to list
        timestamps_list = timestamps
        
        # Run FOOOF analysis if available
        fooof_results = None
        if FOOOF_AVAILABLE:
            try:
                print(f"DEBUG: Running FOOOF on CSV data ({sampling_rate} Hz, {eeg_data_array.shape[1]} samples)...", file=sys.stderr)
                sys.stderr.flush()
                
                # Limit data size to prevent memory issues
                MAX_SAMPLES_FOR_FOOOF = 500000
                eeg_data_for_fooof = eeg_data_array.copy()
                if eeg_data_for_fooof.shape[1] > MAX_SAMPLES_FOR_FOOOF:
                    print(f"DEBUG: Limiting FOOOF data to {MAX_SAMPLES_FOR_FOOOF} samples per channel", file=sys.stderr)
                    sys.stderr.flush()
                    eeg_data_for_fooof = eeg_data_for_fooof[:, :MAX_SAMPLES_FOR_FOOOF]
                
                # Run FOOOF analysis
                try:
                    fooof_results = analyze_signal_quality(
                        eeg_data_for_fooof,
                        sampling_rate,
                        use_fast_mode=False
                    )
                    print(f"DEBUG: FOOOF analysis completed successfully", file=sys.stderr)
                    sys.stderr.flush()
                except (MemoryError, SystemError, Exception) as inner_e:
                    print(f"ERROR: FOOOF analysis failed: {inner_e}", file=sys.stderr)
                    sys.stderr.flush()
                    fooof_results = None
            except Exception as e:
                print(f"ERROR: FOOOF analysis error: {e}", file=sys.stderr)
                sys.stderr.flush()
                fooof_results = None
        else:
            print(f"WARNING: FOOOF analysis not available: {FOOOF_IMPORT_ERROR}", file=sys.stderr)
            sys.stderr.flush()
        
        return eeg_data_for_json, channel_names, sampling_rate, timestamps_list, total_duration, fooof_results
        
    except Exception as e:
        print(f"ERROR: Error loading CSV file: {e}", file=sys.stderr)
        sys.stderr.flush()
        raise

def decimate_data(eeg_data, target_samples=2000000):
    """
    Decimate data if it's too large for JSON serialization.
    
    Args:
        eeg_data: List of lists (n_samples x n_channels)
        target_samples: Maximum number of samples to keep
    
    Returns:
        Decimated eeg_data and new sampling rate
    """
    if len(eeg_data) <= target_samples:
        return eeg_data, None
    
    decimation_factor = len(eeg_data) // target_samples + 1
    decimated_data = eeg_data[::decimation_factor]
    return decimated_data, decimation_factor

if __name__ == "__main__":
    if len(sys.argv) < 2:
        output = {"error": "Usage: python csv_loader.py <csv_file_path> [sampling_rate]"}
        print(json.dumps(output))
        sys.exit(1)
    
    csv_file_path = sys.argv[1]
    expected_sampling_rate = float(sys.argv[2]) if len(sys.argv) > 2 else None
    
    try:
        print("DEBUG: Starting CSV loading process...", file=sys.stderr)
        sys.stderr.flush()
        
        eeg_data, channel_names, sampling_rate, timestamps, total_duration, fooof_results = load_csv_eeg_data(
            csv_file_path, expected_sampling_rate
        )
        
        # eeg_data is now (channels, samples) format
        num_channels = len(eeg_data)
        num_samples = len(eeg_data[0]) if num_channels > 0 else 0
        print(f"DEBUG: CSV file loaded. Data shape: {num_channels} channels x {num_samples} samples", file=sys.stderr)
        sys.stderr.flush()
        
        # Decimate if necessary
        original_samples = num_samples
        eeg_data, decimation_factor = decimate_data(eeg_data)
        if decimation_factor:
            # After decimation, recalculate dimensions
            num_channels_after = len(eeg_data)
            num_samples_after = len(eeg_data[0]) if num_channels_after > 0 else 0
            new_sampling_rate = sampling_rate / decimation_factor
            print(f"DEBUG: Data too large for JSON. Decimated by factor {decimation_factor}. New shape: {num_channels_after} channels x {num_samples_after} samples, new sampling rate: {new_sampling_rate:.2f} Hz", file=sys.stderr)
            sys.stderr.flush()
        else:
            new_sampling_rate = sampling_rate
        
        print("DEBUG: Serializing to JSON...", file=sys.stderr)
        sys.stderr.flush()
        
        json_serialization_start_time = time.time()

        # Resolve 10-20 positions for all channels (normalized head coordinates)
        channel_positions = resolve_channel_positions(channel_names)

        output = {
            "eeg_data": eeg_data,
            "channel_names": channel_names,
            "sampling_rate": new_sampling_rate,
            "timestamps": timestamps[::decimation_factor] if decimation_factor and len(timestamps) > 0 else timestamps,
            "original_total_duration": total_duration,
            "fooof_quality_analysis": fooof_results,  # Include FOOOF results in JSON
            "channel_positions": channel_positions,
            "error": None
        }
        json_output = json.dumps(output)
        print(f"DEBUG: JSON dump complete. JSON string length: {len(json_output)}", file=sys.stderr)
        sys.stderr.flush()
        print(f"DEBUG: JSON serialization took {time.time() - json_serialization_start_time:.2f} seconds.", file=sys.stderr)
        sys.stderr.flush()
        
        # ONLY JSON goes to stdout
        print(json_output)
        sys.stdout.flush()
        print("DEBUG: JSON serialization complete.", file=sys.stderr)
        sys.stderr.flush()
        
    except FileNotFoundError as e:
        output = {"error": str(e)}
        json_output = json.dumps(output)
        print(json_output)
        sys.stdout.flush()
        sys.stderr.write(f"ERROR: {str(e)}\n")
        sys.stderr.flush()
        sys.exit(1)
    except ValueError as e:
        output = {"error": str(e)}
        json_output = json.dumps(output)
        print(json_output)
        sys.stdout.flush()
        sys.stderr.write(f"ERROR: {str(e)}\n")
        sys.stderr.flush()
        sys.exit(1)
    except Exception as e:
        output = {"error": f"Unexpected error: {str(e)}"}
        json_output = json.dumps(output)
        print(json_output)
        sys.stdout.flush()
        sys.stderr.write(f"ERROR: {str(e)}\n")
        sys.stderr.flush()
        sys.exit(1)

