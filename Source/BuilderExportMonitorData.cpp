#include "BuilderExportMonitorData.h"

BuilderExportMonitorData BuilderExportMonitorData::fromJsonFile (const juce::File& path)
{
    BuilderExportMonitorData d;
    if (! path.existsAsFile())
        return d;

    const auto parsed = juce::JSON::parse (path.loadFileAsString());
    if (parsed.isVoid())
        return d;

    d.valid = (bool) parsed.getProperty ("valid", false);
    if (! d.valid)
        return d;

    d.objectType = parsed.getProperty ("object_type", juce::String()).toString();
    d.formatLabel = parsed.getProperty ("format", juce::String()).toString();
    d.outputPath = parsed.getProperty ("output_path", juce::String()).toString();
    d.nChannels = (int) parsed.getProperty ("n_channels", 0);
    d.durationSec = (float) (double) parsed.getProperty ("duration_sec", 0.0);
    d.nEpochs = (int) parsed.getProperty ("n_epochs", 0);
    d.sfreq = (float) (double) parsed.getProperty ("sfreq", 0.0);
    d.sourceFile = parsed.getProperty ("source_file", juce::String()).toString();
    d.fileSizeBytes = (int64) (double) parsed.getProperty ("file_size_bytes", 0.0);
    d.fileSizeMb = (float) (double) parsed.getProperty ("file_size_mb", 0.0);
    return d;
}
