#pragma once

#include <JuceHeader.h>

/** PyTorch EEG-TCNet spec export for BUILDER (via scripts/dl_pipeline_run.py). */
class BuilderEegTcNetExporter
{
public:
    struct Params
    {
        int f1 = 8;
        int tcnKernel = 4;
        int tcnBlocks = 2;
        int dilationMult = 2;
        bool causal = true;
        float dropout = 0.3f;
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
