import sys
import os
import time  # Import time module
import datetime
import traceback
from scipy.signal import decimate  # Import decimate from scipy.signal
import xml.etree.ElementTree as ET
import xml.dom.minidom

# Keep stderr separate for debug logs (XML dumps)
# stdout will only contain JSON output for C++ parsing

import json
from typing import Dict, Any, List, Tuple, Optional


class XDFEEGDataLoader:
    """
    A class to load XDF files and extract primary EEG data, handling clock drift
    and stream synchronization.
    """

    def __init__(self):
        """
        Initializes the XDFEEGDataLoader.
        """
        pass

    def _load_xdf_file(self, xdf_file_path: str) -> Tuple[List[Dict[str, Any]], Dict[str, Any]]:
        """
        Loads an XDF file and returns a list of dictionaries, each representing a stream, and the header.

        Args:
            xdf_file_path: The path to the .xdf file.

        Returns:
            A tuple containing:
            - A list of stream dictionaries.
            - The header dictionary.

        Raises:
            FileNotFoundError: If the xdf_file_path does not exist.
            Exception: If there's an error loading the XDF file.
        """
        start_time = time.time()
        try:
            print(f"DEBUG: Before pyxdf.load_xdf({xdf_file_path})...", file=sys.stderr)
            sys.stderr.flush()
            # handle clock drift and synchronize streams
            streams, header = pyxdf.load_xdf(xdf_file_path, dejitter_timestamps=True, synchronize_clocks=True)
            print(f"DEBUG: After pyxdf.load_xdf. Took {time.time() - start_time:.2f} seconds.", file=sys.stderr)
            sys.stderr.flush()
            return streams, header
        except FileNotFoundError:
            print(f"ERROR: XDF file not found at: {xdf_file_path}", file=sys.stderr)
            sys.stderr.flush()
            raise FileNotFoundError(f"XDF file not found at: {xdf_file_path}")
        except Exception as e:
            print(f"ERROR: Error loading XDF file {xdf_file_path}: {e}", file=sys.stderr)
            sys.stderr.flush()
            raise Exception(f"Error loading XDF file {xdf_file_path}: {e}")

    def _dump_stream_info(self, eeg_stream: Dict[str, Any], stream_index: int) -> None:
        """
        Dumps the stream info/desc structure for debugging.
        Prints to stderr to avoid corrupting JSON output on stdout.
        
        Args:
            eeg_stream: The EEG stream dictionary.
            stream_index: Index of the stream in the streams list.
        """
        print(f"EEG_STREAM_HEADER_XML: ========== STREAM {stream_index} INFO/DESC DUMP ==========", file=sys.stderr)
        sys.stderr.flush()
        
        # Dump info structure
        if 'info' in eeg_stream:
            print(f"EEG_STREAM_HEADER_XML: --- INFO KEYS ---", file=sys.stderr)
            sys.stderr.flush()
            self._dump_dict_keys(eeg_stream['info'], prefix="EEG_STREAM_HEADER_XML: info.")
            
            # Try to reconstruct XML from info structure
            try:
                info_xml = self._reconstruct_xml_from_dict(eeg_stream['info'], "info")
                if info_xml:
                    print(f"EEG_STREAM_HEADER_XML: --- INFO XML (RECONSTRUCTED) ---", file=sys.stderr)
                    sys.stderr.flush()
                    print(f"EEG_STREAM_HEADER_XML: {info_xml}", file=sys.stderr)
                    sys.stderr.flush()
            except Exception as e:
                print(f"EEG_STREAM_HEADER_XML: Could not reconstruct XML from info: {e}", file=sys.stderr)
                sys.stderr.flush()
        
        # Dump desc structure
        if 'desc' in eeg_stream:
            print(f"EEG_STREAM_HEADER_XML: --- DESC KEYS ---", file=sys.stderr)
            sys.stderr.flush()
            self._dump_dict_keys(eeg_stream['desc'], prefix="EEG_STREAM_HEADER_XML: desc.")
            
            # Try to reconstruct XML from desc structure
            try:
                desc_xml = self._reconstruct_xml_from_dict(eeg_stream['desc'], "desc")
                if desc_xml:
                    print(f"EEG_STREAM_HEADER_XML: --- DESC XML (RECONSTRUCTED) ---", file=sys.stderr)
                    sys.stderr.flush()
                    print(f"EEG_STREAM_HEADER_XML: {desc_xml}", file=sys.stderr)
                    sys.stderr.flush()
            except Exception as e:
                print(f"EEG_STREAM_HEADER_XML: Could not reconstruct XML from desc: {e}", file=sys.stderr)
                sys.stderr.flush()
        
        print(f"EEG_STREAM_HEADER_XML: ========== END STREAM {stream_index} DUMP ==========", file=sys.stderr)
        sys.stderr.flush()
    
    def _dump_dict_keys(self, d: Dict[str, Any], prefix: str = "", max_depth: int = 5, current_depth: int = 0) -> None:
        """Recursively dump dictionary keys for debugging. Prints to stderr."""
        if current_depth >= max_depth:
            return
        for key, value in d.items():
            if isinstance(value, dict):
                print(f"{prefix}{key} (dict with keys: {list(value.keys())})", file=sys.stderr)
                sys.stderr.flush()
                self._dump_dict_keys(value, prefix=f"{prefix}{key}.", max_depth=max_depth, current_depth=current_depth+1)
            elif isinstance(value, list):
                print(f"{prefix}{key} (list, length: {len(value)})", file=sys.stderr)
                sys.stderr.flush()
                if len(value) > 0 and isinstance(value[0], dict):
                    print(f"{prefix}{key}[0] (dict with keys: {list(value[0].keys())})", file=sys.stderr)
                    sys.stderr.flush()
            else:
                print(f"{prefix}{key} = {str(value)[:100]}", file=sys.stderr)
                sys.stderr.flush()
    
    def _dump_complete_structure(self, obj: Any, name: str = "root", indent: int = 0, max_depth: int = 10, current_depth: int = 0) -> None:
        """Dump complete structure recursively with full details."""
        if current_depth >= max_depth:
            print("  " * indent + f"{name}: <max depth reached>", file=sys.stderr)
            sys.stderr.flush()
            return
        
        indent_str = "  " * indent
        
        if obj is None:
            print(f"{indent_str}{name}: None", file=sys.stderr)
            sys.stderr.flush()
        elif isinstance(obj, dict):
            print(f"{indent_str}{name}: dict (keys: {list(obj.keys())})", file=sys.stderr)
            sys.stderr.flush()
            for key, value in obj.items():
                self._dump_complete_structure(value, f"{name}.{key}", indent + 1, max_depth, current_depth + 1)
        elif isinstance(obj, list):
            print(f"{indent_str}{name}: list (length: {len(obj)})", file=sys.stderr)
            sys.stderr.flush()
            if len(obj) > 0:
                # Dump first element in detail
                print(f"{indent_str}  [{name}][0]:", file=sys.stderr)
                sys.stderr.flush()
                self._dump_complete_structure(obj[0], f"{name}[0]", indent + 1, max_depth, current_depth + 1)
                # If there are more elements, show a summary
                if len(obj) > 1:
                    print(f"{indent_str}  ... ({len(obj) - 1} more elements)", file=sys.stderr)
                    sys.stderr.flush()
                    # Dump last element too if different structure might be there
                    if len(obj) > 2:
                        print(f"{indent_str}  [{name}][{len(obj)-1}]:", file=sys.stderr)
                        sys.stderr.flush()
                        self._dump_complete_structure(obj[-1], f"{name}[{len(obj)-1}]", indent + 1, max_depth, current_depth + 1)
        elif isinstance(obj, (str, int, float, bool)):
            print(f"{indent_str}{name}: {type(obj).__name__} = {repr(obj)}", file=sys.stderr)
            sys.stderr.flush()
        else:
            print(f"{indent_str}{name}: {type(obj).__name__} = {str(obj)[:200]}", file=sys.stderr)
            sys.stderr.flush()
    
    def _reconstruct_xml_from_dict(self, d: Dict[str, Any], root_name: str) -> Optional[str]:
        """Attempt to reconstruct XML string from dictionary structure."""
        try:
            root = ET.Element(root_name)
            self._dict_to_xml(d, root)
            rough_string = ET.tostring(root, encoding='unicode')
            dom = xml.dom.minidom.parseString(rough_string)
            return dom.toprettyxml(indent="  ")
        except Exception as e:
            return None
    
    def _dict_to_xml(self, d: Dict[str, Any], parent: ET.Element) -> None:
        """Recursively convert dictionary to XML elements."""
        for key, value in d.items():
            if isinstance(value, dict):
                child = ET.SubElement(parent, key)
                self._dict_to_xml(value, child)
            elif isinstance(value, list):
                for item in value:
                    if isinstance(item, dict):
                        child = ET.SubElement(parent, key)
                        self._dict_to_xml(item, child)
                    else:
                        child = ET.SubElement(parent, key)
                        child.text = str(item)
            else:
                child = ET.SubElement(parent, key)
                child.text = str(value)

    def extract_eeg_stream(self, streams: List[Dict[str, Any]], header: Optional[Dict[str, Any]] = None) -> Tuple[List[List[float]], List[str], float, List[float], float, Optional[Dict[str, Any]]]:
        """
        Extracts the primary EEG stream from a list of XDF streams.

        Args:
            streams: A list of stream dictionaries loaded from an XDF file.
            header: Optional header dictionary from XDF file.

        Returns:
            A tuple containing:
            - A 2D list of EEG data (channels x samples) - DECIMATED for JSON transfer.
            - A list of channel names.
            - The sampling rate of the EEG stream (DECIMATED rate).
            - A list of timestamps for the EEG data (DECIMATED).
            - The original total duration before decimation.
            - FOOOF quality analysis results (None if FOOOF not available or failed).

        Raises:
            ValueError: If no EEG stream is found or if the EEG stream is malformed.
        """
        start_time = time.time()
        eeg_stream = None
        eeg_stream_index = -1
        
        # CRITICAL: Strict minimum sampling rate threshold for raw EEG data
        # Any stream with rate < 100 Hz is NOT raw EEG (likely markers, aux, or motion sensors)
        MIN_EEG_SAMPLING_RATE = 100.0  # Hz - strict threshold
        
        # Valid EEG sampling rates (Hz) - preferred rates
        VALID_EEG_SAMPLING_RATES = [250, 500, 1000]
        
        def get_stream_sampling_rate(stream):
            """Helper to extract sampling rate from stream info."""
            if 'info' not in stream or 'nominal_srate' not in stream['info']:
                return None
            try:
                srate_val = stream['info']['nominal_srate']
                if isinstance(srate_val, list) and len(srate_val) > 0:
                    srate = float(srate_val[0])
                elif isinstance(srate_val, (int, float)):
                    srate = float(srate_val)
                else:
                    return None
                # Reject irregular rates (0) or invalid rates
                if srate <= 0 or srate < MIN_EEG_SAMPLING_RATE:
                    return None
                return srate
            except (ValueError, TypeError, IndexError):
                return None
        
        def get_stream_name(stream, idx):
            """Helper to extract stream name."""
            if 'info' in stream and 'name' in stream['info']:
                name_val = stream['info']['name']
                if isinstance(name_val, list) and len(name_val) > 0:
                    return str(name_val[0])
                elif isinstance(name_val, str):
                    return str(name_val)
            return f"Stream {idx}"
        
        def get_stream_type(stream):
            """Helper to extract stream type."""
            if 'info' not in stream or 'type' not in stream['info']:
                return None
            stream_type = stream['info']['type']
            if isinstance(stream_type, list) and len(stream_type) > 0:
                return str(stream_type[0]).strip()
            elif isinstance(stream_type, str):
                return stream_type.strip()
            return None
        
        # STEP 1: Find all streams with type='EEG' strictly, but ONLY if rate >= 100 Hz
        eeg_candidates = []
        for idx, stream in enumerate(streams):
            stream_type = get_stream_type(stream)
            if stream_type != 'EEG':
                continue
            
            # Get sampling rate - CRITICAL: must be >= 100 Hz
            srate = get_stream_sampling_rate(stream)
            if srate is None:
                name = get_stream_name(stream, idx)
                print(f"DEBUG: Skipping stream '{name}' (type: EEG) because sampling rate is missing, 0, or < {MIN_EEG_SAMPLING_RATE} Hz", file=sys.stderr)
                sys.stderr.flush()
                continue
            
            # Even if type is 'EEG', reject if rate is too low
            if srate < MIN_EEG_SAMPLING_RATE:
                name = get_stream_name(stream, idx)
                print(f"DEBUG: Skipping stream '{name}' (type: EEG) because sampling rate ({srate} Hz) is too low for raw EEG (< {MIN_EEG_SAMPLING_RATE} Hz)", file=sys.stderr)
                sys.stderr.flush()
                continue
            
            name = get_stream_name(stream, idx)
            eeg_candidates.append({
                'stream': stream,
                'index': idx,
                'srate': srate,
                'name': name
            })
        
        # STEP 2: Filter by preferred sampling rates if we have candidates
        if eeg_candidates:
            # First, try to find one with a preferred EEG sampling rate
            for candidate in eeg_candidates:
                if candidate['srate'] in VALID_EEG_SAMPLING_RATES:
                    eeg_stream = candidate['stream']
                    eeg_stream_index = candidate['index']
                    print(f"Selected stream: {candidate['name']} at {candidate['srate']} Hz (type=EEG, preferred rate)", file=sys.stderr)
                    sys.stderr.flush()
                    break
            
            # If no preferred rate found, use the first candidate with rate >= 100 Hz
            if eeg_stream is None:
                eeg_stream = eeg_candidates[0]['stream']
                eeg_stream_index = eeg_candidates[0]['index']
                print(f"Selected stream: {eeg_candidates[0]['name']} at {eeg_candidates[0]['srate']} Hz (type=EEG, rate >= {MIN_EEG_SAMPLING_RATE} Hz)", file=sys.stderr)
                sys.stderr.flush()
        
        # STEP 3: Fallback - if no type='EEG' found, check by sampling rate >= 100 Hz
        if eeg_stream is None:
            for idx, stream in enumerate(streams):
                srate = get_stream_sampling_rate(stream)
                if srate is None:
                    continue
                
                # CRITICAL: Only accept streams with rate >= 100 Hz
                if srate >= MIN_EEG_SAMPLING_RATE:
                    name = get_stream_name(stream, idx)
                    stream_type = get_stream_type(stream) or "unknown"
                    eeg_stream = stream
                    eeg_stream_index = idx
                    print(f"Selected stream: {name} at {srate} Hz (fallback: rate >= {MIN_EEG_SAMPLING_RATE} Hz, type: {stream_type})", file=sys.stderr)
                    sys.stderr.flush()
                    break
                else:
                    # Log skipped stream
                    name = get_stream_name(stream, idx)
                    stream_type = get_stream_type(stream) or "unknown"
                    print(f"DEBUG: Skipping stream '{name}' (type: {stream_type}) because sampling rate ({srate} Hz) is too low for raw EEG (< {MIN_EEG_SAMPLING_RATE} Hz)", file=sys.stderr)
                    sys.stderr.flush()
        
        # STEP 4: Last resort - try by name containing 'EEG', but ONLY if rate >= 100 Hz
        if eeg_stream is None:
            for idx, stream in enumerate(streams):
                name = get_stream_name(stream, idx)
                if name and 'EEG' in str(name).upper():
                    srate = get_stream_sampling_rate(stream)
                    if srate is None or srate < MIN_EEG_SAMPLING_RATE:
                        stream_type = get_stream_type(stream) or "unknown"
                        srate_str = f"{srate} Hz" if srate is not None else "missing/0"
                        print(f"DEBUG: Skipping stream '{name}' (type: {stream_type}, name contains 'EEG') because sampling rate ({srate_str}) is too low for raw EEG (< {MIN_EEG_SAMPLING_RATE} Hz)", file=sys.stderr)
                        sys.stderr.flush()
                        continue
                    
                    # Only accept if rate is valid
                    stream_type = get_stream_type(stream) or "unknown"
                    eeg_stream = stream
                    eeg_stream_index = idx
                    print(f"Selected stream: {name} at {srate} Hz (fallback: name contains 'EEG', rate >= {MIN_EEG_SAMPLING_RATE} Hz, type: {stream_type})", file=sys.stderr)
                    sys.stderr.flush()
                    break

        if eeg_stream is None:
            print("ERROR: No EEG stream found in the XDF file.", file=sys.stderr)
            sys.stderr.flush()
            raise ValueError("No EEG stream found in the XDF file.")
        
        # Dump the stream header for debugging
        self._dump_stream_info(eeg_stream, eeg_stream_index)

        if 'time_series' not in eeg_stream or eeg_stream['time_series'] is None:
            print("ERROR: EEG stream found but contains no time_series data.", file=sys.stderr)
            sys.stderr.flush()
            raise ValueError("EEG stream found but contains no time_series data.")

        if 'info' not in eeg_stream or 'nominal_srate' not in eeg_stream['info']:
            print("ERROR: EEG stream info missing nominal_srate.", file=sys.stderr)
            sys.stderr.flush()
            raise ValueError("EEG stream info missing nominal_srate.")

        # D'abord, récupérer eeg_data pour connaître le nombre de canaux
        eeg_data = eeg_stream['time_series']
        timestamps = eeg_stream['time_stamps']
        
        # Ensure eeg_data is 2D (samples x channels)
        if eeg_data.ndim == 1:
            eeg_data = eeg_data.reshape(-1, 1) # Reshape to (samples, 1)
        
        num_channels = eeg_data.shape[1] if eeg_data.ndim > 1 else 1
        
        # CRITICAL: Extract sampling rate IMMEDIATELY after getting raw data
        # This MUST happen before any processing or decimation
        sampling_rate = float(eeg_stream['info']['nominal_srate'][0])
        print(f"DEBUG: Extracted raw data: {eeg_data.shape}, sampling rate: {sampling_rate} Hz", file=sys.stderr)
        sys.stderr.flush()
        
        # CRITICAL VALIDATION: Verify that the selected stream has a valid sampling rate
        if sampling_rate < 100.0:
            error_msg = f"CRITICAL ERROR: Selected stream has sampling rate {sampling_rate} Hz, which is below the minimum threshold of 100 Hz for raw EEG data. This stream is likely a marker or auxiliary stream, not the main EEG stream."
            print(f"ERROR: {error_msg}", file=sys.stderr)
            sys.stderr.flush()
            raise ValueError(error_msg)
        
        # CRITICAL FIX: Run FOOOF analysis IMMEDIATELY on RAW data
        # MUST happen BEFORE any channel name extraction, BEFORE any decimation
        # FOOOF requires high-frequency data to calculate the 1/f slope accurately
        fooof_results = None
        if FOOOF_AVAILABLE:
            try:
                print(f"DEBUG: Running FOOOF on RAW data ({sampling_rate} Hz, {eeg_data.shape[0]} samples)...", file=sys.stderr)
                sys.stderr.flush()
                
                # Prepare data for FOOOF: transpose to (channels, samples) format
                # Use RAW eeg_data - no processing has happened yet
                eeg_data_for_fooof = eeg_data.T  # Transpose from (samples, channels) to (channels, samples)
                
                # Limit data size to prevent memory issues that could cause crashes
                MAX_SAMPLES_FOR_FOOOF = 500000  # Limit to 500k samples per channel
                if eeg_data_for_fooof.shape[1] > MAX_SAMPLES_FOR_FOOOF:
                    print(f"DEBUG: Limiting FOOOF data to {MAX_SAMPLES_FOR_FOOOF} samples per channel", file=sys.stderr)
                    sys.stderr.flush()
                    eeg_data_for_fooof = eeg_data_for_fooof[:, :MAX_SAMPLES_FOR_FOOOF]
                
                # Run FOOOF analysis on RAW data with ORIGINAL sampling rate
                try:
                    fooof_results = analyze_signal_quality(
                        eeg_data_for_fooof,
                        sampling_rate,  # ORIGINAL sampling rate, NOT decimated
                        use_fast_mode=False  # Use real FOOOF, not fast heuristic
                    )
                except (MemoryError, SystemError, Exception) as inner_e:
                    print(f"ERROR: FOOOF analysis failed: {inner_e}", file=sys.stderr)
                    sys.stderr.flush()
                    fooof_results = None
                
                if fooof_results and 'error' not in fooof_results:
                    quality_flags = fooof_results.get('quality_flags', [])
                    good_count = sum(quality_flags) if quality_flags else 0
                    print(f"DEBUG: FOOOF complete. Good: {good_count}/{len(quality_flags)}", file=sys.stderr)
                    sys.stderr.flush()
                else:
                    fooof_results = None
            except Exception as e:
                print(f"WARNING: FOOOF failed: {e}", file=sys.stderr)
                sys.stderr.flush()
                fooof_results = None
        
        # Get channel_count from info if available
        channel_count_from_info = None
        if 'info' in eeg_stream and 'channel_count' in eeg_stream['info']:
            try:
                channel_count_from_info = int(eeg_stream['info']['channel_count'][0])
                print(f"DEBUG: channel_count from info: {channel_count_from_info}, actual channels: {num_channels}", file=sys.stderr)
                sys.stderr.flush()
            except (ValueError, IndexError, TypeError) as e:
                print(f"DEBUG: Could not parse channel_count from info: {e}", file=sys.stderr)
                sys.stderr.flush()
        
        # DUMP COMPLETE STRUCTURE FOR DEBUGGING
        print("=" * 80, file=sys.stderr)
        print("COMPLETE STRUCTURE DUMP: info.desc", file=sys.stderr)
        print("=" * 80, file=sys.stderr)
        sys.stderr.flush()
        if 'info' in eeg_stream and 'desc' in eeg_stream['info']:
            info_desc_raw = eeg_stream['info']['desc']
            self._dump_complete_structure(info_desc_raw, "info.desc", max_depth=10)
        print("=" * 80, file=sys.stderr)
        sys.stderr.flush()
        
        # DUMP COMPLETE STRUCTURE FOR DEBUGGING
        print("=" * 80, file=sys.stderr)
        print("COMPLETE STRUCTURE DUMP: info.desc", file=sys.stderr)
        print("=" * 80, file=sys.stderr)
        sys.stderr.flush()
        if 'info' in eeg_stream and 'desc' in eeg_stream['info']:
            info_desc_raw = eeg_stream['info']['desc']
            self._dump_complete_structure(info_desc_raw, "info.desc", max_depth=10)
        print("=" * 80, file=sys.stderr)
        sys.stderr.flush()
        
        # Essayer plusieurs méthodes pour récupérer les noms de canaux (dans l'ordre de priorité)
        channel_names = None
        
        # PRIORITY 1: info.desc.channels.channel[k].label
        if channel_names is None:
            try:
                if 'info' in eeg_stream and 'desc' in eeg_stream['info']:
                    info_desc_raw = eeg_stream['info']['desc']
                    # desc can be a list or a dict
                    if isinstance(info_desc_raw, list) and len(info_desc_raw) > 0:
                        info_desc = info_desc_raw[0]
                    elif isinstance(info_desc_raw, dict):
                        info_desc = info_desc_raw
                    else:
                        info_desc = None
                    
                    if info_desc is not None and isinstance(info_desc, dict) and 'channels' in info_desc:
                        channels_desc = info_desc['channels']
                        print(f"DEBUG: Method 1a: channels_desc type: {type(channels_desc)}", file=sys.stderr)
                        sys.stderr.flush()
                        
                        # channels_desc can be:
                        # 1. A dict with 'channel' key
                        # 2. A list directly (list of channel dicts)
                        # 3. A list containing a dict with 'channel' key
                        channels_list = None
                        if isinstance(channels_desc, dict) and 'channel' in channels_desc:
                            channels_list = channels_desc['channel']
                        elif isinstance(channels_desc, list):
                            # Check if it's a list of channel dicts directly
                            if len(channels_desc) > 0 and isinstance(channels_desc[0], dict):
                                # Check if first element has 'channel' key (nested structure)
                                if 'channel' in channels_desc[0]:
                                    channels_list = channels_desc[0]['channel']
                                else:
                                    # It's a direct list of channel dicts
                                    channels_list = channels_desc
                            else:
                                channels_list = channels_desc
                        
                        if channels_list is not None and isinstance(channels_list, list):
                            print(f"DEBUG: Method 1a: channels_list type: {type(channels_list)}, length: {len(channels_list)}", file=sys.stderr)
                            sys.stderr.flush()
                            channel_names = []
                            for idx, ch in enumerate(channels_list):
                                if isinstance(ch, dict):
                                    # Try label first
                                    label = None
                                    if 'label' in ch:
                                        label_val = ch['label']
                                        print(f"DEBUG: Method 1a: ch[{idx}].label type: {type(label_val)}, value: {label_val}", file=sys.stderr)
                                        sys.stderr.flush()
                                        if isinstance(label_val, list) and len(label_val) > 0:
                                            label = str(label_val[0]).strip()
                                        elif isinstance(label_val, str):
                                            label = label_val.strip()
                                    # Try name if label not found
                                    if not label and 'name' in ch:
                                        name_val = ch['name']
                                        if isinstance(name_val, list) and len(name_val) > 0:
                                            label = str(name_val[0]).strip()
                                        elif isinstance(name_val, str):
                                            label = name_val.strip()
                                    
                                    if label:
                                        channel_names.append(label)
                                    else:
                                        print(f"DEBUG: Method 1a: ch[{idx}] has no valid label/name, breaking", file=sys.stderr)
                                        sys.stderr.flush()
                                        channel_names = None
                                        break
                                else:
                                    print(f"DEBUG: Method 1a: ch[{idx}] is not a dict, breaking", file=sys.stderr)
                                    sys.stderr.flush()
                                    channel_names = None
                                    break
                            
                            if channel_names is not None and len(channel_names) == num_channels:
                                print(f"DEBUG: Method 1a (info.desc.channels.channel[k].label) SUCCESS: {len(channel_names)} labels", file=sys.stderr)
                                sys.stderr.flush()
                                print(f"DEBUG: First few labels: {channel_names[:min(5, len(channel_names))]}", file=sys.stderr)
                                sys.stderr.flush()
                            else:
                                if channel_names is not None:
                                    print(f"DEBUG: Method 1a found {len(channel_names)} labels but expected {num_channels}", file=sys.stderr)
                                    sys.stderr.flush()
                                channel_names = None
                        else:
                            print(f"DEBUG: Method 1a: channels_desc structure not recognized", file=sys.stderr)
                            sys.stderr.flush()
                    else:
                        print(f"DEBUG: Method 1a: info_desc is None or not dict or 'channels' not in it. info_desc type: {type(info_desc)}, keys: {list(info_desc.keys()) if isinstance(info_desc, dict) else 'N/A'}", file=sys.stderr)
                        sys.stderr.flush()
            except (KeyError, IndexError, TypeError, AttributeError) as e:
                print(f"DEBUG: Method 1a (info.desc.channels.channel[k].label) failed: {e}", file=sys.stderr)
                import traceback
                traceback.print_exc(file=sys.stderr)
                sys.stderr.flush()
                channel_names = None
        
        # PRIORITY 2: info.desc.channels.channel[k].name
        if channel_names is None:
            try:
                if 'info' in eeg_stream and 'desc' in eeg_stream['info']:
                    info_desc_raw = eeg_stream['info']['desc']
                    # desc can be a list or a dict
                    if isinstance(info_desc_raw, list) and len(info_desc_raw) > 0:
                        info_desc = info_desc_raw[0]
                    elif isinstance(info_desc_raw, dict):
                        info_desc = info_desc_raw
                    else:
                        info_desc = None
                    
                    if info_desc is not None and isinstance(info_desc, dict) and 'channels' in info_desc:
                        channels_desc = info_desc['channels']
                        if isinstance(channels_desc, dict) and 'channel' in channels_desc:
                            channels_list = channels_desc['channel']
                            if isinstance(channels_list, list):
                                channel_names = []
                                for ch in channels_list:
                                    if isinstance(ch, dict) and 'name' in ch:
                                        name_val = ch['name']
                                        if isinstance(name_val, list) and len(name_val) > 0:
                                            label = str(name_val[0]).strip()
                                        elif isinstance(name_val, str):
                                            label = name_val.strip()
                                        else:
                                            channel_names = None
                                            break
                                        
                                        if label:
                                            channel_names.append(label)
                                        else:
                                            channel_names = None
                                            break
                                    else:
                                        channel_names = None
                                        break
                                
                                if channel_names is not None and len(channel_names) == num_channels:
                                    print(f"DEBUG: Method 1b (info.desc.channels.channel[k].name) SUCCESS: {len(channel_names)} labels", file=sys.stderr)
                                    sys.stderr.flush()
                                    print(f"DEBUG: First few labels: {channel_names[:min(5, len(channel_names))]}", file=sys.stderr)
                                    sys.stderr.flush()
                                else:
                                    if channel_names is not None:
                                        print(f"DEBUG: Method 1b found {len(channel_names)} labels but expected {num_channels}", file=sys.stderr)
                                        sys.stderr.flush()
                                    channel_names = None
            except (KeyError, IndexError, TypeError, AttributeError) as e:
                print(f"DEBUG: Method 1b (info.desc.channels.channel[k].name) failed: {e}", file=sys.stderr)
                sys.stdout.flush()
                channel_names = None
        
        # PRIORITY 3: info.desc.channel[k].label (variantes)
        if channel_names is None:
            try:
                if 'info' in eeg_stream and 'desc' in eeg_stream['info']:
                    info_desc_raw = eeg_stream['info']['desc']
                    # desc can be a list or a dict
                    if isinstance(info_desc_raw, list) and len(info_desc_raw) > 0:
                        info_desc = info_desc_raw[0]
                    elif isinstance(info_desc_raw, dict):
                        info_desc = info_desc_raw
                    else:
                        info_desc = None
                    
                    if info_desc is not None and isinstance(info_desc, dict) and 'channel' in info_desc:
                        channels_list = info_desc['channel']
                        if isinstance(channels_list, list):
                            channel_names = []
                            for ch in channels_list:
                                if isinstance(ch, dict):
                                    label = None
                                    if 'label' in ch:
                                        label_val = ch['label']
                                        if isinstance(label_val, list) and len(label_val) > 0:
                                            label = str(label_val[0]).strip()
                                        elif isinstance(label_val, str):
                                            label = label_val.strip()
                                    if not label and 'name' in ch:
                                        name_val = ch['name']
                                        if isinstance(name_val, list) and len(name_val) > 0:
                                            label = str(name_val[0]).strip()
                                        elif isinstance(name_val, str):
                                            label = name_val.strip()
                                    
                                    if label:
                                        channel_names.append(label)
                                    else:
                                        channel_names = None
                                        break
                                else:
                                    channel_names = None
                                    break
                            
                            if channel_names is not None and len(channel_names) == num_channels:
                                print(f"DEBUG: Method 2 (info.desc.channel[k].label) SUCCESS: {len(channel_names)} labels", file=sys.stderr)
                                sys.stderr.flush()
                                print(f"DEBUG: First few labels: {channel_names[:min(5, len(channel_names))]}", file=sys.stderr)
                                sys.stderr.flush()
                            else:
                                if channel_names is not None:
                                    print(f"DEBUG: Method 2 found {len(channel_names)} labels but expected {num_channels}", file=sys.stderr)
                                    sys.stderr.flush()
                                channel_names = None
            except (KeyError, IndexError, TypeError, AttributeError) as e:
                print(f"DEBUG: Method 2 (info.desc.channel[k].label) failed: {e}", file=sys.stderr)
                sys.stdout.flush()
                channel_names = None
        
        # PRIORITY 4: desc.channels (format alternatif - ancienne méthode)
        if channel_names is None:
            try:
                if 'desc' in eeg_stream and 'channels' in eeg_stream['desc']:
                    channels_desc = eeg_stream['desc']['channels']
                    if isinstance(channels_desc, dict) and 'channel' in channels_desc:
                        channels_list = channels_desc['channel']
                        if isinstance(channels_list, list):
                            channel_names = []
                            for ch in channels_list:
                                if isinstance(ch, dict):
                                    label = None
                                    if 'label' in ch:
                                        label_val = ch['label']
                                        if isinstance(label_val, list) and len(label_val) > 0:
                                            label = str(label_val[0]).strip()
                                        elif isinstance(label_val, str):
                                            label = label_val.strip()
                                    if not label and 'name' in ch:
                                        name_val = ch['name']
                                        if isinstance(name_val, list) and len(name_val) > 0:
                                            label = str(name_val[0]).strip()
                                        elif isinstance(name_val, str):
                                            label = name_val.strip()
                                    
                                    if label:
                                        channel_names.append(label)
                                    else:
                                        channel_names = None
                                        break
                                else:
                                    channel_names = None
                                    break
                            # Vérifier qu'on a bien récupéré tous les noms
                            if channel_names is not None and len(channel_names) == num_channels:
                                print(f"DEBUG: Method 3 (desc.channels) SUCCESS: {len(channel_names)} labels", file=sys.stderr)
                                sys.stderr.flush()
                                print(f"DEBUG: First few labels: {channel_names[:min(5, len(channel_names))]}", file=sys.stderr)
                                sys.stderr.flush()
                            else:
                                if channel_names is not None:
                                    print(f"DEBUG: Method 3 found {len(channel_names)} labels but expected {num_channels}", file=sys.stderr)
                                    sys.stderr.flush()
                                channel_names = None
            except (KeyError, IndexError, TypeError, AttributeError) as e:
                print(f"DEBUG: Method 3 (desc.channels) failed: {e}", file=sys.stderr)
                sys.stdout.flush()
                pass
        
        # PRIORITY 5: channel_array (format standard XDF - ancienne méthode)
        if channel_names is None:
            try:
                if 'channel_array' in eeg_stream['info'] and eeg_stream['info']['channel_array']:
                    channel_array = eeg_stream['info']['channel_array'][0]
                    if 'channel' in channel_array:
                        channel_names = []
                        for ch in channel_array['channel']:
                            if isinstance(ch, dict):
                                label = None
                                if 'label' in ch:
                                    label_val = ch['label']
                                    if isinstance(label_val, list) and len(label_val) > 0:
                                        label = str(label_val[0]).strip()
                                    elif isinstance(label_val, str):
                                        label = label_val.strip()
                                if not label and 'name' in ch:
                                    name_val = ch['name']
                                    if isinstance(name_val, list) and len(name_val) > 0:
                                        label = str(name_val[0]).strip()
                                    elif isinstance(name_val, str):
                                        label = name_val.strip()
                                
                                if label:
                                    channel_names.append(label)
                                else:
                                    channel_names = None
                                    break
                            else:
                                channel_names = None
                                break
                        # Vérifier qu'on a bien récupéré tous les noms
                        if channel_names is not None and len(channel_names) == num_channels:
                            print(f"DEBUG: Method 4 (channel_array) SUCCESS: {len(channel_names)} labels", file=sys.stderr)
                            sys.stderr.flush()
                            print(f"DEBUG: First few labels: {channel_names[:min(5, len(channel_names))]}", file=sys.stderr)
                            sys.stderr.flush()
                        else:
                            if channel_names is not None:
                                print(f"DEBUG: Method 4 found {len(channel_names)} labels but expected {num_channels}", file=sys.stderr)
                                sys.stderr.flush()
                            channel_names = None
            except (KeyError, IndexError, TypeError) as e:
                print(f"DEBUG: Method 4 (channel_array) failed: {e}", file=sys.stderr)
                sys.stdout.flush()
                channel_names = None
        
        # PRIORITY 6: channel_count et noms dans info (ancienne méthode)
        if channel_names is None:
            try:
                if 'channel_count' in eeg_stream['info']:
                    num_channels_from_info = int(eeg_stream['info']['channel_count'][0])
                    # Vérifier que le nombre correspond
                    if num_channels_from_info != num_channels:
                        print(f"DEBUG: channel_count mismatch: info says {num_channels_from_info} but data has {num_channels}", file=sys.stderr)
                        sys.stderr.flush()
                        raise ValueError("Channel count mismatch")
                    channel_names = []
                    for i in range(num_channels):
                        ch_key = f'ch{i+1}'
                        if ch_key in eeg_stream['info']:
                            ch_info = eeg_stream['info'][ch_key]
                            if isinstance(ch_info, list) and len(ch_info) > 0:
                                if isinstance(ch_info[0], dict):
                                    label = ch_info[0].get('label', [None])
                                    if isinstance(label, list) and len(label) > 0:
                                        label = str(label[0]).strip()
                                    elif isinstance(label, str):
                                        label = label.strip()
                                    else:
                                        label = None
                                    
                                    if not label:
                                        name = ch_info[0].get('name', [None])
                                        if isinstance(name, list) and len(name) > 0:
                                            label = str(name[0]).strip()
                                        elif isinstance(name, str):
                                            label = name.strip()
                                    
                                    if label:
                                        channel_names.append(label)
                                    else:
                                        channel_names = None
                                        break
                                else:
                                    channel_names = None
                                    break
                            else:
                                channel_names = None
                                break
                        else:
                            channel_names = None
                            break
                    
                    if channel_names is not None and len(channel_names) == num_channels:
                        print(f"DEBUG: Method 5 (channel_count/chX) SUCCESS: {len(channel_names)} labels", file=sys.stderr)
                        sys.stderr.flush()
                        print(f"DEBUG: First few labels: {channel_names[:min(5, len(channel_names))]}", file=sys.stderr)
                        sys.stderr.flush()
            except (KeyError, IndexError, TypeError, ValueError) as e:
                print(f"DEBUG: Method 5 (channel_count/chX) failed: {e}")
                sys.stdout.flush()
                pass
        
        # Fallback: générer des noms génériques
        if channel_names is None:
            channel_names = [f"EEG {i+1}" for i in range(num_channels)]
            print(f"DEBUG: Using fallback channel names: {len(channel_names)} channels", file=sys.stderr)
            sys.stderr.flush()
        
        # Vérification finale: si channel_count != nombre de labels trouvés, log un warning
        if channel_count_from_info is not None:
            if len(channel_names) != channel_count_from_info:
                print(f"WARNING: channel_count mismatch: info says {channel_count_from_info} but we have {len(channel_names)} labels")
                sys.stdout.flush()
                # Apply fallback for missing channels
                if len(channel_names) < channel_count_from_info:
                    print(f"WARNING: Adding fallback names for missing channels", file=sys.stderr)
                    sys.stdout.flush()
                    for i in range(len(channel_names), channel_count_from_info):
                        channel_names.append(f"EEG {i+1}")
        
        # Vérification finale
        if channel_names is not None:
            print(f"DEBUG: Final channel names count: {len(channel_names)}, first few: {channel_names[:min(5, len(channel_names))]}", file=sys.stderr)
            sys.stderr.flush()
            if len(channel_names) != num_channels:
                print(f"WARNING: Final channel names count ({len(channel_names)}) != actual channels ({num_channels})", file=sys.stderr)
                sys.stderr.flush()
                # Ensure we have the right number
                if len(channel_names) < num_channels:
                    for i in range(len(channel_names), num_channels):
                        channel_names.append(f"EEG {i+1}")
                elif len(channel_names) > num_channels:
                    channel_names = channel_names[:num_channels]

        
        # Calculate original total duration before decimation
        original_total_duration = 0.0
        if len(timestamps) > 1:
            original_total_duration = timestamps[-1] - timestamps[0]
        
        # Decimate data if it's too large for initial transfer
        MAX_TOTAL_SAMPLES_FOR_JSON = 2000000  # Target 2 million total samples for JSON transfer
        current_total_samples = eeg_data.shape[0] * eeg_data.shape[1]

        if current_total_samples > MAX_TOTAL_SAMPLES_FOR_JSON:
            print(f"DEBUG: Data too large for JSON. Original total samples: {current_total_samples}. Decimating...", file=sys.stderr)
            sys.stderr.flush()

            # Calculate decimation factor
            decimation_factor = max(2, int(current_total_samples / MAX_TOTAL_SAMPLES_FOR_JSON))
            
            # Decimate eeg_data along the time axis (axis=0 for samples)
            eeg_data = decimate(eeg_data, decimation_factor, axis=0)
            # Decimate timestamps
            timestamps = decimate(timestamps, decimation_factor)
            
            sampling_rate /= decimation_factor
            print(f"DEBUG: Decimation complete. New total samples: {eeg_data.shape[0] * eeg_data.shape[1]}, new sampling rate: {sampling_rate:.2f}", file=sys.stderr)
            sys.stderr.flush()

        # Transpose to (channels, samples) for consistency with JUCE Recording structure
        eeg_data_transposed = eeg_data.T 

        # Convert numpy arrays to lists for JSON serialization
        eeg_data_list = eeg_data_transposed.tolist()
        timestamps_list = timestamps.tolist()

        print(f"DEBUG: extract_eeg_stream took {time.time() - start_time:.2f} seconds.", file=sys.stderr)
        sys.stderr.flush()
        # Return tuple with fooof_results (can be None if FOOOF not available or failed)
        return eeg_data_list, channel_names, sampling_rate, timestamps_list, original_total_duration, fooof_results

if __name__ == "__main__":
    # Redirect stderr to a log file
    log_filename = f"xdf_loader_error_{datetime.datetime.now().strftime('%Y%m%d_%H%M%S')}.log"
    script_dir = os.path.dirname(os.path.abspath(__file__))
    log_filepath = os.path.join(script_dir, log_filename)

    # Try to open log file for stderr redirection
    try:
        sys.stderr = open(log_filepath, "w")
        # Tell C++ where the Python log file is
        print(f"PYTHON_ERROR_LOG_PATH: {log_filepath}")
        sys.stdout.flush()  # Ensure this is written immediately
    except Exception as e:
        # If we cannot open the file, at least report something on original stderr
        original_stderr = sys.__stderr__
        print(f"ERROR: Could not open Python error log file: {log_filepath} - {e}", file=original_stderr)
        original_stderr.flush()

    overall_start_time = time.time()

    try:
        # Import third-party and local modules *after* stderr redirection so that
        # any ImportError is captured in our log file.
        try:
            import pyxdf  # type: ignore
            import numpy as np  # type: ignore
            from channel_positions import resolve_channel_positions  # type: ignore
        except Exception as import_err:
            msg = f"Import error in xdf_loader: {import_err}"
            output = {"error": msg}
            # JSON vers stdout pour le C++
            print(json.dumps(output))
            sys.stdout.flush()
            # Log lisible + stacktrace à la fois sur stderr et stdout
            print(f"ERROR: {msg}", file=sys.stderr)
            traceback.print_exc(file=sys.stderr)
            print(f"ERROR: {msg}")
            print("ERROR: " + traceback.format_exc())
            sys.stderr.flush()
            sys.exit(1)

        # Import FOOOF analysis function (optional)
        try:
            from fooof_quality_analysis import analyze_signal_quality  # type: ignore
            FOOOF_AVAILABLE = True
        except ImportError:
            try:
                script_dir_for_fooof = os.path.dirname(os.path.abspath(__file__))
                if script_dir_for_fooof not in sys.path:
                    sys.path.insert(0, script_dir_for_fooof)
                from fooof_quality_analysis import analyze_signal_quality  # type: ignore
                FOOOF_AVAILABLE = True
            except ImportError:
                FOOOF_AVAILABLE = False
                print("WARNING: FOOOF analysis not available. Signal quality analysis will be skipped.", file=sys.stderr)
                sys.stderr.flush()

        if len(sys.argv) < 2:
            msg = "No XDF file path provided."
            output = {"error": msg}
            print(json.dumps(output))
            sys.stdout.flush()
            print(f"ERROR: {msg}", file=sys.stderr)
            sys.stderr.flush()
            sys.exit(1)

        xdf_file_path = sys.argv[1]

        loader = XDFEEGDataLoader()

        print("DEBUG: Starting XDF loading process...", file=sys.stderr)
        sys.stderr.flush()
        streams, header = loader._load_xdf_file(xdf_file_path)
        print("DEBUG: XDF file loaded. Extracting EEG stream...", file=sys.stderr)
        sys.stderr.flush()
        eeg_data, channel_names, sampling_rate, timestamps, original_total_duration, fooof_results = loader.extract_eeg_stream(streams, header)
        print("DEBUG: EEG stream extracted. Serializing to JSON...", file=sys.stderr)
        sys.stderr.flush()

        json_serialization_start_time = time.time()

        # Resolve 10-20 positions for all channels (normalized head coordinates)
        channel_positions = resolve_channel_positions(channel_names)

        output = {
            "eeg_data": eeg_data,
            "channel_names": channel_names,
            "sampling_rate": sampling_rate,
            "timestamps": timestamps,
            "original_total_duration": original_total_duration,
            "fooof_quality_analysis": fooof_results,  # Include FOOOF results in JSON
            "channel_positions": channel_positions,
            "error": None,
        }
        json_output = json.dumps(output)
        print(f"DEBUG: JSON dump complete. JSON string length: {len(json_output)}", file=sys.stderr)
        sys.stderr.flush()
        print(f"DEBUG: JSON serialization took {time.time() - json_serialization_start_time:.2f} seconds.", file=sys.stderr)
        sys.stderr.flush()

        # ONLY JSON goes to stdout - this is the only print to stdout
        print(json_output)
        sys.stdout.flush()
        print("DEBUG: JSON serialization complete.", file=sys.stderr)
        sys.stderr.flush()

    except FileNotFoundError as e:
        msg = str(e)
        output = {"error": msg}
        print(json.dumps(output))
        sys.stdout.flush()
        print(f"ERROR: {msg}", file=sys.stderr)
        traceback.print_exc(file=sys.stderr)
        print(f"ERROR: {msg}")
        print("ERROR: " + traceback.format_exc())
        sys.stderr.flush()
        sys.exit(1)
    except ValueError as e:
        msg = str(e)
        output = {"error": msg}
        print(json.dumps(output))
        sys.stdout.flush()
        print(f"ERROR: {msg}", file=sys.stderr)
        traceback.print_exc(file=sys.stderr)
        print(f"ERROR: {msg}")
        print("ERROR: " + traceback.format_exc())
        sys.stderr.flush()
        sys.exit(1)
    except Exception as e:
        msg = f"An unexpected error occurred: {str(e)}"
        output = {"error": msg}
        print(json.dumps(output))
        sys.stdout.flush()
        print(f"ERROR: {msg}", file=sys.stderr)
        traceback.print_exc(file=sys.stderr)
        print(f"ERROR: {msg}")
        print("ERROR: " + traceback.format_exc())
        sys.stderr.flush()
        sys.exit(1)
    finally:
        try:
            sys.stderr.write(f"DEBUG: Overall Python script execution took {time.time() - overall_start_time:.2f} seconds.\n")
            sys.stderr.flush()
        except Exception:
            pass
        try:
            if sys.stderr not in (None, sys.__stderr__):
                sys.stderr.close()
        except Exception:
            pass
