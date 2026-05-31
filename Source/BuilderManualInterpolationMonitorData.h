#pragma once

#include <JuceHeader.h>
#include <vector>

struct BuilderManualInterpolationChannelPos
{
    juce::String name;
    float xMm = 0.0f;
    float yMm = 0.0f;
    float zMm = 0.0f;
};

struct BuilderManualInterpolationMonitorData
{
    bool valid = false;
    int nChannels = 0;
    int nRepaired = 0;
    std::vector<juce::String> chNames;
    std::vector<juce::String> repaired;
    std::vector<BuilderManualInterpolationChannelPos> chPositions;
    bool epochsUpdated = false;
    int nEpochs = 0;
    juce::String plotPngFileName;
    bool plotOk = false;

    static BuilderManualInterpolationMonitorData fromJsonFile (const juce::File& path);
};
