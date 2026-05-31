#include "BuilderGraphSnn.h"
#include "BuilderParamUi.h"

namespace BuilderGraphSnn
{
namespace
{
constexpr int kDynamicsIndex = 0;
constexpr int kTauIndex = 1;
constexpr int kResetIndex = 2;
constexpr int kLastIndex = 2;

const char* kDynamics[] = { "LIF", "Izhikevich" };
constexpr int kDynamicsCount = 2;
const char* kDynamicsKeys[] = { "lif", "izhikevich" };
const float kTauMs[] = { 2.0f, 5.0f, 10.0f, 20.0f, 40.0f };
constexpr int kTauCount = 5;
} // namespace

float tauMsFromIndex (const int index) { return kTauMs[juce::jlimit (0, kTauCount - 1, index)]; }

bool isSnnArchitectureToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("SNN ARCHITECTURE"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("DlSnnArchitecture"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("SNN Architecture"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("snn-architecture");
}

bool emitsUntrainedModel (const BuilderGraph::Node& node)
{
    return isSnnArchitectureToolNode (node) && ! node.snnModelTrained;
}

void syncSnnNodeState (BuilderGraph::Node& node)
{
    if (! isSnnArchitectureToolNode (node))
        return;
    node.builtinId = "SNN ARCHITECTURE";
    node.toolInstance.name = "SNN Architecture";
    node.toolInstance.filterType = "DlSnnArchitecture";
    node.snnNeuronDynamics = juce::jlimit (0, kDynamicsCount - 1, node.snnNeuronDynamics);
    node.snnTauIndex = juce::jlimit (0, kTauCount - 1, node.snnTauIndex);
    node.snnModelTrained = false;
}

int paramRowCount (const BuilderGraph::Node& node) { return isSnnArchitectureToolNode (node) ? kLastIndex + 1 : 0; }

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isSnnArchitectureToolNode (node))
        return {};
    return {
        { paramLabel (kDynamicsIndex), kDynamics[juce::jlimit (0, kDynamicsCount - 1, node.snnNeuronDynamics)] },
        { paramLabel (kTauIndex), juce::String (tauMsFromIndex (node.snnTauIndex), 0) + " ms" },
        { paramLabel (kResetIndex), node.snnSoftReset ? "Soft Reset" : "Hard Reset" },
    };
}

juce::String paramLabel (const int i)
{
    if (i == kDynamicsIndex)
        return "Neuron Dynamics";
    if (i == kTauIndex)
        return "Membrane Time Constant";
    if (i == kResetIndex)
        return "Reset Mechanism";
    return {};
}

bool paramIsDropdown (const int i) { return i == kDynamicsIndex; }
bool paramIsToggle (const int i) { return i == kResetIndex; }
bool paramSliderEnabled (const int i) { return i == kTauIndex; }

float sliderNormalised (const BuilderGraph::Node& node, const int i)
{
    if (i == kTauIndex)
        return (float) node.snnTauIndex / (float) juce::jmax (1, kTauCount - 1);
    return 0.5f;
}

void setSliderFromNormalised (BuilderGraph::Node& node, const int i, const float t)
{
    if (i == kTauIndex)
        node.snnTauIndex = (int) std::lround (juce::jlimit (0.0f, 1.0f, t) * (float) (kTauCount - 1));
    node.snnModelSpecJsonPath.clear();
    node.snnModelTrained = false;
}

void stepParam (BuilderGraph::Node& node, const int i, const bool next)
{
    if (i == kDynamicsIndex)
        node.snnNeuronDynamics = next ? (node.snnNeuronDynamics + 1) % kDynamicsCount
                                      : (node.snnNeuronDynamics + kDynamicsCount - 1) % kDynamicsCount;
    else if (i == kResetIndex)
        node.snnSoftReset = ! node.snnSoftReset;
    node.snnModelSpecJsonPath.clear();
    node.snnModelTrained = false;
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (! isSnnArchitectureToolNode (node) || node.collapsed)
        return hit;
    for (int i = 0; i <= kLastIndex; ++i)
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
        node.snnModelSpecJsonPath = specPath.getFullPathName();
    if (manifestPath.existsAsFile())
        node.mlArtifactPath = manifestPath.getFullPathName();
    node.snnModelTrained = false;
}

juce::Point<int> modelOutPortPosition (const BuilderGraph::Node& node, const Recording*)
{
    return { node.position.x + BuilderGraph::cardWidth - 28, node.position.y + BuilderGraph::headerHeight / 2 };
}

juce::String dynamicsKeyForNode (const BuilderGraph::Node& node)
{
    return kDynamicsKeys[juce::jlimit (0, kDynamicsCount - 1, node.snnNeuronDynamics)];
}
} // namespace BuilderGraphSnn
