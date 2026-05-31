#include "BuilderGraphAdversarialFit.h"
#include "BuilderGraphMlPorts.h"
#include "BuilderParamUi.h"

namespace BuilderGraphAdversarialFit
{
namespace
{
constexpr int kDiscSteps = 0;
constexpr int kGpWeight = 1;
constexpr int kBatch = 2;
constexpr int kEpochs = 3;
constexpr int kLr = 4;
constexpr int kLast = 4;
} // namespace

bool isAdversarialFitToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("ADVERSARIAL FIT"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("DlAdversarialFit"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Adversarial Fit"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("adversarial-fit");
}

bool acceptsMlDataInput (const BuilderGraph::Node& node) { return isAdversarialFitToolNode (node); }
bool acceptsGeneratorModelInput (const BuilderGraph::Node& node) { return isAdversarialFitToolNode (node); }
bool canEmitGeneratorModelOut (const BuilderGraph::Node& node) { return isAdversarialFitToolNode (node); }

void syncAdversarialFitNodeState (BuilderGraph::Node& node)
{
    if (! isAdversarialFitToolNode (node))
        return;
    node.builtinId = "ADVERSARIAL FIT";
    node.toolInstance.name = "Adversarial Fit";
    node.toolInstance.filterType = "DlAdversarialFit";
    node.genAdvDiscriminatorSteps = juce::jlimit (1, 20, node.genAdvDiscriminatorSteps > 0 ? node.genAdvDiscriminatorSteps : 5);
    node.genAdvGradientPenalty = juce::jlimit (0.1f, 50.0f, node.genAdvGradientPenalty > 0 ? node.genAdvGradientPenalty : 10.0f);
    if (node.dlBatchSize <= 0) node.dlBatchSize = 16;
    if (node.dlMaxEpochs <= 0) node.dlMaxEpochs = 50;
    if (node.dlLearningRate <= 0) node.dlLearningRate = 0.0002f;
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isAdversarialFitToolNode (node))
        return {};
    return {
        { paramLabel (kDiscSteps), juce::String (node.genAdvDiscriminatorSteps) },
        { paramLabel (kGpWeight), juce::String (node.genAdvGradientPenalty, 1) },
        { paramLabel (kBatch), juce::String (node.dlBatchSize) },
        { paramLabel (kEpochs), juce::String (node.dlMaxEpochs) },
        { paramLabel (kLr), juce::String (node.dlLearningRate, 4) },
    };
}

int paramRowCount (const BuilderGraph::Node& node) { return isAdversarialFitToolNode (node) ? kLast + 1 : 0; }

juce::String paramLabel (const int i)
{
    if (i == kDiscSteps) return "Discriminator Steps";
    if (i == kGpWeight) return "Gradient Penalty Weight";
    if (i == kBatch) return "Batch Size";
    if (i == kEpochs) return "Max Epochs";
    if (i == kLr) return "Learning Rate";
    return {};
}

bool paramSliderEnabled (const int i) { return i == kDiscSteps || i == kGpWeight || i == kBatch || i == kEpochs || i == kLr; }

float sliderNormalised (const BuilderGraph::Node& node, const int i)
{
    if (i == kDiscSteps) return (float) (node.genAdvDiscriminatorSteps - 1) / 19.0f;
    if (i == kGpWeight) return (node.genAdvGradientPenalty - 0.1f) / 49.9f;
    if (i == kBatch) return (float) (node.dlBatchSize - 4) / 124.0f;
    if (i == kEpochs) return (float) (node.dlMaxEpochs - 10) / 490.0f;
    if (i == kLr) return (node.dlLearningRate - 0.00001f) / 0.00999f;
    return 0.5f;
}

void setSliderFromNormalised (BuilderGraph::Node& node, const int i, const float t)
{
    const float u = juce::jlimit (0.0f, 1.0f, t);
    if (i == kDiscSteps) node.genAdvDiscriminatorSteps = 1 + (int) std::lround (u * 19.0f);
    if (i == kGpWeight) node.genAdvGradientPenalty = 0.1f + u * 49.9f;
    if (i == kBatch) node.dlBatchSize = 4 + (int) std::lround (u * 124.0f);
    if (i == kEpochs) node.dlMaxEpochs = 10 + (int) std::lround (u * 490.0f);
    if (i == kLr) node.dlLearningRate = 0.00001f + u * 0.00999f;
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (! isAdversarialFitToolNode (node) || node.collapsed)
        return hit;
    for (int i = 0; i <= kLast; ++i)
        if (paramSliderEnabled (i) && BuilderGraph::paramControlBounds (node, i).contains (p))
        {
            hit.paramIndex = i;
            hit.kind = BuilderGraph::NotchParamHitKind::slider;
            return hit;
        }
    return hit;
}

juce::Point<int> dataInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    return BuilderGraphMlPorts::leftPortAtRow (node, 0, BuilderGraphMlPorts::computeBand (node, 2, 1, recording));
}
juce::Point<int> generatorModelInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    return BuilderGraphMlPorts::leftPortAtRow (node, 1, BuilderGraphMlPorts::computeBand (node, 2, 1, recording));
}
juce::Point<int> generatorModelOutPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    return BuilderGraphMlPorts::rightPortAtRow (node, 0, BuilderGraphMlPorts::computeBand (node, 2, 1, recording));
}
} // namespace BuilderGraphAdversarialFit
