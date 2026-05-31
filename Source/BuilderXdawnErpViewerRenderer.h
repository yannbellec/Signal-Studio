#pragma once

#include <JuceHeader.h>
#include <vector>

struct XdawnErpData
{
    bool valid = false;
    juce::String title;
    std::vector<float> timesMs;
    std::vector<float> curveTarget;
    std::vector<float> curveNontarget;
    float p300Ms = 300.0f;
    juce::String displayMode;
};

class BuilderXdawnErpViewerRenderer
{
public:
    static XdawnErpData loadFromJson (const juce::File& jsonFile);
    static bool render (const XdawnErpData& data, int plotW, int plotH, juce::Image& out);
};
