#include "BuilderGraphTSCeption.h"
#include "BuilderParamUi.h"

namespace BuilderGraphTSCeption
{
namespace
{
constexpr int kTempFiltersMin = 4;
constexpr int kTempFiltersMax = 40;
constexpr int kAsymKernelsMin = 1;
constexpr int kAsymKernelsMax = 12;
constexpr int kGlobalKernelsMin = 1;
constexpr int kGlobalKernelsMax = 12;
} // namespace

bool isTSCeptionToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("TSCEPTION")
        || node.builtinId.equalsIgnoreCase ("TSCEPTION ARCHITECTURE"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("DlTSCeptionArchitecture"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("TSCeption")
        && ! node.toolInstance.name.containsIgnoreCase ("Fit")
        && ! node.toolInstance.name.containsIgnoreCase ("Predict"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("tsception-architecture");
}

bool emitsUntrainedModel (const BuilderGraph::Node& node)
{
    return isTSCeptionToolNode (node) && ! node.tscModelTrained;
}

void syncNodeState (BuilderGraph::Node& node)
{
    if (! isTSCeptionToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "TSCEPTION";
    node.toolInstance.name = "TSCeption";
    node.toolInstance.filterType = "DlTSCeptionArchitecture";
    node.toolInstance.order = 0;
    node.tscTemporalFilters = juce::jlimit (kTempFiltersMin, kTempFiltersMax,
                                             node.tscTemporalFilters > 0 ? node.tscTemporalFilters : 15);
    node.tscAsymKernels = juce::jlimit (kAsymKernelsMin, kAsymKernelsMax,
                                         node.tscAsymKernels > 0 ? node.tscAsymKernels : 4);
    node.tscGlobalKernels = juce::jlimit (kGlobalKernelsMin, kGlobalKernelsMax,
                                           node.tscGlobalKernels > 0 ? node.tscGlobalKernels : 4);
    node.tscDropout = juce::jlimit (0.0f, 0.9f, node.tscDropout);
    node.tscModelTrained = false;
}

int temporalFilters (const BuilderGraph::Node& node) { return juce::jlimit (kTempFiltersMin, kTempFiltersMax, node.tscTemporalFilters); }
int asymKernels (const BuilderGraph::Node& node) { return juce::jlimit (kAsymKernelsMin, kAsymKernelsMax, node.tscAsymKernels); }
int globalKernels (const BuilderGraph::Node& node) { return juce::jlimit (kGlobalKernelsMin, kGlobalKernelsMax, node.tscGlobalKernels); }
float dropout (const BuilderGraph::Node& node) { return juce::jlimit (0.0f, 0.9f, node.tscDropout); }

void setTemporalFilters (BuilderGraph::Node& node, int v) { node.tscTemporalFilters = juce::jlimit (kTempFiltersMin, kTempFiltersMax, v); }
void setAsymKernels (BuilderGraph::Node& node, int v) { node.tscAsymKernels = juce::jlimit (kAsymKernelsMin, kAsymKernelsMax, v); }
void setGlobalKernels (BuilderGraph::Node& node, int v) { node.tscGlobalKernels = juce::jlimit (kGlobalKernelsMin, kGlobalKernelsMax, v); }
void setDropout (BuilderGraph::Node& node, float v) { node.tscDropout = juce::jlimit (0.0f, 0.9f, v); }

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isTSCeptionToolNode (node))
        return {};
    return {
        { paramLabel (paramTemporalFilters), juce::String (temporalFilters (node)) },
        { paramLabel (paramAsymKernels), juce::String (asymKernels (node)) },
        { paramLabel (paramGlobalKernels), juce::String (globalKernels (node)) },
        { paramLabel (paramDropout), juce::String (dropout (node), 2) },
    };
}

int paramRowCount (const BuilderGraph::Node& node) { return isTSCeptionToolNode (node) ? lastParamIndex + 1 : 0; }

juce::String paramLabel (const int paramIndex)
{
    switch (paramIndex)
    {
        case paramTemporalFilters: return "Temporal Filters";
        case paramAsymKernels:     return "Asym Kernels";
        case paramGlobalKernels:   return "Global Kernels";
        case paramDropout:         return "Dropout";
        default: return {};
    }
}

bool paramIsSlider (const int) { return true; }

juce::Rectangle<int> sliderBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    if (! paramIsSlider (paramIndex)) return {};
    return BuilderGraph::paramControlBounds (node, paramIndex).reduced (2, 5);
}

float sliderNormalised (const BuilderGraph::Node& node, const int paramIndex)
{
    if (paramIndex == paramTemporalFilters) return (float) (temporalFilters (node) - kTempFiltersMin) / (float) (kTempFiltersMax - kTempFiltersMin);
    if (paramIndex == paramAsymKernels) return (float) (asymKernels (node) - kAsymKernelsMin) / (float) (kAsymKernelsMax - kAsymKernelsMin);
    if (paramIndex == paramGlobalKernels) return (float) (globalKernels (node) - kGlobalKernelsMin) / (float) (kGlobalKernelsMax - kGlobalKernelsMin);
    if (paramIndex == paramDropout) return dropout (node) / 0.9f;
    return 0.5f;
}

void setSliderFromNormalised (BuilderGraph::Node& node, const int paramIndex, const float t)
{
    const float u = juce::jlimit (0.0f, 1.0f, t);
    if (paramIndex == paramTemporalFilters) setTemporalFilters (node, kTempFiltersMin + (int) std::lround (u * (float) (kTempFiltersMax - kTempFiltersMin)));
    else if (paramIndex == paramAsymKernels) setAsymKernels (node, kAsymKernelsMin + (int) std::lround (u * (float) (kAsymKernelsMax - kAsymKernelsMin)));
    else if (paramIndex == paramGlobalKernels) setGlobalKernels (node, kGlobalKernelsMin + (int) std::lround (u * (float) (kGlobalKernelsMax - kGlobalKernelsMin)));
    else if (paramIndex == paramDropout) setDropout (node, u * 0.9f);
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult r;
    if (! isTSCeptionToolNode (node)) return r;
    for (int i = 0; i <= lastParamIndex; ++i)
    {
        if (sliderBounds (node, i).contains (p))
        { r.paramIndex = i; r.kind = BuilderGraph::NotchParamHitKind::slider; return r; }
    }
    return r;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool) { juce::ignoreUnused (node, paramIndex); }

juce::Point<int> modelOutPortPosition (const BuilderGraph::Node& node, const Recording*)
{
    return { node.position.x + BuilderGraph::cardWidth - 28, node.position.y + BuilderGraph::headerHeight / 2 };
}
} // namespace BuilderGraphTSCeption
