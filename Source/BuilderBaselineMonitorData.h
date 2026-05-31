#pragma once

#include <JuceHeader.h>
#include <vector>

struct BuilderBaselineMonitorData
{
    bool valid = false;
    float baselineBmin = -0.2f;
    float baselineBmax = 0.0f;
    float epochTmin = -0.2f;
    float epochTmax = 0.8f;
    int nEpochs = 0;
    juce::String previewChName;
    float offsetBeforeUv = 0.0f;
    float offsetAfterUv = 0.0f;
    std::vector<float> timesSec;
    std::vector<float> meanBeforeUv;
    std::vector<float> meanAfterUv;
    juce::String plotPngFileName;
    bool plotOk = false;

    static BuilderBaselineMonitorData fromJsonFile (const juce::File& path);
};
