#pragma once

#include "BuilderExportMonitorData.h"
#include <JuceHeader.h>

namespace BuilderExportRenderer
{
struct RenderOptions
{
    bool showStatsOverlay = true;
};

bool renderExportSummary (const BuilderExportMonitorData& data,
                          const RenderOptions& options,
                          int widthPx,
                          int heightPx,
                          juce::Image& outImage);
} // namespace BuilderExportRenderer
