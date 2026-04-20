#!/usr/bin/env python3
"""
Standalone Python script to generate EEG topoplot with 64 standard channels.
Uses MNE to create proper electrode positions based on 10-05 standard montage.
"""

import numpy as np
import json
import os

def estimate_position_from_name(ch_name):
    """Estimate 3D position from channel name (fallback when MNE unavailable)"""
    # This is a simplified heuristic - real positions come from MNE
    # Based on standard 10-05 naming conventions
    ch_upper = ch_name.upper()
    
    # Default sphere radius (standard head radius in MNE)
    radius = 0.095
    
    # Determine approximate elevation (phi) from name
    if 'FP' in ch_upper or ch_upper.startswith('FP'):
        phi = 0.2  # Anterior
    elif 'AF' in ch_upper:
        phi = 0.3
    elif ch_upper.startswith('F') and 'Z' not in ch_upper and 'C' not in ch_upper and 'T' not in ch_upper:
        phi = 0.4
    elif 'FC' in ch_upper or 'FT' in ch_upper:
        phi = 0.5
    elif ch_upper.startswith('C') and 'Z' not in ch_upper and 'P' not in ch_upper:
        phi = 0.6
    elif 'CP' in ch_upper or 'TP' in ch_upper:
        phi = 0.7
    elif ch_upper.startswith('P') and 'Z' not in ch_upper and 'O' not in ch_upper:
        phi = 0.8
    elif 'PO' in ch_upper:
        phi = 0.9
    elif ch_upper.startswith('O') or 'OI' in ch_upper or 'IZ' in ch_upper:
        phi = 1.0
    else:
        phi = 0.6  # Default
    
    # Determine azimuth (theta) - left/right
    if 'Z' in ch_upper or ch_upper.endswith('Z'):
        theta = 0.0  # Midline
    elif any(x in ch_upper for x in ['1', '3', '5', '7', '9']):
        theta = -np.pi / 3  # Left
    elif any(x in ch_upper for x in ['2', '4', '6', '8', '10']):
        theta = np.pi / 3  # Right
    else:
        theta = 0.0
    
    # Convert spherical to 3D cartesian
    x = radius * np.sin(phi) * np.cos(theta)
    y = radius * np.sin(phi) * np.sin(theta)
    z = radius * np.cos(phi)
    
    return (x, y, z)

# List of 64 standard EEG channel names (10-05 system)
channel_names_64 = [
    # Frontal
    'Fp1', 'Fpz', 'Fp2',
    'AF7', 'AF3', 'AFz', 'AF4', 'AF8',
    # Frontal
    'F9', 'F7', 'F5', 'F3', 'F1', 'Fz', 'F2', 'F4', 'F6', 'F8', 'F10',
    # Frontotemporal
    'FT9', 'FT7', 'FC5', 'FC3', 'FC1', 'FCz', 'FC2', 'FC4', 'FC6', 'FT8', 'FT10',
    # Central
    'T9', 'T7', 'C5', 'C3', 'C1', 'Cz', 'C2', 'C4', 'C6', 'T8', 'T10',
    # Centroparietal
    'TP9', 'TP7', 'CP5', 'CP3', 'CP1', 'CPz', 'CP2', 'CP4', 'CP6', 'TP8', 'TP10',
    # Parietal
    'P9', 'P7', 'P5', 'P3', 'P1', 'Pz', 'P2', 'P4', 'P6', 'P8', 'P10',
    # Parieto-occipital
    'PO9', 'PO7', 'PO3', 'POz', 'PO4', 'PO8', 'PO10',
    # Occipital
    'O1', 'Oz', 'O2', 'OI1', 'OI2', 'Iz'
]

# Ensure we have exactly 64 channels
if len(channel_names_64) < 64:
    additional_channels = ['I1', 'I2']
    channel_names_64.extend(additional_channels[:64 - len(channel_names_64)])
elif len(channel_names_64) > 64:
    channel_names_64 = channel_names_64[:64]

print(f"Using {len(channel_names_64)} channels:")
print(", ".join(channel_names_64))

# Try to use MNE, but fallback to manual calculation if it fails
try:
    import mne
    import matplotlib.pyplot as plt
    
    print("\nAttempting to use MNE...")
    
    # Create MNE info object
    info = mne.create_info(
        ch_names=channel_names_64,
        sfreq=500.0,  # Dummy sampling rate
        ch_types='eeg'
    )
    
    # Load standard 10-05 montage
    montage = mne.channels.make_standard_montage('standard_1005')
    
    # Apply montage to info
    info.set_montage(montage)
    
    # Create a figure
    fig, ax = plt.subplots(figsize=(12, 10))
    
    # Plot sensors with names
    mne.viz.plot_sensors(
        info,
        kind='topomap',
        show_names=True,
        axes=ax,
        ch_type='eeg',
        title='EEG Topoplot - 64 Standard Channels (10-05 System)'
    )
    
    # Save the figure
    plt.tight_layout()
    plt.savefig('topoplot_64channels.png', dpi=300, bbox_inches='tight')
    print("\nTopoplot saved as 'topoplot_64channels.png'")
    
    # Get the 3D positions from montage
    pos_3d = montage.get_positions()['ch_pos']
    use_mne = True
    
except Exception as e:
    print(f"\nMNE import/usage failed: {e}")
    print("Using manual calculation based on standard 10-05 positions...")
    use_mne = False
    
    # Calculate positions for all channels using heuristic
    pos_3d = {}
    for ch_name in channel_names_64:
        pos_3d[ch_name] = estimate_position_from_name(ch_name)

# Extract and print the positions for use in C++ code
print("\n=== Electrode Positions (normalized 0-1, for C++ code) ===")
print("// Format: {\"ChannelName\", {x, y}}")
print("// These positions use azimuthal equidistant projection")
print("std::map<juce::String, std::pair<float, float>> standardPositions = {")

# Convert 3D to 2D using azimuthal equidistant projection
pos_2d_dict = {}

for ch_name in channel_names_64:
    if ch_name in pos_3d:
        x_3d, y_3d, z_3d = pos_3d[ch_name]
        
        # Convert 3D cartesian to spherical coordinates
        r = np.sqrt(x_3d**2 + y_3d**2 + z_3d**2)
        
        if r > 0:
            # Spherical coordinates
            theta = np.arctan2(y_3d, x_3d)  # Azimuth (longitude)
            phi = np.arccos(np.clip(z_3d / r, -1, 1))  # Elevation (colatitude)
            
            # Azimuthal equidistant projection (standard for EEG topoplots)
            if phi < np.pi / 2:  # Only project electrodes on the upper hemisphere
                # Distance from center in 2D
                rho = phi  # For azimuthal equidistant, distance = angle
                
                # Convert to 2D coordinates
                x_2d = rho * np.cos(theta)
                y_2d = rho * np.sin(theta)
                
                # Normalize to 0-1 range (where 0.5, 0.5 is center)
                max_radius = np.pi / 2  # Maximum phi for upper hemisphere
                scale = 0.45  # Scale factor to fit in 0.05-0.95 range
                
                x_norm = 0.5 + (x_2d / max_radius) * scale
                y_norm = 0.5 + (y_2d / max_radius) * scale
                
                # Clamp to valid range
                x_norm = np.clip(x_norm, 0.0, 1.0)
                y_norm = np.clip(y_norm, 0.0, 1.0)
                
                pos_2d_dict[ch_name] = (x_norm, y_norm)
            else:
                # Electrode on lower hemisphere, use fallback
                x_norm = 0.5 + (x_3d / r) * 0.4
                y_norm = 0.5 + (y_3d / r) * 0.4
                pos_2d_dict[ch_name] = (x_norm, y_norm)

# Print in C++ format
for ch_name in channel_names_64:
    if ch_name in pos_2d_dict:
        x, y = pos_2d_dict[ch_name]
        if ch_name in pos_3d and use_mne:
            x_3d, y_3d, z_3d = pos_3d[ch_name]
            # Use string formatting to avoid f-string brace issues
            print('    {{"{0}", {{{1:.4f}f, {2:.4f}f}}}},  // 3D: ({3:.3f}, {4:.3f}, {5:.3f})'.format(
                ch_name, x, y, x_3d, y_3d, z_3d))
        else:
            print('    {{"{0}", {{{1:.4f}f, {2:.4f}f}}}},'.format(ch_name, x, y))

print("};")

# Also save positions to a JSON file
positions_dict = {}
for ch_name in channel_names_64:
    if ch_name in pos_2d_dict:
        positions_dict[ch_name] = {
            'x_2d': float(pos_2d_dict[ch_name][0]),
            'y_2d': float(pos_2d_dict[ch_name][1])
        }
        if ch_name in pos_3d and use_mne:
            x_3d, y_3d, z_3d = pos_3d[ch_name]
            positions_dict[ch_name].update({
                'x_3d': float(x_3d),
                'y_3d': float(y_3d),
                'z_3d': float(z_3d)
            })

repo_root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
out_path = os.path.join(repo_root, "data", "electrode_positions_64ch.json")
os.makedirs(os.path.dirname(out_path), exist_ok=True)
with open(out_path, 'w') as f:
    json.dump(positions_dict, f, indent=2)

print("\n2D positions saved to 'data/electrode_positions_64ch.json'")
if use_mne:
    print("3D positions also included in JSON (from MNE standard_1005 montage)")
else:
    print("Positions calculated using heuristic (MNE not available)")
print("\nScript completed!")
