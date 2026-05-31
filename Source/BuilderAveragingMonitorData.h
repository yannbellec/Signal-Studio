#pragma once

#include <JuceHeader.h>
#include <vector>

/** Averaging (evoked) monitor artifacts from averaging_monitor.json. */
struct BuilderAveragingMonitorData
{
    bool valid = false;
    juce::String condition;
    int nEpochs = 0;
    int nEpochsTotal = 0;
    double sfreq = 250.0;
    float tminSec = -0.2f;
    float tmaxSec = 0.8f;

    std::vector<float> timesMs;
    std::vector<juce::String> chNames;
    /** n_channels x n_times (microvolts). */
    std::vector<std::vector<float>> dataUv;
    std::vector<std::vector<float>> semUv;

    std::vector<float> peakTimesMs;
    juce::String jointImageFileName;
    bool plotJointRequested = true;
    bool plotJointOk = false;

    static BuilderAveragingMonitorData fromJsonFile (const juce::File& path);
};
