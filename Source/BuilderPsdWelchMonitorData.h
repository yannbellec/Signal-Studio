#pragma once

#include <JuceHeader.h>
#include <vector>

/** Welch PSD monitor artifacts from psd_welch_monitor.json (MNE compute_psd). */
struct BuilderPsdWelchMonitorData
{
    bool valid = false;
    juce::String condition;
    int nEpochs = 0;
    int nEpochsTotal = 0;
    double sfreq = 250.0;
    float fminHz = 0.0f;
    float fmaxHz = 50.0f;

    std::vector<float> freqsHz;
    std::vector<juce::String> chNames;
    /** n_channels x n_freqs (uV^2/Hz). */
    std::vector<std::vector<float>> powerUv2Hz;
    std::vector<std::vector<float>> powerDb;
    std::vector<float> grandAvgUv2Hz;
    std::vector<float> grandAvgDb;

    juce::String plotPngFileName;
    bool plotOk = false;

    static BuilderPsdWelchMonitorData fromJsonFile (const juce::File& path);
};
