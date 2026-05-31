#pragma once

#include "Recording.h"
#include <JuceHeader.h>
#include <vector>

/**
    Behavioral sequence linker (meta-event generator).
    For each trigger A at tA, search condition B in [tA + minMs, tA + maxMs].
    Emits a new marker (success) or omission meta-event when NOT is enabled.
*/
namespace BehavioralLinker
{
struct RuleConfig
{
    juce::String eventTriggerA;
    juce::String eventConditionB;
    juce::String outputEventName;
    double windowMinMs = 200.0;
    double windowMaxMs = 800.0;
    /**
        Success mode: true = meta at A onset, false = at first matching B onset.
        NOT (omission) mode: ignored; meta is always placed at A (stimulus-aligned ERP).
    */
    bool placeAtTriggerA = true;
    /** true = emit when B is absent in the search window (omission). */
    bool conditionNot = false;
    /** Match BrainVision-style codes (suffix after last space). */
    bool brainVisionTrim = false;
    /** Replace prior meta-events with the same output name before adding new ones. */
    bool replacePriorMetaWithSameName = true;
};

struct ApplyResult
{
    std::vector<Recording::Marker> markers;
    int triggersScanned = 0;
    int metaEventsCreated = 0;
    int windowsWithConditionB = 0;
    int windowsWithoutConditionB = 0;
    juce::String error;
    bool ok() const { return error.isEmpty(); }
};

juce::StringArray uniqueMarkerLabels (const std::vector<Recording::Marker>& markers);

/**
    Pattern: one label, or several aliases split by comma or pipe (each token is trimmed).
    A marker named literally "a, b" cannot be expressed as two aliases without renaming.
*/
bool markerMatchesPattern (const juce::String& markerText,
                           const juce::String& pattern,
                           bool brainVisionTrim);

/**
    @param totalDurationSec  used to clamp output times (optional, 0 = no upper clamp).
*/
ApplyResult applySequenceRule (const std::vector<Recording::Marker>& inputMarkers,
                               const RuleConfig& config,
                               double totalDurationSec = 0.0);

juce::String defaultOutputNameForTrigger (const juce::String& triggerLabel, bool conditionNot);

} // namespace BehavioralLinker
