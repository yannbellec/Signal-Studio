#pragma once

#include <JuceHeader.h>
#include <vector>

struct FbcspSelectionData
{
    bool valid = false;
    juce::String title;
    juce::String topBandLabel;
    std::vector<juce::String> bandLabels;
    std::vector<float> bandScores;
    std::vector<std::vector<float>> patternWeights;
    int nChannels = 0;
};

class BuilderFbcspSelectionRenderer
{
public:
    static FbcspSelectionData loadFromJson (const juce::File& jsonFile);
    static bool render (const FbcspSelectionData& data, int plotW, int plotH, juce::Image& out);
};
