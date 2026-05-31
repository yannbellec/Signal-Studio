#pragma once

#include <JuceHeader.h>

/** PyTorch ShallowConvNet spec export for BUILDER (via scripts/dl_pipeline_run.py). */
class BuilderShallowConvNetExporter
{
public:
    struct Params
    {
        int temporalKernel = 25;
        int nFilters = 40;
        int poolWindow = 75;
        int poolStride = 15;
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
