#pragma once
#include <JuceHeader.h>

class BuilderTSCeptionExporter
{
public:
    struct Params
    {
        int nTemporalFilters = 15;
        int asymKernels = 4;
        int globalKernels = 4;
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
