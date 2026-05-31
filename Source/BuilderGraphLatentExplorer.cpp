#include "BuilderGraphLatentExplorer.h"
#include "BuilderGraphMlPorts.h"
#include "BuilderGraphSvm.h"
#include "BuilderGraphDl.h"
#include "BuilderGraphGnn.h"
#include "BuilderGraphAutoencoder.h"
#include "BuilderMonitorPlotRender.h"
#include "BuilderLatentExplorerRunner.h"
#include "BuilderParamUi.h"

namespace BuilderGraphLatentExplorer
{
namespace
{
constexpr int kModelLink = 0;
constexpr int kDataLink = 1;
constexpr int kLabelsLink = 2;
constexpr int kProjection = 3;
constexpr int kLast = 3;

const char* kProjections[] = { "PCA", "UMAP", "t-SNE" };
constexpr int kProjCount = 3;
} // namespace

bool isLatentSpaceExplorerToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("LATENT SPACE EXPLORER"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("LatentSpaceExplorer"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Latent Space"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("latent-space-explorer");
}

bool acceptsModelInput (const BuilderGraph::Node& node) { return isLatentSpaceExplorerToolNode (node); }
bool acceptsMlDataInput (const BuilderGraph::Node& node) { return isLatentSpaceExplorerToolNode (node); }
bool acceptsMlTargetInput (const BuilderGraph::Node& node) { return isLatentSpaceExplorerToolNode (node); }

int mlPortStripHeight (const BuilderGraph::Node& node, const Recording*)
{
    return isLatentSpaceExplorerToolNode (node) ? BuilderGraphMlPorts::stripHeightForRowCount (3) : 0;
}

juce::Point<int> modelInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    return BuilderGraphMlPorts::leftPortAtRow (node, 0, BuilderGraphMlPorts::computeBand (node, 3, 0, recording));
}
juce::Point<int> dataInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    return BuilderGraphMlPorts::leftPortAtRow (node, 1, BuilderGraphMlPorts::computeBand (node, 3, 0, recording));
}
juce::Point<int> labelsInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    return BuilderGraphMlPorts::leftPortAtRow (node, 2, BuilderGraphMlPorts::computeBand (node, 3, 0, recording));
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

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isLatentSpaceExplorerToolNode (node))
        return {};
    return {
        { "MODEL", node.modelInputFromNodeId >= 0 ? "Linked" : "-" },
        { "DATA", node.mlDataInputFromNodeId >= 0 ? "Linked" : "-" },
        { "LABELS", node.mlTargetInputFromNodeId >= 0 ? "Linked" : "Optional" },
        { "Projection", kProjections[juce::jlimit (0, kProjCount - 1, node.aeLatentProjection)] },
    };
}

bool paramIsLinkStatus (const BuilderGraph::Node&, const int i)
{
    return i == kModelLink || i == kDataLink || i == kLabelsLink;
}
bool paramIsCycle (const int i) { return i == kProjection; }

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (paramIndex == kProjection)
        node.aeLatentProjection = next ? (node.aeLatentProjection + 1) % kProjCount
                                     : (node.aeLatentProjection + kProjCount - 1) % kProjCount;
    node.aeLatentExplorerJsonPath.clear();
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (! isLatentSpaceExplorerToolNode (node) || node.collapsed)
        return hit;
    for (int i = 0; i <= kLast; ++i)
    {
        if (paramIsLinkStatus (node, i) && BuilderParamUi::tryAssignParamControlHit (hit, node, i, p, false))
            return hit;
        if (paramIsCycle (i) && BuilderParamUi::tryAssignParamControlHit (hit, node, i, p, true))
            return hit;
    }
    return hit;
}

void syncNodeState (BuilderGraph::Node& node)
{
    if (! isLatentSpaceExplorerToolNode (node))
        return;
    node.builtinId = "LATENT SPACE EXPLORER";
    node.toolInstance.name = "Latent Space Explorer";
    node.toolInstance.filterType = "LatentSpaceExplorer";
}

juce::File monitorJsonFile (const BuilderGraph::Node& node)
{
    if (node.aeLatentExplorerJsonPath.isNotEmpty())
        return juce::File (node.aeLatentExplorerJsonPath);
    return {};
}

bool ensurePlotArtifacts (const BuilderGraph& graph, BuilderGraph::Node& node, const int recordingIndex,
                          juce::String& errorOut)
{
    return BuilderLatentExplorerRunner::runMonitor (graph, node, recordingIndex, errorOut);
}
} // namespace BuilderGraphLatentExplorer
