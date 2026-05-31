#pragma once

#include <JuceHeader.h>
#include <vector>

struct SyntheticInspectorData
{
    bool valid = false;
    juce::String title;
    juce::String viewMode;
    std::vector<float> realSeries;
    std::vector<float> synthSeries;
    std::vector<float> psdFreqs;
    std::vector<float> psdReal;
    std::vector<float> psdSynth;
    std::vector<std::array<float, 2>> points;
    std::vector<int> domains;
    float fid = -1.0f;
    bool fidComputed = false;
};

class BuilderSyntheticInspectorRenderer
{
public:
    static SyntheticInspectorData loadFromJson (const juce::File& jsonFile);
    static bool render (const SyntheticInspectorData& data, int plotW, int plotH, juce::Image& out);
};
