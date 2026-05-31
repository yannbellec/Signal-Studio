#pragma once

#include "BuilderAveragingMonitorData.h"
#include <JuceHeader.h>
#include <vector>

/** Cluster permutation monitor: difference ERP + binary stat mask for ERP overlay. */
struct BuilderClusterPermutationMonitorData
{
    BuilderAveragingMonitorData waveform;
    std::vector<std::vector<int>> statMask;
    float pValueThreshold = 0.05f;
    int nPermutations = 1000;
    int nSignificantClusters = 0;
    float maskCoverage = 0.0f;
    juce::String conditionA;
    juce::String conditionB;
    int nEpochsA = 0;
    int nEpochsB = 0;

    bool valid() const { return waveform.valid; }

    static BuilderClusterPermutationMonitorData fromJsonFile (const juce::File& path);
};
