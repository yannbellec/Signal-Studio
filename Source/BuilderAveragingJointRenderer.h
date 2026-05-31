#pragma once

#include "BuilderAveragingMonitorData.h"
#include <JuceHeader.h>

namespace BuilderAveragingJointRenderer
{
struct RenderOptions
{
    bool preferJointPng = true;
    bool drawButterflyFallback = true;
    int zoomPercent = 100;
};

bool renderAveragingJointPlot (const BuilderAveragingMonitorData& data,
                               const juce::File& jointPngFile,
                               const RenderOptions& options,
                               int plotW,
                               int plotH,
                               juce::Image& out);
} // namespace BuilderAveragingJointRenderer
