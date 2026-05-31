#include "BuilderGraphLatencyShifter.h"
#include "BuilderParamUi.h"
#include "Tools/EventMapper.h"
#include "Tools/LatencyShifter.h"

namespace BuilderGraphLatencyShifter
{
namespace
{
int paramsBlockHeight (const BuilderGraph::Node& node)
{
    int h = statusBannerHeight (node);
    for (int i = 0; i < paramRowCount(); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

juce::StringArray buildTargetChoices (const std::vector<Recording::Marker>& markers)
{
    juce::StringArray choices;
    choices.add ("All");
    choices.addArray (LatencyShifter::uniqueMarkerLabels (markers));
    return choices;
}
} // namespace

int paramRowCount()
{
    return 3;
}

int statusBannerHeight (const BuilderGraph::Node& node)
{
    return hasStatusBanner (node) ? statusBannerHeightPx : 0;
}

bool hasStatusBanner (const BuilderGraph::Node& node)
{
    return node.latencyShifterLastCount >= 0;
}

juce::String statusBannerText (const BuilderGraph::Node& node)
{
    if (node.latencyShifterLastCount < 0)
        return {};
    const juce::String off = offsetDisplay (node);
    if (node.latencyShifterLastCount == 0)
        return "Shifted 0 events (" + off + ")";
    if (node.latencyShifterLastCount == 1)
        return "Shifted 1 event (" + off + ")";
    return "Shifted " + juce::String (node.latencyShifterLastCount) + " events (" + off + ")";
}

juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node)
{
    if (! hasStatusBanner (node))
        return {};

    const int left = (int) std::floor (BuilderGraph::bodyContentLeftX (node));
    const int right = (int) std::ceil (BuilderGraph::bodyContentRightX (node));
    const int y = BuilderGraph::bodyContentStartY (node);
    return { left, y, juce::jmax (1, right - left), statusBannerHeightPx };
}

void setLastShiftedCount (BuilderGraph::Node& node, const int count)
{
    node.latencyShifterLastCount = juce::jmax (0, count);
}

void clearStatusBanner (BuilderGraph::Node& node)
{
    node.latencyShifterLastCount = -1;
}

bool visualizeOpen (const BuilderGraph::Node& node)
{
    return node.latencyShifterVisualizeOpen;
}

void setVisualizeOpen (BuilderGraph::Node& node, const bool open)
{
    node.latencyShifterVisualizeOpen = open;
}

void toggleVisualize (BuilderGraph::Node& node)
{
    node.latencyShifterVisualizeOpen = ! node.latencyShifterVisualizeOpen;
}

void setSanityBeforeMarkers (BuilderGraph::Node& node, const std::vector<Recording::Marker>& markers)
{
    node.latencyShifterSanityBeforeMarkersJson = EventMapper::markersToJson (markers);
}

std::vector<Recording::Marker> sanityBeforeMarkers (const BuilderGraph::Node& node)
{
    return EventMapper::markersFromJson (node.latencyShifterSanityBeforeMarkersJson);
}

int timelinePlotAreaHeight (const BuilderGraph::Node& node)
{
    return visualizeOpen (node) ? timelinePlotAreaHeightPx : 0;
}

juce::Rectangle<int> timelinePlotAreaBounds (const BuilderGraph::Node& node)
{
    if (! visualizeOpen (node))
        return {};

    const int left = (int) std::floor (BuilderGraph::bodyContentLeftX (node));
    const int right = (int) std::ceil (BuilderGraph::bodyContentRightX (node));
    const int y = BuilderGraph::bodyContentStartY (node) + paramsBlockHeight (node);
    return { left, y, juce::jmax (1, right - left), timelinePlotAreaHeightPx };
}

juce::String targetLabel (const BuilderGraph::Node& node)
{
    if (node.latencyShifterTarget.trim().isEmpty())
        return "All";
    return node.latencyShifterTarget.trim();
}

void setTargetLabel (BuilderGraph::Node& node, const juce::String& label)
{
    node.latencyShifterTarget = label.trim().isEmpty() ? "All" : label.trim();
}

void stepTarget (BuilderGraph::Node& node, const std::vector<Recording::Marker>& markers, const bool next)
{
    const auto choices = buildTargetChoices (markers);
    if (choices.isEmpty())
    {
        setTargetLabel (node, "All");
        return;
    }

    int idx = 0;
    const juce::String cur = targetLabel (node);
    for (int i = 0; i < choices.size(); ++i)
    {
        if (choices[i].equalsIgnoreCase (cur))
        {
            idx = i;
            break;
        }
    }

    idx = (idx + (next ? 1 : choices.size() - 1)) % choices.size();
    setTargetLabel (node, choices[idx]);
}

float offsetMs (const BuilderGraph::Node& node)
{
    return node.latencyShifterOffsetMs;
}

void setOffsetMs (BuilderGraph::Node& node, const float ms)
{
    node.latencyShifterOffsetMs = juce::jlimit (-60000.0f, 60000.0f, ms);
}

void stepOffsetMs (BuilderGraph::Node& node, const bool next)
{
    float step = 1.0f;
    const float absMs = std::abs (node.latencyShifterOffsetMs);
    if (absMs >= 100.0f)
        step = 10.0f;
    else if (absMs >= 20.0f)
        step = 5.0f;
    setOffsetMs (node, node.latencyShifterOffsetMs + (next ? step : -step));
}

juce::String offsetDisplay (const BuilderGraph::Node& node)
{
    const float ms = node.latencyShifterOffsetMs;
    const juce::String sign = ms >= 0.0f ? "+" : "";
    return sign + juce::String (ms, ms == (float) (int) ms ? 0 : 1) + " ms";
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node,
                                                                 const Recording* recording)
{
    juce::String targetDisp = targetLabel (node);
    if (recording != nullptr)
    {
        const auto labels = LatencyShifter::uniqueMarkerLabels (recording->markers);
        if (! labels.isEmpty() && ! targetLabel (node).equalsIgnoreCase ("All"))
        {
            bool found = false;
            for (const auto& lab : labels)
                if (lab.equalsIgnoreCase (targetLabel (node)))
                    found = true;
            if (! found)
                targetDisp = targetLabel (node) + " (?)";
        }
    }

    return { { "Target", targetDisp },
             { "Shift", offsetDisplay (node) },
             { "Timeline", visualizeOpen (node) ? "Hide preview" : "Show preview" } };
}

bool paramIsTargetDropdown (int paramIndex)
{
    return paramIndex == targetParamIndex;
}

bool paramIsOffsetStepper (int paramIndex)
{
    return paramIndex == offsetParamIndex;
}

bool paramIsVisualizeButton (int paramIndex)
{
    return paramIndex == visualizeParamIndex;
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (! BuilderGraph::isLatencyShifterToolNode (node))
        return result;

    for (int paramIndex = 0; paramIndex < paramRowCount(); ++paramIndex)
    {
        if (paramIsVisualizeButton (paramIndex))
        {
            if (! BuilderGraph::paramControlBounds (node, paramIndex).contains (p))
                continue;
            result.paramIndex = paramIndex;
            result.kind = BuilderGraph::NotchParamHitKind::dropdown;
            return result;
        }

        if (! BuilderGraph::paramControlBounds (node, paramIndex).contains (p))
            continue;

        if (BuilderParamUi::tryAssignParamControlHit (result, node, paramIndex, p, paramIsTargetDropdown (paramIndex)))
            return result;
    }
    return result;
}

void stepParam (BuilderGraph::Node& node,
                const int paramIndex,
                const bool next,
                const std::vector<Recording::Marker>& markers)
{
    if (paramIndex == targetParamIndex)
        stepTarget (node, markers, next);
    else if (paramIndex == offsetParamIndex)
        stepOffsetMs (node, next);
}

} // namespace BuilderGraphLatencyShifter
