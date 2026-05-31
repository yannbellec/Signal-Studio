#include "BuilderGraphClusterPermutation.h"
#include "BuilderParamUi.h"
#include "BuilderGraphReject.h"
#include "BuilderGraphConcatenate.h"

namespace BuilderGraphClusterPermutation
{
namespace
{
bool pathMatches (const BuilderGraph::Node& node, const char* segment)
{
    return node.sbuilderPath.containsIgnoreCase (segment);
}

juce::String nodeShortLabel (const BuilderGraph* graph, const int nodeId)
{
    if (graph == nullptr || nodeId < 0)
        return "(disconnected)";
    if (const auto* n = graph->findNode (nodeId))
    {
        if (n->kind == BuilderGraph::NodeKind::eeg)
            return n->title.isNotEmpty() ? n->title : "EEG";
        if (n->toolInstance.name.isNotEmpty())
            return n->toolInstance.name;
        if (n->builtinId.isNotEmpty())
            return n->builtinId;
    }
    return "Node #" + juce::String (nodeId);
}
} // namespace

bool isClusterPermutationToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("CLUSTER PERMUTATION")
        || node.builtinId.equalsIgnoreCase ("CLUSTER PERM")
        || node.builtinId.equalsIgnoreCase ("CLUSTER STATS"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Cluster Permutation")
        || node.toolInstance.name.containsIgnoreCase ("Cluster Perm"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("ClusterPermutation"))
        return true;
    return pathMatches (node, "reject/cluster-permutation")
           || pathMatches (node, "cluster-permutation");
}

void syncClusterPermutationNodeState (BuilderGraph::Node& node)
{
    if (! isClusterPermutationToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "CLUSTER PERMUTATION";
    node.toolInstance.name = "Cluster Permutation";
    node.toolInstance.filterType = "ClusterPermutation";
    if (node.toolInstance.value <= 0.0f || node.toolInstance.value > 0.5f)
        node.toolInstance.value = 0.05f;
    if (node.toolInstance.gain < 10.0f)
        node.toolInstance.gain = 1000.0f;
}

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph*)
{
    juce::DynamicObject::Ptr o (new juce::DynamicObject());
    if (! isClusterPermutationToolNode (node))
        return juce::var (o.get());

    o->setProperty ("pValueThreshold", (double) pValueThreshold (node));
    o->setProperty ("nPermutations", permutationCount (node));
    return juce::var (o.get());
}

int statusBannerHeight (const BuilderGraph::Node& node)
{
    return hasStatusBanner (node) ? 20 : 0;
}

bool hasStatusBanner (const BuilderGraph::Node& node)
{
    return isClusterPermutationToolNode (node)
           && (node.rejectEpochsBefore >= 0 || node.rejectLastError.isNotEmpty());
}

juce::String statusBannerText (const BuilderGraph::Node& node)
{
    if (node.rejectLastError.isNotEmpty())
        return node.rejectLastError;
    return node.rejectLastMessage;
}

juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node)
{
    const int h = statusBannerHeight (node);
    if (h <= 0)
        return {};
    const int left = (int) std::floor (BuilderGraph::bodyContentLeftX (node));
    const int right = (int) std::ceil (BuilderGraph::bodyContentRightX (node));
    const int y = BuilderGraph::bodyContentStartY (node);
    return { left, y, juce::jmax (1, right - left), h };
}

void setRunStatus (BuilderGraph::Node& node, const int epochsA, const int epochsB, const juce::String& extra)
{
    node.rejectEpochsBefore = epochsA;
    node.rejectEpochsAfter = epochsB;
    node.rejectLastError.clear();
    node.rejectLastMessage = extra;
}

void setRunError (BuilderGraph::Node& node, const juce::String& error)
{
    node.rejectEpochsBefore = -1;
    node.rejectEpochsAfter = -1;
    node.rejectLastError = error;
    node.rejectLastMessage.clear();
}

void clearStatusBanner (BuilderGraph::Node& node)
{
    node.rejectEpochsBefore = -1;
    node.rejectEpochsAfter = -1;
    node.rejectLastError.clear();
    node.rejectLastMessage.clear();
}

void setClusterPermutationMonitorPath (BuilderGraph::Node& node, const juce::File& jsonPath)
{
    node.rejectClusterPermutationMonitorJsonPath = jsonPath.getFullPathName();
}

void clearClusterPermutationMonitorPaths (BuilderGraph::Node& node)
{
    node.rejectClusterPermutationMonitorJsonPath.clear();
}

float pValueThreshold (const BuilderGraph::Node& node)
{
    const float v = node.toolInstance.value;
    return (v > 0.0f && v <= 0.2f) ? v : 0.05f;
}

void stepPValue (BuilderGraph::Node& node, const bool next)
{
    float v = pValueThreshold (node);
    v = next ? v + 0.01f : v - 0.01f;
    node.toolInstance.value = juce::jlimit (0.01f, 0.2f, v);
}

int permutationCount (const BuilderGraph::Node& node)
{
    return juce::jlimit (100, 10000, (int) std::lround (node.toolInstance.gain));
}

void stepPermutations (BuilderGraph::Node& node, const bool next)
{
    int n = permutationCount (node);
    n = juce::jlimit (100, 10000, n + (next ? 100 : -100));
    node.toolInstance.gain = (float) n;
}

juce::String inputCondADisplay (const BuilderGraph::Node& node, const BuilderGraph* graph)
{
    return "IN A: " + nodeShortLabel (graph, node.inputFromNodeId);
}

juce::String inputCondBDisplay (const BuilderGraph::Node& node, const BuilderGraph* graph)
{
    return "IN B: " + nodeShortLabel (graph, node.secondInputFromNodeId);
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node,
                                                                const BuilderGraph* graph)
{
    return {
        { paramLabel (cpPValueParamIndex), juce::String (pValueThreshold (node), 2) },
        { paramLabel (cpPermutationsParamIndex), juce::String (permutationCount (node)) },
        { "IN A", inputCondADisplay (node, graph) },
        { "IN B", inputCondBDisplay (node, graph) },
    };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    if (isClusterPermutationToolNode (node))
        return 4;
    return 0;
}

juce::String paramLabel (const int paramIndex)
{
    if (paramIndex == cpPValueParamIndex)
        return "p-value";
    if (paramIndex == cpPermutationsParamIndex)
        return "permutations";
    return {};
}

bool paramIsToggle (int) { return false; }
bool paramIsDropdown (int) { return false; }
juce::Rectangle<int> toggleBounds (const BuilderGraph::Node&, int) { return {}; }

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (node.collapsed || ! isClusterPermutationToolNode (node))
        return result;

    for (int i = 0; i <= cpLastParamIndex; ++i)
    {
        if (BuilderParamUi::tryAssignParamControlHit (result, node, i, p, false))
            return result;
    }
    return result;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    switch (paramIndex)
    {
        case cpPValueParamIndex:
            stepPValue (node, next);
            break;
        case cpPermutationsParamIndex:
            stepPermutations (node, next);
            break;
        default:
            break;
    }
    syncClusterPermutationNodeState (node);
}

bool acceptsEpochsInput (const BuilderGraph::Node& source)
{
    return BuilderGraphReject::isEpochingToolNode (source)
           || BuilderGraphReject::isAutoRejectToolNode (source)
           || BuilderGraphReject::isMneThresholdRejectToolNode (source)
           || BuilderGraphConcatenate::isConcatenateEpochsToolNode (source);
}
} // namespace BuilderGraphClusterPermutation
