#pragma once

#include "BuilderGraphStructureRenderer.h"
#include <JuceHeader.h>
#include <vector>

struct MlModelInspectorData
{
    bool valid = false;
    juce::String mode;
    juce::String title;
    std::vector<std::vector<float>> matrix;
    int depthMax = 1;
    int featureMax = 1;
    bool featureGatEnabled = false;
    GraphStructurePayload graph;
    juce::String error;
};

namespace BuilderMlModelInspectorRenderer
{
MlModelInspectorData loadFromJson (const juce::File& jsonFile);
bool render (const MlModelInspectorData& data, int plotW, int plotH, juce::Image& out,
             double pulsePhase01 = 0.0, bool animatePulse = false);
} // namespace BuilderMlModelInspectorRenderer
