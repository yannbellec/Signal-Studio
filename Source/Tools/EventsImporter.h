#pragma once

#include "Recording.h"
#include <JuceHeader.h>
#include <vector>

/** Import event/marker times from EEG / marker files into Recording::Marker list. */
namespace EventsImporter
{
/** Strip control chars / mojibake from marker labels after import. */
juce::String sanitizeMarkerText (const juce::String& text);

/** Same cleanup for short UI strings (file names on cards); keeps "—" when empty. */
juce::String sanitizeUiText (const juce::String& text);

struct Result
{
    std::vector<Recording::Marker> markers;
    juce::String source;
    juce::String error;
    bool ok() const { return error.isEmpty(); }
};

/** File chooser pattern for external marker import (all supported extensions). */
juce::String externalMarkerFileChooserWildcard();

/** Human-readable list of supported external marker formats (for error dialogs). */
juce::String supportedExternalFormatsDescription();

/** True if extension may be imported as an external marker file. */
bool isSupportedExternalMarkerExtension (const juce::String& extLower);

/** Marker extension for a path (PhysioNet `*.edf.event` is not plain `.event`). */
juce::String markerFileExtensionLower (const juce::File& file);

/** PhysioNet EEG Motor Movement sidecar next to an `.edf` (`basename.edf.event`). */
juce::File physioNetEdfEventSidecarForEdf (const juce::File& edfFile);

/** Parse PhysioBank-compatible `.edf.event` (binary wrapper around `T0 duration:` records). */
Result importPhysioNetEdfEventMarkers (const juce::File& edfEventFile);

/**
 * External marker file only: rejects unsupported extensions and empty parses.
 * Use importFromEegCompanionFile when loading events from the EEG source path on Run.
 */
Result importExternalMarkerFile (const juce::File& file,
                                 double sampleRateHint = 0.0,
                                 double totalDurationHint = 0.0);

/** Reads markers from the EEG recording's source file (Run / file load). */
Result importFromEegCompanionFile (const juce::File& file,
                                   double sampleRateHint = 0.0,
                                   double totalDurationHint = 0.0);

/** @deprecated Use importFromEegCompanionFile or importExternalMarkerFile. */
Result importFromFile (const juce::File& file,
                       double sampleRateHint = 0.0,
                       double totalDurationHint = 0.0);

/** BrainVision: parse .vmrk next to .vhdr (or path given). */
Result importBrainVisionMarkers (const juce::File& vhdrOrVmrkFile, double sampleRateHz);

/** Tabular events (BIDS events.tsv, CSV/TSV with onset + label columns). */
Result importTableMarkers (const juce::File& tableFile, double sampleRateHint);

/** Legacy CSV: marker/trigger column on continuous data export. */
Result importCsvMarkers (const juce::File& csvFile, double sampleRateHint);

/** JSON array of {time, text} or {onset, trial_type}. */
Result importJsonMarkers (const juce::File& jsonFile);

/** Plain text: one event per line (time sec + label, or sample index + label). */
Result importTextMarkers (const juce::File& textFile, double sampleRateHint);

/** HDF5 native export: markers group. */
Result importHdf5Markers (const juce::File& hdf5File);

} // namespace EventsImporter
