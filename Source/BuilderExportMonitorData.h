#pragma once

#include <JuceHeader.h>

struct BuilderExportMonitorData
{
    bool valid = false;
    juce::String objectType;
    juce::String formatLabel;
    juce::String outputPath;
    int nChannels = 0;
    float durationSec = 0.0f;
    int nEpochs = 0;
    float sfreq = 0.0f;
    juce::String sourceFile;
    int64 fileSizeBytes = 0;
    float fileSizeMb = 0.0f;

    static BuilderExportMonitorData fromJsonFile (const juce::File& path);
};
