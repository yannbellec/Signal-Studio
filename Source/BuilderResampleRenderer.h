#pragma once

#include "BuilderResampleMonitorData.h"
#include <JuceHeader.h>

namespace BuilderResampleRenderer
{
struct RenderOptions
{
    bool preferCachedPng = true;
    bool showStatsOverlay = true;
};

bool renderResampleSummary (const BuilderResampleMonitorData& data,
                            const juce::File& cachedPng,
                            const RenderOptions& options,
                            int widthPx,
                            int heightPx,
                            juce::Image& outImage);
} // namespace BuilderResampleRenderer
