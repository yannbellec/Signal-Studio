#include "LatencyShifter.h"
#include <algorithm>
#include <cmath>
#include <set>

namespace LatencyShifter
{
bool markerMatchesTarget (const juce::String& markerText, const juce::String& targetLabel)
{
    if (targetLabel.trim().equalsIgnoreCase ("All"))
        return true;
    return markerText.trim().equalsIgnoreCase (targetLabel.trim());
}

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

int countAffected (const std::vector<Recording::Marker>& markers, const juce::String& targetLabel)
{
    int n = 0;
    for (const auto& m : markers)
        if (markerMatchesTarget (m.text, targetLabel))
            ++n;
    return n;
}

std::vector<Recording::Marker> applyShift (const std::vector<Recording::Marker>& in,
                                            const juce::String& targetLabel,
                                            const float offsetMs,
                                            const double sampleRate,
                                            const double totalDurationSec)
{
    juce::ignoreUnused (sampleRate);

    const double offsetSec = (double) offsetMs / 1000.0;
    std::vector<Recording::Marker> out;
    out.reserve (in.size());

    for (auto m : in)
    {
        if (markerMatchesTarget (m.text, targetLabel))
        {
            m.time += offsetSec;
            if (totalDurationSec > 0.0)
                m.time = juce::jlimit (0.0, totalDurationSec, m.time);
            else if (m.time < 0.0)
                m.time = 0.0;
        }
        out.push_back (std::move (m));
    }
    return out;
}

} // namespace LatencyShifter
