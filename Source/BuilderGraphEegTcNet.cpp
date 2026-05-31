#include "BuilderGraphEegTcNet.h"
#include "BuilderParamUi.h"

namespace BuilderGraphEegTcNet
{
namespace
{
constexpr int kF1Min = 4;
constexpr int kF1Max = 32;
constexpr int kTcnKernelMin = 2;
constexpr int kTcnKernelMax = 16;
constexpr int kTcnBlocksMin = 1;
constexpr int kTcnBlocksMax = 8;
constexpr int kDilationOptions = 2; // 0=x2, 1=x3
} // namespace

bool isEegTcNetToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("EEGTCNET")
        || node.builtinId.equalsIgnoreCase ("EEG-TCNET ARCHITECTURE"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("DlEegTcNetArchitecture"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("EEG-TCNet")
        && ! node.toolInstance.name.containsIgnoreCase ("Fit")
        && ! node.toolInstance.name.containsIgnoreCase ("Predict"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("eeg-tcnet-architecture");
}

bool emitsUntrainedModel (const BuilderGraph::Node& node)
{
    return isEegTcNetToolNode (node) && ! node.eegTcNetModelTrained;
}

void syncNodeState (BuilderGraph::Node& node)
{
    if (! isEegTcNetToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "EEGTCNET";
    node.toolInstance.name = "EEG-TCNet";
    node.toolInstance.filterType = "DlEegTcNetArchitecture";
    node.toolInstance.order = 0;
    node.tcnF1 = juce::jlimit (kF1Min, kF1Max, node.tcnF1 > 0 ? node.tcnF1 : 8);
    node.tcnKernelSize = juce::jlimit (kTcnKernelMin, kTcnKernelMax, node.tcnKernelSize > 0 ? node.tcnKernelSize : 4);
    node.tcnNumBlocks = juce::jlimit (kTcnBlocksMin, kTcnBlocksMax, node.tcnNumBlocks > 0 ? node.tcnNumBlocks : 2);
    node.tcnDilationMultIndex = juce::jlimit (0, kDilationOptions - 1, node.tcnDilationMultIndex);
    node.tcnDropout = juce::jlimit (0.0f, 0.9f, node.tcnDropout);
    node.eegTcNetModelTrained = false;
}

int spatialFilters (const BuilderGraph::Node& node) { return juce::jlimit (kF1Min, kF1Max, node.tcnF1); }
int tcnKernel (const BuilderGraph::Node& node) { return juce::jlimit (kTcnKernelMin, kTcnKernelMax, node.tcnKernelSize); }
int tcnBlocks (const BuilderGraph::Node& node) { return juce::jlimit (kTcnBlocksMin, kTcnBlocksMax, node.tcnNumBlocks); }
int dilationMultIndex (const BuilderGraph::Node& node) { return juce::jlimit (0, kDilationOptions - 1, node.tcnDilationMultIndex); }
int dilationMultValue (const BuilderGraph::Node& node) { return dilationMultIndex (node) == 0 ? 2 : 3; }
bool causal (const BuilderGraph::Node& node) { return node.tcnCausal; }
float dropout (const BuilderGraph::Node& node) { return juce::jlimit (0.0f, 0.9f, node.tcnDropout); }

void setSpatialFilters (BuilderGraph::Node& node, int v) { node.tcnF1 = juce::jlimit (kF1Min, kF1Max, v); }
void setTcnKernel (BuilderGraph::Node& node, int v) { node.tcnKernelSize = juce::jlimit (kTcnKernelMin, kTcnKernelMax, v); }
void setTcnBlocks (BuilderGraph::Node& node, int v) { node.tcnNumBlocks = juce::jlimit (kTcnBlocksMin, kTcnBlocksMax, v); }
void setDilationMultIndex (BuilderGraph::Node& node, int v) { node.tcnDilationMultIndex = juce::jlimit (0, kDilationOptions - 1, v); }
void setCausal (BuilderGraph::Node& node, bool v) { node.tcnCausal = v; }
void setDropout (BuilderGraph::Node& node, float v) { node.tcnDropout = juce::jlimit (0.0f, 0.9f, v); }

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isEegTcNetToolNode (node))
        return {};
    static const juce::String dilLabels[] = { "x2", "x3" };
    return {
        { paramLabel (paramSpatialFilters), juce::String (spatialFilters (node)) },
        { paramLabel (paramTcnKernel), juce::String (tcnKernel (node)) },
        { paramLabel (paramTcnBlocks), juce::String (tcnBlocks (node)) },
        { paramLabel (paramDilationMult), dilLabels[dilationMultIndex (node)] },
        { paramLabel (paramCausal), causal (node) ? "On" : "Off" },
        { paramLabel (paramDropout), juce::String (dropout (node), 2) },
    };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    return isEegTcNetToolNode (node) ? lastParamIndex + 1 : 0;
}

juce::String paramLabel (const int paramIndex)
{
    switch (paramIndex)
    {
        case paramSpatialFilters: return "Spatial Filters (F1)";
        case paramTcnKernel:      return "TCN Kernel";
        case paramTcnBlocks:      return "TCN Blocks";
        case paramDilationMult:   return "Dilation";
        case paramCausal:         return "Causal";
        case paramDropout:        return "Dropout";
        default: return {};
    }
}

bool paramIsSlider (const int paramIndex)
{
    return paramIndex == paramSpatialFilters
        || paramIndex == paramTcnKernel
        || paramIndex == paramTcnBlocks
        || paramIndex == paramDropout;
}

bool paramIsDropdown (const int paramIndex)
{
    return paramIndex == paramDilationMult;
}

bool paramIsToggle (const int paramIndex)
{
    return paramIndex == paramCausal;
}

juce::Rectangle<int> sliderBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    if (! paramIsSlider (paramIndex))
        return {};
    return BuilderGraph::paramControlBounds (node, paramIndex).reduced (2, 5);
}

float sliderNormalised (const BuilderGraph::Node& node, const int paramIndex)
{
    if (paramIndex == paramSpatialFilters)
        return (float) (spatialFilters (node) - kF1Min) / (float) (kF1Max - kF1Min);
    if (paramIndex == paramTcnKernel)
        return (float) (tcnKernel (node) - kTcnKernelMin) / (float) (kTcnKernelMax - kTcnKernelMin);
    if (paramIndex == paramTcnBlocks)
        return (float) (tcnBlocks (node) - kTcnBlocksMin) / (float) (kTcnBlocksMax - kTcnBlocksMin);
    if (paramIndex == paramDropout)
        return dropout (node) / 0.9f;
    return 0.5f;
}

void setSliderFromNormalised (BuilderGraph::Node& node, const int paramIndex, const float t)
{
    const float u = juce::jlimit (0.0f, 1.0f, t);
    if (paramIndex == paramSpatialFilters)
        setSpatialFilters (node, kF1Min + (int) std::lround (u * (float) (kF1Max - kF1Min)));
    else if (paramIndex == paramTcnKernel)
        setTcnKernel (node, kTcnKernelMin + (int) std::lround (u * (float) (kTcnKernelMax - kTcnKernelMin)));
    else if (paramIndex == paramTcnBlocks)
        setTcnBlocks (node, kTcnBlocksMin + (int) std::lround (u * (float) (kTcnBlocksMax - kTcnBlocksMin)));
    else if (paramIndex == paramDropout)
        setDropout (node, u * 0.9f);
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult r;
    if (! isEegTcNetToolNode (node))
        return r;
    for (int i = 0; i <= lastParamIndex; ++i)
    {
        if (paramIsSlider (i) && sliderBounds (node, i).contains (p))
        {
            r.paramIndex = i;
            r.kind = BuilderGraph::NotchParamHitKind::slider;
            return r;
        }
        if (paramIsToggle (i) && BuilderGraph::paramControlBounds (node, i).contains (p))
        {
            r.paramIndex = i;
            r.kind = BuilderGraph::NotchParamHitKind::toggle;
            return r;
        }
        if (paramIsDropdown (i)
            && BuilderParamUi::tryAssignParamControlHit (r, node, i, p, true))
            return r;
    }
    return r;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (paramIndex == paramDilationMult)
    {
        int idx = dilationMultIndex (node) + (next ? 1 : -1);
        if (idx >= kDilationOptions) idx = 0;
        if (idx < 0) idx = kDilationOptions - 1;
        setDilationMultIndex (node, idx);
    }
    else if (paramIndex == paramCausal)
    {
        setCausal (node, ! causal (node));
    }
}

juce::Point<int> modelOutPortPosition (const BuilderGraph::Node& node, const Recording*)
{
    return { node.position.x + BuilderGraph::cardWidth - 28, node.position.y + BuilderGraph::headerHeight / 2 };
}
} // namespace BuilderGraphEegTcNet
