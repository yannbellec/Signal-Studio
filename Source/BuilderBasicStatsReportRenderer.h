#pragma once

#include "BuilderBasicStatsMonitorData.h"
#include <JuceHeader.h>

namespace BuilderBasicStatsReportRenderer
{
struct RenderOptions
{
    bool showGauge = true;
};

bool renderBasicStatsReport (const BuilderBasicStatsMonitorData& data,
                             const RenderOptions& options,
                             int widthPx,
                             int heightPx,
                             juce::Image& outImage);
} // namespace BuilderBasicStatsReportRenderer
