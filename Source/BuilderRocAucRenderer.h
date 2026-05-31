#pragma once

#include "BuilderRocAucMonitorData.h"
#include <JuceHeader.h>

struct BuilderRocAucRenderer
{
    struct RenderOptions
    {
        int curveKind = 0;
        bool confidenceBand = false;
    };

    static bool renderRocPlot (const BuilderRocAucMonitorData& data,
                               int widthPx,
                               int heightPx,
                               juce::Image& outImage);
    static bool renderRocPlot (const BuilderRocAucMonitorData& data,
                               int widthPx,
                               int heightPx,
                               juce::Image& outImage,
                               const RenderOptions& opts);
};
