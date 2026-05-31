#pragma once

#include "BuilderConcatenateMonitorData.h"
#include <JuceHeader.h>

namespace BuilderConcatenateRenderer
{
struct RenderOptions
{
    bool preferCachedPng = true;
    bool showStatsOverlay = true;
};

bool renderConcatenateSummary (const BuilderConcatenateMonitorData& data,
                               const juce::File& cachedPng,
                               const RenderOptions& options,
                               int widthPx,
                               int heightPx,
                               juce::Image& out);
} // namespace BuilderConcatenateRenderer
