#pragma once

#include <JuceHeader.h>
#include <array>
#include <utility>
#include <vector>

struct GraphStructurePayload
{
    bool valid = false;
    juce::String title;
    juce::String layoutName;
    std::vector<std::array<float, 2>> screenPos;
    std::vector<std::pair<int, int>> edges;
    std::vector<float> edgeWeights;
    std::vector<float> nodeActivation;
    std::vector<juce::String> chNames;
    bool showLabels = true;
    float edgeThreshold = 0.0f;
    juce::String error;
};

namespace BuilderGraphStructureRenderer
{
GraphStructurePayload loadFromJson (const juce::File& jsonFile);

bool render (const GraphStructurePayload& data,
             int plotW,
             int plotH,
             juce::Image& outImage,
             double pulsePhase01 = 0.0,
             bool animatePulse = false,
             const juce::String& headerTitle = "Graph Structure Viewer");
} // namespace BuilderGraphStructureRenderer
