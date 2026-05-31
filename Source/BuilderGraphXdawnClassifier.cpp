#include "BuilderGraphXdawnClassifier.h"
#include "BuilderGraphMlPorts.h"
#include "BuilderParamUi.h"

namespace BuilderGraphXdawnClassifier
{
namespace
{
constexpr int kClassifier = 0;
constexpr int kLast = 0;
const char* kClassifiers[] = { "BLDA (Bayesian LDA)", "SVM (Linear)" };
constexpr int kClassifierCount = 2;
const char* kClassifierKeys[] = { "blda", "svm" };
} // namespace

bool isXdawnClassifierToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("XDAWN CLASSIFIER"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("XdawnClassifier"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("xDAWN Classifier"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("xdawn-classifier");
}

bool emitsUntrainedModel (const BuilderGraph::Node& node)
{
    return isXdawnClassifierToolNode (node) && ! node.xdawnClassifierTrained;
}

void syncNodeState (BuilderGraph::Node& node)
{
    if (! isXdawnClassifierToolNode (node))
        return;
    node.builtinId = "XDAWN CLASSIFIER";
    node.toolInstance.name = "xDAWN Classifier";
    node.toolInstance.filterType = "XdawnClassifier";
    node.xdawnClassifierType = juce::jlimit (0, kClassifierCount - 1, node.xdawnClassifierType);
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isXdawnClassifierToolNode (node))
        return {};
    return {
        { paramLabel (kClassifier), kClassifiers[juce::jlimit (0, kClassifierCount - 1, node.xdawnClassifierType)] },
    };
}

int paramRowCount (const BuilderGraph::Node& node) { return isXdawnClassifierToolNode (node) ? kLast + 1 : 0; }
juce::String paramLabel (const int i)
{
    if (i == kClassifier) return "Classifier";
    return {};
}
bool paramIsCycle (const int i) { return i == kClassifier; }

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (paramIndex == kClassifier)
        node.xdawnClassifierType = next ? (node.xdawnClassifierType + 1) % kClassifierCount
                                      : (node.xdawnClassifierType + kClassifierCount - 1) % kClassifierCount;
    node.xdawnClassifierSpecJsonPath.clear();
    node.xdawnClassifierTrained = false;
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (! isXdawnClassifierToolNode (node) || node.collapsed)
        return hit;
    if (paramIsCycle (kClassifier) && BuilderParamUi::tryAssignParamControlHit (hit, node, kClassifier, p, true))
        return hit;
    return hit;
}

void setRunStatus (BuilderGraph::Node& node, const juce::String& message)
{
    node.rejectLastError.clear();
    node.rejectLastMessage = message;
    node.xdawnClassifierTrained = message.containsIgnoreCase ("trained");
}
void setRunError (BuilderGraph::Node& node, const juce::String& error)
{
    node.rejectLastMessage.clear();
    node.rejectLastError = error;
    node.xdawnClassifierTrained = false;
}
void setModelSpecPath (BuilderGraph::Node& node, const juce::File& jsonPath)
{
    node.xdawnClassifierSpecJsonPath = jsonPath.getFullPathName();
    node.xdawnClassifierTrained = false;
}

juce::String classifierKeyForNode (const BuilderGraph::Node& node)
{
    return kClassifierKeys[juce::jlimit (0, kClassifierCount - 1, node.xdawnClassifierType)];
}

juce::Point<int> modelOutPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    juce::ignoreUnused (recording);
    return BuilderGraphMlPorts::rightPortAtRow (node, 0, BuilderGraphMlPorts::computeBand (node, 0, 1, recording));
}
} // namespace BuilderGraphXdawnClassifier
