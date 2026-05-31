#include "BuilderGraphShallowConvNet.h"
#include "BuilderParamUi.h"

namespace BuilderGraphShallowConvNet
{
namespace
{
constexpr int kTemporalKernelMin = 10;
constexpr int kTemporalKernelMax = 100;
constexpr int kNFiltersMin = 8;
constexpr int kNFiltersMax = 80;
constexpr int kPoolWindowMin = 25;
constexpr int kPoolWindowMax = 150;
} // namespace

bool isShallowConvNetToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("SHALLOWCONVNET")
        || node.builtinId.equalsIgnoreCase ("SHALLOWCONVNET ARCHITECTURE"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("DlShallowConvNetArchitecture"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("ShallowConvNet")
        && ! node.toolInstance.name.containsIgnoreCase ("Fit")
        && ! node.toolInstance.name.containsIgnoreCase ("Predict"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("shallowconvnet-architecture");
}

bool emitsUntrainedModel (const BuilderGraph::Node& node)
{
    return isShallowConvNetToolNode (node) && ! node.shallowConvNetModelTrained;
}

void syncNodeState (BuilderGraph::Node& node)
{
    if (! isShallowConvNetToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "SHALLOWCONVNET";
    node.toolInstance.name = "ShallowConvNet";
    node.toolInstance.filterType = "DlShallowConvNetArchitecture";
    node.toolInstance.order = 0;
    node.scnTemporalKernel = juce::jlimit (kTemporalKernelMin, kTemporalKernelMax,
                                            node.scnTemporalKernel > 0 ? node.scnTemporalKernel : 25);
    node.scnNFilters = juce::jlimit (kNFiltersMin, kNFiltersMax,
                                      node.scnNFilters > 0 ? node.scnNFilters : 40);
    node.scnPoolWindow = juce::jlimit (kPoolWindowMin, kPoolWindowMax,
                                        node.scnPoolWindow > 0 ? node.scnPoolWindow : 75);
    node.scnDropout = juce::jlimit (0.0f, 0.9f, node.scnDropout);
    node.shallowConvNetModelTrained = false;
}

int temporalKernel (const BuilderGraph::Node& node) { return juce::jlimit (kTemporalKernelMin, kTemporalKernelMax, node.scnTemporalKernel); }
int nFilters (const BuilderGraph::Node& node) { return juce::jlimit (kNFiltersMin, kNFiltersMax, node.scnNFilters); }
int poolWindow (const BuilderGraph::Node& node) { return juce::jlimit (kPoolWindowMin, kPoolWindowMax, node.scnPoolWindow); }
float dropout (const BuilderGraph::Node& node) { return juce::jlimit (0.0f, 0.9f, node.scnDropout); }

void setTemporalKernel (BuilderGraph::Node& node, int v) { node.scnTemporalKernel = juce::jlimit (kTemporalKernelMin, kTemporalKernelMax, v); }
void setNFilters (BuilderGraph::Node& node, int v) { node.scnNFilters = juce::jlimit (kNFiltersMin, kNFiltersMax, v); }
void setPoolWindow (BuilderGraph::Node& node, int v) { node.scnPoolWindow = juce::jlimit (kPoolWindowMin, kPoolWindowMax, v); }
void setDropout (BuilderGraph::Node& node, float v) { node.scnDropout = juce::jlimit (0.0f, 0.9f, v); }

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isShallowConvNetToolNode (node))
        return {};
    return {
        { paramLabel (paramTemporalKernel), juce::String (temporalKernel (node)) },
        { paramLabel (paramNFilters), juce::String (nFilters (node)) },
        { paramLabel (paramPoolWindow), juce::String (poolWindow (node)) },
        { paramLabel (paramDropout), juce::String (dropout (node), 2) },
    };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    return isShallowConvNetToolNode (node) ? lastParamIndex + 1 : 0;
}

juce::String paramLabel (const int paramIndex)
{
    switch (paramIndex)
    {
        case paramTemporalKernel: return "Temporal Kernel";
        case paramNFilters:       return "Filters";
        case paramPoolWindow:     return "Pool Window";
        case paramDropout:        return "Dropout";
        default: return {};
    }
}

bool paramIsSlider (const int) { return true; }

int statusBannerHeight (const BuilderGraph::Node& node) { return hasStatusBanner (node) ? 22 : 0; }
bool hasStatusBanner (const BuilderGraph::Node& node) { return isShallowConvNetToolNode (node) && node.mlLastSampleCount >= 0; }
juce::String statusBannerText (const BuilderGraph::Node& node)
{
    if (node.mlLastSampleCount >= 0)
        return "Spec ready";
    return {};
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
void setRunStatus (BuilderGraph::Node& node, const juce::String& message)
{
    if (! isShallowConvNetToolNode (node))
        return;
    node.mlLastSampleCount = 1;
    node.mlLastFeatureCount = -1;
    juce::ignoreUnused (message);
}
void setRunError (BuilderGraph::Node& node, const juce::String& error)
{
    if (! isShallowConvNetToolNode (node))
        return;
    node.mlLastSampleCount = -2;
    juce::ignoreUnused (error);
}
void setModelExportArtifacts (BuilderGraph::Node& node, const juce::File& specPath, const juce::File& manifestPath)
{
    if (specPath.existsAsFile())
        node.shallowConvNetModelSpecJsonPath = specPath.getFullPathName();
    if (manifestPath.existsAsFile())
        node.mlArtifactPath = manifestPath.getFullPathName();
    node.shallowConvNetModelTrained = false;
}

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
    if (paramIndex == paramNFilters)
        return (float) (nFilters (node) - kNFiltersMin) / (float) (kNFiltersMax - kNFiltersMin);
    if (paramIndex == paramPoolWindow)
        return (float) (poolWindow (node) - kPoolWindowMin) / (float) (kPoolWindowMax - kPoolWindowMin);
    if (paramIndex == paramDropout)
        return dropout (node) / 0.9f;
    return 0.5f;
}

void setSliderFromNormalised (BuilderGraph::Node& node, const int paramIndex, const float t)
{
    const float u = juce::jlimit (0.0f, 1.0f, t);
    if (paramIndex == paramTemporalKernel)
        setTemporalKernel (node, kTemporalKernelMin + (int) std::lround (u * (float) (kTemporalKernelMax - kTemporalKernelMin)));
    else if (paramIndex == paramNFilters)
        setNFilters (node, kNFiltersMin + (int) std::lround (u * (float) (kNFiltersMax - kNFiltersMin)));
    else if (paramIndex == paramPoolWindow)
        setPoolWindow (node, kPoolWindowMin + (int) std::lround (u * (float) (kPoolWindowMax - kPoolWindowMin)));
    else if (paramIndex == paramDropout)
        setDropout (node, u * 0.9f);
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult r;
    if (! isShallowConvNetToolNode (node))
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
} // namespace BuilderGraphShallowConvNet
