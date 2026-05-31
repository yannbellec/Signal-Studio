#pragma once

#include <JuceHeader.h>

struct BuilderSourceEstimateMonitorData
{
    bool valid = false;
    juce::String method;
    float snr = 3.0f;
    float lambda2 = 0.0f;
    juce::String evokedFile;
    int nVertices = 0;
    int nTimes = 0;
    float peakAmp = 0.0f;
    float peakTimeS = 0.0f;
    int peakTIdx = 0;
    juce::String plotPngFileName;
    bool plotOk = false;

    static BuilderSourceEstimateMonitorData fromJsonFile (const juce::File& path);
};
