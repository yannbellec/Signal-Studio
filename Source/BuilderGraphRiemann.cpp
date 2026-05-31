#include "BuilderGraphRiemann.h"
#include "BuilderGraphMlPorts.h"
#include "BuilderParamUi.h"

namespace BuilderGraphRiemann
{
namespace
{
bool pathMatches (const BuilderGraph::Node& node, const char* segment)
{
    return node.sbuilderPath.containsIgnoreCase (segment);
}

const char* kAlgorithms[] = { "MDM", "Tangent+LR", "Tangent+SVM" };
constexpr int kAlgorithmCount = 3;
const char* kMetrics[] = { "Riemann", "Log-Euclidean", "Kullback-Leibler" };
constexpr int kMetricCount = 3;
constexpr juce::uint32 kModelWireArgb = 0xffe8c040;
} // namespace

bool isRiemannClassifierToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("RIEMANNIAN CLASSIFIER")
        || node.builtinId.equalsIgnoreCase ("RIEMANN CLASSIFIER"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("RiemannClassifier"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Riemannian"))
        return ! node.toolInstance.name.containsIgnoreCase ("Manifold");
    return pathMatches (node, "riemannian-classifier");
}

bool emitsUntrainedModel (const BuilderGraph::Node& node)
{
    return isRiemannClassifierToolNode (node) && ! node.riemannModelTrained;
}

void syncRiemannNodeState (BuilderGraph::Node& node)
{
    if (! isRiemannClassifierToolNode (node))
        return;
    node.builtinId = "RIEMANNIAN CLASSIFIER";
    node.toolInstance.name = "Riemannian Classifier";
    node.toolInstance.filterType = "RiemannClassifier";
    node.riemannAlgorithm = juce::jlimit (0, kAlgorithmCount - 1, node.riemannAlgorithm);
    node.riemannMetric = juce::jlimit (0, kMetricCount - 1, node.riemannMetric);
    node.riemannModelTrained = false;
}

int algorithmIndex (const BuilderGraph::Node& node)
{
    return juce::jlimit (0, kAlgorithmCount - 1, node.riemannAlgorithm);
}

void stepAlgorithm (BuilderGraph::Node& node, const bool next)
{
    node.riemannAlgorithm = next ? (algorithmIndex (node) + 1) % kAlgorithmCount
                                : (algorithmIndex (node) + kAlgorithmCount - 1) % kAlgorithmCount;
}

juce::String algorithmLabel (const int index)
{
    const int i = juce::jlimit (0, kAlgorithmCount - 1, index);
    if (i == 0)
        return "mdm";
    if (i == 2)
        return "tangent_svm";
    return "tangent_lr";
}

int metricIndex (const BuilderGraph::Node& node)
{
    return juce::jlimit (0, kMetricCount - 1, node.riemannMetric);
}

void stepMetric (BuilderGraph::Node& node, const bool next)
{
    node.riemannMetric = next ? (metricIndex (node) + 1) % kMetricCount : (metricIndex (node) + kMetricCount - 1) % kMetricCount;
}

juce::String metricLabel (const int index)
{
    return kMetrics[juce::jlimit (0, kMetricCount - 1, index)];
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isRiemannClassifierToolNode (node))
        return {};
    return {
        { paramLabel (riemannAlgorithmParamIndex), kAlgorithms[(size_t) algorithmIndex (node)] },
        { paramLabel (riemannMetricParamIndex), metricLabel (metricIndex (node)) },
    };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    return isRiemannClassifierToolNode (node) ? riemannLastParamIndex + 1 : 0;
}

juce::String paramLabel (const int paramIndex)
{
    if (paramIndex == riemannAlgorithmParamIndex)
        return "Algorithm";
    if (paramIndex == riemannMetricParamIndex)
        return "Metric";
    return {};
}

bool paramIsDropdown (const int paramIndex)
{
    return paramIndex == riemannAlgorithmParamIndex || paramIndex == riemannMetricParamIndex;
}

int statusBannerHeight (const BuilderGraph::Node& node)
{
    return hasStatusBanner (node) ? 22 : 0;
}

bool hasStatusBanner (const BuilderGraph::Node& node)
{
    return isRiemannClassifierToolNode (node)
           && (node.rejectLastMessage.isNotEmpty() || node.rejectLastError.isNotEmpty());
}

juce::String statusBannerText (const BuilderGraph::Node& node)
{
    if (node.rejectLastError.isNotEmpty())
        return node.rejectLastError;
    return node.rejectLastMessage;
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
    node.rejectLastError.clear();
    node.rejectLastMessage = message;
    node.riemannModelTrained = message.containsIgnoreCase ("trained");
}

void setRunError (BuilderGraph::Node& node, const juce::String& error)
{
    node.rejectLastMessage.clear();
    node.rejectLastError = error;
    node.riemannModelTrained = false;
}

void setModelSpecPath (BuilderGraph::Node& node, const juce::File& jsonPath)
{
    node.riemannModelSpecJsonPath = jsonPath.getFullPathName();
    node.riemannModelTrained = false;
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (node.collapsed || ! isRiemannClassifierToolNode (node))
        return hit;
    for (int i = 0; i < paramRowCount (node); ++i)
    {
        if (paramIsDropdown (i) && BuilderGraph::paramControlBounds (node, i).contains (p))
        {
            hit.paramIndex = i;
            hit.kind = BuilderGraph::NotchParamHitKind::dropdown;
            return hit;
        }
    }
    return hit;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (paramIndex == riemannAlgorithmParamIndex)
        stepAlgorithm (node, next);
    else if (paramIndex == riemannMetricParamIndex)
        stepMetric (node, next);
}

juce::Point<int> modelOutPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    juce::ignoreUnused (recording);
    const auto band = BuilderGraphMlPorts::computeBand (node, 0, 1, recording);
    return BuilderGraphMlPorts::rightPortAtRow (node, 0, band);
}

juce::Colour modelWireColour() { return juce::Colour (kModelWireArgb); }
} // namespace BuilderGraphRiemann
