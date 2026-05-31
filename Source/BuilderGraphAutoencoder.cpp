#include "BuilderGraphAutoencoder.h"
#include "BuilderParamUi.h"

namespace BuilderGraphAutoencoder
{
namespace
{
constexpr int kBackboneParamIndex = 0;
constexpr int kLatentParamIndex = 1;
constexpr int kDenoisingParamIndex = 2;
constexpr int kLastParamIndex = 2;

const char* kBackbones[] = { "CNN / 1D-Conv", "LSTM / Temporal", "Transformer" };
constexpr int kBackboneCount = 3;
const int kLatentDims[] = { 2, 8, 32, 128 };
constexpr int kLatentCount = 4;

const char* kBackboneKeys[] = { "cnn", "lstm", "transformer" };
} // namespace

int latentDimFromIndex (const int index)
{
    return kLatentDims[juce::jlimit (0, kLatentCount - 1, index)];
}

int latentDimIndexFromValue (const int dim)
{
    for (int i = 0; i < kLatentCount; ++i)
        if (kLatentDims[i] == dim)
            return i;
    return 1;
}

bool isAutoencoderArchitectureToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("AUTOENCODER ARCHITECTURE")
        || node.builtinId.equalsIgnoreCase ("RIEMANNIAN AUTOENCODER"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("DlAutoencoderArchitecture"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Autoencoder Architecture"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("autoencoder-architecture");
}

bool emitsUntrainedModel (const BuilderGraph::Node& node)
{
    return isAutoencoderArchitectureToolNode (node) && ! node.aeModelTrained;
}

void syncAutoencoderNodeState (BuilderGraph::Node& node)
{
    if (! isAutoencoderArchitectureToolNode (node))
        return;
    node.builtinId = "AUTOENCODER ARCHITECTURE";
    node.toolInstance.name = "Autoencoder Architecture";
    node.toolInstance.filterType = "DlAutoencoderArchitecture";
    node.aeBackboneType = juce::jlimit (0, kBackboneCount - 1, node.aeBackboneType);
    node.aeLatentDimIndex = juce::jlimit (0, kLatentCount - 1, node.aeLatentDimIndex);
    node.aeModelTrained = false;
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isAutoencoderArchitectureToolNode (node))
        return {};
    return {
        { paramLabel (kBackboneParamIndex), kBackbones[juce::jlimit (0, kBackboneCount - 1, node.aeBackboneType)] },
        { paramLabel (kLatentParamIndex), juce::String (latentDimFromIndex (node.aeLatentDimIndex)) },
        { paramLabel (kDenoisingParamIndex), node.aeDenoisingMode ? "On" : "Off" },
    };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    return isAutoencoderArchitectureToolNode (node) ? kLastParamIndex + 1 : 0;
}

juce::String paramLabel (const int paramIndex)
{
    if (paramIndex == kBackboneParamIndex)
        return "Backbone Type";
    if (paramIndex == kLatentParamIndex)
        return "Latent Dimension";
    if (paramIndex == kDenoisingParamIndex)
        return "Denoising Mode";
    return {};
}

bool paramIsDropdown (const int paramIndex) { return paramIndex == kBackboneParamIndex; }
bool paramIsToggle (const int paramIndex) { return paramIndex == kDenoisingParamIndex; }
bool paramSliderEnabled (const int paramIndex) { return paramIndex == kLatentParamIndex; }

float sliderNormalised (const BuilderGraph::Node& node, const int paramIndex)
{
    if (paramIndex == kLatentParamIndex)
        return (float) node.aeLatentDimIndex / (float) juce::jmax (1, kLatentCount - 1);
    return 0.5f;
}

void setSliderFromNormalised (BuilderGraph::Node& node, const int paramIndex, const float t)
{
    if (paramIndex == kLatentParamIndex)
        node.aeLatentDimIndex = (int) std::lround (juce::jlimit (0.0f, 1.0f, t) * (float) (kLatentCount - 1));
    node.aeModelSpecJsonPath.clear();
    node.aeModelTrained = false;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (paramIndex == kBackboneParamIndex)
        node.aeBackboneType = next ? (node.aeBackboneType + 1) % kBackboneCount
                                   : (node.aeBackboneType + kBackboneCount - 1) % kBackboneCount;
    else if (paramIndex == kDenoisingParamIndex)
        node.aeDenoisingMode = ! node.aeDenoisingMode;
    node.aeModelSpecJsonPath.clear();
    node.aeModelTrained = false;
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (! isAutoencoderArchitectureToolNode (node) || node.collapsed)
        return hit;
    for (int i = 0; i <= kLastParamIndex; ++i)
    {
        if (paramIsToggle (i) && BuilderGraph::paramControlBounds (node, i).contains (p))
        {
            hit.paramIndex = i;
            hit.kind = BuilderGraph::NotchParamHitKind::toggle;
            return hit;
        }
        if (paramSliderEnabled (i) && BuilderGraph::paramControlBounds (node, i).contains (p))
        {
            hit.paramIndex = i;
            hit.kind = BuilderGraph::NotchParamHitKind::slider;
            return hit;
        }
        if (paramIsDropdown (i) && BuilderParamUi::tryAssignParamControlHit (hit, node, i, p, true))
            return hit;
    }
    return hit;
}

int statusBannerHeight (const BuilderGraph::Node& node) { return hasStatusBanner (node) ? 22 : 0; }
bool hasStatusBanner (const BuilderGraph::Node& node)
{
    return isAutoencoderArchitectureToolNode (node) && node.mlLastSampleCount >= 0;
}
juce::String statusBannerText (const BuilderGraph::Node&) { return "Spec ready"; }

void setRunStatus (BuilderGraph::Node& node, const juce::String& message)
{
    node.mlLastSampleCount = 1;
    node.mlLastFeatureCount = latentDimFromIndex (node.aeLatentDimIndex);
    juce::ignoreUnused (message);
}
void setRunError (BuilderGraph::Node& node, const juce::String& error)
{
    node.mlLastSampleCount = -2;
    juce::ignoreUnused (error);
}
void setModelExportArtifacts (BuilderGraph::Node& node, const juce::File& specPath, const juce::File& manifestPath)
{
    if (specPath.existsAsFile())
        node.aeModelSpecJsonPath = specPath.getFullPathName();
    if (manifestPath.existsAsFile())
        node.mlArtifactPath = manifestPath.getFullPathName();
    node.aeModelTrained = false;
}

juce::String backboneKeyForNode (const BuilderGraph::Node& node)
{
    return kBackboneKeys[juce::jlimit (0, kBackboneCount - 1, node.aeBackboneType)];
}

juce::Point<int> modelOutPortPosition (const BuilderGraph::Node& node, const Recording*)
{
    return { node.position.x + BuilderGraph::cardWidth - 28, node.position.y + BuilderGraph::headerHeight / 2 };
}
} // namespace BuilderGraphAutoencoder
