#pragma once

#include "BuilderFunctionalConnectivityMonitorData.h"
#include <JuceHeader.h>

namespace BuilderFunctionalConnectivityRenderer
{
struct RenderOptions
{
    int viewMode = 0;
    int colormap = 0;
    bool preferCachedPng = true;
};

bool renderFunctionalConnectivity (const BuilderFunctionalConnectivityMonitorData& data,
                                   const juce::File& heatmapPng,
                                   const juce::File& chordPng,
                                   const RenderOptions& options,
                                   int widthPx,
                                   int heightPx,
                                   juce::Image& outImage);
} // namespace BuilderFunctionalConnectivityRenderer
