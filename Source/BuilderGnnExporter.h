#pragma once

#include <JuceHeader.h>

/** PyTorch Geometric GNN spec export (scripts/dl_pipeline_run.py). */
class BuilderGnnExporter
{
public:
    struct Params
    {
        int layerType = 0;
        int hiddenLayers = 3;
        int globalPool = 0;
        int nChannels = 0;
        int nFeatures = 1;
        int nClasses = 2;
        bool learnableAdjacency = false;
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
