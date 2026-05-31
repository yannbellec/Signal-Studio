#include "BuilderGraphFbcspClassifier.h"
#include "BuilderGraphMlPorts.h"
#include "BuilderParamUi.h"

namespace BuilderGraphFbcspClassifier
{
namespace
{
constexpr int kMComponents = 0;
constexpr int kSelection = 1;
constexpr int kKFeatures = 2;
constexpr int kClassifier = 3;
constexpr int kLast = 3;

const char* kSelections[] = { "MIBIF (Mutual Information)", "ANOVA F-Value", "Lasso (L1)" };
constexpr int kSelectionCount = 3;
const char* kSelectionKeys[] = { "mibif", "anova", "lasso" };

const char* kClassifiers[] = { "SVM (Linear)", "LDA", "XGBoost" };
constexpr int kClassifierCount = 3;
const char* kClassifierKeys[] = { "svm", "lda", "xgboost" };

constexpr juce::uint32 kModelWireArgb = 0xffe8c040;
} // namespace

bool isFbcspClassifierToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("FBCSP CLASSIFIER"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("FbcspClassifier"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("FBCSP"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("fbcsp-classifier");
}

bool emitsUntrainedModel (const BuilderGraph::Node& node)
{
    return isFbcspClassifierToolNode (node) && ! node.fbcspModelTrained;
}

void syncNodeState (BuilderGraph::Node& node)
{
    if (! isFbcspClassifierToolNode (node))
        return;
    node.builtinId = "FBCSP CLASSIFIER";
    node.toolInstance.name = "FBCSP Classifier";
    node.toolInstance.filterType = "FbcspClassifier";
    node.fbcspMComponents = juce::jlimit (1, 16, node.fbcspMComponents > 0 ? node.fbcspMComponents : 4);
    node.fbcspFeatureSelection = juce::jlimit (0, kSelectionCount - 1, node.fbcspFeatureSelection);
    node.fbcspFeaturesToKeep = juce::jlimit (2, 64, node.fbcspFeaturesToKeep > 0 ? node.fbcspFeaturesToKeep : 10);
    node.fbcspFinalClassifier = juce::jlimit (0, kClassifierCount - 1, node.fbcspFinalClassifier);
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isFbcspClassifierToolNode (node))
        return {};
    return {
        { paramLabel (kMComponents), juce::String (node.fbcspMComponents) },
        { paramLabel (kSelection), kSelections[juce::jlimit (0, kSelectionCount - 1, node.fbcspFeatureSelection)] },
        { paramLabel (kKFeatures), juce::String (node.fbcspFeaturesToKeep) },
        { paramLabel (kClassifier), kClassifiers[juce::jlimit (0, kClassifierCount - 1, node.fbcspFinalClassifier)] },
    };
}

int paramRowCount (const BuilderGraph::Node& node) { return isFbcspClassifierToolNode (node) ? kLast + 1 : 0; }

juce::String paramLabel (const int i)
{
    if (i == kMComponents) return "CSP Components (m)";
    if (i == kSelection) return "Feature Selection Method";
    if (i == kKFeatures) return "Features to Keep (k)";
    if (i == kClassifier) return "Final Classifier";
    return {};
}

bool paramIsCycle (const int i) { return i == kSelection || i == kClassifier; }
bool paramSliderEnabled (const int i) { return i == kMComponents || i == kKFeatures; }

float sliderNormalised (const BuilderGraph::Node& node, const int i)
{
    if (i == kMComponents) return (float) (node.fbcspMComponents - 1) / 15.0f;
    if (i == kKFeatures) return (float) (node.fbcspFeaturesToKeep - 2) / 62.0f;
    return 0.5f;
}

void setSliderFromNormalised (BuilderGraph::Node& node, const int i, const float t)
{
    const float u = juce::jlimit (0.0f, 1.0f, t);
    if (i == kMComponents) node.fbcspMComponents = 1 + (int) std::lround (u * 15.0f);
    if (i == kKFeatures) node.fbcspFeaturesToKeep = 2 + (int) std::lround (u * 62.0f);
    node.fbcspModelSpecJsonPath.clear();
    node.fbcspModelTrained = false;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (paramIndex == kSelection)
        node.fbcspFeatureSelection = next ? (node.fbcspFeatureSelection + 1) % kSelectionCount
                                          : (node.fbcspFeatureSelection + kSelectionCount - 1) % kSelectionCount;
    else if (paramIndex == kClassifier)
        node.fbcspFinalClassifier = next ? (node.fbcspFinalClassifier + 1) % kClassifierCount
                                         : (node.fbcspFinalClassifier + kClassifierCount - 1) % kClassifierCount;
    node.fbcspModelSpecJsonPath.clear();
    node.fbcspModelTrained = false;
}

juce::String selectionKeyForNode (const BuilderGraph::Node& node)
{
    return kSelectionKeys[juce::jlimit (0, kSelectionCount - 1, node.fbcspFeatureSelection)];
}
juce::String classifierKeyForNode (const BuilderGraph::Node& node)
{
    return kClassifierKeys[juce::jlimit (0, kClassifierCount - 1, node.fbcspFinalClassifier)];
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (! isFbcspClassifierToolNode (node) || node.collapsed)
        return hit;
    for (int i = 0; i <= kLast; ++i)
    {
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
    node.rejectLastError.clear();
    node.rejectLastMessage = message;
    node.fbcspModelTrained = message.containsIgnoreCase ("trained");
}
void setRunError (BuilderGraph::Node& node, const juce::String& error)
{
    node.rejectLastMessage.clear();
    node.rejectLastError = error;
    node.fbcspModelTrained = false;
}
void setModelSpecPath (BuilderGraph::Node& node, const juce::File& jsonPath)
{
    node.fbcspModelSpecJsonPath = jsonPath.getFullPathName();
    node.fbcspModelTrained = false;
}

juce::Point<int> modelOutPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    juce::ignoreUnused (recording);
    return BuilderGraphMlPorts::rightPortAtRow (node, 0, BuilderGraphMlPorts::computeBand (node, 0, 1, recording));
}
} // namespace BuilderGraphFbcspClassifier
