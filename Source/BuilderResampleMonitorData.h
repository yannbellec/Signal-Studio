#pragma once

#include <JuceHeader.h>

/** Resample monitor artifacts from resample_monitor.json (MNE resample). */
struct BuilderResampleMonitorData
{
    bool valid = false;
    bool skipped = false;
    juce::String skipReason;
    float sfreqBefore = 0.0f;
    float sfreqAfter = 0.0f;
    int nSamplesBefore = 0;
    int nSamplesAfter = 0;
    float durationSecBefore = 0.0f;
    float durationSecAfter = 0.0f;
    bool rawResampled = false;
    bool epochsResampled = false;
    int nEpochs = 0;
    float reductionFactor = 1.0f;
    juce::String plotPngFileName;
    bool plotOk = false;

    static BuilderResampleMonitorData fromJsonFile (const juce::File& path);
};
