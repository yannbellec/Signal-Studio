#pragma once

#include "Tools/Recording.h"
#include <JuceHeader.h>
#include <vector>

/** Event-related potential (ERP) average waveform for BUILDER ERP monitor. */
namespace BuilderErpRenderer
{
struct RenderOptions
{
    float tPreMs = -200.0f;
    float tPostMs = 800.0f;
    float baselineStartMs = -200.0f;
    float baselineEndMs = 0.0f;
    juce::String eventTagA = "1";
    juce::String eventTagB;
    bool allChannels = true;
    int channelIndex = 0;
    float smoothMs = 10.0f;
    int minTrials = 5;
    bool showSemBand = true;
    bool normalizeAmplitude = false;
    bool overlayConditionB = false;
};

bool renderErpWaveform (const std::vector<Recording::Channel>& channels,
                      double sampleRate,
                      const std::vector<Recording::Marker>& markers,
                      const RenderOptions& options,
                      int widthPx,
                      int heightPx,
                      juce::Image& outImage);
} // namespace BuilderErpRenderer
