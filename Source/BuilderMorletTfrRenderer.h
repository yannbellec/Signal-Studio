#pragma once

#include "BuilderMorletTfrMonitorData.h"
#include <JuceHeader.h>

/** Morlet TFR heatmap (time X, frequency Y, power color) from MNE monitor JSON. */
namespace BuilderMorletTfrRenderer
{
struct RenderOptions
{
    int colormap = 0;
    bool showTimeZeroLine = true;
    bool preferCachedPng = false;
    int zoomPercent = 100;
};

bool renderMorletTfrHeatmap (const BuilderMorletTfrMonitorData& data,
                            const juce::File& cachedPng,
                            const RenderOptions& options,
                            int widthPx,
                            int heightPx,
                            juce::Image& outImage);
} // namespace BuilderMorletTfrRenderer
