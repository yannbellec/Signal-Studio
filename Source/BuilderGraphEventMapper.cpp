#include "BuilderGraphEventMapper.h"
#include "Tools/EventMapper.h"

namespace BuilderGraphEventMapper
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
} // namespace

int paramRowCount()
{
    return 4;
}

int statusBannerHeight (const BuilderGraph::Node& node)
{
    return hasStatusBanner (node) ? statusBannerHeightPx : 0;
}

bool hasStatusBanner (const BuilderGraph::Node& node)
{
    return node.eventMapperLastCount >= 0;
}

juce::String statusBannerText (const BuilderGraph::Node& node)
{
    if (node.eventMapperLastCount < 0)
        return {};
    if (node.eventMapperLastCount == 0)
        return "Mapped (no markers in)";
    if (node.eventMapperLastCount == 1)
        return "Mapped 1 marker";
    return "Mapped " + juce::String (node.eventMapperLastCount) + " markers";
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

void setLastMappedCount (BuilderGraph::Node& node, const int count)
{
    node.eventMapperLastCount = juce::jmax (0, count);
}

void clearStatusBanner (BuilderGraph::Node& node)
{
    node.eventMapperLastCount = -1;
}

bool visualizeOpen (const BuilderGraph::Node& node)
{
    return node.eventMapperVisualizeOpen;
}

void setVisualizeOpen (BuilderGraph::Node& node, const bool open)
{
    node.eventMapperVisualizeOpen = open;
}

void toggleVisualize (BuilderGraph::Node& node)
{
    node.eventMapperVisualizeOpen = ! node.eventMapperVisualizeOpen;
}

void setSanityBeforeMarkers (BuilderGraph::Node& node, const std::vector<Recording::Marker>& markers)
{
    node.eventMapperSanityBeforeMarkersJson = EventMapper::markersToJson (markers);
}

std::vector<Recording::Marker> sanityBeforeMarkers (const BuilderGraph::Node& node)
{
    return EventMapper::markersFromJson (node.eventMapperSanityBeforeMarkersJson);
}

int sanityPlotAreaHeight (const BuilderGraph::Node& node)
{
    return visualizeOpen (node) ? sanityPlotAreaHeightPx : 0;
}

juce::Rectangle<int> sanityPlotAreaBounds (const BuilderGraph::Node& node)
{
    if (! visualizeOpen (node))
        return {};

    const int left = (int) std::floor (BuilderGraph::bodyContentLeftX (node));
    const int right = (int) std::ceil (BuilderGraph::bodyContentRightX (node));
    const int y = BuilderGraph::bodyContentStartY (node) + paramsBlockHeight (node);
    return { left, y, juce::jmax (1, right - left), sanityPlotAreaHeightPx };
}

bool keepUnmappedMarkers (const BuilderGraph::Node& node)
{
    return node.eventMapperKeepUnmapped;
}

void setKeepUnmappedMarkers (BuilderGraph::Node& node, const bool keep)
{
    node.eventMapperKeepUnmapped = keep;
}

void stepUnmappedAction (BuilderGraph::Node& node)
{
    node.eventMapperKeepUnmapped = ! node.eventMapperKeepUnmapped;
}

bool brainVisionTrim (const BuilderGraph::Node& node)
{
    return node.eventMapperBrainVisionTrim;
}

void setBrainVisionTrim (BuilderGraph::Node& node, const bool enabled)
{
    node.eventMapperBrainVisionTrim = enabled;
}

juce::String& rulesJson (BuilderGraph::Node& node)
{
    return node.eventMapperRulesJson;
}

juce::String rulesJson (const BuilderGraph::Node& node)
{
    return node.eventMapperRulesJson;
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    const auto rules = EventMapper::parseRulesJson (rulesJson (node));
    const int nRules = (int) rules.size();
    juce::String rulesSummary;
    if (nRules <= 0)
        rulesSummary = "No rules defined";
    else if (nRules == 1)
        rulesSummary = "1 rule active";
    else
        rulesSummary = juce::String (nRules) + " rules active";

    return { { "Unmapped events", keepUnmappedMarkers (node) ? "Keep in timeline" : "Drop / delete" },
             { "Rules", rulesSummary },
             { "Edit", "Edit Rules..." },
             { "Preview", visualizeOpen (node) ? "Hide chart" : "Show chart" } };
}

bool paramIsEditButton (int paramIndex)
{
    return paramIndex == editMappingParamIndex;
}

bool paramIsVisualizeButton (int paramIndex)
{
    return paramIndex == visualizeParamIndex;
}

bool paramIsUnmappedToggle (int paramIndex)
{
    return paramIndex == unmappedActionParamIndex;
}

juce::Rectangle<int> editButtonBounds (const BuilderGraph::Node& node)
{
    return BuilderGraph::paramControlBounds (node, editMappingParamIndex);
}

juce::Rectangle<int> visualizeButtonBounds (const BuilderGraph::Node& node)
{
    return BuilderGraph::paramControlBounds (node, visualizeParamIndex);
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (! BuilderGraph::isEventMapperToolNode (node))
        return result;

    if (BuilderGraph::carToggleBounds (node, unmappedActionParamIndex).contains (p))
    {
        result.paramIndex = unmappedActionParamIndex;
        result.kind = BuilderGraph::NotchParamHitKind::stepperPrev;
        return result;
    }

    if (editButtonBounds (node).contains (p))
    {
        result.paramIndex = editMappingParamIndex;
        result.kind = BuilderGraph::NotchParamHitKind::dropdown;
        return result;
    }

    if (visualizeButtonBounds (node).contains (p))
    {
        result.paramIndex = visualizeParamIndex;
        result.kind = BuilderGraph::NotchParamHitKind::dropdown;
    }
    return result;
}

} // namespace BuilderGraphEventMapper
