#pragma once

#include <JuceHeader.h>
#include <vector>

struct ReconMonitorData
{
    bool valid = false;
    juce::String title;
    juce::String overlayMode;
    std::vector<float> timesSec;
    std::vector<float> original;
    std::vector<float> reconstructed;
    std::vector<float> residual;
    float rmse = 0.0f;
    float correlation = 0.0f;
};

namespace BuilderReconMonitorRenderer
{
ReconMonitorData loadFromJson (const juce::File& jsonFile);
bool render (const ReconMonitorData& data, int plotW, int plotH, juce::Image& out);
} // namespace BuilderReconMonitorRenderer
