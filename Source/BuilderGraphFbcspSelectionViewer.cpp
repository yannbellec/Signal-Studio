#include "BuilderGraphFbcspSelectionViewer.h"
#include "BuilderFbcspSelectionRunner.h"
#include "BuilderGraphMlPorts.h"
#include "BuilderMonitorPlotRender.h"
#include "BuilderParamUi.h"

namespace BuilderGraphFbcspSelectionViewer
{
namespace
{
constexpr int kModelLink = 0;
constexpr int kSort = 1;
constexpr int kLast = 1;
const char* kSortModes[] = { "Band Order", "Feature Importance" };
constexpr int kSortCount = 2;
} // namespace

bool isFbcspSelectionViewerToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("FBCSP SELECTION VIEWER"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("FbcspSelectionViewer"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("FBCSP Selection"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("fbcsp-selection");
}

bool acceptsModelInput (const BuilderGraph::Node& node) { return isFbcspSelectionViewerToolNode (node); }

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
    if (! isFbcspSelectionViewerToolNode (node))
        return {};
    return {
        { "MODEL", node.modelInputFromNodeId >= 0 ? "Linked" : "-" },
        { "Sort By", kSortModes[juce::jlimit (0, kSortCount - 1, node.fbcspViewerSortMode)] },
    };
}

bool paramIsLinkStatus (const BuilderGraph::Node&, const int i) { return i == kModelLink; }
bool paramIsCycle (const int i) { return i == kSort; }

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (paramIndex == kSort)
        node.fbcspViewerSortMode = next ? (node.fbcspViewerSortMode + 1) % kSortCount
                                        : (node.fbcspViewerSortMode + kSortCount - 1) % kSortCount;
    node.fbcspSelectionJsonPath.clear();
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (! isFbcspSelectionViewerToolNode (node) || node.collapsed)
        return hit;
    for (int i = 0; i <= kLast; ++i)
        if (paramIsCycle (i) && BuilderParamUi::tryAssignParamControlHit (hit, node, i, p, true))
            return hit;
    return hit;
}

void syncNodeState (BuilderGraph::Node& node)
{
    if (! isFbcspSelectionViewerToolNode (node))
        return;
    node.builtinId = "FBCSP SELECTION VIEWER";
    node.toolInstance.name = "FBCSP Selection Viewer";
    node.toolInstance.filterType = "FbcspSelectionViewer";
}

juce::File monitorJsonFile (const BuilderGraph::Node& node)
{
    if (node.fbcspSelectionJsonPath.isNotEmpty())
        return juce::File (node.fbcspSelectionJsonPath);
    return {};
}

bool ensurePlotArtifacts (const BuilderGraph& graph, BuilderGraph::Node& node, const int recordingIndex, juce::String& errorOut)
{
    return BuilderFbcspSelectionRunner::runViewer (graph, node, recordingIndex, errorOut);
}
} // namespace BuilderGraphFbcspSelectionViewer
