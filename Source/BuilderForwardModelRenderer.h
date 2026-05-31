#pragma once

#include "BuilderForwardModelMonitorData.h"
#include <JuceHeader.h>

namespace BuilderForwardModelRenderer
{
struct RenderOptions
{
    bool preferCachedPng = true;
    bool showStatsOverlay = true;
};

bool renderForwardModelSummary (const BuilderForwardModelMonitorData& data,
                                const juce::File& cachedPng,
                                const RenderOptions& options,
                                int widthPx,
                                int heightPx,
                                juce::Image& outImage);
} // namespace BuilderForwardModelRenderer
