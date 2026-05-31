#include "BuilderGraphDeepConvNet.h"
#include "BuilderParamUi.h"

namespace BuilderGraphDeepConvNet
{
namespace
{
constexpr int kTemporalKernelMin = 5;
constexpr int kTemporalKernelMax = 100;
constexpr int kFirstFiltersMin = 8;
constexpr int kFirstFiltersMax = 64;
constexpr int kDeepBlocksMin = 1;
constexpr int kDeepBlocksMax = 6;

const char* kActivations[] = { "ELU", "ReLU", "LeakyReLU" };
constexpr int kNumActivations = 3;
const char* kPoolings[] = { "Max Pooling", "Average Pooling" };
constexpr int kNumPoolings = 2;
} // namespace

bool isDeepConvNetToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("DEEPCONVNET")
        || node.builtinId.equalsIgnoreCase ("DEEPCONVNET ARCHITECTURE"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("DlDeepConvNetArchitecture"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("DeepConvNet")
        && ! node.toolInstance.name.containsIgnoreCase ("Fit")
        && ! node.toolInstance.name.containsIgnoreCase ("Predict"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("deepconvnet-architecture");
}

bool emitsUntrainedModel (const BuilderGraph::Node& node)
{
    return isDeepConvNetToolNode (node) && ! node.deepConvNetModelTrained;
}

void syncNodeState (BuilderGraph::Node& node)
{
    if (! isDeepConvNetToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "DEEPCONVNET";
    node.toolInstance.name = "DeepConvNet";
    node.toolInstance.filterType = "DlDeepConvNetArchitecture";
    node.toolInstance.order = 0;
    node.dcnTemporalKernel = juce::jlimit (kTemporalKernelMin, kTemporalKernelMax,
                                            node.dcnTemporalKernel > 0 ? node.dcnTemporalKernel : 10);
    node.dcnFirstFilters = juce::jlimit (kFirstFiltersMin, kFirstFiltersMax,
                                          node.dcnFirstFilters > 0 ? node.dcnFirstFilters : 25);
    node.dcnDeepBlocks = juce::jlimit (kDeepBlocksMin, kDeepBlocksMax,
                                        node.dcnDeepBlocks > 0 ? node.dcnDeepBlocks : 3);
    node.dcnActivationIndex = juce::jlimit (0, kNumActivations - 1, node.dcnActivationIndex);
    node.dcnPoolingIndex = juce::jlimit (0, kNumPoolings - 1, node.dcnPoolingIndex);
    node.dcnDropout = juce::jlimit (0.0f, 0.9f, node.dcnDropout);
    node.deepConvNetModelTrained = false;
}

int temporalKernel (const BuilderGraph::Node& node) { return juce::jlimit (kTemporalKernelMin, kTemporalKernelMax, node.dcnTemporalKernel); }
int firstFilters (const BuilderGraph::Node& node) { return juce::jlimit (kFirstFiltersMin, kFirstFiltersMax, node.dcnFirstFilters); }
int deepBlocks (const BuilderGraph::Node& node) { return juce::jlimit (kDeepBlocksMin, kDeepBlocksMax, node.dcnDeepBlocks); }
int activationIndex (const BuilderGraph::Node& node) { return juce::jlimit (0, kNumActivations - 1, node.dcnActivationIndex); }
int poolingIndex (const BuilderGraph::Node& node) { return juce::jlimit (0, kNumPoolings - 1, node.dcnPoolingIndex); }
float dropout (const BuilderGraph::Node& node) { return juce::jlimit (0.0f, 0.9f, node.dcnDropout); }

void setTemporalKernel (BuilderGraph::Node& node, int v) { node.dcnTemporalKernel = juce::jlimit (kTemporalKernelMin, kTemporalKernelMax, v); }
void setFirstFilters (BuilderGraph::Node& node, int v) { node.dcnFirstFilters = juce::jlimit (kFirstFiltersMin, kFirstFiltersMax, v); }
void setDeepBlocks (BuilderGraph::Node& node, int v) { node.dcnDeepBlocks = juce::jlimit (kDeepBlocksMin, kDeepBlocksMax, v); }
void setActivationIndex (BuilderGraph::Node& node, int v) { node.dcnActivationIndex = juce::jlimit (0, kNumActivations - 1, v); }
void setPoolingIndex (BuilderGraph::Node& node, int v) { node.dcnPoolingIndex = juce::jlimit (0, kNumPoolings - 1, v); }
void setDropout (BuilderGraph::Node& node, float v) { node.dcnDropout = juce::jlimit (0.0f, 0.9f, v); }

juce::String activationName (int idx) { return kActivations[juce::jlimit (0, kNumActivations - 1, idx)]; }
juce::String poolingName (int idx) { return kPoolings[juce::jlimit (0, kNumPoolings - 1, idx)]; }
int numActivationChoices() { return kNumActivations; }
int numPoolingChoices() { return kNumPoolings; }

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isDeepConvNetToolNode (node))
        return {};
    return {
        { paramLabel (paramTemporalKernel), juce::String (temporalKernel (node)) },
        { paramLabel (paramFirstFilters), juce::String (firstFilters (node)) },
        { paramLabel (paramDeepBlocks), juce::String (deepBlocks (node)) },
        { paramLabel (paramActivation), activationName (activationIndex (node)) },
        { paramLabel (paramPooling), poolingName (poolingIndex (node)) },
        { paramLabel (paramDropout), juce::String (dropout (node), 2) },
    };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    return isDeepConvNetToolNode (node) ? lastParamIndex + 1 : 0;
}

juce::String paramLabel (const int paramIndex)
{
    switch (paramIndex)
    {
        case paramTemporalKernel: return "Temporal Kernel";
        case paramFirstFilters:   return "First Filters";
        case paramDeepBlocks:     return "Deep Blocks";
        case paramActivation:     return "Activation";
        case paramPooling:        return "Pooling";
        case paramDropout:        return "Dropout";
        default: return {};
    }
}

bool paramIsSlider (const int paramIndex)
{
    return paramIndex == paramTemporalKernel
        || paramIndex == paramFirstFilters
        || paramIndex == paramDeepBlocks
        || paramIndex == paramDropout;
}

bool paramIsDropdown (const int paramIndex)
{
    return paramIndex == paramActivation || paramIndex == paramPooling;
}

int statusBannerHeight (const BuilderGraph::Node& node) { return hasStatusBanner (node) ? 22 : 0; }
bool hasStatusBanner (const BuilderGraph::Node& node) { return isDeepConvNetToolNode (node) && node.mlLastSampleCount >= 0; }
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
    if (! isDeepConvNetToolNode (node))
        return;
    node.mlLastSampleCount = 1;
    node.mlLastFeatureCount = -1;
    juce::ignoreUnused (message);
}
void setRunError (BuilderGraph::Node& node, const juce::String& error)
{
    if (! isDeepConvNetToolNode (node))
        return;
    node.mlLastSampleCount = -2;
    juce::ignoreUnused (error);
}
void setModelExportArtifacts (BuilderGraph::Node& node, const juce::File& specPath, const juce::File& manifestPath)
{
    if (specPath.existsAsFile())
        node.deepConvNetModelSpecJsonPath = specPath.getFullPathName();
    if (manifestPath.existsAsFile())
        node.mlArtifactPath = manifestPath.getFullPathName();
    node.deepConvNetModelTrained = false;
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
    if (paramIndex == paramFirstFilters)
        return (float) (firstFilters (node) - kFirstFiltersMin) / (float) (kFirstFiltersMax - kFirstFiltersMin);
    if (paramIndex == paramDeepBlocks)
        return (float) (deepBlocks (node) - kDeepBlocksMin) / (float) (kDeepBlocksMax - kDeepBlocksMin);
    if (paramIndex == paramDropout)
        return dropout (node) / 0.9f;
    return 0.5f;
}

void setSliderFromNormalised (BuilderGraph::Node& node, const int paramIndex, const float t)
{
    const float u = juce::jlimit (0.0f, 1.0f, t);
    if (paramIndex == paramTemporalKernel)
        setTemporalKernel (node, kTemporalKernelMin + (int) std::lround (u * (float) (kTemporalKernelMax - kTemporalKernelMin)));
    else if (paramIndex == paramFirstFilters)
        setFirstFilters (node, kFirstFiltersMin + (int) std::lround (u * (float) (kFirstFiltersMax - kFirstFiltersMin)));
    else if (paramIndex == paramDeepBlocks)
        setDeepBlocks (node, kDeepBlocksMin + (int) std::lround (u * (float) (kDeepBlocksMax - kDeepBlocksMin)));
    else if (paramIndex == paramDropout)
        setDropout (node, u * 0.9f);
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult r;
    if (! isDeepConvNetToolNode (node))
        return r;
    for (int i = 0; i <= lastParamIndex; ++i)
    {
        if (paramIsSlider (i) && sliderBounds (node, i).contains (p))
        {
            r.paramIndex = i;
            r.kind = BuilderGraph::NotchParamHitKind::slider;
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
    if (paramIndex == paramActivation)
    {
        int idx = activationIndex (node) + (next ? 1 : -1);
        if (idx >= kNumActivations) idx = 0;
        if (idx < 0) idx = kNumActivations - 1;
        setActivationIndex (node, idx);
    }
    else if (paramIndex == paramPooling)
    {
        int idx = poolingIndex (node) + (next ? 1 : -1);
        if (idx >= kNumPoolings) idx = 0;
        if (idx < 0) idx = kNumPoolings - 1;
        setPoolingIndex (node, idx);
    }
}

juce::Point<int> modelOutPortPosition (const BuilderGraph::Node& node, const Recording*)
{
    return { node.position.x + BuilderGraph::cardWidth - 28, node.position.y + BuilderGraph::headerHeight / 2 };
}
} // namespace BuilderGraphDeepConvNet
