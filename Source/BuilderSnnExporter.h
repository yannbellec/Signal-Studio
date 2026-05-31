#pragma once

#include <JuceHeader.h>

namespace BuilderSnnExporter
{
struct Params
{
    int nChannels = 32;
    int nTimeSteps = 128;
    int nClasses = 2;
    juce::String dynamics = "lif";
    float tauMs = 10.0f;
    float timeStepMs = 1.0f;
    bool softReset = false;
    float threshold = 1.0f;
};

struct RunResult
{
    bool ok = false;
    juce::String summary;
    juce::String error;
    juce::File modelSpecPath;
    juce::File manifestPath;
};

juce::File resolveScript();
RunResult exportUntrainedSpec (const Params& params, const juce::File& outputDir, int nodeId);
} // namespace BuilderSnnExporter
