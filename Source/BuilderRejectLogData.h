#pragma once

#include <JuceHeader.h>
#include <vector>

/** Parsed autoreject RejectLog (labels 0=good, 1=bad, 2=interpolated). */
struct BuilderRejectLogData
{
    bool valid = false;
    int nEpochs = 0;
    int nChannels = 0;
    std::vector<int> labels;
    std::vector<int> badEpochs;
    juce::StringArray chNames;

    static BuilderRejectLogData fromJsonFile (const juce::File& path);
    static BuilderRejectLogData fromVar (const juce::var& root);
};
