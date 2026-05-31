#include "BuilderGraphTransferLearning.h"
#include "BuilderParamUi.h"

namespace BuilderGraphTransferLearning
{
namespace
{
constexpr int kAlignmentIndex = 0;
constexpr int kBackboneIndex = 1;
constexpr int kLastParamIndex = 1;

const char* kAlignments[] = { "Adversarial (DANN)", "CORAL", "Riemannian Procrustes" };
constexpr int kAlignmentCount = 3;
const char* kAlignmentKeys[] = { "dann", "coral", "procrustes" };

const char* kBackbones[] = { "EEGNet", "ShallowConvNet", "Transformer" };
constexpr int kBackboneCount = 3;
const char* kBackboneKeys[] = { "eegnet", "shallow", "transformer" };
} // namespace

bool isTransferLearningArchitectureToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("TRANSFER LEARNING ARCHITECTURE"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("DlTransferLearningArchitecture"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Transfer Learning"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("transfer-learning");
}

bool emitsUntrainedModel (const BuilderGraph::Node& node)
{
    return isTransferLearningArchitectureToolNode (node) && ! node.daModelTrained;
}

void syncTransferLearningNodeState (BuilderGraph::Node& node)
{
    if (! isTransferLearningArchitectureToolNode (node))
        return;
    node.builtinId = "TRANSFER LEARNING ARCHITECTURE";
    node.toolInstance.name = "Transfer Learning Architecture";
    node.toolInstance.filterType = "DlTransferLearningArchitecture";
    node.daAlignmentStrategy = juce::jlimit (0, kAlignmentCount - 1, node.daAlignmentStrategy);
    node.daBackboneType = juce::jlimit (0, kBackboneCount - 1, node.daBackboneType);
    node.daModelTrained = false;
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isTransferLearningArchitectureToolNode (node))
        return {};
    return {
        { paramLabel (kAlignmentIndex), kAlignments[juce::jlimit (0, kAlignmentCount - 1, node.daAlignmentStrategy)] },
        { paramLabel (kBackboneIndex), kBackbones[juce::jlimit (0, kBackboneCount - 1, node.daBackboneType)] },
    };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    return isTransferLearningArchitectureToolNode (node) ? kLastParamIndex + 1 : 0;
}

juce::String paramLabel (const int paramIndex)
{
    if (paramIndex == kAlignmentIndex)
        return "Alignment Strategy";
    if (paramIndex == kBackboneIndex)
        return "Feature Extractor";
    return {};
}

bool paramIsCycle (const int paramIndex)
{
    return paramIndex == kAlignmentIndex || paramIndex == kBackboneIndex;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (paramIndex == kAlignmentIndex)
        node.daAlignmentStrategy = next ? (node.daAlignmentStrategy + 1) % kAlignmentCount
                                        : (node.daAlignmentStrategy + kAlignmentCount - 1) % kAlignmentCount;
    else if (paramIndex == kBackboneIndex)
        node.daBackboneType = next ? (node.daBackboneType + 1) % kBackboneCount
                                   : (node.daBackboneType + kBackboneCount - 1) % kBackboneCount;
    node.daModelSpecJsonPath.clear();
    node.daModelTrained = false;
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (! isTransferLearningArchitectureToolNode (node) || node.collapsed)
        return hit;
    for (int i = 0; i <= kLastParamIndex; ++i)
        if (paramIsCycle (i) && BuilderParamUi::tryAssignParamControlHit (hit, node, i, p, true))
            return hit;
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
        node.daModelSpecJsonPath = specPath.getFullPathName();
    if (manifestPath.existsAsFile())
        node.mlArtifactPath = manifestPath.getFullPathName();
    node.daModelTrained = false;
}

juce::String alignmentKeyForNode (const BuilderGraph::Node& node)
{
    return kAlignmentKeys[juce::jlimit (0, kAlignmentCount - 1, node.daAlignmentStrategy)];
}

juce::String backboneKeyForNode (const BuilderGraph::Node& node)
{
    return kBackboneKeys[juce::jlimit (0, kBackboneCount - 1, node.daBackboneType)];
}

juce::Point<int> modelOutPortPosition (const BuilderGraph::Node& node, const Recording*)
{
    return { node.position.x + BuilderGraph::cardWidth - 28, node.position.y + BuilderGraph::headerHeight / 2 };
}
} // namespace BuilderGraphTransferLearning
