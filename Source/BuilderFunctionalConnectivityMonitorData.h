#pragma once

#include <JuceHeader.h>
#include <vector>

/** Functional connectivity monitor from functional_connectivity_monitor.json. */
struct BuilderFunctionalConnectivityMonitorData
{
    bool valid = false;
    juce::String method;
    juce::String methodLabel;
    juce::String band;
    float fminHz = 8.0f;
    float fmaxHz = 12.0f;
    int nChannels = 0;
    int nChannelsPlot = 0;
    int nEpochs = 0;
    std::vector<juce::String> chNames;
    /** Symmetric N x N coupling in [0, 1]. */
    std::vector<std::vector<float>> matrix;
    juce::String heatmapPngFileName;
    juce::String chordPngFileName;
    bool heatmapOk = false;
    bool chordOk = false;

    static BuilderFunctionalConnectivityMonitorData fromJsonFile (const juce::File& path);
};
