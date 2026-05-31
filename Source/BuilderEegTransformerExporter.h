#pragma once

#include <JuceHeader.h>

/** PyTorch EEG-Transformer spec export for BUILDER (via scripts/dl_pipeline_run.py). */
class BuilderEegTransformerExporter
{
public:
    struct Params
    {
        int nHeads = 8;
        int nLayers = 4;
        int embedDim = 64;
        int mlpExpansion = 4;
        float dropout = 0.1f;
        int nChannels = 0;
        int nPatches = 0;
        int patchLen = 0;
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
