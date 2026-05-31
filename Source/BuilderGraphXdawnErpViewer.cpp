#include "BuilderGraphXdawnErpViewer.h"
#include "BuilderXdawnErpViewerRunner.h"
#include "BuilderGraphMlPorts.h"
#include "BuilderMonitorPlotRender.h"
#include "BuilderParamUi.h"

namespace BuilderGraphXdawnErpViewer
{
namespace
{
constexpr int kModelLink = 0;
constexpr int kDataLink = 1;
constexpr int kDisplay = 2;
constexpr int kBaseline = 3;
constexpr int kLast = 3;

const char* kDisplayModes[] = {
    "Raw Electrode Cz",
    "xDAWN Spatial Filter 1",
    "xDAWN Spatial Filter 2",
    "xDAWN Spatial Filter 3",
};
constexpr int kDisplayCount = 4;
const char* kDisplayKeys[] = { "raw_cz", "xdawn_filter_1", "xdawn_filter_2", "xdawn_filter_3" };
} // namespace

bool isXdawnErpViewerToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("XDAWN ERP VIEWER"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("XdawnErpViewer"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("xDAWN") && node.toolInstance.name.containsIgnoreCase ("ERP"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("xdawn-erp");
}

bool acceptsModelInput (const BuilderGraph::Node& node) { return isXdawnErpViewerToolNode (node); }
bool acceptsMlDataInput (const BuilderGraph::Node& node) { return isXdawnErpViewerToolNode (node); }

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

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isXdawnErpViewerToolNode (node))
        return {};
    return {
        { "MODEL", node.modelInputFromNodeId >= 0 ? "Linked" : "-" },
        { "DATA", node.mlDataInputFromNodeId >= 0 ? "Linked" : "-" },
        { "Display Channel / Filter", kDisplayModes[juce::jlimit (0, kDisplayCount - 1, node.xdawnErpDisplayMode)] },
        { "Show Baseline", node.xdawnErpShowBaseline ? "On" : "Off" },
    };
}

bool paramIsLinkStatus (const BuilderGraph::Node&, const int i) { return i == kModelLink || i == kDataLink; }
bool paramIsCycle (const int i) { return i == kDisplay; }
bool paramIsToggle (const int i) { return i == kBaseline; }

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (paramIndex == kDisplay)
        node.xdawnErpDisplayMode = next ? (node.xdawnErpDisplayMode + 1) % kDisplayCount
                                        : (node.xdawnErpDisplayMode + kDisplayCount - 1) % kDisplayCount;
    else if (paramIndex == kBaseline)
        node.xdawnErpShowBaseline = ! node.xdawnErpShowBaseline;
    node.xdawnErpJsonPath.clear();
}

juce::String displayKeyForNode (const BuilderGraph::Node& node)
{
    return kDisplayKeys[juce::jlimit (0, kDisplayCount - 1, node.xdawnErpDisplayMode)];
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (! isXdawnErpViewerToolNode (node) || node.collapsed)
        return hit;
    for (int i = 0; i <= kLast; ++i)
    {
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

void syncNodeState (BuilderGraph::Node& node)
{
    if (! isXdawnErpViewerToolNode (node))
        return;
    node.builtinId = "XDAWN ERP VIEWER";
    node.toolInstance.name = "ERP / xDAWN Enhancer Viewer";
    node.toolInstance.filterType = "XdawnErpViewer";
}

juce::File monitorJsonFile (const BuilderGraph::Node& node)
{
    if (node.xdawnErpJsonPath.isNotEmpty())
        return juce::File (node.xdawnErpJsonPath);
    return {};
}

bool ensurePlotArtifacts (const BuilderGraph& graph, BuilderGraph::Node& node, const int recordingIndex, juce::String& errorOut)
{
    return BuilderXdawnErpViewerRunner::runViewer (graph, node, recordingIndex, errorOut);
}

juce::Point<int> modelInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    const auto band = BuilderGraphMlPorts::computeBand (node, 2, 0, recording);
    return BuilderGraphMlPorts::leftPortAtRow (node, 0, band);
}
juce::Point<int> dataInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    const auto band = BuilderGraphMlPorts::computeBand (node, 2, 0, recording);
    return BuilderGraphMlPorts::leftPortAtRow (node, 1, band);
}
} // namespace BuilderGraphXdawnErpViewer
