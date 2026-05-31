#pragma once

#include <JuceHeader.h>
#include <vector>

/** Morlet TFR monitor artifacts from morlet_tfr_monitor.json (MNE tfr_morlet). */
struct BuilderMorletTfrMonitorData
{
    bool valid = false;
    juce::String condition;
    int nEpochs = 0;
    int nEpochsTotal = 0;
    int channelIndex = -1;
    double sfreq = 250.0;
    float fminHz = 4.0f;
    float fmaxHz = 40.0f;
    float nCycles = 7.0f;
    juce::String nCyclesMode;
    int decim = 1;
    bool averageEpochs = true;
    bool useFft = true;
    bool zeroMean = false;
    float tminMs = 0.0f;
    float tmaxMs = 0.0f;

    std::vector<float> timesMs;
    std::vector<float> freqsHz;
    /** n_freqs x n_times (dB). */
    std::vector<std::vector<float>> powerDb;
    std::vector<juce::String> chNames;

    juce::String plotPngFileName;
    bool plotOk = false;

    static BuilderMorletTfrMonitorData fromJsonFile (const juce::File& path);
};
