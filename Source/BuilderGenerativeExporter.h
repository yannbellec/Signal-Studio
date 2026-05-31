#pragma once

#include <JuceHeader.h>

class BuilderGenerativeExporter
{
public:
    struct Params
    {
        int nChannels = 32;
        int nTimes = 256;
        juce::String algorithm = "wgan_gp";
        juce::String backbone = "cnn";
        int latentDim = 64;
        bool conditioning = false;
        int nClasses = 2;
    };

    struct RunResult
    {
        bool ok = false;
        juce::String error;
        juce::String summary;
        juce::File modelSpecPath;
        juce::File manifestPath;
    };

    static RunResult exportUntrainedSpec (const Params& params, const juce::File& outputDir, int nodeId);
};
