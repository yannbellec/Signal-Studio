#pragma once

#include "Tools/CspEngine.h"
#include "Tools/Recording.h"
#include <JuceHeader.h>
#include <vector>

/** 2D labeled scatter (point cloud) for BUILDER; ideal after CSP. */
namespace BuilderScatterRenderer
{
struct RenderOptions
{
    CspEngine::Params cspParams;
    int axisChannelIndexX = 0;
    int axisChannelIndexY = 1;
    bool log10Power = true;
    bool showEllipses = true;
    juce::String axisLabelX;
    juce::String axisLabelY;
};

bool renderScatterPlot (const std::vector<Recording::Channel>& channels,
                        double sampleRate,
                        const std::vector<Recording::Marker>& markers,
                        double totalDurationSec,
                        const RenderOptions& options,
                        int widthPx,
                        int heightPx,
                        juce::Image& outImage);

/** Pick default X/Y channel indices (prefers CSP 1 / CSP 2). */
void resolveDefaultScatterAxes (const std::vector<Recording::Channel>& channels,
                                int& axisXOut,
                                int& axisYOut,
                                juce::String& labelXOut,
                                juce::String& labelYOut);
} // namespace BuilderScatterRenderer
