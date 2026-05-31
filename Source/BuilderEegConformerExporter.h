#pragma once

#include <JuceHeader.h>

/** PyTorch EEG-Conformer spec export for BUILDER (via scripts/dl_pipeline_run.py). */
class BuilderEegConformerExporter
{
public:
    struct Params
    {
        int temporalKernel = 25;
        int nFilters = 40;
        int embedDim = 40;
        int nHeads = 10;
        int nLayers = 6;
        int poolKernel = 75;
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
