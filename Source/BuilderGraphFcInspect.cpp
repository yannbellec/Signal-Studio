#include "BuilderGraphFcInspect.h"
#include "BuilderGraphFunctionalConnectivityMonitor.h"
#include "BuilderGraphEegNet.h"
#include "BuilderGraphEegTransformer.h"
#include "BuilderGraphDl.h"
#include "BuilderGraphMl.h"
#include "BuilderGraphMlPorts.h"
#include "BuilderFcInspectRunner.h"

namespace BuilderGraphFcInspect
{
bool isDualPortFcMatrixMonitor (const BuilderGraph::Node& node)
{
    return BuilderGraphFunctionalConnectivityMonitor::isFunctionalConnectivityMatrixMonitorToolNode (node);
}

bool acceptsModelInput (const BuilderGraph::Node& node) { return isDualPortFcMatrixMonitor (node); }
bool acceptsMlDataInput (const BuilderGraph::Node& node) { return isDualPortFcMatrixMonitor (node); }
bool hasModelInput (const BuilderGraph::Node& node) { return node.modelInputFromNodeId >= 0; }
bool hasDataInput (const BuilderGraph::Node& node) { return node.mlDataInputFromNodeId >= 0; }

bool hasExclusiveInputConflict (const BuilderGraph::Node& node)
{
    return isDualPortFcMatrixMonitor (node) && hasModelInput (node) && hasDataInput (node);
}

void clearInspectCache (BuilderGraph::Node& node)
{
    node.viewerInspectJsonPath.clear();
    node.viewerInspectPlotPath.clear();
    node.viewerInspectLastError.clear();
}

void onModelInputConnected (BuilderGraph::Node& node)
{
    node.mlDataInputFromNodeId = -2;
    node.mlDataInputSourceOutPort = 0;
    node.mlDataInputConnectedAtSec = -1.0;
    node.viewInputFromNodeId = -2;
    clearInspectCache (node);
}

void onDataInputConnected (BuilderGraph::Node& node)
{
    node.modelInputFromNodeId = -2;
    node.modelInputSourceOutPort = 0;
    node.modelInputConnectedAtSec = -1.0;
    node.viewInputFromNodeId = -2;
    clearInspectCache (node);
}

int mlPortStripHeight (const BuilderGraph::Node& node, const Recording* recording)
{
    juce::ignoreUnused (recording);
    if (! isDualPortFcMatrixMonitor (node))
        return 0;
    return BuilderGraphMlPorts::stripHeightForRowCount (2);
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
        return "Target has no MODEL IN.";
    if (hasDataInput (*target))
        return "Disconnect DATA IN first (one input at a time).";
    if (! BuilderGraphEegNet::isEegNetToolNode (*src)
        && ! BuilderGraphEegTransformer::isEegTransformerToolNode (*src)
        && ! BuilderGraphDl::canEmitModelOut (*src))
        return "Source has no MODEL OUT.";
    if (sourceId == targetId)
        return "Cannot link a node to itself.";
    return {};
}

juce::String linkBlockedReasonData (const BuilderGraph& graph,
                                    const int targetId,
                                    const int sourceId,
                                    const int sourceOutPort)
{
    juce::ignoreUnused (sourceOutPort);
    const auto* target = graph.findNode (targetId);
    const auto* src = graph.findNode (sourceId);
    if (target == nullptr || src == nullptr)
        return "Invalid nodes.";
    if (! acceptsMlDataInput (*target))
        return "Target has no DATA IN.";
    if (hasModelInput (*target))
        return "Disconnect MODEL IN first (one input at a time).";
    const bool srcEmits = BuilderGraphMl::canEmitMlDataOut (*src) || BuilderGraphDl::canEmitMlDataOut (*src);
    if (! srcEmits)
        return "Source has no DATA OUT.";
    if (sourceId == targetId)
        return "Cannot link a node to itself.";
    return {};
}

juce::String activeInputMode (const BuilderGraph::Node& node)
{
    if (! isDualPortFcMatrixMonitor (node))
        return {};
    if (hasExclusiveInputConflict (node))
        return "conflict";
    if (hasModelInput (node))
        return "model";
    if (hasDataInput (node))
        return "data";
    return {};
}

juce::File plotImageFile (const BuilderGraph::Node& node)
{
    if (node.viewerInspectPlotPath.isNotEmpty())
        return juce::File (node.viewerInspectPlotPath);
    return {};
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
    errorOut.clear();
    if (! isDualPortFcMatrixMonitor (node))
    {
        errorOut = "Not a dual-port FC matrix monitor.";
        return false;
    }
    if (hasExclusiveInputConflict (node))
    {
        errorOut = "Connect only MODEL or DATA, not both.";
        return false;
    }
    if (activeInputMode (node).isEmpty())
    {
        errorOut = "Connect MODEL IN (Fit) or DATA IN (epochs/features).";
        return false;
    }
    return BuilderFcInspectRunner::runMonitor (graph, node, recordingIndex, errorOut);
}

bool loadCachedPlotIntoImage (const BuilderGraph::Node& node, juce::Image& outImage)
{
    outImage = juce::Image();
    const auto png = plotImageFile (node);
    if (! png.existsAsFile())
        return false;
    outImage = juce::ImageFileFormat::loadFrom (png);
    return outImage.isValid();
}
} // namespace BuilderGraphFcInspect
