#pragma once

#include <JuceHeader.h>
#include <vector>

struct BuilderForwardModelChannelPos
{
    juce::String name;
    float xMm = 0.0f;
    float yMm = 0.0f;
    float zMm = 0.0f;
};

struct BuilderForwardModelMonitorData
{
    bool valid = false;
    juce::String templateName;
    juce::String modelType;
    juce::String sourceSpacing;
    int nSources = 0;
    int nChannels = 0;
    int nChannelsPositioned = 0;
    int nnz = 0;
    bool precomputedSrc = false;
    bool precomputedBem = false;
    std::vector<BuilderForwardModelChannelPos> chPositions;
    juce::String plotPngFileName;
    bool plotOk = false;

    static BuilderForwardModelMonitorData fromJsonFile (const juce::File& path);
};
