#pragma once

#include "Recording.h"
#include <JuceHeader.h>
#include <vector>

/** Shift event onset times to correct display / response latency (BUILDER LATENCY SHIFTER). */
namespace LatencyShifter
{
/** Distinct marker.text values (sorted), excluding empty. */
juce::StringArray uniqueMarkerLabels (const std::vector<Recording::Marker>& markers);

/** Apply offset in ms; @p targetLabel "All" shifts every marker. Times clamped to [0, totalDurationSec] when duration > 0. */
std::vector<Recording::Marker> applyShift (const std::vector<Recording::Marker>& in,
                                            const juce::String& targetLabel,
                                            float offsetMs,
                                            double sampleRate,
                                            double totalDurationSec);

/** Count markers that would be shifted for the given target. */
int countAffected (const std::vector<Recording::Marker>& markers, const juce::String& targetLabel);

bool markerMatchesTarget (const juce::String& markerText, const juce::String& targetLabel);
} // namespace LatencyShifter
