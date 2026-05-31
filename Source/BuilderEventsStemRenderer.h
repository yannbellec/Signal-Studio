#pragma once

#include "Tools/Recording.h"
#include <JuceHeader.h>
#include <vector>

/** MNE-style event stem plot (time vs trigger ID) for BUILDER. */
namespace BuilderEventsStemRenderer
{
struct RenderOptions
{
    bool showEventLabels = false;
};

bool renderEventsStemPlot (const std::vector<Recording::Marker>& markers,
                           double durationSec,
                           const RenderOptions& options,
                           int widthPx,
                           int heightPx,
                           juce::Image& outImage);
} // namespace BuilderEventsStemRenderer
