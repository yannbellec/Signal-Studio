#include "BuilderGraphEegNet.h"
#include "BuilderParamUi.h"

namespace BuilderGraphEegNet
{
namespace
{
bool pathMatches (const BuilderGraph::Node& node, const char* segment)
{
    return node.sbuilderPath.containsIgnoreCase (segment);
}

constexpr int kF1Min = 4;
constexpr int kF1Max = 32;
constexpr int kDMin = 1;
constexpr int kDMax = 4;
} // namespace

bool isEegNetToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("EEGNET")
        || node.builtinId.equalsIgnoreCase ("EEGNET ARCHITECTURE"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("DlEegNetArchitecture"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("EEGNet")
        && ! node.toolInstance.name.containsIgnoreCase ("Fit")
        && ! node.toolInstance.name.containsIgnoreCase ("Predict"))
        return true;
    return pathMatches (node, "eegnet-architecture");
}

bool emitsUntrainedModel (const BuilderGraph::Node& node)
{
    return isEegNetToolNode (node) && ! node.eegNetModelTrained;
}

void syncEegNetNodeState (BuilderGraph::Node& node)
{
    if (! isEegNetToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "EEGNET";
    node.toolInstance.name = "EEGNet";
    node.toolInstance.filterType = "DlEegNetArchitecture";
    node.toolInstance.order = 0;
    node.dlF1 = juce::jlimit (kF1Min, kF1Max, node.dlF1 > 0 ? node.dlF1 : 8);
    node.dlDepthMultiplier = juce::jlimit (kDMin, kDMax, node.dlDepthMultiplier > 0 ? node.dlDepthMultiplier : 2);
    node.dlDropout = juce::jlimit (0.0f, 0.9f, node.dlDropout);
    node.eegNetModelTrained = false;
}

int f1 (const BuilderGraph::Node& node) { return juce::jlimit (kF1Min, kF1Max, node.dlF1); }
int depthMultiplier (const BuilderGraph::Node& node) { return juce::jlimit (kDMin, kDMax, node.dlDepthMultiplier); }
float dropout (const BuilderGraph::Node& node) { return juce::jlimit (0.0f, 0.9f, node.dlDropout); }

void setF1 (BuilderGraph::Node& node, const int v) { node.dlF1 = juce::jlimit (kF1Min, kF1Max, v); }
void setDepthMultiplier (BuilderGraph::Node& node, const int v) { node.dlDepthMultiplier = juce::jlimit (kDMin, kDMax, v); }
void setDropout (BuilderGraph::Node& node, const float v) { node.dlDropout = juce::jlimit (0.0f, 0.9f, v); }

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isEegNetToolNode (node))
        return {};
    return {
        { paramLabel (eegNetF1ParamIndex), juce::String (f1 (node)) },
        { paramLabel (eegNetDParamIndex), juce::String (depthMultiplier (node)) },
        { paramLabel (eegNetDropoutParamIndex), juce::String (dropout (node), 2) },
    };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    return isEegNetToolNode (node) ? eegNetLastParamIndex + 1 : 0;
}

juce::String paramLabel (const int paramIndex)
{
    if (paramIndex == eegNetF1ParamIndex)
        return "F1 (Temporal)";
    if (paramIndex == eegNetDParamIndex)
        return "D (Spatial)";
    if (paramIndex == eegNetDropoutParamIndex)
        return "Dropout";
    return {};
}

bool paramIsSlider (const int) { return true; }

int statusBannerHeight (const BuilderGraph::Node& node) { return hasStatusBanner (node) ? 22 : 0; }
bool hasStatusBanner (const BuilderGraph::Node& node) { return isEegNetToolNode (node) && node.mlLastSampleCount >= 0; }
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
    if (! isEegNetToolNode (node))
        return;
    node.mlLastSampleCount = 1;
    node.mlLastFeatureCount = -1;
    juce::ignoreUnused (message);
}
void setRunError (BuilderGraph::Node& node, const juce::String& error)
{
    if (! isEegNetToolNode (node))
        return;
    node.mlLastSampleCount = -2;
    juce::ignoreUnused (error);
}
void setModelSpecPath (BuilderGraph::Node& node, const juce::File& jsonPath)
{
    setModelExportArtifacts (node, jsonPath, {});
}

void setModelExportArtifacts (BuilderGraph::Node& node, const juce::File& specPath, const juce::File& manifestPath)
{
    if (specPath.existsAsFile())
        node.eegNetModelSpecJsonPath = specPath.getFullPathName();
    if (manifestPath.existsAsFile())
        node.mlArtifactPath = manifestPath.getFullPathName();
    node.eegNetModelTrained = false;
}

juce::Rectangle<int> sliderBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    if (! paramIsSlider (paramIndex))
        return {};
    return BuilderGraph::paramControlBounds (node, paramIndex).reduced (2, 5);
}

float sliderNormalised (const BuilderGraph::Node& node, const int paramIndex)
{
    if (paramIndex == eegNetF1ParamIndex)
        return (float) (f1 (node) - kF1Min) / (float) (kF1Max - kF1Min);
    if (paramIndex == eegNetDParamIndex)
        return (float) (depthMultiplier (node) - kDMin) / (float) (kDMax - kDMin);
    if (paramIndex == eegNetDropoutParamIndex)
        return dropout (node) / 0.9f;
    return 0.5f;
}

void setSliderFromNormalised (BuilderGraph::Node& node, const int paramIndex, const float t)
{
    const float u = juce::jlimit (0.0f, 1.0f, t);
    if (paramIndex == eegNetF1ParamIndex)
        setF1 (node, kF1Min + (int) std::lround (u * (float) (kF1Max - kF1Min)));
    else if (paramIndex == eegNetDParamIndex)
        setDepthMultiplier (node, kDMin + (int) std::lround (u * (float) (kDMax - kDMin)));
    else if (paramIndex == eegNetDropoutParamIndex)
        setDropout (node, u * 0.9f);
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult r;
    if (! isEegNetToolNode (node))
        return r;
    for (int i = 0; i <= eegNetLastParamIndex; ++i)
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
} // namespace BuilderGraphEegNet
