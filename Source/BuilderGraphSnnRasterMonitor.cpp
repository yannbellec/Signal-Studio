#include "BuilderGraphSnnRasterMonitor.h"
#include "BuilderSnnRasterRunner.h"
#include "BuilderGraphMlPorts.h"
#include "BuilderGraphSvm.h"
#include "BuilderMonitorPlotRender.h"
#include "BuilderParamUi.h"

namespace BuilderGraphSnnRasterMonitor
{
namespace
{
constexpr int kModelLink = 0;
constexpr int kSpikesLink = 1;
constexpr int kLayerIndex = 2;
constexpr int kViewIndex = 3;
constexpr int kLast = 3;

const char* kLayers[] = { "Input Spikes", "Hidden Layer 1", "Output Layer" };
constexpr int kLayerCount = 3;
const char* kLayerKeys[] = { "input", "hidden", "output" };
} // namespace

bool isSnnRasterMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("SNN RASTER MONITOR")
        || node.builtinId.equalsIgnoreCase ("RASTER PLOT & MEMBRANE VIEWER"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("SnnRasterMonitor"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Raster"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("snn-raster");
}

bool acceptsModelInput (const BuilderGraph::Node& node) { return isSnnRasterMonitorToolNode (node); }
bool acceptsMlSpikesInput (const BuilderGraph::Node& node) { return isSnnRasterMonitorToolNode (node); }

int mlPortStripHeight (const BuilderGraph::Node& node, const Recording*)
{
    return isSnnRasterMonitorToolNode (node) ? BuilderGraphMlPorts::stripHeightForRowCount (2) : 0;
}

juce::Point<int> modelInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    return BuilderGraphMlPorts::leftPortAtRow (node, 0, BuilderGraphMlPorts::computeBand (node, 2, 0, recording));
}

juce::Point<int> spikesInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    return BuilderGraphMlPorts::leftPortAtRow (node, 1, BuilderGraphMlPorts::computeBand (node, 2, 0, recording));
}

int plotAreaHeight() { return BuilderMonitorPlotRender::universalMonitorPlotLayoutHeightPx; }

int paramRowCount() { return kLast + 1; }

int paramsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < paramRowCount(); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

int bodyPlotHeight (const BuilderGraph::Node& node) { return paramsPixelHeight (node) + plotAreaHeight(); }

void syncNodeState (BuilderGraph::Node& node)
{
    if (! isSnnRasterMonitorToolNode (node))
        return;
    node.builtinId = "SNN RASTER MONITOR";
    node.toolInstance.name = "Raster Plot & Membrane Viewer";
    node.toolInstance.filterType = "SnnRasterMonitor";
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isSnnRasterMonitorToolNode (node))
        return {};
    return {
        { "MODEL", node.modelInputFromNodeId >= 0 ? "Linked" : "-" },
        { "SPIKES", node.mlSpikesInputFromNodeId >= 0 ? "Linked" : "-" },
        { "Layer to Inspect", kLayers[juce::jlimit (0, kLayerCount - 1, node.snnRasterLayerIndex)] },
        { "View Mode", node.snnRasterMembraneMode ? "Membrane Potential" : "Raster Plot" },
    };
}

bool paramIsLinkStatus (const BuilderGraph::Node&, const int i)
{
    return i == kModelLink || i == kSpikesLink;
}
bool paramIsCycle (const int i) { return i == kLayerIndex; }
bool paramIsToggle (const int i) { return i == kViewIndex; }

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (paramIndex == kLayerIndex)
        node.snnRasterLayerIndex = next ? (node.snnRasterLayerIndex + 1) % kLayerCount
                                        : (node.snnRasterLayerIndex + kLayerCount - 1) % kLayerCount;
    else if (paramIndex == kViewIndex)
        node.snnRasterMembraneMode = ! node.snnRasterMembraneMode;
    node.snnRasterMonitorJsonPath.clear();
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (! isSnnRasterMonitorToolNode (node) || node.collapsed)
        return hit;
    for (int i = 0; i <= kLast; ++i)
    {
        if (paramIsLinkStatus (node, i) && BuilderParamUi::tryAssignParamControlHit (hit, node, i, p, false))
            return hit;
        if (paramIsToggle (i) && BuilderGraph::paramControlBounds (node, i).contains (p))
        {
            hit.paramIndex = i;
            hit.kind = BuilderGraph::NotchParamHitKind::toggle;
            return hit;
        }
        if (paramIsCycle (i) && BuilderParamUi::tryAssignParamControlHit (hit, node, i, p, true))
            return hit;
    }
    return hit;
}

juce::File monitorJsonFile (const BuilderGraph::Node& node)
{
    if (node.snnRasterMonitorJsonPath.isNotEmpty())
        return juce::File (node.snnRasterMonitorJsonPath);
    return {};
}

bool ensurePlotArtifacts (const BuilderGraph& graph, BuilderGraph::Node& node, const int recordingIndex,
                          juce::String& errorOut)
{
    return BuilderSnnRasterRunner::runMonitor (graph, node, recordingIndex, errorOut);
}
} // namespace BuilderGraphSnnRasterMonitor
