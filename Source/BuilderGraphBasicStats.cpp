#include "BuilderParamUi.h"
#include "BuilderGraphBasicStats.h"
#include "BuilderGraphReject.h"
#include "BuilderGraphConcatenate.h"

namespace BuilderGraphBasicStats
{
namespace
{
bool pathMatches (const BuilderGraph::Node& node, const char* segment)
{
    return node.sbuilderPath.containsIgnoreCase (segment);
}

juce::String nodeShortLabel (const BuilderGraph* graph, const int nodeId)
{
    if (graph == nullptr || nodeId < 0)
        return "(disconnected)";
    if (const auto* n = graph->findNode (nodeId))
    {
        if (n->kind == BuilderGraph::NodeKind::eeg)
            return n->title.isNotEmpty() ? n->title : "EEG";
        if (n->toolInstance.name.isNotEmpty())
            return n->toolInstance.name;
        if (n->builtinId.isNotEmpty())
            return n->builtinId;
    }
    return "Node #" + juce::String (nodeId);
}
} // namespace

bool isBasicStatsTtestToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("BASIC STATS TTEST")
        || node.builtinId.equalsIgnoreCase ("BASIC STATS")
        || node.builtinId.equalsIgnoreCase ("BASIC_STATS"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Basic Stats")
        && node.toolInstance.name.containsIgnoreCase ("T"))
        return true;
    if (node.toolInstance.name.equalsIgnoreCase ("Basic Stats (T-Test)"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("BasicStatsTtest"))
        return true;
    return pathMatches (node, "basic-stats-ttest");
}

bool isBasicStatsReportMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("BASIC STATS REPORT")
        || node.builtinId.equalsIgnoreCase ("BASIC STATS MONITOR"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Basic Stats")
        && node.toolInstance.name.containsIgnoreCase ("Report"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("BasicStatsReportMonitor"))
        return true;
    return pathMatches (node, "basic-stats-report");
}

void syncBasicStatsTtestNodeState (BuilderGraph::Node& node)
{
    if (! isBasicStatsTtestToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "BASIC STATS TTEST";
    node.toolInstance.name = "Basic Stats (T-Test)";
    node.toolInstance.filterType = "BasicStatsTtest";
    node.toolInstance.order = 0;
    node.toolInstance.linked = true;
    node.toolInstance.solo = true;
    if (node.builderBasicStatsTminMs <= 0.0f)
        node.builderBasicStatsTminMs = 250.0f;
    if (node.builderBasicStatsTmaxMs <= node.builderBasicStatsTminMs)
        node.builderBasicStatsTmaxMs = 350.0f;
}

void syncBasicStatsReportMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isBasicStatsReportMonitorToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "BASIC STATS REPORT";
    node.toolInstance.name = "BASIC STATS REPORT";
    node.toolInstance.filterType = "BasicStatsReportMonitor";
    if (node.toolInstance.order <= 0)
        node.toolInstance.order = 1;
    if (node.toolInstance.gain < 50.0f)
        node.toolInstance.gain = 100.0f;
    node.toolInstance.linked = true;
    node.toolInstance.zeroPhase = true;
}

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph*)
{
    juce::DynamicObject::Ptr o (new juce::DynamicObject());
    if (! isBasicStatsTtestToolNode (node))
        return juce::var (o.get());

    o->setProperty ("channel", channelName (node));
    o->setProperty ("tminMs", (double) tminMs (node));
    o->setProperty ("tmaxMs", (double) tmaxMs (node));
    o->setProperty ("testType", isPairedTest (node) ? "paired" : "independent");
    o->setProperty ("alpha", 0.05);
    return juce::var (o.get());
}

int statusBannerHeight (const BuilderGraph::Node& node)
{
    return hasStatusBanner (node) ? 20 : 0;
}

bool hasStatusBanner (const BuilderGraph::Node& node)
{
    return isBasicStatsTtestToolNode (node)
           && (node.rejectEpochsBefore >= 0 || node.rejectLastError.isNotEmpty());
}

juce::String statusBannerText (const BuilderGraph::Node& node)
{
    if (node.rejectLastError.isNotEmpty())
        return node.rejectLastError;
    return node.rejectLastMessage;
}

juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node)
{
    const int h = statusBannerHeight (node);
    if (h <= 0)
        return {};
    const int left = (int) std::floor (BuilderGraph::bodyContentLeftX (node));
    const int right = (int) std::ceil (BuilderGraph::bodyContentRightX (node));
    const int y = BuilderGraph::bodyContentStartY (node);
    return { left, y, juce::jmax (1, right - left), h };
}

void setRunStatus (BuilderGraph::Node& node, const int epochsA, const int epochsB, const juce::String& extra)
{
    node.rejectEpochsBefore = epochsA;
    node.rejectEpochsAfter = epochsB;
    node.rejectLastError.clear();
    node.rejectLastMessage = extra;
}

void setRunError (BuilderGraph::Node& node, const juce::String& error)
{
    node.rejectEpochsBefore = -1;
    node.rejectEpochsAfter = -1;
    node.rejectLastError = error;
    node.rejectLastMessage.clear();
}

void clearStatusBanner (BuilderGraph::Node& node)
{
    node.rejectEpochsBefore = -1;
    node.rejectEpochsAfter = -1;
    node.rejectLastError.clear();
    node.rejectLastMessage.clear();
}

void setBasicStatsMonitorPath (BuilderGraph::Node& node, const juce::File& jsonPath)
{
    node.rejectBasicStatsMonitorJsonPath = jsonPath.getFullPathName();
}

void clearBasicStatsMonitorPaths (BuilderGraph::Node& node)
{
    node.rejectBasicStatsMonitorJsonPath.clear();
}

juce::String& channelName (BuilderGraph::Node& node)
{
    return node.builderBasicStatsChannel;
}

juce::String channelName (const BuilderGraph::Node& node)
{
    return node.builderBasicStatsChannel;
}

void setChannelName (BuilderGraph::Node& node, const juce::String& name)
{
    node.builderBasicStatsChannel = name.trim();
}

juce::String channelDisplay (const BuilderGraph::Node& node)
{
    const auto ch = channelName (node);
    return ch.isEmpty() ? "(pick channel)" : ch;
}

float tminMs (const BuilderGraph::Node& node)
{
    return juce::jmax (0.0f, node.builderBasicStatsTminMs);
}

float tmaxMs (const BuilderGraph::Node& node)
{
    return juce::jmax (tminMs (node) + 1.0f, node.builderBasicStatsTmaxMs);
}

void stepTminMs (BuilderGraph::Node& node, const bool next)
{
    float v = tminMs (node);
    v = next ? v + 10.0f : v - 10.0f;
    node.builderBasicStatsTminMs = juce::jmax (0.0f, v);
    if (node.builderBasicStatsTmaxMs <= node.builderBasicStatsTminMs)
        node.builderBasicStatsTmaxMs = node.builderBasicStatsTminMs + 10.0f;
}

void stepTmaxMs (BuilderGraph::Node& node, const bool next)
{
    float v = tmaxMs (node);
    v = next ? v + 10.0f : v - 10.0f;
    node.builderBasicStatsTmaxMs = juce::jmax (tminMs (node) + 1.0f, v);
}

bool isPairedTest (const BuilderGraph::Node& node)
{
    return node.toolInstance.order != 0;
}

void stepTestType (BuilderGraph::Node& node, const bool next)
{
    juce::ignoreUnused (next);
    node.toolInstance.order = isPairedTest (node) ? 0 : 1;
}

juce::String testTypeLabel (const BuilderGraph::Node& node)
{
    return isPairedTest (node) ? "Paired" : "Independent";
}

juce::String inputCondADisplay (const BuilderGraph::Node& node, const BuilderGraph* graph)
{
    return "IN A: " + nodeShortLabel (graph, node.inputFromNodeId);
}

juce::String inputCondBDisplay (const BuilderGraph::Node& node, const BuilderGraph* graph)
{
    return "IN B: " + nodeShortLabel (graph, node.secondInputFromNodeId);
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node,
                                                                const BuilderGraph* graph)
{
    if (isBasicStatsReportMonitorToolNode (node))
    {
        return {
            { paramLabel (bsMonGaugeParamIndex), node.toolInstance.linked ? "On" : "Off" },
            { paramLabel (bsMonZoomParamIndex), juce::String (juce::jmax (50, (int) std::lround (node.toolInstance.gain))) + "%" },
        };
    }

    return {
        { paramLabel (bsChannelParamIndex), channelDisplay (node) },
        { paramLabel (bsTminMsParamIndex), juce::String (tminMs (node), 0) + " ms" },
        { paramLabel (bsTmaxMsParamIndex), juce::String (tmaxMs (node), 0) + " ms" },
        { paramLabel (bsTypeParamIndex), testTypeLabel (node) },
        { "IN A", inputCondADisplay (node, graph) },
        { "IN B", inputCondBDisplay (node, graph) },
    };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    if (isBasicStatsReportMonitorToolNode (node))
        return bsMonLastParamIndex + 1;
    if (isBasicStatsTtestToolNode (node))
        return bsLastParamIndex + 1;
    return 0;
}

juce::String paramLabel (const int paramIndex)
{
    if (paramIndex == bsChannelParamIndex)
        return "Channel";
    if (paramIndex == bsTminMsParamIndex)
        return "tmin";
    if (paramIndex == bsTmaxMsParamIndex)
        return "tmax";
    if (paramIndex == bsTypeParamIndex)
        return "Type";
    if (paramIndex == bsMonGaugeParamIndex)
        return "gauge";
    if (paramIndex == bsMonZoomParamIndex)
        return "zoom";
    return {};
}

bool paramIsToggle (const int paramIndex)
{
    return paramIndex == bsMonGaugeParamIndex;
}

bool paramIsChannelPicker (const int paramIndex)
{
    return paramIndex == bsChannelParamIndex;
}

juce::Rectangle<int> toggleBounds (const BuilderGraph::Node&, int) { return {}; }

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (node.collapsed)
        return result;
    if (! isBasicStatsTtestToolNode (node) && ! isBasicStatsReportMonitorToolNode (node))
        return result;

    const int last = isBasicStatsReportMonitorToolNode (node) ? bsMonLastParamIndex : bsTypeParamIndex;
    for (int i = 0; i <= last; ++i)
    {
        if (! BuilderGraph::paramControlBounds (node, i).contains (p))
            continue;
        result.paramIndex = i;
        if (paramIsChannelPicker (i) || paramIsToggle (i) || i == bsTypeParamIndex)
            result.kind = BuilderGraph::NotchParamHitKind::dropdown;
        else if (BuilderParamUi::tryAssignParamControlHit (result, node, i, p, false))
            return result;
        return result;
    }
    return result;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (isBasicStatsReportMonitorToolNode (node))
    {
        switch (paramIndex)
        {
            case bsMonGaugeParamIndex:
                node.toolInstance.linked = ! node.toolInstance.linked;
                break;
            case bsMonZoomParamIndex:
            {
                int z = juce::jmax (50, (int) std::lround (node.toolInstance.gain));
                z = juce::jlimit (50, 400, z + (next ? 10 : -10));
                node.toolInstance.gain = (float) z;
                break;
            }
            default:
                break;
        }
        syncBasicStatsReportMonitorNodeState (node);
        return;
    }

    switch (paramIndex)
    {
        case bsTminMsParamIndex:
            stepTminMs (node, next);
            break;
        case bsTmaxMsParamIndex:
            stepTmaxMs (node, next);
            break;
        case bsTypeParamIndex:
            stepTestType (node, next);
            break;
        default:
            break;
    }
    syncBasicStatsTtestNodeState (node);
}

bool acceptsEpochsInput (const BuilderGraph::Node& source)
{
    return BuilderGraphReject::isEpochingToolNode (source)
           || BuilderGraphReject::isAutoRejectToolNode (source)
           || BuilderGraphReject::isMneThresholdRejectToolNode (source)
           || BuilderGraphConcatenate::isConcatenateEpochsToolNode (source);
}

int basicStatsPlotAreaHeight() { return 200; }

int basicStatsParamsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < paramRowCount (node); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

int basicStatsBodyPlotHeight (const BuilderGraph::Node& node)
{
    return basicStatsParamsPixelHeight (node) + basicStatsPlotAreaHeight();
}
} // namespace BuilderGraphBasicStats
