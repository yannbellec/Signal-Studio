#include "BuilderGraphEegConformer.h"
#include "BuilderParamUi.h"

namespace BuilderGraphEegConformer
{
namespace
{
constexpr int kTemporalKernelMin = 5;
constexpr int kTemporalKernelMax = 65;
constexpr int kFiltersMin = 8;
constexpr int kFiltersMax = 80;
constexpr int kEmbedDimMin = 8;
constexpr int kEmbedDimMax = 128;
constexpr int kHeadsMin = 1;
constexpr int kHeadsMax = 16;
constexpr int kLayersMin = 1;
constexpr int kLayersMax = 12;
constexpr int kPoolKernelMin = 4;
constexpr int kPoolKernelMax = 150;
constexpr int kPoolStrideMin = 1;
constexpr int kPoolStrideMax = 75;
} // namespace

bool isEegConformerToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("EEGCONFORMER")
        || node.builtinId.equalsIgnoreCase ("EEG-CONFORMER ARCHITECTURE"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("DlEegConformerArchitecture"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("EEG-Conformer")
        && ! node.toolInstance.name.containsIgnoreCase ("Fit")
        && ! node.toolInstance.name.containsIgnoreCase ("Predict"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("eeg-conformer-architecture");
}

bool emitsUntrainedModel (const BuilderGraph::Node& node)
{
    return isEegConformerToolNode (node) && ! node.eegConformerModelTrained;
}

void syncNodeState (BuilderGraph::Node& node)
{
    if (! isEegConformerToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "EEGCONFORMER";
    node.toolInstance.name = "EEG-Conformer";
    node.toolInstance.filterType = "DlEegConformerArchitecture";
    node.toolInstance.order = 0;
    node.cfmTemporalKernel = juce::jlimit (kTemporalKernelMin, kTemporalKernelMax,
                                            node.cfmTemporalKernel > 0 ? node.cfmTemporalKernel : 25);
    node.cfmSpatialFilters = juce::jlimit (kFiltersMin, kFiltersMax,
                                            node.cfmSpatialFilters > 0 ? node.cfmSpatialFilters : 40);
    node.cfmEmbedDim = juce::jlimit (kEmbedDimMin, kEmbedDimMax,
                                      node.cfmEmbedDim > 0 ? node.cfmEmbedDim : 40);
    node.cfmHeads = juce::jlimit (kHeadsMin, kHeadsMax, node.cfmHeads > 0 ? node.cfmHeads : 10);
    node.cfmLayers = juce::jlimit (kLayersMin, kLayersMax, node.cfmLayers > 0 ? node.cfmLayers : 6);
    node.cfmPoolKernel = juce::jlimit (kPoolKernelMin, kPoolKernelMax, node.cfmPoolKernel > 0 ? node.cfmPoolKernel : 75);
    node.cfmPoolStride = juce::jlimit (kPoolStrideMin, kPoolStrideMax, node.cfmPoolStride > 0 ? node.cfmPoolStride : 15);
    node.cfmDropout = juce::jlimit (0.0f, 0.9f, node.cfmDropout);
    node.eegConformerModelTrained = false;
}

int temporalKernel (const BuilderGraph::Node& node) { return juce::jlimit (kTemporalKernelMin, kTemporalKernelMax, node.cfmTemporalKernel); }
int spatialFilters (const BuilderGraph::Node& node) { return juce::jlimit (kFiltersMin, kFiltersMax, node.cfmSpatialFilters); }
int embedDim (const BuilderGraph::Node& node) { return juce::jlimit (kEmbedDimMin, kEmbedDimMax, node.cfmEmbedDim); }
int heads (const BuilderGraph::Node& node) { return juce::jlimit (kHeadsMin, kHeadsMax, node.cfmHeads); }
int layers (const BuilderGraph::Node& node) { return juce::jlimit (kLayersMin, kLayersMax, node.cfmLayers); }
int poolKernel (const BuilderGraph::Node& node) { return juce::jlimit (kPoolKernelMin, kPoolKernelMax, node.cfmPoolKernel); }
int poolStride (const BuilderGraph::Node& node) { return juce::jlimit (kPoolStrideMin, kPoolStrideMax, node.cfmPoolStride); }
float dropout (const BuilderGraph::Node& node) { return juce::jlimit (0.0f, 0.9f, node.cfmDropout); }

void setTemporalKernel (BuilderGraph::Node& node, int v) { node.cfmTemporalKernel = juce::jlimit (kTemporalKernelMin, kTemporalKernelMax, v); }
void setSpatialFilters (BuilderGraph::Node& node, int v) { node.cfmSpatialFilters = juce::jlimit (kFiltersMin, kFiltersMax, v); }
void setEmbedDim (BuilderGraph::Node& node, int v) { node.cfmEmbedDim = juce::jlimit (kEmbedDimMin, kEmbedDimMax, v); }
void setHeads (BuilderGraph::Node& node, int v) { node.cfmHeads = juce::jlimit (kHeadsMin, kHeadsMax, v); }
void setLayers (BuilderGraph::Node& node, int v) { node.cfmLayers = juce::jlimit (kLayersMin, kLayersMax, v); }
void setPoolKernel (BuilderGraph::Node& node, int v) { node.cfmPoolKernel = juce::jlimit (kPoolKernelMin, kPoolKernelMax, v); }
void setPoolStride (BuilderGraph::Node& node, int v) { node.cfmPoolStride = juce::jlimit (kPoolStrideMin, kPoolStrideMax, v); }
void setDropout (BuilderGraph::Node& node, float v) { node.cfmDropout = juce::jlimit (0.0f, 0.9f, v); }

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isEegConformerToolNode (node))
        return {};
    return {
        { paramLabel (paramTemporalKernel), juce::String (temporalKernel (node)) },
        { paramLabel (paramSpatialFilters), juce::String (spatialFilters (node)) },
        { paramLabel (paramEmbedDim), juce::String (embedDim (node)) },
        { paramLabel (paramHeads), juce::String (heads (node)) },
        { paramLabel (paramLayers), juce::String (layers (node)) },
        { paramLabel (paramPoolKernel), juce::String (poolKernel (node)) },
        { paramLabel (paramPoolStride), juce::String (poolStride (node)) },
        { paramLabel (paramDropout), juce::String (dropout (node), 2) },
    };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    return isEegConformerToolNode (node) ? lastParamIndex + 1 : 0;
}

juce::String paramLabel (const int paramIndex)
{
    switch (paramIndex)
    {
        case paramTemporalKernel: return "Temporal Kernel";
        case paramSpatialFilters: return "Spatial Filters";
        case paramEmbedDim:       return "Embed Dim";
        case paramHeads:          return "Heads";
        case paramLayers:         return "Layers";
        case paramPoolKernel:     return "Pool Kernel";
        case paramPoolStride:     return "Pool Stride";
        case paramDropout:        return "Dropout";
        default: return {};
    }
}

bool paramIsSlider (const int) { return true; }

juce::Rectangle<int> sliderBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    if (! paramIsSlider (paramIndex))
        return {};
    return BuilderGraph::paramControlBounds (node, paramIndex).reduced (2, 5);
}

float sliderNormalised (const BuilderGraph::Node& node, const int paramIndex)
{
    if (paramIndex == paramTemporalKernel)
        return (float) (temporalKernel (node) - kTemporalKernelMin) / (float) (kTemporalKernelMax - kTemporalKernelMin);
    if (paramIndex == paramSpatialFilters)
        return (float) (spatialFilters (node) - kFiltersMin) / (float) (kFiltersMax - kFiltersMin);
    if (paramIndex == paramEmbedDim)
        return (float) (embedDim (node) - kEmbedDimMin) / (float) (kEmbedDimMax - kEmbedDimMin);
    if (paramIndex == paramHeads)
        return (float) (heads (node) - kHeadsMin) / (float) (kHeadsMax - kHeadsMin);
    if (paramIndex == paramLayers)
        return (float) (layers (node) - kLayersMin) / (float) (kLayersMax - kLayersMin);
    if (paramIndex == paramPoolKernel)
        return (float) (poolKernel (node) - kPoolKernelMin) / (float) (kPoolKernelMax - kPoolKernelMin);
    if (paramIndex == paramPoolStride)
        return (float) (poolStride (node) - kPoolStrideMin) / (float) (kPoolStrideMax - kPoolStrideMin);
    if (paramIndex == paramDropout)
        return dropout (node) / 0.9f;
    return 0.5f;
}

void setSliderFromNormalised (BuilderGraph::Node& node, const int paramIndex, const float t)
{
    const float u = juce::jlimit (0.0f, 1.0f, t);
    if (paramIndex == paramTemporalKernel)
        setTemporalKernel (node, kTemporalKernelMin + (int) std::lround (u * (float) (kTemporalKernelMax - kTemporalKernelMin)));
    else if (paramIndex == paramSpatialFilters)
        setSpatialFilters (node, kFiltersMin + (int) std::lround (u * (float) (kFiltersMax - kFiltersMin)));
    else if (paramIndex == paramEmbedDim)
        setEmbedDim (node, kEmbedDimMin + (int) std::lround (u * (float) (kEmbedDimMax - kEmbedDimMin)));
    else if (paramIndex == paramHeads)
        setHeads (node, kHeadsMin + (int) std::lround (u * (float) (kHeadsMax - kHeadsMin)));
    else if (paramIndex == paramLayers)
        setLayers (node, kLayersMin + (int) std::lround (u * (float) (kLayersMax - kLayersMin)));
    else if (paramIndex == paramPoolKernel)
        setPoolKernel (node, kPoolKernelMin + (int) std::lround (u * (float) (kPoolKernelMax - kPoolKernelMin)));
    else if (paramIndex == paramPoolStride)
        setPoolStride (node, kPoolStrideMin + (int) std::lround (u * (float) (kPoolStrideMax - kPoolStrideMin)));
    else if (paramIndex == paramDropout)
        setDropout (node, u * 0.9f);
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult r;
    if (! isEegConformerToolNode (node))
        return r;
    for (int i = 0; i <= lastParamIndex; ++i)
    {
        if (sliderBounds (node, i).contains (p))
        {
            r.paramIndex = i;
            r.kind = BuilderGraph::NotchParamHitKind::slider;
            return r;
        }
    }
    return r;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool)
{
    juce::ignoreUnused (node, paramIndex);
}

juce::Point<int> modelOutPortPosition (const BuilderGraph::Node& node, const Recording*)
{
    return { node.position.x + BuilderGraph::cardWidth - 28, node.position.y + BuilderGraph::headerHeight / 2 };
}
} // namespace BuilderGraphEegConformer
