#pragma once

#include <JuceHeader.h>
#include <vector>

struct BuilderDropChannelsMonitorData
{
    bool valid = false;
    int nChannelsBefore = 0;
    int nChannelsAfter = 0;
    std::vector<juce::String> chNamesBefore;
    std::vector<juce::String> chNamesAfter;
    std::vector<juce::String> dropped;
    bool epochsDropped = false;
    int nEpochs = 0;
    juce::String plotPngFileName;
    bool plotOk = false;

    static BuilderDropChannelsMonitorData fromJsonFile (const juce::File& path);
};
