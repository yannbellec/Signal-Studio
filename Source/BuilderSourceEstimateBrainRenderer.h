#pragma once

#include "BuilderSourceEstimateMonitorData.h"
#include <JuceHeader.h>

namespace BuilderSourceEstimateBrainRenderer
{
struct RenderOptions
{
    bool preferCachedPng = true;
    bool showStatsOverlay = true;
};

bool renderSourceEstimateBrain (const BuilderSourceEstimateMonitorData& data,
                                const juce::File& cachedPng,
                                const RenderOptions& options,
                                int widthPx,
                                int heightPx,
                                juce::Image& outImage);
} // namespace BuilderSourceEstimateBrainRenderer
