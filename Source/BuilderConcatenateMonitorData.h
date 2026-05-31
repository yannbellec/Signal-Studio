#pragma once

#include <JuceHeader.h>
#include <vector>

struct BuilderConcatenateMonitorData
{
    bool valid = false;
    int nEpochsBefore = 0;
    int nEpochsAfter = 0;
    int nInputs = 0;
    std::vector<juce::String> inputLabels;
    std::vector<int> nEpochsPerInput;
    bool addKeys = true;
    juce::String copyAnnotations;
    juce::String plotPngFileName;
    bool plotOk = false;

    static BuilderConcatenateMonitorData fromJsonFile (const juce::File& path);
};
