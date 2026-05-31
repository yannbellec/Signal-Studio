#pragma once

#include <JuceHeader.h>

class BuilderFbcspClassifier
{
public:
    struct Params
    {
        int mComponents = 4;
        juce::String selectionMethod = "mibif";
        int kFeatures = 10;
        juce::String finalClassifier = "svm";
    };

    struct RunResult
    {
        bool ok = false;
        juce::String error;
        juce::String summary;
        juce::File modelSpecPath;
    };

    static RunResult exportUntrainedSpec (const Params& params, const juce::File& outputDir, int nodeId);
};
