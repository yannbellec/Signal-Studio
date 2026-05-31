#pragma once

#include <JuceHeader.h>

/** PyTorch EEGNet spec export for BUILDER (via scripts/dl_pipeline_run.py). */
class BuilderEegNetExporter
{
public:
    struct Params
    {
        int F1 = 8;
        int D = 2;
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
