#include "BuilderGraphMlModelInspector.h"
#include "BuilderGraphMlPorts.h"
#include "BuilderMonitorPlotRender.h"
#include "BuilderParamUi.h"
#include "BuilderGraphRiemann.h"
#include "BuilderGraphSvm.h"
#include "BuilderGraphFbcspClassifier.h"
#include "BuilderGraphXdawnClassifier.h"
#include "BuilderGraphMl.h"
#include "BuilderGraphDl.h"
#include "BuilderGraphGnn.h"
#include "BuilderMlModelInspectorRunner.h"

namespace BuilderGraphMlModelInspector
{
namespace
{
constexpr int kDepthParamIndex = 0;
constexpr int kFeatureParamIndex = 1;
constexpr int kSparsityParamIndex = 2;
constexpr int kAnimateParamIndex = 3;
constexpr int kModelLinkParamIndex = 4;
constexpr int kGraphLinkParamIndex = 5;
constexpr int kDataLinkParamIndex = 6;

constexpr int kGnnDepthParamIndex = 0;
constexpr int kGnnFeatureParamIndex = 1;
constexpr int kGnnAnimateParamIndex = 2;
constexpr int kGnnModelLinkParamIndex = 3;
constexpr int kGnnGraphLinkParamIndex = 4;
constexpr int kGnnDataLinkParamIndex = 5;

void applyInspectorLimitsFromJson (BuilderGraph::Node& node)
{
    const auto jsonFile = monitorJsonFile (node);
    if (! jsonFile.existsAsFile())
        return;
    const auto parsed = juce::JSON::parse (jsonFile);
    if (! parsed.isObject())
        return;
    node.mlInspectorDepthMax = juce::jmax (1, (int) parsed.getProperty ("depth_max", 1));
    node.mlInspectorFeatureMax = juce::jmax (1, (int) parsed.getProperty ("feature_max", 1));
    node.mlInspectorDepthSliderEnabled = node.mlInspectorDepthMax > 1;
    node.mlInspectorDepth = juce::jlimit (1, node.mlInspectorDepthMax, node.mlInspectorDepth);
    node.mlInspectorFeature = juce::jlimit (1, node.mlInspectorFeatureMax, node.mlInspectorFeature);
    node.mlInspectorGnnMode = parsed.getProperty ("mode", "").toString().equalsIgnoreCase ("gnn");
    node.mlInspectorFeatureGatEnabled = (bool) parsed.getProperty ("feature_gat_enabled", false);
}

juce::String depthDisplayValue (const BuilderGraph::Node& node)
{
    if (! node.mlInspectorDepthSliderEnabled)
        return isGnnMode (node) ? "Layer 1 (fixed)" : "1 (fixed)";
    if (isGnnMode (node))
        return "Layer " + juce::String (node.mlInspectorDepth) + " / " + juce::String (node.mlInspectorDepthMax);
    return juce::String (node.mlInspectorDepth) + " / " + juce::String (node.mlInspectorDepthMax);
}

juce::String featureDisplayValue (const BuilderGraph::Node& node)
{
    return juce::String (node.mlInspectorFeature) + " / " + juce::String (node.mlInspectorFeatureMax);
}
} // namespace

bool isMlModelInspectorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("UNIVERSAL MODEL INSPECTOR")
        || node.builtinId.equalsIgnoreCase ("MODEL INSPECTOR"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("MlModelInspector"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Model Inspector"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("model-inspector");
}

bool acceptsModelInput (const BuilderGraph::Node& node) { return isMlModelInspectorToolNode (node); }
bool acceptsMlDataInput (const BuilderGraph::Node& node) { return isMlModelInspectorToolNode (node); }
bool acceptsMlGraphInput (const BuilderGraph::Node& node) { return isMlModelInspectorToolNode (node); }

void invalidateInspectArtifacts (BuilderGraph::Node& node)
{
    node.viewerInspectJsonPath.clear();
    node.viewerInspectPlotPath.clear();
    node.viewerInspectLastError.clear();
}

void onModelInputConnected (BuilderGraph::Node& node) { invalidateInspectArtifacts (node); }
void onMlDataInputConnected (BuilderGraph::Node& node) { invalidateInspectArtifacts (node); }
void onMlGraphInputConnected (BuilderGraph::Node& node) { invalidateInspectArtifacts (node); }

bool isGnnMode (const BuilderGraph::Node& node)
{
    if (! isMlModelInspectorToolNode (node))
        return false;
    if (node.mlInspectorGnnMode)
        return true;
    if (node.modelInputFromNodeId >= 0)
    {
        // Heuristic before first run
        return node.gnnModelSpecJsonPath.isNotEmpty() || node.mlGraphInputFromNodeId >= 0;
    }
    return false;
}

int mlPortStripHeight (const BuilderGraph::Node& node, const Recording* recording)
{
    juce::ignoreUnused (recording);
    return isMlModelInspectorToolNode (node) ? BuilderGraphMlPorts::stripHeightForRowCount (3) : 0;
}

juce::Point<int> modelInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    const auto band = BuilderGraphMlPorts::computeBand (node, 3, 0, recording);
    return BuilderGraphMlPorts::leftPortAtRow (node, 0, band);
}

juce::Point<int> graphInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    const auto band = BuilderGraphMlPorts::computeBand (node, 3, 0, recording);
    return BuilderGraphMlPorts::leftPortAtRow (node, 1, band);
}

juce::Point<int> dataInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    const auto band = BuilderGraphMlPorts::computeBand (node, 3, 0, recording);
    return BuilderGraphMlPorts::leftPortAtRow (node, 2, band);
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
        && ! BuilderGraphRiemann::emitsUntrainedModel (*src)
        && ! BuilderGraphSvm::isSvmToolNode (*src)
        && ! BuilderGraphSvm::emitsUntrainedModel (*src)
        && ! BuilderGraphFbcspClassifier::isFbcspClassifierToolNode (*src)
        && ! BuilderGraphFbcspClassifier::emitsUntrainedModel (*src)
        && ! BuilderGraphXdawnClassifier::isXdawnClassifierToolNode (*src)
        && ! BuilderGraphXdawnClassifier::emitsUntrainedModel (*src)
        && ! BuilderGraphMl::canEmitModelOut (*src)
        && ! BuilderGraphDl::canEmitModelOut (*src)
        && ! BuilderGraphGnn::emitsUntrainedGnnModel (*src)
        && ! (BuilderGraphGnn::isGnnArchitectureToolNode (*src) && src->gnnModelTrained))
        return "Wire classifier spec, GNN Architecture, or trained Fit.";
    return {};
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
        return "Wire Graph Adjacency Builder GRAPH OUT.";
    return {};
}

juce::String linkBlockedReasonData (const BuilderGraph& graph, const int targetId, const int sourceId,
                                    const int sourceOutPort)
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

int paramsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < paramRowCount (node); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

int paramRowCount (const BuilderGraph::Node& node)
{
    if (! isMlModelInspectorToolNode (node))
        return 0;
    return isGnnMode (node) ? 6 : 5;
}

int bodyPlotHeight (const BuilderGraph::Node& node)
{
    return paramsPixelHeight (node) + plotAreaHeight();
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isMlModelInspectorToolNode (node))
        return {};
    BuilderGraph::Node scratch = node;
    applyInspectorLimitsFromJson (scratch);
    if (isGnnMode (scratch))
    {
        return {
            { "Target Depth", depthDisplayValue (scratch) },
            { "Feature Index", scratch.mlInspectorFeatureGatEnabled ? featureDisplayValue (scratch) : "N/A (not GAT)" },
            { "Message Passing", scratch.gnnPulseAnimation ? "Play" : "Pause" },
            { "MODEL", scratch.modelInputFromNodeId >= 0 ? "Linked" : "-" },
            { "GRAPH", scratch.mlGraphInputFromNodeId >= 0 ? "Linked" : "-" },
            { "DATA", scratch.mlDataInputFromNodeId >= 0 ? "Linked" : "-" },
        };
    }
    return {
        { "Target Depth", depthDisplayValue (scratch) },
        { "Feature Index", featureDisplayValue (scratch) },
        { "Sparsity", juce::String (scratch.mlInspectorSparsityPct, 0) + "%" },
        { "MODEL", scratch.modelInputFromNodeId >= 0 ? "Linked" : "-" },
        { "DATA", scratch.mlDataInputFromNodeId >= 0 ? "Linked" : "-" },
    };
}

bool paramIsSlider (const BuilderGraph::Node& node, const int paramIndex)
{
    if (! isMlModelInspectorToolNode (node))
        return false;
    if (isGnnMode (node))
        return paramIndex == kGnnDepthParamIndex
               || (paramIndex == kGnnFeatureParamIndex && node.mlInspectorFeatureGatEnabled);
    return paramIndex == kDepthParamIndex || paramIndex == kFeatureParamIndex || paramIndex == kSparsityParamIndex;
}

bool paramIsToggle (const BuilderGraph::Node& node, const int paramIndex)
{
    return isMlModelInspectorToolNode (node) && isGnnMode (node) && paramIndex == kGnnAnimateParamIndex;
}

bool paramIsLinkStatus (const BuilderGraph::Node& node, const int paramIndex)
{
    if (! isMlModelInspectorToolNode (node))
        return false;
    if (isGnnMode (node))
        return paramIndex >= 3 && paramIndex <= 5;
    return paramIndex == 3 || paramIndex == 4;
}

bool depthSliderEnabled (const BuilderGraph::Node& node)
{
    BuilderGraph::Node scratch = node;
    applyInspectorLimitsFromJson (scratch);
    return scratch.mlInspectorDepthSliderEnabled;
}

bool paramSliderEnabled (const BuilderGraph::Node& node, const int paramIndex)
{
    if (paramIndex == kDepthParamIndex || paramIndex == kGnnDepthParamIndex)
        return depthSliderEnabled (node);
    if (isGnnMode (node) && paramIndex == kGnnFeatureParamIndex)
        return node.mlInspectorFeatureGatEnabled;
    return paramIsSlider (node, paramIndex);
}

float sliderNormalised (const BuilderGraph::Node& node, const int paramIndex)
{
    BuilderGraph::Node scratch = node;
    applyInspectorLimitsFromJson (scratch);
    if (paramIndex == kDepthParamIndex || paramIndex == kGnnDepthParamIndex)
    {
        const int maxD = juce::jmax (1, scratch.mlInspectorDepthMax);
        return (float) (scratch.mlInspectorDepth - 1) / (float) juce::jmax (1, maxD - 1);
    }
    if (paramIndex == kFeatureParamIndex || paramIndex == kGnnFeatureParamIndex)
    {
        const int maxF = juce::jmax (1, scratch.mlInspectorFeatureMax);
        return (float) (scratch.mlInspectorFeature - 1) / (float) juce::jmax (1, maxF - 1);
    }
    if (paramIndex == kSparsityParamIndex)
        return scratch.mlInspectorSparsityPct / 100.0f;
    return 0.5f;
}

void setSliderFromNormalised (BuilderGraph::Node& node, const int paramIndex, const float t)
{
    applyInspectorLimitsFromJson (node);
    const float u = juce::jlimit (0.0f, 1.0f, t);
    if ((paramIndex == kDepthParamIndex || paramIndex == kGnnDepthParamIndex) && node.mlInspectorDepthSliderEnabled)
    {
        const int maxD = juce::jmax (1, node.mlInspectorDepthMax);
        node.mlInspectorDepth = 1 + (int) std::lround (u * (float) juce::jmax (0, maxD - 1));
    }
    else if (paramIndex == kFeatureParamIndex || paramIndex == kGnnFeatureParamIndex)
    {
        const int maxF = juce::jmax (1, node.mlInspectorFeatureMax);
        node.mlInspectorFeature = 1 + (int) std::lround (u * (float) juce::jmax (0, maxF - 1));
    }
    else if (paramIndex == kSparsityParamIndex)
        node.mlInspectorSparsityPct = u * 100.0f;
    node.viewerInspectJsonPath.clear();
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (isGnnMode (node) && paramIndex == kGnnAnimateParamIndex)
        node.gnnPulseAnimation = ! node.gnnPulseAnimation;
    node.viewerInspectJsonPath.clear();
    juce::ignoreUnused (next);
}

void syncMlModelInspectorNodeState (BuilderGraph::Node& node)
{
    if (! isMlModelInspectorToolNode (node))
        return;
    node.builtinId = "UNIVERSAL MODEL INSPECTOR";
    node.toolInstance.name = "Universal Model Inspector";
    node.toolInstance.filterType = "MlModelInspector";
    node.mlInspectorDepthMax = juce::jmax (1, node.mlInspectorDepthMax);
    node.mlInspectorFeatureMax = juce::jmax (1, node.mlInspectorFeatureMax);
    node.mlInspectorDepth = juce::jlimit (1, node.mlInspectorDepthMax, node.mlInspectorDepth);
    node.mlInspectorFeature = juce::jlimit (1, node.mlInspectorFeatureMax, node.mlInspectorFeature);
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (node.collapsed || ! isMlModelInspectorToolNode (node))
        return hit;
    for (int i = 0; i < paramRowCount (node); ++i)
    {
        if (paramIsToggle (node, i) && BuilderGraph::paramControlBounds (node, i).contains (p))
        {
            hit.paramIndex = i;
            hit.kind = BuilderGraph::NotchParamHitKind::toggle;
            return hit;
        }
        if (paramIsLinkStatus (node, i))
        {
            if (BuilderParamUi::tryAssignParamControlHit (hit, node, i, p, false))
                return hit;
            continue;
        }
        if (paramIsSlider (node, i) && paramSliderEnabled (node, i)
            && BuilderGraph::paramControlBounds (node, i).contains (p))
        {
            hit.paramIndex = i;
            hit.kind = BuilderGraph::NotchParamHitKind::slider;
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

bool ensurePlotArtifacts (const BuilderGraph& graph, BuilderGraph::Node& node, const int recordingIndex,
                          juce::String& errorOut)
{
    if (! BuilderMlModelInspectorRunner::runMonitor (graph, node, recordingIndex, errorOut))
        return false;
    applyInspectorLimitsFromJson (node);
    return true;
}
} // namespace BuilderGraphMlModelInspector
