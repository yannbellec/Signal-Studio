#include "BuilderGraphEegTransformer.h"
#include "BuilderParamUi.h"

namespace BuilderGraphEegTransformer
{
namespace
{
bool pathMatches (const BuilderGraph::Node& node, const char* segment)
{
    return node.sbuilderPath.containsIgnoreCase (segment);
}

constexpr int kHeadsMin = 1;
constexpr int kHeadsMax = 16;
constexpr int kLayersMin = 1;
constexpr int kLayersMax = 12;
constexpr int kEmbedOptions[] = { 64, 128, 256 };

int snapEmbedDim (int dim, const int heads)
{
    const int h = juce::jmax (1, heads);
    for (const int opt : kEmbedOptions)
    {
        if (opt >= dim && opt % h == 0)
            return opt;
    }
    for (const int opt : kEmbedOptions)
    {
        if (opt % h == 0)
            return opt;
    }
    return 64;
}
} // namespace

bool isEegTransformerToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("EEG TRANSFORMER")
        || node.builtinId.equalsIgnoreCase ("EEG-TRANSFORMER")
        || node.builtinId.equalsIgnoreCase ("EEG TRANSFORMER ARCHITECTURE"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("DlEegTransformerArchitecture"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("EEG-Transformer")
        || node.toolInstance.name.containsIgnoreCase ("EEG Transformer"))
        return ! node.toolInstance.name.containsIgnoreCase ("Fit")
               && ! node.toolInstance.name.containsIgnoreCase ("Predict");
    return pathMatches (node, "eeg-transformer-architecture");
}

bool emitsUntrainedModel (const BuilderGraph::Node& node)
{
    return isEegTransformerToolNode (node) && ! node.eegTransformerModelTrained;
}

void syncEegTransformerNodeState (BuilderGraph::Node& node)
{
    if (! isEegTransformerToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "EEG TRANSFORMER";
    node.toolInstance.name = "EEG-Transformer";
    node.toolInstance.filterType = "DlEegTransformerArchitecture";
    node.toolInstance.order = 0;
    node.dlNumHeads = juce::jlimit (kHeadsMin, kHeadsMax, node.dlNumHeads > 0 ? node.dlNumHeads : 8);
    node.dlNumLayers = juce::jlimit (kLayersMin, kLayersMax, node.dlNumLayers > 0 ? node.dlNumLayers : 4);
    node.dlEmbedDim = snapEmbedDim (node.dlEmbedDim > 0 ? node.dlEmbedDim : 64, node.dlNumHeads);
    node.dlMlpExpansionRate = node.dlMlpExpansionRate == 2 ? 2 : 4;
    node.dlTransformerDropout = juce::jlimit (0.1f, 0.5f, node.dlTransformerDropout > 0.0f ? node.dlTransformerDropout : 0.25f);
    node.eegTransformerModelTrained = false;
}

int numHeads (const BuilderGraph::Node& node) { return juce::jlimit (kHeadsMin, kHeadsMax, node.dlNumHeads); }
int numLayers (const BuilderGraph::Node& node) { return juce::jlimit (kLayersMin, kLayersMax, node.dlNumLayers); }
int embedDim (const BuilderGraph::Node& node) { return snapEmbedDim (node.dlEmbedDim, numHeads (node)); }
int mlpExpansion (const BuilderGraph::Node& node) { return node.dlMlpExpansionRate == 2 ? 2 : 4; }
float dropout (const BuilderGraph::Node& node) { return juce::jlimit (0.1f, 0.5f, node.dlTransformerDropout); }

void setNumHeads (BuilderGraph::Node& node, const int v)
{
    node.dlNumHeads = juce::jlimit (kHeadsMin, kHeadsMax, v);
    node.dlEmbedDim = snapEmbedDim (node.dlEmbedDim, node.dlNumHeads);
}
void setNumLayers (BuilderGraph::Node& node, const int v) { node.dlNumLayers = juce::jlimit (kLayersMin, kLayersMax, v); }
void setEmbedDim (BuilderGraph::Node& node, const int v) { node.dlEmbedDim = snapEmbedDim (v, numHeads (node)); }
void setMlpExpansion (BuilderGraph::Node& node, const int v) { node.dlMlpExpansionRate = v == 2 ? 2 : 4; }
void setDropout (BuilderGraph::Node& node, const float v) { node.dlTransformerDropout = juce::jlimit (0.1f, 0.5f, v); }

juce::String embedDimLabel (const int dim) { return juce::String (dim); }
juce::String mlpLabel (const int rate) { return rate == 2 ? "2x" : "4x"; }

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isEegTransformerToolNode (node))
        return {};
    return {
        { paramLabel (eegTransformerHeadsParamIndex), juce::String (numHeads (node)) },
        { paramLabel (eegTransformerLayersParamIndex), juce::String (numLayers (node)) },
        { paramLabel (eegTransformerEmbedParamIndex), embedDimLabel (embedDim (node)) },
        { paramLabel (eegTransformerMlpParamIndex), mlpLabel (mlpExpansion (node)) },
        { paramLabel (eegTransformerDropoutParamIndex), juce::String (dropout (node), 2) },
    };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    return isEegTransformerToolNode (node) ? eegTransformerLastParamIndex + 1 : 0;
}

juce::String paramLabel (const int paramIndex)
{
    if (paramIndex == eegTransformerHeadsParamIndex)
        return "Attention Heads";
    if (paramIndex == eegTransformerLayersParamIndex)
        return "Num Layers";
    if (paramIndex == eegTransformerEmbedParamIndex)
        return "Embedding Dim";
    if (paramIndex == eegTransformerMlpParamIndex)
        return "MLP Expansion";
    if (paramIndex == eegTransformerDropoutParamIndex)
        return "Dropout";
    return {};
}

bool paramIsSlider (const int paramIndex)
{
    return paramIndex == eegTransformerHeadsParamIndex || paramIndex == eegTransformerLayersParamIndex
           || paramIndex == eegTransformerDropoutParamIndex;
}

bool paramIsDropdown (const int paramIndex)
{
    return paramIndex == eegTransformerEmbedParamIndex || paramIndex == eegTransformerMlpParamIndex;
}

int statusBannerHeight (const BuilderGraph::Node& node) { return hasStatusBanner (node) ? 22 : 0; }
bool hasStatusBanner (const BuilderGraph::Node& node) { return isEegTransformerToolNode (node) && node.mlLastSampleCount >= 0; }
juce::String statusBannerText (const BuilderGraph::Node&) { return "Spec ready"; }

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
    if (! isEegTransformerToolNode (node))
        return;
    node.mlLastSampleCount = 1;
    node.mlLastFeatureCount = -1;
    juce::ignoreUnused (message);
}

void setRunError (BuilderGraph::Node& node, const juce::String& error)
{
    if (! isEegTransformerToolNode (node))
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
        node.eegTransformerModelSpecJsonPath = specPath.getFullPathName();
    if (manifestPath.existsAsFile())
        node.mlArtifactPath = manifestPath.getFullPathName();
    node.eegTransformerModelTrained = false;
}

juce::Rectangle<int> sliderBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    if (! paramIsSlider (paramIndex))
        return {};
    return BuilderGraph::paramControlBounds (node, paramIndex).reduced (2, 5);
}

float sliderNormalised (const BuilderGraph::Node& node, const int paramIndex)
{
    if (paramIndex == eegTransformerHeadsParamIndex)
        return (float) (numHeads (node) - kHeadsMin) / (float) (kHeadsMax - kHeadsMin);
    if (paramIndex == eegTransformerLayersParamIndex)
        return (float) (numLayers (node) - kLayersMin) / (float) (kLayersMax - kLayersMin);
    if (paramIndex == eegTransformerDropoutParamIndex)
        return (dropout (node) - 0.1f) / 0.4f;
    return 0.5f;
}

void setSliderFromNormalised (BuilderGraph::Node& node, const int paramIndex, const float t)
{
    const float u = juce::jlimit (0.0f, 1.0f, t);
    if (paramIndex == eegTransformerHeadsParamIndex)
        setNumHeads (node, kHeadsMin + (int) std::lround (u * (float) (kHeadsMax - kHeadsMin)));
    else if (paramIndex == eegTransformerLayersParamIndex)
        setNumLayers (node, kLayersMin + (int) std::lround (u * (float) (kLayersMax - kLayersMin)));
    else if (paramIndex == eegTransformerDropoutParamIndex)
        setDropout (node, 0.1f + u * 0.4f);
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult r;
    if (! isEegTransformerToolNode (node))
        return r;
    for (int i = 0; i <= eegTransformerLastParamIndex; ++i)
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

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool)
{
    if (paramIndex == eegTransformerEmbedParamIndex)
    {
        int idx = 0;
        for (int i = 0; i < 3; ++i)
            if (kEmbedOptions[i] == embedDim (node))
                idx = i;
        idx = (idx + 1) % 3;
        setEmbedDim (node, kEmbedOptions[idx]);
    }
    else if (paramIndex == eegTransformerMlpParamIndex)
    {
        setMlpExpansion (node, mlpExpansion (node) == 2 ? 4 : 2);
    }
}

juce::Point<int> modelOutPortPosition (const BuilderGraph::Node& node, const Recording*)
{
    return { node.position.x + BuilderGraph::cardWidth - 28, node.position.y + BuilderGraph::headerHeight / 2 };
}
} // namespace BuilderGraphEegTransformer
