#pragma once

#include <JuceHeader.h>

class BuilderRiemannClassifier
{
public:
    struct Params
    {
        juce::String algorithm = "tangent_lr";
        juce::String metric = "riemann";
    };

    struct RunResult
    {
        bool ok = false;
        juce::String error;
        juce::String summary;
        juce::File modelSpecPath;
    };

    static RunResult exportUntrainedSpec (const Params& params, const juce::File& outputDir, int nodeId);
    static juce::File resolveScript();
};
