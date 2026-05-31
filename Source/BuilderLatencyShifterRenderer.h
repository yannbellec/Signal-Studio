#pragma once

#include "Recording.h"
#include <JuceHeader.h>
#include <vector>

/** Before/after timeline preview for LATENCY SHIFTER card. */
namespace BuilderLatencyShifterRenderer
{
void paintShiftTimeline (juce::Graphics& g,
                         juce::Rectangle<float> bounds,
                         const std::vector<Recording::Marker>& before,
                         const std::vector<Recording::Marker>& after,
                         const juce::String& targetLabel,
                         float offsetMs,
                         double totalDurationSec);

juce::Image renderShiftTimeline (const std::vector<Recording::Marker>& before,
                                 const std::vector<Recording::Marker>& after,
                                 const juce::String& targetLabel,
                                 float offsetMs,
                                 double totalDurationSec,
                                 int widthPx,
                                 int heightPx);
} // namespace BuilderLatencyShifterRenderer
