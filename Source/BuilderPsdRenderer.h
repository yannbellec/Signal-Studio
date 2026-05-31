#pragma once

#include "Tools/Recording.h"
#include <JuceHeader.h>
#include <vector>

/** Welch PSD line plot for BUILDER PSD monitor cards. */
namespace BuilderPsdRenderer
{
struct RenderOptions
{
    bool scaleDb = true;
    bool allChannels = true;
    int channelIndex = 0;
    int fftSize = 1024;
    float overlapPercent = 50.0f;
    float fMaxHz = 80.0f;
    int windowType = 0;
    bool aggregateMedian = false;
    bool showLineNoiseMarkers = true;
};

bool renderPsdPlot (const std::vector<Recording::Channel>& channels,
                    double sampleRate,
                    const RenderOptions& options,
                    int widthPx,
                    int heightPx,
                    juce::Image& outImage);
} // namespace BuilderPsdRenderer
