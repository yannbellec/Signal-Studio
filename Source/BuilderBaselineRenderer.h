#pragma once

#include "BuilderBaselineMonitorData.h"
#include <JuceHeader.h>

namespace BuilderBaselineRenderer
{
struct RenderOptions
{
    bool preferCachedPng = true;
    bool showStatsOverlay = true;
};

bool renderBaselineCorrectionSummary (const BuilderBaselineMonitorData& data,
                                      const juce::File& cachedPng,
                                      const RenderOptions& options,
                                      int widthPx,
                                      int heightPx,
                                      juce::Image& outImage);
} // namespace BuilderBaselineRenderer
