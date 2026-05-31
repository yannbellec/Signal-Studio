#pragma once

#include <JuceHeader.h>

namespace BuilderGnnBrainRenderer
{
struct GnnBrainPayload
{
    bool valid = false;
    std::vector<std::array<float, 3>> nodePos;
    std::vector<std::pair<int, int>> edges;
    std::vector<float> nodeActivation;
    std::vector<juce::String> chNames;
    juce::String phaseLabel;
    bool pulseOn = true;
};

bool loadFromJson (const juce::File& jsonFile, GnnBrainPayload& out);

bool renderGnnBrain (const GnnBrainPayload& data,
                     const juce::File& cachedPng,
                     int widthPx,
                     int heightPx,
                     juce::Image& outImage,
                     double pulsePhase01 = 0.0);
} // namespace BuilderGnnBrainRenderer
