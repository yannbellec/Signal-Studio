#pragma once

#include <JuceHeader.h>

namespace BuilderAutoencoderExporter
{
struct Params
{
    int nChannels = 32;
    int nTimes = 256;
    juce::String backbone = "cnn";
    int latentDim = 8;
    bool denoising = false;
    float dropout = 0.25f;
};

struct RunResult
{
    bool ok = false;
    juce::String error;
    juce::String summary;
    juce::File modelSpecPath;
    juce::File manifestPath;
};

juce::File resolveScript();
RunResult exportUntrainedSpec (const Params& params, const juce::File& outputDir, int nodeId);
} // namespace BuilderAutoencoderExporter
