#pragma once

#include "BuilderThresholdMonitorData.h"
#include "Tools/Recording.h"
#include <JuceHeader.h>
#include <vector>

namespace BuilderMneThresholdMonitorRenderer
{
enum class InspectMode
{
    continuous = 0,
    epoch = 1,
    channel = 2
};

struct RenderOptions
{
    InspectMode inspectMode = InspectMode::continuous;
    int epochIndex = 0;
    int channelIndex = 0;
    float tminSec = -0.2f;
    float tmaxSec = 0.8f;
    float peakRejectUv = 0.0f;
    float flatRejectUv = 0.0f;
};

bool renderThresholdMonitor (const std::vector<Recording::Channel>& channels,
                             double sampleRate,
                             const BuilderThresholdMonitorData& data,
                             const RenderOptions& options,
                             int widthPx,
                             int heightPx,
                             juce::Image& outImage);
} // namespace BuilderMneThresholdMonitorRenderer
