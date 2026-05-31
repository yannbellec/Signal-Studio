#include "BuilderGraphSyntheticInspector.h"
#include "BuilderGraphMlPorts.h"
#include "BuilderMonitorPlotRender.h"
#include "BuilderSyntheticInspectorRunner.h"
#include "BuilderParamUi.h"

namespace BuilderGraphSyntheticInspector
{
namespace
{
constexpr int kRealLink = 0;
constexpr int kSynthLink = 1;
constexpr int kViewMode = 2;
constexpr int kFidButton = 3;
constexpr int kLast = 3;

const char* kViews[] = { "Time Domain (Ondes)", "Frequency Domain (PSD)", "UMAP / t-SNE Projection" };
constexpr int kViewCount = 3;
} // namespace

bool isSyntheticInspectorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("SYNTHETIC EEG INSPECTOR"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("DlSyntheticEegInspector"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Synthetic EEG"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("synthetic-inspector");
}

bool acceptsMlDataInput (const BuilderGraph::Node& node) { return isSyntheticInspectorToolNode (node); }
bool acceptsMlSyntheticDataInput (const BuilderGraph::Node& node) { return isSyntheticInspectorToolNode (node); }

int mlPortStripHeight (const BuilderGraph::Node& node, const Recording*)
{
    return isSyntheticInspectorToolNode (node) ? BuilderGraphMlPorts::stripHeightForRowCount (2) : 0;
}

juce::Point<int> realDataInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    return BuilderGraphMlPorts::leftPortAtRow (node, 0, BuilderGraphMlPorts::computeBand (node, 2, 0, recording));
}
juce::Point<int> syntheticDataInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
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

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isSyntheticInspectorToolNode (node))
        return {};
    juce::String fidStr = "-";
    if (node.genInspectorFidScore >= 0.0f)
        fidStr = juce::String (node.genInspectorFidScore, 3);
    else if (node.genInspectorComputeFid)
        fidStr = "computing…";
    return {
        { "REAL DATA", node.mlDataInputFromNodeId >= 0 ? "Linked" : "-" },
        { "SYNTHETIC DATA", node.mlSyntheticDataInputFromNodeId >= 0 ? "Linked" : "-" },
        { "View Mode", kViews[juce::jlimit (0, kViewCount - 1, node.genInspectorViewMode)] },
        { "Calculate FID Score", fidStr },
    };
}

bool paramIsLinkStatus (const BuilderGraph::Node&, const int i)
{
    return i == kRealLink || i == kSynthLink;
}
bool paramIsCycle (const int i) { return i == kViewMode; }
bool paramIsButton (const int i) { return i == kFidButton; }

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (paramIndex == kViewMode)
        node.genInspectorViewMode = next ? (node.genInspectorViewMode + 1) % kViewCount
                                         : (node.genInspectorViewMode + kViewCount - 1) % kViewCount;
    else if (paramIndex == kFidButton)
        node.genInspectorComputeFid = true;
    node.genInspectorJsonPath.clear();
}

juce::String viewModeKey (const BuilderGraph::Node& node)
{
    const int m = juce::jlimit (0, kViewCount - 1, node.genInspectorViewMode);
    if (m == 0) return "time";
    if (m == 1) return "psd";
    return "umap";
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (! isSyntheticInspectorToolNode (node) || node.collapsed)
        return hit;
    for (int i = 0; i <= kLast; ++i)
    {
        if ((paramIsCycle (i) || paramIsButton (i))
            && BuilderParamUi::tryAssignParamControlHit (hit, node, i, p, true))
            return hit;
    }
    return hit;
}

void syncNodeState (BuilderGraph::Node& node)
{
    if (! isSyntheticInspectorToolNode (node))
        return;
    node.builtinId = "SYNTHETIC EEG INSPECTOR";
    node.toolInstance.name = "Synthetic EEG Inspector";
    node.toolInstance.filterType = "DlSyntheticEegInspector";
}

juce::File monitorJsonFile (const BuilderGraph::Node& node)
{
    if (node.genInspectorJsonPath.isNotEmpty())
        return juce::File (node.genInspectorJsonPath);
    return {};
}

bool ensurePlotArtifacts (const BuilderGraph& graph, BuilderGraph::Node& node, const int recordingIndex, juce::String& errorOut)
{
    return BuilderSyntheticInspectorRunner::runInspector (graph, node, recordingIndex, errorOut);
}
} // namespace BuilderGraphSyntheticInspector
