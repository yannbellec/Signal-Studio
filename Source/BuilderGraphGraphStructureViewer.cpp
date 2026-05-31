#include "BuilderGraphGraphStructureViewer.h"
#include "BuilderGraphGnn.h"
#include "BuilderGraphGnnPorts.h"
#include "BuilderGraphMlPorts.h"
#include "BuilderGraphStructureRenderer.h"
#include "BuilderMonitorPlotRender.h"
#include "BuilderParamUi.h"
#include "BuilderGraphStructureViewerRunner.h"

namespace BuilderGraphGraphStructureViewer
{
namespace
{
constexpr int kLayoutParamIndex = 0;
constexpr int kThresholdParamIndex = 1;
constexpr int kLabelsParamIndex = 2;
constexpr int kGraphLinkParamIndex = 3;

const char* kLayouts[] = { "3D Cap", "2D Topo", "Force-Directed" };
constexpr int kLayoutCount = 3;
} // namespace

bool isGraphStructureViewerToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("GRAPH STRUCTURE VIEWER")
        || node.builtinId.equalsIgnoreCase ("GRAPH STRUCTURE"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("GraphStructureViewer"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Graph Structure"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("graph-structure-viewer");
}

bool acceptsMlGraphInput (const BuilderGraph::Node& node) { return isGraphStructureViewerToolNode (node); }

int mlPortStripHeight (const BuilderGraph::Node& node, const Recording*)
{
    return isGraphStructureViewerToolNode (node) ? BuilderGraphMlPorts::stripHeightForRowCount (1) : 0;
}

juce::Point<int> graphInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    return BuilderGraphGnnPorts::graphInPortPosition (node, recording);
}

int plotAreaHeight() { return BuilderMonitorPlotRender::universalMonitorPlotLayoutHeightPx; }

int paramsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < paramRowCount (node); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

int paramRowCount (const BuilderGraph::Node& node)
{
    return isGraphStructureViewerToolNode (node) ? 4 : 0;
}

int bodyPlotHeight (const BuilderGraph::Node& node)
{
    return paramsPixelHeight (node) + plotAreaHeight();
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isGraphStructureViewerToolNode (node))
        return {};
    return {
        { paramLabel (kLayoutParamIndex), kLayouts[juce::jlimit (0, kLayoutCount - 1, node.gnnGraphLayoutMode)] },
        { paramLabel (kThresholdParamIndex), juce::String (node.gnnGraphEdgeThreshold, 2) },
        { paramLabel (kLabelsParamIndex), node.gnnGraphShowLabels ? "On" : "Off" },
        { "GRAPH", node.mlGraphInputFromNodeId >= 0 ? "Linked" : "-" },
    };
}

juce::String paramLabel (const int paramIndex)
{
    if (paramIndex == kLayoutParamIndex)
        return "Layout / Render";
    if (paramIndex == kThresholdParamIndex)
        return "Edge Threshold";
    if (paramIndex == kLabelsParamIndex)
        return "Show Node Labels";
    return {};
}

bool paramIsCycle (const int paramIndex) { return paramIndex == kLayoutParamIndex; }
bool paramIsSlider (const int paramIndex) { return paramIndex == kThresholdParamIndex; }
bool paramIsToggle (const int paramIndex) { return paramIndex == kLabelsParamIndex; }

float sliderNormalised (const BuilderGraph::Node& node, const int paramIndex)
{
    if (paramIndex == kThresholdParamIndex)
        return juce::jlimit (0.0f, 1.0f, node.gnnGraphEdgeThreshold);
    return 0.5f;
}

void setSliderFromNormalised (BuilderGraph::Node& node, const int paramIndex, const float t)
{
    if (paramIndex == kThresholdParamIndex)
        node.gnnGraphEdgeThreshold = juce::jlimit (0.0f, 1.0f, t);
    node.gnnGraphStructureJsonPath.clear();
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (paramIndex == kLayoutParamIndex)
        node.gnnGraphLayoutMode = next ? (node.gnnGraphLayoutMode + 1) % kLayoutCount
                                       : (node.gnnGraphLayoutMode + kLayoutCount - 1) % kLayoutCount;
    else if (paramIndex == kLabelsParamIndex)
        node.gnnGraphShowLabels = ! node.gnnGraphShowLabels;
    node.gnnGraphStructureJsonPath.clear();
}

juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    if (! paramIsToggle (paramIndex))
        return {};
    return BuilderGraph::paramControlBounds (node, paramIndex);
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (! isGraphStructureViewerToolNode (node) || node.collapsed)
        return hit;
    for (int i = 0; i < paramRowCount (node); ++i)
    {
        if (paramIsToggle (i) && toggleBounds (node, i).contains (p))
        {
            hit.paramIndex = i;
            hit.kind = BuilderGraph::NotchParamHitKind::toggle;
            return hit;
        }
        if (paramIsSlider (i) && BuilderGraph::paramControlBounds (node, i).contains (p))
        {
            hit.paramIndex = i;
            hit.kind = BuilderGraph::NotchParamHitKind::slider;
            return hit;
        }
        if (paramIsCycle (i) && BuilderParamUi::tryAssignParamControlHit (hit, node, i, p, true))
            return hit;
        if (i == kGraphLinkParamIndex && BuilderParamUi::tryAssignParamControlHit (hit, node, i, p, false))
            return hit;
    }
    return hit;
}

void syncNodeState (BuilderGraph::Node& node)
{
    if (! isGraphStructureViewerToolNode (node))
        return;
    node.builtinId = "GRAPH STRUCTURE VIEWER";
    node.toolInstance.name = "Graph Structure Viewer";
    node.toolInstance.filterType = "GraphStructureViewer";
    node.gnnGraphLayoutMode = juce::jlimit (0, kLayoutCount - 1, node.gnnGraphLayoutMode);
    node.gnnGraphEdgeThreshold = juce::jlimit (0.0f, 1.0f, node.gnnGraphEdgeThreshold);
}

juce::String linkBlockedReasonGraph (const BuilderGraph& graph, const int targetId, const int sourceId)
{
    const auto* target = graph.findNode (targetId);
    const auto* src = graph.findNode (sourceId);
    if (target == nullptr || src == nullptr)
        return "Invalid nodes.";
    if (! acceptsMlGraphInput (*target))
        return "No GRAPH IN.";
    if (! BuilderGraphGnn::canEmitMlGraphOut (*src))
        return "Source has no graph output — run Graph Adjacency Builder.";
    return {};
}

juce::File monitorJsonFile (const BuilderGraph::Node& node)
{
    if (node.gnnGraphStructureJsonPath.isNotEmpty())
        return juce::File (node.gnnGraphStructureJsonPath);
    return {};
}

bool ensurePlotArtifacts (const BuilderGraph& graph, BuilderGraph::Node& node, const int recordingIndex,
                          juce::String& errorOut)
{
    return BuilderGraphStructureViewerRunner::runMonitor (graph, node, recordingIndex, errorOut);
}
} // namespace BuilderGraphGraphStructureViewer
