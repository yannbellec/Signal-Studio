#include "BuilderGraphRiemannManifold.h"
#include "BuilderMonitorPlotRender.h"
#include "BuilderGraphMlPorts.h"
#include "BuilderGraphDl.h"
#include "BuilderGraphRiemann.h"
#include "BuilderGraphMl.h"
#include "BuilderRiemannManifoldRunner.h"

namespace BuilderGraphRiemannManifold
{
bool isRiemannManifoldMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("RIEMANNIAN MANIFOLD VIEWER")
        || node.builtinId.equalsIgnoreCase ("RIEMANN MANIFOLD"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("RiemannManifoldMonitor"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Riemannian Manifold"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("riemannian-manifold");
}

bool acceptsModelInput (const BuilderGraph::Node& node)
{
    return isRiemannManifoldMonitorToolNode (node);
}

bool acceptsMlDataInput (const BuilderGraph::Node& node)
{
    return isRiemannManifoldMonitorToolNode (node);
}

int mlPortStripHeight (const BuilderGraph::Node& node, const Recording* recording)
{
    juce::ignoreUnused (recording);
    return isRiemannManifoldMonitorToolNode (node) ? BuilderGraphMlPorts::stripHeightForRowCount (2) : 0;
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

juce::String linkBlockedReasonModel (const BuilderGraph& graph, const int targetId, const int sourceId)
{
    const auto* target = graph.findNode (targetId);
    const auto* src = graph.findNode (sourceId);
    if (target == nullptr || src == nullptr)
        return "Invalid nodes.";
    if (! acceptsModelInput (*target))
        return "No MODEL IN.";
    if (! BuilderGraphRiemann::isRiemannClassifierToolNode (*src)
        && ! BuilderGraphMl::canEmitModelOut (*src)
        && ! BuilderGraphDl::canEmitModelOut (*src))
        return "Wire Riemannian Classifier or trained Model Fit.";
    return {};
}

juce::String linkBlockedReasonData (const BuilderGraph& graph, const int targetId, const int sourceId, const int sourceOutPort)
{
    juce::ignoreUnused (sourceOutPort);
    const auto* target = graph.findNode (targetId);
    const auto* src = graph.findNode (sourceId);
    if (target == nullptr || src == nullptr)
        return "Invalid nodes.";
    if (! acceptsMlDataInput (*target))
        return "No DATA IN.";
    if (! BuilderGraphMl::canEmitMlDataOut (*src))
        return "Source has no DATA OUT.";
    return {};
}

int plotAreaHeight() { return BuilderMonitorPlotRender::universalMonitorPlotLayoutHeightPx; }

int paramRowCount (const BuilderGraph::Node& node)
{
    return isRiemannManifoldMonitorToolNode (node) ? 3 : 0;
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isRiemannManifoldMonitorToolNode (node))
        return {};
    const juce::String mode = node.riemannManifoldViewMode == 0 ? "Covariance Heatmaps" : "Tangent Scatter";
    return {
        { "View Mode", mode },
        { "Show Means", node.riemannManifoldShowMeans ? "On" : "Off" },
        { "DATA", node.mlDataInputFromNodeId >= 0 ? "Linked" : "-" },
    };
}

bool paramIsDropdown (const BuilderGraph::Node& node, const int paramIndex)
{
    return isRiemannManifoldMonitorToolNode (node) && paramIndex == 0;
}

bool paramIsToggle (const BuilderGraph::Node& node, const int paramIndex)
{
    return isRiemannManifoldMonitorToolNode (node) && paramIndex == 1;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (! isRiemannManifoldMonitorToolNode (node))
        return;
    if (paramIndex == 0)
        node.riemannManifoldViewMode = next ? (node.riemannManifoldViewMode + 1) % 2
                                           : (node.riemannManifoldViewMode + 2 - 1) % 2;
    else if (paramIndex == 1)
        node.riemannManifoldShowMeans = ! node.riemannManifoldShowMeans;
    node.viewerInspectJsonPath.clear();
    node.viewerInspectLastError.clear();
}

void syncRiemannManifoldNodeState (BuilderGraph::Node& node)
{
    if (! isRiemannManifoldMonitorToolNode (node))
        return;
    node.builtinId = "RIEMANNIAN MANIFOLD VIEWER";
    node.toolInstance.name = "Riemannian Manifold Viewer";
    node.toolInstance.filterType = "RiemannManifoldMonitor";
}

int bodyPlotHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < paramRowCount (node); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h + plotAreaHeight();
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (node.collapsed || ! isRiemannManifoldMonitorToolNode (node))
        return hit;
    for (int i = 0; i < paramRowCount (node); ++i)
    {
        if (paramIsDropdown (node, i) && BuilderGraph::paramControlBounds (node, i).contains (p))
        {
            hit.paramIndex = i;
            hit.kind = BuilderGraph::NotchParamHitKind::dropdown;
            return hit;
        }
        if (paramIsToggle (node, i) && BuilderGraph::paramControlBounds (node, i).contains (p))
        {
            hit.paramIndex = i;
            hit.kind = BuilderGraph::NotchParamHitKind::toggle;
            return hit;
        }
    }
    return hit;
}

juce::File monitorJsonFile (const BuilderGraph::Node& node)
{
    if (node.viewerInspectJsonPath.isNotEmpty())
        return juce::File (node.viewerInspectJsonPath);
    return {};
}

bool ensurePlotArtifacts (const BuilderGraph& graph,
                          BuilderGraph::Node& node,
                          const int recordingIndex,
                          juce::String& errorOut)
{
    return BuilderRiemannManifoldRunner::runMonitor (graph, node, recordingIndex, errorOut);
}
} // namespace BuilderGraphRiemannManifold
