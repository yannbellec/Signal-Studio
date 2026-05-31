#pragma once

#include "Tools/Recording.h"
#include <JuceHeader.h>
#include <vector>

/** MNE-style epochs image (2D heatmap: time ms x trial index) for BUILDER. */
namespace BuilderEpochsImageRenderer
{
struct RenderOptions
{
    float tPreMs = -200.0f;
    float tPostMs = 800.0f;
    float baselineStartMs = -200.0f;
    float baselineEndMs = 0.0f;
    bool applyBaseline = true;
    bool allChannels = true;
    int channelIndex = 0;
    int colormapIndex = 0;
    bool symmetricScale = true;
    int sortTrialsIndex = 0;
    bool showMeanRow = false;
    int minTrials = 1;
};

bool renderEpochsImage (const std::vector<Recording::Channel>& channels,
                      double sampleRate,
                      const std::vector<Recording::Marker>& markers,
                      const RenderOptions& options,
                      int widthPx,
                      int heightPx,
                      juce::Image& outImage);
} // namespace BuilderEpochsImageRenderer
