#pragma once

#include <JuceHeader.h>

class BuilderTransferLearningExporter
{
public:
    struct Params
    {
        int nChannels = 32;
        int nTimes = 256;
        int nClasses = 2;
        juce::String alignment = "dann";
        juce::String backbone = "eegnet";
        float dropout = 0.5f;
    };

    struct RunResult
    {
        bool ok = false;
        juce::String error;
        juce::String summary;
        juce::File modelSpecPath;
        juce::File manifestPath;
    };

    static juce::File resolveScript();
    static RunResult exportUntrainedSpec (const Params& params, const juce::File& outputDir, int nodeId);
};
