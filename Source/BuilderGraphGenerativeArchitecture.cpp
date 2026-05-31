#include "BuilderGraphGenerativeArchitecture.h"
#include "BuilderParamUi.h"

namespace BuilderGraphGenerativeArchitecture
{
namespace
{
constexpr int kAlgoIndex = 0;
constexpr int kBackboneIndex = 1;
constexpr int kLatentIndex = 2;
constexpr int kCondIndex = 3;
constexpr int kLastParamIndex = 3;

const char* kAlgos[] = { "WGAN-GP", "Diffusion (DDPM)" };
constexpr int kAlgoCount = 2;
const char* kAlgoKeys[] = { "wgan_gp", "diffusion" };

const char* kBackbones[] = { "CNN 1D", "LSTM" };
constexpr int kBackboneCount = 2;
const char* kBackboneKeys[] = { "cnn", "lstm" };

const int kLatentDims[] = { 16, 64, 128 };
constexpr int kLatentCount = 3;
} // namespace

int latentDimFromIndex (const int index)
{
    return kLatentDims[juce::jlimit (0, kLatentCount - 1, index)];
}

bool isGenerativeArchitectureToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("GENERATIVE ARCHITECTURE"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("DlGenerativeArchitecture"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Generative Architecture"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("generative-architecture");
}

bool emitsUntrainedGenerator (const BuilderGraph::Node& node)
{
    return isGenerativeArchitectureToolNode (node) && ! node.genModelTrained;
}

void syncGenerativeArchitectureNodeState (BuilderGraph::Node& node)
{
    if (! isGenerativeArchitectureToolNode (node))
        return;
    node.builtinId = "GENERATIVE ARCHITECTURE";
    node.toolInstance.name = "Generative Architecture (GAN / Diffusion)";
    node.toolInstance.filterType = "DlGenerativeArchitecture";
    node.genAlgorithmType = juce::jlimit (0, kAlgoCount - 1, node.genAlgorithmType);
    node.genBackboneType = juce::jlimit (0, kBackboneCount - 1, node.genBackboneType);
    node.genLatentDimIndex = juce::jlimit (0, kLatentCount - 1, node.genLatentDimIndex);
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isGenerativeArchitectureToolNode (node))
        return {};
    return {
        { paramLabel (kAlgoIndex), kAlgos[juce::jlimit (0, kAlgoCount - 1, node.genAlgorithmType)] },
        { paramLabel (kBackboneIndex), kBackbones[juce::jlimit (0, kBackboneCount - 1, node.genBackboneType)] },
        { paramLabel (kLatentIndex), juce::String (latentDimFromIndex (node.genLatentDimIndex)) },
        { paramLabel (kCondIndex), node.genConditioning ? "On" : "Off" },
    };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    return isGenerativeArchitectureToolNode (node) ? kLastParamIndex + 1 : 0;
}

juce::String paramLabel (const int paramIndex)
{
    if (paramIndex == kAlgoIndex) return "Algorithm Type";
    if (paramIndex == kBackboneIndex) return "Generator Backbone";
    if (paramIndex == kLatentIndex) return "Latent Dimension";
    if (paramIndex == kCondIndex) return "Conditioning";
    return {};
}

bool paramIsCycle (const int i) { return i == kAlgoIndex || i == kBackboneIndex; }
bool paramIsToggle (const int i) { return i == kCondIndex; }
bool paramSliderEnabled (const int i) { return i == kLatentIndex; }

float sliderNormalised (const BuilderGraph::Node& node, const int paramIndex)
{
    if (paramIndex == kLatentIndex)
        return (float) node.genLatentDimIndex / (float) juce::jmax (1, kLatentCount - 1);
    return 0.5f;
}

void setSliderFromNormalised (BuilderGraph::Node& node, const int paramIndex, const float t)
{
    if (paramIndex == kLatentIndex)
        node.genLatentDimIndex = (int) std::lround (juce::jlimit (0.0f, 1.0f, t) * (float) (kLatentCount - 1));
    node.genModelSpecJsonPath.clear();
    node.genModelTrained = false;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (paramIndex == kAlgoIndex)
        node.genAlgorithmType = next ? (node.genAlgorithmType + 1) % kAlgoCount
                                     : (node.genAlgorithmType + kAlgoCount - 1) % kAlgoCount;
    else if (paramIndex == kBackboneIndex)
        node.genBackboneType = next ? (node.genBackboneType + 1) % kBackboneCount
                                    : (node.genBackboneType + kBackboneCount - 1) % kBackboneCount;
    else if (paramIndex == kCondIndex)
        node.genConditioning = ! node.genConditioning;
    node.genModelSpecJsonPath.clear();
    node.genModelTrained = false;
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (! isGenerativeArchitectureToolNode (node) || node.collapsed)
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
        if (paramIsCycle (i) && BuilderParamUi::tryAssignParamControlHit (hit, node, i, p, true))
            return hit;
    }
    return hit;
}

void setRunStatus (BuilderGraph::Node& node, const juce::String& message)
{
    node.mlLastSampleCount = 1;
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
        node.genModelSpecJsonPath = specPath.getFullPathName();
    if (manifestPath.existsAsFile())
        node.mlArtifactPath = manifestPath.getFullPathName();
    node.genModelTrained = false;
}

juce::String algorithmKeyForNode (const BuilderGraph::Node& node)
{
    return kAlgoKeys[juce::jlimit (0, kAlgoCount - 1, node.genAlgorithmType)];
}
juce::String backboneKeyForNode (const BuilderGraph::Node& node)
{
    return kBackboneKeys[juce::jlimit (0, kBackboneCount - 1, node.genBackboneType)];
}

juce::Point<int> generatorOutPortPosition (const BuilderGraph::Node& node, const Recording*)
{
    return { node.position.x + BuilderGraph::cardWidth - 28, node.position.y + BuilderGraph::headerHeight / 2 };
}
} // namespace BuilderGraphGenerativeArchitecture
