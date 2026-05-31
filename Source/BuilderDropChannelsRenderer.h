#pragma once

#include "BuilderDropChannelsMonitorData.h"
#include <JuceHeader.h>

namespace BuilderDropChannelsRenderer
{
struct RenderOptions
{
    bool preferCachedPng = true;
    bool showStatsOverlay = true;
};

bool renderDropChannelsSummary (const BuilderDropChannelsMonitorData& data,
                                const juce::File& cachedPng,
                                const RenderOptions& options,
                                int widthPx,
                                int heightPx,
                                juce::Image& outImage);
} // namespace BuilderDropChannelsRenderer
