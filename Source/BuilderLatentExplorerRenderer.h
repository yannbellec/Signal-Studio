#pragma once

#include <JuceHeader.h>
#include <vector>

struct LatentExplorerData
{
    bool valid = false;
    juce::String title;
    juce::String projection;
    std::vector<std::array<float, 2>> points;
    std::vector<int> labels;
    bool hasLabels = false;
};

namespace BuilderLatentExplorerRenderer
{
LatentExplorerData loadFromJson (const juce::File& jsonFile);
bool render (const LatentExplorerData& data, int plotW, int plotH, juce::Image& out);
} // namespace BuilderLatentExplorerRenderer
