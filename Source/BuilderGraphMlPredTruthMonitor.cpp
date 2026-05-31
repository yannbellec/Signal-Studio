#include "BuilderGraphMlPredTruthMonitor.h"
#include "BuilderGraphConfusionMatrixMonitor.h"
#include "BuilderGraphClassificationReportMonitor.h"
#include "BuilderGraphRocAucMonitor.h"
#include "BuilderGraphMl.h"
#include "BuilderGraphDl.h"

namespace BuilderGraphMlPredTruthMonitor
{
bool isMlPredTruthMonitorToolNode (const BuilderGraph::Node& node)
{
    return BuilderGraphConfusionMatrixMonitor::isConfusionMatrixMonitorToolNode (node)
           || BuilderGraphClassificationReportMonitor::isClassificationReportMonitorToolNode (node)
           || BuilderGraphRocAucMonitor::isRocAucMonitorToolNode (node);
}

namespace
{
int leftInputSlotY (const BuilderGraph::Node& node, const int slotIndex, const Recording* recording)
{
    const int top = mlPortBandTopY (node, recording);
    const int stripH = mlPortStripHeight (node, recording);
    constexpr int portCount = 2;
    return portCount <= 1 ? top + stripH / 2
                          : top + 10 + (slotIndex * (stripH - 20)) / juce::jmax (1, portCount - 1);
}
} // namespace

int mlPortBandTopY (const BuilderGraph::Node& node, const Recording* recording)
{
    juce::ignoreUnused (recording);
    const int bodyH = BuilderGraph::headerHeight + BuilderGraph::outPortRowHeight + BuilderGraph::bodyTopGap
                        + BuilderGraph::paramBodyHeightForNode (node, recording) + BuilderGraph::cardPaddingBottom;
    return node.position.y + bodyH;
}

int mlPortStripHeight (const BuilderGraph::Node& node, const Recording* recording)
{
    juce::ignoreUnused (node, recording);
    return 58;
}

juce::Point<int> predInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    return { node.position.x + 28, leftInputSlotY (node, 0, recording) };
}

juce::Point<int> truthInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    return { node.position.x + 28, leftInputSlotY (node, 1, recording) };
}

juce::String linkBlockedReasonPred (const BuilderGraph& graph, const int targetId, const int sourceId,
                                    const int sourceOutPort)
{
    const auto* target = graph.findNode (targetId);
    const auto* src = graph.findNode (sourceId);
    if (target == nullptr || src == nullptr)
        return "Invalid nodes.";
    if (! isMlPredTruthMonitorToolNode (*target))
        return "Target is not an ML metrics monitor.";
    if (! BuilderGraphMl::canEmitMlTargetOut (*src))
        return "Source has no TARGET OUT.";
    if (sourceOutPort < 0 || sourceOutPort >= BuilderGraphMl::mlTargetOutPortCount (*src))
        return "Invalid TARGET OUT port.";
    if (BuilderGraphMl::cardKind (*src) == BuilderGraphMl::CardKind::modelPredict)
        return {};
    if (BuilderGraphDl::cardKind (*src) == BuilderGraphDl::CardKind::neuralNetPredict)
        return {};
    return "PRED IN expects Neural Net Predict or Model Predict.";
    if (sourceId == targetId)
        return "Cannot link a node to itself.";
    return {};
}

juce::String linkBlockedReasonTruth (const BuilderGraph& graph, const int targetId, const int sourceId,
                                     const int sourceOutPort)
{
    const auto* target = graph.findNode (targetId);
    const auto* src = graph.findNode (sourceId);
    if (target == nullptr || src == nullptr)
        return "Invalid nodes.";
    if (! isMlPredTruthMonitorToolNode (*target))
        return "Target is not an ML metrics monitor.";
    if (! BuilderGraphMl::canEmitMlTargetOut (*src))
        return "Source has no TARGET OUT.";
    if (sourceOutPort < 0 || sourceOutPort >= BuilderGraphMl::mlTargetOutPortCount (*src))
        return "Invalid TARGET OUT port.";
    if (BuilderGraphMl::cardKind (*src) == BuilderGraphMl::CardKind::trainTestSplit && sourceOutPort != 1)
        return "TRUTH IN expects y_test (port 1) from Train/Test Split.";
    if (sourceId == targetId)
        return "Cannot link a node to itself.";
    return {};
}
} // namespace BuilderGraphMlPredTruthMonitor
