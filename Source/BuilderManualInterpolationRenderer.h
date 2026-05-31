#pragma once

#include "BuilderManualInterpolationMonitorData.h"
#include <JuceHeader.h>

namespace BuilderManualInterpolationRenderer
{
struct RenderOptions
{
    bool preferCachedPng = true;
    bool showStatsOverlay = true;
};

bool renderManualInterpolationTopo (const BuilderManualInterpolationMonitorData& data,
                                    const juce::File& cachedPng,
                                    const RenderOptions& options,
                                    int widthPx,
                                    int heightPx,
                                    juce::Image& outImage);
} // namespace BuilderManualInterpolationRenderer
