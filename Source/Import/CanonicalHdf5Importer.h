#pragma once

#include "Tools/Recording.h"
#include <JuceHeader.h>
#include <memory>

namespace CanonicalHdf5Importer
{
inline constexpr const char* kSchemaVersion = "signal_studio_import_v1";

/** True if file has root schema_version == signal_studio_import_v1. */
bool isCanonicalImportFile (const juce::File& h5File);

/** Import signal_studio_import_v1 HDF5 into Recording. */
bool importFromFile (const juce::File& h5File,
                     Recording& rec,
                     juce::String& outError);

/** Build Recording from canonical import file (heap allocated). */
std::unique_ptr<Recording> loadRecording (const juce::File& h5File, juce::String& outError);
} // namespace CanonicalHdf5Importer
