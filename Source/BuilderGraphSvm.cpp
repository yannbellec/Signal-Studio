#include "BuilderGraphSvm.h"
#include "BuilderParamUi.h"

namespace BuilderGraphSvm
{
namespace
{
bool pathMatches (const BuilderGraph::Node& node, const char* segment)
{
    return node.sbuilderPath.containsIgnoreCase (segment);
}

const char* kKernels[] = { "Linear", "RBF", "Poly" };
constexpr int kKernelCount = 3;

const char* kGammas[] = { "Scale", "Auto" };
constexpr int kGammaCount = 2;

constexpr juce::uint32 kModelWireArgb = 0xffe8c040;
} // namespace

bool isSvmToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("SVM")
        || node.builtinId.equalsIgnoreCase ("SUPPORT VECTOR MACHINE"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Support Vector")
        && ! node.toolInstance.name.containsIgnoreCase ("Train"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("SvmClassifier"))
        return true;
    return pathMatches (node, "svm.sbuilder");
}

bool isSvmTrainToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("SVM TRAIN")
        || node.builtinId.equalsIgnoreCase ("SVM_TRAIN"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("SVM Train"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("SvmTrain"))
        return true;
    return pathMatches (node, "svm-train");
}

bool emitsUntrainedModel (const BuilderGraph::Node& node)
{
    return isSvmToolNode (node) && ! node.svmModelTrained;
}

bool acceptsModelInput (const BuilderGraph::Node& node)
{
    return isSvmTrainToolNode (node);
}

void syncSvmNodeState (BuilderGraph::Node& node)
{
    if (! isSvmToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "SVM";
    node.toolInstance.name = "SVM";
    node.toolInstance.filterType = "SvmClassifier";
    node.toolInstance.order = 0;
    node.toolInstance.orderLow = juce::jlimit (0, kKernelCount - 1, node.toolInstance.orderLow);
    if (node.toolInstance.gain < kCMin || node.toolInstance.gain > kCMax)
        node.toolInstance.gain = 1.0f;
    node.svmModelTrained = false;
}

void syncSvmTrainNodeState (BuilderGraph::Node& node)
{
    if (! isSvmTrainToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "SVM TRAIN";
    node.toolInstance.name = "SVM Train";
    node.toolInstance.filterType = "SvmTrain";
}

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph*)
{
    juce::DynamicObject::Ptr o (new juce::DynamicObject());
    if (isSvmToolNode (node))
    {
        o->setProperty ("kernel", kernelLabel (kernelIndex (node)).toLowerCase());
        o->setProperty ("C", penaltyC (node));
        if (kernelIndex (node) == 1)
            o->setProperty ("gamma", gammaLabel (gammaIndex (node)).toLowerCase());
        o->setProperty ("sklearn", "sklearn.svm.SVC");
        o->setProperty ("trained", node.svmModelTrained);
        if (node.svmModelSpecJsonPath.isNotEmpty())
            o->setProperty ("model_spec_path", node.svmModelSpecJsonPath);
        if (node.svmTrainedModelPath.isNotEmpty())
            o->setProperty ("model_path", node.svmTrainedModelPath);
    }
    else if (isSvmTrainToolNode (node))
    {
        o->setProperty ("role", "fit");
        o->setProperty ("model_input_node", node.modelInputFromNodeId);
    }
    return juce::var (o.get());
}

int kernelIndex (const BuilderGraph::Node& node)
{
    return juce::jlimit (0, kKernelCount - 1, node.toolInstance.orderLow);
}

void stepKernel (BuilderGraph::Node& node, const bool next)
{
    node.toolInstance.orderLow = next ? (kernelIndex (node) + 1) % kKernelCount
                                    : (kernelIndex (node) + kKernelCount - 1) % kKernelCount;
}

juce::String kernelLabel (const int index)
{
    return kKernels[juce::jlimit (0, kKernelCount - 1, index)];
}

float penaltyC (const BuilderGraph::Node& node)
{
    return juce::jlimit (kCMin, kCMax, node.toolInstance.gain);
}

void setPenaltyC (BuilderGraph::Node& node, const float c)
{
    node.toolInstance.gain = juce::jlimit (kCMin, kCMax, c);
}

void stepPenaltyC (BuilderGraph::Node& node, const bool next)
{
    setPenaltyC (node, penaltyC (node) + (next ? kCStep : -kCStep));
}

void setPenaltyCFromSliderNormalised (BuilderGraph::Node& node, const float normalised01)
{
    const float t = juce::jlimit (0.0f, 1.0f, normalised01);
    const int steps = (int) std::lround ((kCMax - kCMin) / kCStep);
    const int idx = juce::jlimit (0, steps, (int) std::lround (t * (float) steps));
    setPenaltyC (node, kCMin + (float) idx * kCStep);
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (isSvmTrainToolNode (node))
        return { { "Model IN", node.modelInputFromNodeId >= 0 ? "Linked" : "-" },
                 { "Data IN", node.inputFromNodeId >= 0 ? "Linked" : "-" } };
    if (! isSvmToolNode (node))
        return {};
    std::vector<std::pair<juce::String, juce::String>> rows;
    rows.push_back ({ paramLabel (svmKernelParamIndex), kernelLabel (kernelIndex (node)) });
    rows.push_back ({ paramLabel (svmCPenaltyParamIndex), juce::String (penaltyC (node), 1) });
    if (kernelIndex (node) == 1)
        rows.push_back ({ paramLabel (svmGammaParamIndex), gammaLabel (gammaIndex (node)) });
    return rows;
}

int paramRowCount (const BuilderGraph::Node& node)
{
    if (isSvmToolNode (node))
        return kernelIndex (node) == 1 ? svmLastParamIndex + 1 : svmCPenaltyParamIndex + 1;
    if (isSvmTrainToolNode (node))
        return 2;
    return 0;
}

juce::String paramLabel (const int paramIndex)
{
    if (paramIndex == svmKernelParamIndex)
        return "Kernel";
    if (paramIndex == svmCPenaltyParamIndex)
        return "C (Penalty)";
    if (paramIndex == svmGammaParamIndex)
        return "Gamma";
    return {};
}

int gammaIndex (const BuilderGraph::Node& node)
{
    return juce::jlimit (0, kGammaCount - 1, node.mlGammaIndex);
}

void stepGamma (BuilderGraph::Node& node, const bool next)
{
    node.mlGammaIndex = next ? (gammaIndex (node) + 1) % kGammaCount
                            : (gammaIndex (node) + kGammaCount - 1) % kGammaCount;
}

juce::String gammaLabel (const int index)
{
    return kGammas[juce::jlimit (0, kGammaCount - 1, index)];
}

bool paramIsDropdown (const int paramIndex)
{
    return paramIndex == svmKernelParamIndex || paramIndex == svmGammaParamIndex;
}

bool paramIsSlider (const int paramIndex)
{
    return paramIndex == svmCPenaltyParamIndex;
}

int statusBannerHeight (const BuilderGraph::Node& node)
{
    return hasStatusBanner (node) ? 20 : 0;
}

bool hasStatusBanner (const BuilderGraph::Node& node)
{
    return (isSvmToolNode (node) || isSvmTrainToolNode (node))
           && (node.rejectLastError.isNotEmpty() || node.rejectLastMessage.isNotEmpty());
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
}

void setRunError (BuilderGraph::Node& node, const juce::String& error)
{
    node.rejectLastError = error;
    node.rejectLastMessage.clear();
}

void clearStatusBanner (BuilderGraph::Node& node)
{
    node.rejectLastError.clear();
    node.rejectLastMessage.clear();
}

void setModelSpecPath (BuilderGraph::Node& node, const juce::File& jsonPath)
{
    node.svmModelSpecJsonPath = jsonPath.getFullPathName();
    node.svmModelTrained = false;
}

void setTrainedModelPath (BuilderGraph::Node& node, const juce::File& joblibPath)
{
    node.svmTrainedModelPath = joblibPath.getFullPathName();
    node.svmModelTrained = true;
}

juce::Rectangle<int> sliderBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    if (! paramIsSlider (paramIndex))
        return {};
    return BuilderGraph::paramControlBounds (node, paramIndex).reduced (2, 5);
}

float sliderNormalised (const BuilderGraph::Node& node)
{
    return (penaltyC (node) - kCMin) / (kCMax - kCMin);
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (node.collapsed || ! isSvmToolNode (node))
        return result;

    const int lastIdx = kernelIndex (node) == 1 ? svmLastParamIndex : svmCPenaltyParamIndex;
    for (int i = 0; i <= lastIdx; ++i)
    {
        if (paramIsSlider (i))
        {
            if (sliderBounds (node, i).contains (p))
            {
                result.paramIndex = i;
                result.kind = BuilderGraph::NotchParamHitKind::slider;
                return result;
            }
            continue;
        }
        if (BuilderParamUi::tryAssignParamControlHit (result, node, i, p, paramIsDropdown (i)))
            return result;
    }
    return result;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    switch (paramIndex)
    {
        case svmKernelParamIndex:
            stepKernel (node, next);
            break;
        case svmCPenaltyParamIndex:
            stepPenaltyC (node, next);
            break;
        case svmGammaParamIndex:
            stepGamma (node, next);
            break;
        default:
            break;
    }
    syncSvmNodeState (node);
}

juce::Point<int> modelOutPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    juce::ignoreUnused (recording);
    if (node.collapsed)
        return { node.position.x + BuilderGraph::cardWidth - 28, node.position.y + BuilderGraph::headerHeight / 2 };
    const int cardH = BuilderGraph::cardHeightForNode (node, recording);
    const int y = node.position.y + cardH - BuilderGraph::footerHeight - BuilderGraph::viewPortRowHeight / 2;
    return { node.position.x + BuilderGraph::cardWidth - 36, y };
}

juce::Point<int> modelInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    juce::ignoreUnused (recording);
    if (node.collapsed)
        return { node.position.x + 28, node.position.y + BuilderGraph::headerHeight / 2 };
    const int cardH = BuilderGraph::cardHeightForNode (node, recording);
    const int y = node.position.y + cardH - BuilderGraph::footerHeight - BuilderGraph::viewPortRowHeight / 2;
    return { node.position.x + 36, y };
}

juce::Colour modelWireColour()
{
    return juce::Colour (kModelWireArgb);
}
} // namespace BuilderGraphSvm
