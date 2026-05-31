#pragma once

#include "Recording.h"
#include <JuceHeader.h>
#include <vector>

/** Remap event / trigger codes to semantic labels (Builder EVENT MAPPER). */
namespace EventMapper
{
struct Rule
{
    juce::String codesCsv;
    juce::String label;
};

/** Parse JSON array: [{"codes":"1,2","label":"Fixation"}, ...]. */
std::vector<Rule> parseRulesJson (const juce::String& json);

juce::String rulesToJson (const std::vector<Rule>& rules);

/** Apply mapping in rule order; first match wins.
    @param brainVisionTrim  when true, also match suffix after last space (BrainVision-style codes). */
std::vector<Recording::Marker> applyMapping (const std::vector<Recording::Marker>& in,
                                              const std::vector<Rule>& rules,
                                              bool keepUnmapped,
                                              bool brainVisionTrim = false);

juce::String defaultRulesJson();

struct LabelCount
{
    juce::String label;
    int count = 0;
};

/** Occurrence count per distinct marker.text (stable sort: count desc, then label). */
std::vector<LabelCount> histogramFromMarkers (const std::vector<Recording::Marker>& markers,
                                               int maxBars = 12);

juce::String markersToJson (const std::vector<Recording::Marker>& markers);
std::vector<Recording::Marker> markersFromJson (const juce::String& json);
} // namespace EventMapper
