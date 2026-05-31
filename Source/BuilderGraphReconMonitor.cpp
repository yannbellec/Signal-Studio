#include "BuilderGraphReconMonitor.h"
#include "BuilderGraphDl.h"
#include "BuilderGraphMlPorts.h"
#include "BuilderMonitorPlotRender.h"
#include "BuilderReconMonitorRunner.h"
#include "BuilderParamUi.h"

namespace BuilderGraphReconMonitor
{
namespace
{
constexpr int kPredLinkIndex = 0;
constexpr int kTargetLinkIndex = 1;
constexpr int kChannelIndex = 2;
constexpr int kOverlayIndex = 3;
constexpr int kLastIndex = 3;

const char* kOverlays[] = { "Superposed", "Side-by-Side", "Residual Error" };
constexpr int kOverlayCount = 3;
} // namespace

bool isSignalReconstructionMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("SIGNAL RECONSTRUCTION MONITOR"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("SignalReconstructionMonitor"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Reconstruction Monitor"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("signal-reconstruction");
}

bool acceptsMlPredInput (const BuilderGraph::Node& node) { return isSignalReconstructionMonitorToolNode (node); }
bool acceptsMlTargetInput (const BuilderGraph::Node& node) { return isSignalReconstructionMonitorToolNode (node); }

int mlPortStripHeight (const BuilderGraph::Node& node, const Recording*)
{
    return isSignalReconstructionMonitorToolNode (node) ? BuilderGraphMlPorts::stripHeightForRowCount (2) : 0;
}

juce::Point<int> predInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    const auto band = BuilderGraphMlPorts::computeBand (node, 2, 0, recording);
    return BuilderGraphMlPorts::leftPortAtRow (node, 0, band);
}

juce::Point<int> targetInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    const auto band = BuilderGraphMlPorts::computeBand (node, 2, 0, recording);
    return BuilderGraphMlPorts::leftPortAtRow (node, 1, band);
}

int plotAreaHeight() { return BuilderMonitorPlotRender::universalMonitorPlotLayoutHeightPx; }
int paramRowCount() { return kLastIndex + 1; }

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
    if (! isSignalReconstructionMonitorToolNode (node))
        return {};
    juce::String ch = "Ch " + juce::String (node.aeReconChannelIndex + 1);
    if (node.aeReconMonitorJsonPath.isNotEmpty())
    {
        const auto parsed = juce::JSON::parse (juce::File (node.aeReconMonitorJsonPath));
        if (parsed.isObject())
            ch = parsed.getProperty ("channel", ch).toString();
    }
    return {
        { "PRED", node.mlPredInputFromNodeId >= 0 ? "Linked" : "-" },
        { "TARGET", node.mlTargetInputFromNodeId >= 0 ? "Linked" : "-" },
        { "Channel to Inspect", ch },
        { "Overlay Mode", kOverlays[juce::jlimit (0, kOverlayCount - 1, node.aeReconOverlayMode)] },
    };
}

juce::String paramLabel (const int i)
{
    if (i == kChannelIndex)
        return "Channel to Inspect";
    if (i == kOverlayIndex)
        return "Overlay Mode";
    return {};
}

bool paramIsLinkStatus (const int i) { return i == kPredLinkIndex || i == kTargetLinkIndex; }
bool paramIsCycle (const int i) { return i == kChannelIndex || i == kOverlayIndex; }
bool paramIsToggle (const int) { return false; }

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (paramIndex == kChannelIndex)
        node.aeReconChannelIndex = next ? node.aeReconChannelIndex + 1 : juce::jmax (0, node.aeReconChannelIndex - 1);
    else if (paramIndex == kOverlayIndex)
        node.aeReconOverlayMode = next ? (node.aeReconOverlayMode + 1) % kOverlayCount
                                       : (node.aeReconOverlayMode + kOverlayCount - 1) % kOverlayCount;
    node.aeReconMonitorJsonPath.clear();
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (! isSignalReconstructionMonitorToolNode (node) || node.collapsed)
        return hit;
    for (int i = 0; i <= kLastIndex; ++i)
    {
        if (paramIsLinkStatus (i) && BuilderParamUi::tryAssignParamControlHit (hit, node, i, p, false))
            return hit;
        if (paramIsCycle (i) && BuilderParamUi::tryAssignParamControlHit (hit, node, i, p, true))
            return hit;
    }
    return hit;
}

void syncNodeState (BuilderGraph::Node& node)
{
    if (! isSignalReconstructionMonitorToolNode (node))
        return;
    node.builtinId = "SIGNAL RECONSTRUCTION MONITOR";
    node.toolInstance.name = "Signal Reconstruction Monitor";
    node.toolInstance.filterType = "SignalReconstructionMonitor";
}

juce::File monitorJsonFile (const BuilderGraph::Node& node)
{
    if (node.aeReconMonitorJsonPath.isNotEmpty())
        return juce::File (node.aeReconMonitorJsonPath);
    return {};
}

bool ensurePlotArtifacts (const BuilderGraph& graph, BuilderGraph::Node& node, const int recordingIndex,
                          juce::String& errorOut)
{
    return BuilderReconMonitorRunner::runMonitor (graph, node, recordingIndex, errorOut);
}
} // namespace BuilderGraphReconMonitor
