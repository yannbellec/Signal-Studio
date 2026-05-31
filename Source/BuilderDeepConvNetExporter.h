#pragma once

#include <JuceHeader.h>

/** PyTorch DeepConvNet spec export for BUILDER (via scripts/dl_pipeline_run.py). */
class BuilderDeepConvNetExporter
{
public:
    struct Params
    {
        int temporalKernel = 25;
        int firstFilters = 25;
        int nDeepBlocks = 3;
        juce::String activation = "elu";
        juce::String pooling = "max";
        float dropout = 0.5f;
        int nChannels = 0;
        int nTimes = 0;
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

    static juce::File resolveScript();
    static RunResult exportUntrainedSpec (const Params& params, const juce::File& outputDir, int nodeId);
};
