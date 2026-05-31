#pragma once

#include "BuilderPsdWelchMonitorData.h"
#include <JuceHeader.h>

/** 2D Welch PSD plot (frequency vs power) from MNE monitor JSON. */
namespace BuilderPsdWelchRenderer
{
struct RenderOptions
{
    bool scaleDb = true;
    bool allChannels = true;
    int channelIndex = 0;
    float fMaxHz = 50.0f;
    bool showLineNoiseMarkers = true;
    bool preferCachedPng = false;
};

bool renderPsdWelchPlot (const BuilderPsdWelchMonitorData& data,
                         const juce::File& cachedPng,
                         const RenderOptions& options,
                         int widthPx,
                         int heightPx,
                         juce::Image& outImage);
} // namespace BuilderPsdWelchRenderer
