#include "BuilderGraphGnn.h"
#include "BuilderGraphGnnPorts.h"
#include "BuilderGraphMl.h"
#include "BuilderGraphMlPorts.h"
#include "BuilderGraphDl.h"
#include "BuilderGraphSvm.h"
#include "BuilderParamUi.h"

namespace BuilderGraphGnn
{
namespace
{
bool pathMatches (const BuilderGraph::Node& node, const char* segment)
{
    return node.sbuilderPath.containsIgnoreCase (segment);
}

const char* kEdgeMethods[] = { "Physical Distance", "Functional Correlation", "Learnable Adjacency" };
constexpr int kEdgeMethodCount = 3;

const char* kLayerTypes[] = { "GCN", "GAT", "ChebConv" };
constexpr int kLayerTypeCount = 3;

const char* kPoolModes[] = { "Mean", "Add", "Max" };
constexpr int kPoolCount = 3;

const char* kVisualPhases[] = { "Layer 1", "Layer 2", "Pooling" };
constexpr int kPhaseCount = 3;
} // namespace

// --- Graph Adjacency Builder ---

bool isGraphAdjacencyBuilderToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("GRAPH ADJACENCY BUILDER")
        || node.builtinId.equalsIgnoreCase ("GRAPH ADJACENCY"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("MlGraphAdjacencyBuilder"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Graph Adjacency"))
        return true;
    return pathMatches (node, "graph-adjacency");
}

bool acceptsEpochsPipelineInput (const BuilderGraph::Node& node) { return isGraphAdjacencyBuilderToolNode (node); }

bool canEmitMlGraphOut (const BuilderGraph::Node& node) { return isGraphAdjacencyBuilderToolNode (node); }

void syncGraphAdjacencyBuilderNodeState (BuilderGraph::Node& node)
{
    if (! isGraphAdjacencyBuilderToolNode (node))
        return;
    node.builtinId = "GRAPH ADJACENCY BUILDER";
    node.toolInstance.name = "Graph Adjacency Builder";
    node.toolInstance.filterType = "MlGraphAdjacencyBuilder";
    node.gnnEdgeMethod = juce::jlimit (0, kEdgeMethodCount - 1, node.gnnEdgeMethod);
    node.gnnSparsityRadiusCm = juce::jlimit (1.0f, 12.0f,
                                            node.gnnSparsityRadiusCm > 0.0f ? node.gnnSparsityRadiusCm : 3.0f);
}

int graphAdjacencyParamRowCount (const BuilderGraph::Node& node)
{
    return isGraphAdjacencyBuilderToolNode (node) ? gaLastParamIndex + 1 : 0;
}

std::vector<std::pair<juce::String, juce::String>> graphAdjacencyParamsRows (const BuilderGraph::Node& node)
{
    if (! isGraphAdjacencyBuilderToolNode (node))
        return {};
    return {
        { graphAdjacencyParamLabel (gaEdgeMethodParamIndex), kEdgeMethods[juce::jlimit (0, kEdgeMethodCount - 1, node.gnnEdgeMethod)] },
        { graphAdjacencyParamLabel (gaSparsityParamIndex), juce::String (node.gnnSparsityRadiusCm, 1) + " cm" },
    };
}

juce::String graphAdjacencyParamLabel (const int paramIndex)
{
    if (paramIndex == gaEdgeMethodParamIndex)
        return "Edge Definition";
    if (paramIndex == gaSparsityParamIndex)
        return "Sparsity Radius";
    return {};
}

bool graphAdjacencyParamIsDropdown (const int paramIndex) { return paramIndex == gaEdgeMethodParamIndex; }
bool graphAdjacencyParamIsSlider (const int paramIndex) { return paramIndex == gaSparsityParamIndex; }

float graphAdjacencySliderNormalised (const BuilderGraph::Node& node, const int paramIndex)
{
    if (paramIndex == gaSparsityParamIndex)
        return (node.gnnSparsityRadiusCm - 1.0f) / 11.0f;
    return 0.5f;
}

void graphAdjacencySetSliderFromNormalised (BuilderGraph::Node& node, const int paramIndex, const float t)
{
    if (paramIndex == gaSparsityParamIndex)
        node.gnnSparsityRadiusCm = 1.0f + juce::jlimit (0.0f, 1.0f, t) * 11.0f;
    node.gnnGraphManifestPath.clear();
}

void graphAdjacencyStepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (paramIndex == gaEdgeMethodParamIndex)
        node.gnnEdgeMethod = next ? (node.gnnEdgeMethod + 1) % kEdgeMethodCount
                                  : (node.gnnEdgeMethod + kEdgeMethodCount - 1) % kEdgeMethodCount;
    node.gnnGraphManifestPath.clear();
}

BuilderGraph::NotchParamHitResult graphAdjacencyFindParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (! isGraphAdjacencyBuilderToolNode (node) || node.collapsed)
        return hit;
    for (int i = 0; i <= gaLastParamIndex; ++i)
    {
        if (graphAdjacencyParamIsSlider (i) && BuilderGraph::paramControlBounds (node, i).contains (p))
        {
            hit.paramIndex = i;
            hit.kind = BuilderGraph::NotchParamHitKind::slider;
            return hit;
        }
        if (graphAdjacencyParamIsDropdown (i)
            && BuilderParamUi::tryAssignParamControlHit (hit, node, i, p, true))
            return hit;
    }
    return hit;
}

juce::String pythonStepGraphAdjacency() { return "graph_adjacency_builder"; }

juce::var buildGraphAdjacencyRunParams (const BuilderGraph& graph, const BuilderGraph::Node& node)
{
    juce::DynamicObject::Ptr o (new juce::DynamicObject());
    o->setProperty ("edge_method", kEdgeMethods[juce::jlimit (0, kEdgeMethodCount - 1, node.gnnEdgeMethod)]);
    o->setProperty ("sparsity_radius_cm", (double) node.gnnSparsityRadiusCm);
    o->setProperty ("learnable_adjacency", node.gnnEdgeMethod == 2);
    juce::ignoreUnused (graph);
    return juce::var (o.get());
}

void setGraphArtifactPath (BuilderGraph::Node& node, const juce::File& manifestPath)
{
    node.gnnGraphManifestPath = manifestPath.getFullPathName();
    node.mlArtifactPath = manifestPath.getFullPathName();
    node.mlLastSampleCount = 1;
    node.mlLastFeatureCount = -1;
}

int graphAdjacencyStatusBannerHeight (const BuilderGraph::Node& node)
{
    return graphAdjacencyHasStatusBanner (node) ? 22 : 0;
}

bool graphAdjacencyHasStatusBanner (const BuilderGraph::Node& node)
{
    return isGraphAdjacencyBuilderToolNode (node) && node.mlLastSampleCount >= 0;
}

juce::String graphAdjacencyStatusBannerText (const BuilderGraph::Node& node)
{
    if (node.mlLastSampleCount == -2)
        return node.rejectLastError.isNotEmpty() ? node.rejectLastError : "Graph build failed";
    if (node.mlLastSampleCount >= 0)
        return "Graph ready";
    return {};
}

juce::Rectangle<int> graphAdjacencyStatusBannerBounds (const BuilderGraph::Node& node)
{
    const int h = graphAdjacencyStatusBannerHeight (node);
    if (h <= 0)
        return {};
    const int left = (int) std::floor (BuilderGraph::bodyContentLeftX (node));
    const int right = (int) std::ceil (BuilderGraph::bodyContentRightX (node));
    return { left, BuilderGraph::bodyContentStartY (node), juce::jmax (1, right - left), h };
}

// --- GNN Architecture ---

bool isGnnArchitectureToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("GNN ARCHITECTURE")
        || node.builtinId.equalsIgnoreCase ("GNN"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("DlGnnArchitecture"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("GNN")
        && node.toolInstance.name.containsIgnoreCase ("Architecture"))
        return true;
    return pathMatches (node, "gnn-architecture");
}

bool emitsUntrainedGnnModel (const BuilderGraph::Node& node)
{
    return isGnnArchitectureToolNode (node) && ! node.gnnModelTrained;
}

void syncGnnArchitectureNodeState (BuilderGraph::Node& node)
{
    if (! isGnnArchitectureToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "GNN ARCHITECTURE";
    node.toolInstance.name = "GNN Architecture";
    node.toolInstance.filterType = "DlGnnArchitecture";
    node.gnnLayerType = juce::jlimit (0, kLayerTypeCount - 1, node.gnnLayerType);
    node.gnnHiddenLayers = juce::jlimit (2, 6, node.gnnHiddenLayers > 0 ? node.gnnHiddenLayers : 3);
    node.gnnGlobalPool = juce::jlimit (0, kPoolCount - 1, node.gnnGlobalPool);
    node.gnnModelTrained = false;
}

std::vector<std::pair<juce::String, juce::String>> gnnArchitectureParamsRows (const BuilderGraph::Node& node)
{
    if (! isGnnArchitectureToolNode (node))
        return {};
    return {
        { gnnArchitectureParamLabel (gnnLayerTypeParamIndex), kLayerTypes[juce::jlimit (0, kLayerTypeCount - 1, node.gnnLayerType)] },
        { gnnArchitectureParamLabel (gnnHiddenLayersParamIndex), juce::String (node.gnnHiddenLayers) },
        { gnnArchitectureParamLabel (gnnPoolParamIndex), kPoolModes[juce::jlimit (0, kPoolCount - 1, node.gnnGlobalPool)] },
    };
}

int gnnArchitectureParamRowCount (const BuilderGraph::Node& node)
{
    return isGnnArchitectureToolNode (node) ? gnnArchLastParamIndex + 1 : 0;
}

juce::String gnnArchitectureParamLabel (const int paramIndex)
{
    if (paramIndex == gnnLayerTypeParamIndex)
        return "Graph Layer Type";
    if (paramIndex == gnnHiddenLayersParamIndex)
        return "Hidden Layers";
    if (paramIndex == gnnPoolParamIndex)
        return "Global Pooling";
    return {};
}

bool gnnArchitectureParamIsDropdown (const int paramIndex)
{
    return paramIndex == gnnLayerTypeParamIndex || paramIndex == gnnPoolParamIndex;
}

bool gnnArchitectureParamIsSlider (const int paramIndex) { return paramIndex == gnnHiddenLayersParamIndex; }

float gnnArchitectureSliderNormalised (const BuilderGraph::Node& node, const int paramIndex)
{
    if (paramIndex == gnnHiddenLayersParamIndex)
        return (float) (node.gnnHiddenLayers - 2) / 4.0f;
    return 0.5f;
}

void gnnArchitectureSetSliderFromNormalised (BuilderGraph::Node& node, const int paramIndex, const float t)
{
    if (paramIndex == gnnHiddenLayersParamIndex)
        node.gnnHiddenLayers = 2 + (int) std::lround (juce::jlimit (0.0f, 1.0f, t) * 4.0f);
    node.gnnModelSpecJsonPath.clear();
    node.gnnModelTrained = false;
}

void gnnArchitectureStepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (paramIndex == gnnLayerTypeParamIndex)
        node.gnnLayerType = next ? (node.gnnLayerType + 1) % kLayerTypeCount
                                 : (node.gnnLayerType + kLayerTypeCount - 1) % kLayerTypeCount;
    else if (paramIndex == gnnPoolParamIndex)
        node.gnnGlobalPool = next ? (node.gnnGlobalPool + 1) % kPoolCount
                                  : (node.gnnGlobalPool + kPoolCount - 1) % kPoolCount;
    node.gnnModelSpecJsonPath.clear();
    node.gnnModelTrained = false;
}

BuilderGraph::NotchParamHitResult gnnArchitectureFindParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (! isGnnArchitectureToolNode (node) || node.collapsed)
        return hit;
    for (int i = 0; i <= gnnArchLastParamIndex; ++i)
    {
        if (gnnArchitectureParamIsSlider (i) && BuilderGraph::paramControlBounds (node, i).contains (p))
        {
            hit.paramIndex = i;
            hit.kind = BuilderGraph::NotchParamHitKind::slider;
            return hit;
        }
        if (gnnArchitectureParamIsDropdown (i)
            && BuilderParamUi::tryAssignParamControlHit (hit, node, i, p, true))
            return hit;
    }
    return hit;
}

juce::Point<int> gnnModelOutPortPosition (const BuilderGraph::Node& node, const Recording*)
{
    return { node.position.x + BuilderGraph::cardWidth - 28, node.position.y + BuilderGraph::headerHeight / 2 };
}

void setGnnModelExportArtifacts (BuilderGraph::Node& node, const juce::File& specPath, const juce::File& manifestPath)
{
    if (specPath.existsAsFile())
        node.gnnModelSpecJsonPath = specPath.getFullPathName();
    if (manifestPath.existsAsFile())
        node.mlArtifactPath = manifestPath.getFullPathName();
    node.gnnModelTrained = false;
    node.mlLastSampleCount = 1;
}

// --- GNN Brain monitor ---

bool isGnnBrainMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.toolInstance.filterType.equalsIgnoreCase ("GnnBrainMonitor"))
        return true;
    if (node.builtinId.equalsIgnoreCase ("GNN BRAIN MONITOR"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("GNN") && node.toolInstance.name.containsIgnoreCase ("Brain"))
        return true;
    return pathMatches (node, "gnn-brain-monitor");
}

bool isGnnBrainMonitorMode (const BuilderGraph::Node& node)
{
    return isGnnBrainMonitorToolNode (node)
           || (node.modelInputFromNodeId >= 0 && node.mlGraphInputFromNodeId >= 0);
}

bool acceptsGnnBrainModelInput (const BuilderGraph::Node& node) { return isGnnBrainMonitorToolNode (node); }
bool acceptsGnnBrainGraphInput (const BuilderGraph::Node& node) { return isGnnBrainMonitorToolNode (node); }

void syncGnnBrainMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isGnnBrainMonitorToolNode (node))
        return;
    node.builtinId = "GNN BRAIN MONITOR";
    node.toolInstance.name = "GNN Brain 3D Monitor";
    node.toolInstance.filterType = "GnnBrainMonitor";
    node.gnnVisualizePhase = juce::jlimit (0, kPhaseCount - 1, node.gnnVisualizePhase);
}

int gnnBrainMonitorPlotAreaHeight() { return 300; }

int gnnBrainMonitorParamRowCount (const BuilderGraph::Node& node)
{
    juce::ignoreUnused (node);
    return isGnnBrainMonitorToolNode (node) ? gnnMonLastParamIndex + 1 : 0;
}

int gnnBrainMonitorParamsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < gnnBrainMonitorParamRowCount (node); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

int gnnBrainMonitorBodyPlotHeight (const BuilderGraph::Node& node)
{
    return gnnBrainMonitorParamsPixelHeight (node) + gnnBrainMonitorPlotAreaHeight();
}

std::vector<std::pair<juce::String, juce::String>> gnnBrainMonitorParamsRows (const BuilderGraph::Node& node)
{
    return {
        { gnnBrainMonitorParamLabel (gnnMonPhaseParamIndex), kVisualPhases[juce::jlimit (0, kPhaseCount - 1, node.gnnVisualizePhase)] },
        { gnnBrainMonitorParamLabel (gnnMonPulseParamIndex), node.gnnPulseAnimation ? "Play" : "Pause" },
        { "MODEL", node.modelInputFromNodeId >= 0 ? "Linked" : "-" },
        { "GRAPH", node.mlGraphInputFromNodeId >= 0 ? "Linked" : "-" },
    };
}

juce::String gnnBrainMonitorParamLabel (const int paramIndex)
{
    if (paramIndex == gnnMonPhaseParamIndex)
        return "Visualize Phase";
    if (paramIndex == gnnMonPulseParamIndex)
        return "Pulse Animation";
    return {};
}

bool gnnBrainMonitorParamIsDropdown (const int paramIndex) { return paramIndex == gnnMonPhaseParamIndex; }
bool gnnBrainMonitorParamIsToggle (const int paramIndex) { return paramIndex == gnnMonPulseParamIndex; }

juce::Rectangle<int> gnnBrainMonitorToggleBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    if (! gnnBrainMonitorParamIsToggle (paramIndex))
        return {};
    return BuilderGraph::paramControlBounds (node, paramIndex);
}

BuilderGraph::NotchParamHitResult gnnBrainMonitorFindParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (! isGnnBrainMonitorToolNode (node) || node.collapsed)
        return hit;
    for (int i = 0; i <= gnnMonLastParamIndex; ++i)
    {
        if (i == gnnMonModelLinkParamIndex || i == gnnMonGraphLinkParamIndex)
        {
            if (BuilderParamUi::tryAssignParamControlHit (hit, node, i, p, false))
                return hit;
            continue;
        }
        if (gnnBrainMonitorParamIsToggle (i) && gnnBrainMonitorToggleBounds (node, i).contains (p))
        {
            hit.paramIndex = i;
            hit.kind = BuilderGraph::NotchParamHitKind::toggle;
            return hit;
        }
        if (gnnBrainMonitorParamIsDropdown (i)
            && BuilderParamUi::tryAssignParamControlHit (hit, node, i, p, true))
            return hit;
    }
    return hit;
}

void gnnBrainMonitorStepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (paramIndex == gnnMonPhaseParamIndex)
        node.gnnVisualizePhase = next ? (node.gnnVisualizePhase + 1) % kPhaseCount
                                      : (node.gnnVisualizePhase + kPhaseCount - 1) % kPhaseCount;
    else if (paramIndex == gnnMonPulseParamIndex)
        node.gnnPulseAnimation = ! node.gnnPulseAnimation;
    node.gnnBrainMonitorJsonPath.clear();
    node.gnnBrainMonitorPngPath.clear();
}

juce::Point<int> gnnBrainModelInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    const auto band = BuilderGraphMlPorts::computeBand (node, 2, 0, recording);
    return BuilderGraphMlPorts::leftPortAtRow (node, 0, band);
}

void setGnnBrainMonitorArtifacts (BuilderGraph::Node& node, const juce::File& jsonPath, const juce::File& pngPath)
{
    node.gnnBrainMonitorJsonPath = jsonPath.getFullPathName();
    node.gnnBrainMonitorPngPath = pngPath.getFullPathName();
}

bool isGnnPipelineNode (const BuilderGraph::Node& node)
{
    return isGraphAdjacencyBuilderToolNode (node) || isGnnArchitectureToolNode (node);
}

bool isGnnRunnableStepNode (const BuilderGraph::Node& node)
{
    return isGraphAdjacencyBuilderToolNode (node);
}
} // namespace BuilderGraphGnn
