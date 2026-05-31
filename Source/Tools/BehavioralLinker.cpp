#include "BehavioralLinker.h"
#include <algorithm>
#include <cmath>
#include <set>

namespace BehavioralLinker
{
namespace
{
juce::StringArray splitPatterns (const juce::String& patternCsv)
{
    juce::StringArray parts;
    parts.addTokens (patternCsv, ",", "|");
    for (auto& p : parts)
        p = p.trim();
    parts.removeEmptyStrings();
    return parts;
}

bool markerMatchesSingle (const juce::String& markerText,
                          const juce::String& code,
                          const bool brainVisionTrim)
{
    const juce::String m = markerText.trim();
    const juce::String c = code.trim();
    if (m.isEmpty() || c.isEmpty())
        return false;
    if (m.equalsIgnoreCase (c))
        return true;

    if (! brainVisionTrim)
        return false;

    const int sp = m.lastIndexOfChar (' ');
    if (sp >= 0)
    {
        const juce::String tail = m.substring (sp + 1).trim();
        if (tail.equalsIgnoreCase (c))
            return true;
    }
    return false;
}

double clampTime (double t, const double totalDurationSec)
{
    if (t < 0.0)
        t = 0.0;
    if (totalDurationSec > 0.0)
        t = juce::jmin (t, totalDurationSec);
    return t;
}

struct IndexedMarker
{
    size_t index = 0;
    double timeSec = 0.0;
    juce::String text;
};

std::vector<IndexedMarker> collectTriggers (const std::vector<Recording::Marker>& markers,
                                            const RuleConfig& config)
{
    std::vector<IndexedMarker> triggers;
    triggers.reserve (markers.size());

    for (size_t i = 0; i < markers.size(); ++i)
    {
        const auto& m = markers[i];
        if (! markerMatchesPattern (m.text, config.eventTriggerA, config.brainVisionTrim))
            continue;

        IndexedMarker t;
        t.index = i;
        t.timeSec = m.time;
        t.text = m.text;
        triggers.push_back (std::move (t));
    }

    std::sort (triggers.begin(), triggers.end(),
               [] (const IndexedMarker& a, const IndexedMarker& b)
               {
                   return a.timeSec < b.timeSec;
               });
    return triggers;
}

bool findConditionInWindow (const std::vector<Recording::Marker>& markers,
                            const RuleConfig& config,
                            const double windowStartSec,
                            const double windowEndSec,
                            const size_t triggerIndex,
                            const std::vector<char>& conditionConsumed,
                            size_t& outConditionIndex,
                            double& outConditionTimeSec,
                            juce::String& outConditionText)
{
    const double tLo = juce::jmin (windowStartSec, windowEndSec);
    const double tHi = juce::jmax (windowStartSec, windowEndSec);

    bool found = false;
    size_t bestIdx = 0;
    double bestT = 0.0;
    juce::String bestText;

    for (size_t i = 0; i < markers.size(); ++i)
    {
        if (i == triggerIndex)
            continue;
        if (i < conditionConsumed.size() && conditionConsumed[i] != 0)
            continue;

        const auto& m = markers[i];
        if (m.time < tLo || m.time > tHi)
            continue;

        if (! markerMatchesPattern (m.text, config.eventConditionB, config.brainVisionTrim))
            continue;

        if (! found || m.time < bestT)
        {
            found = true;
            bestIdx = i;
            bestT = m.time;
            bestText = m.text;
        }
    }

    if (found)
    {
        outConditionIndex = bestIdx;
        outConditionTimeSec = bestT;
        outConditionText = bestText;
    }
    return found;
}
} // namespace

juce::StringArray uniqueMarkerLabels (const std::vector<Recording::Marker>& markers)
{
    std::set<juce::String, std::less<>> labels;
    for (const auto& m : markers)
    {
        juce::String t = m.text.trim();
        if (t.isNotEmpty())
            labels.insert (std::move (t));
    }

    juce::StringArray out;
    for (const auto& lab : labels)
        out.add (lab);
    return out;
}

bool markerMatchesPattern (const juce::String& markerText,
                           const juce::String& pattern,
                           const bool brainVisionTrim)
{
    const auto parts = splitPatterns (pattern);
    if (parts.isEmpty())
        return false;

    for (const auto& p : parts)
        if (markerMatchesSingle (markerText, p, brainVisionTrim))
            return true;
    return false;
}

juce::String defaultOutputNameForTrigger (const juce::String& triggerLabel, const bool conditionNot)
{
    juce::String base = triggerLabel.trim();
    if (base.isEmpty())
        base = "Event";
    base = base.replaceCharacters (" ", "_");
    return conditionNot ? base + "_Omission" : base + "_Success";
}

ApplyResult applySequenceRule (const std::vector<Recording::Marker>& inputMarkers,
                               const RuleConfig& config,
                               const double totalDurationSec)
{
    ApplyResult result;
    result.markers = inputMarkers;

    if (config.eventTriggerA.trim().isEmpty())
    {
        result.error = "Trigger event A is empty.";
        return result;
    }

    if (! config.conditionNot && config.eventConditionB.trim().isEmpty())
    {
        result.error = "Condition event B is empty (disable NOT or set B).";
        return result;
    }

    if (config.outputEventName.trim().isEmpty())
    {
        result.error = "Output event name is empty.";
        return result;
    }

    double minMs = config.windowMinMs;
    double maxMs = config.windowMaxMs;
    if (minMs > maxMs)
        std::swap (minMs, maxMs);

    if (maxMs < 0.0)
    {
        result.error = "Time window is invalid.";
        return result;
    }

    const double minSec = minMs / 1000.0;
    const double maxSec = maxMs / 1000.0;
    const juce::String outName = config.outputEventName.trim();

    if (config.replacePriorMetaWithSameName)
    {
        std::vector<Recording::Marker> kept;
        kept.reserve (result.markers.size());
        for (const auto& m : result.markers)
        {
            if (! m.text.trim().equalsIgnoreCase (outName))
                kept.push_back (m);
        }
        result.markers = std::move (kept);
    }

    const auto triggers = collectTriggers (result.markers, config);
    result.triggersScanned = (int) triggers.size();

    std::vector<char> conditionConsumed (result.markers.size(), 0);

    std::vector<Recording::Marker> metaEvents;
    metaEvents.reserve (triggers.size());

    for (const auto& trig : triggers)
    {
        const double wStart = trig.timeSec + minSec;
        const double wEnd = trig.timeSec + maxSec;

        size_t condIdx = 0;
        double condTime = 0.0;
        juce::String condText;
        const bool hasB = findConditionInWindow (result.markers,
                                                 config,
                                                 wStart,
                                                 wEnd,
                                                 trig.index,
                                                 conditionConsumed,
                                                 condIdx,
                                                 condTime,
                                                 condText);

        if (config.conditionNot)
        {
            if (hasB)
                continue;

            ++result.windowsWithoutConditionB;

            Recording::Marker meta;
            meta.time = clampTime (trig.timeSec, totalDurationSec);
            meta.text = outName;
            metaEvents.push_back (std::move (meta));
            ++result.metaEventsCreated;
            continue;
        }

        if (! hasB)
            continue;

        if (condIdx < conditionConsumed.size())
            conditionConsumed[condIdx] = 1;

        ++result.windowsWithConditionB;

        double outTime = config.placeAtTriggerA ? trig.timeSec : condTime;
        outTime = clampTime (outTime, totalDurationSec);

        Recording::Marker meta;
        meta.time = outTime;
        meta.text = outName;
        metaEvents.push_back (std::move (meta));
        ++result.metaEventsCreated;
    }

    result.markers.insert (result.markers.end(), metaEvents.begin(), metaEvents.end());
    std::sort (result.markers.begin(), result.markers.end(),
               [] (const Recording::Marker& a, const Recording::Marker& b)
               {
                   if (a.time != b.time)
                       return a.time < b.time;
                   return a.text.compareIgnoreCase (b.text) < 0;
               });

    return result;
}

} // namespace BehavioralLinker
