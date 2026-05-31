#include "BuilderGraphConfusionMatrixMonitor.h"
#include "BuilderGraphMl.h"
#include "BuilderMonitorPlotRender.h"
#include "BuilderParamUi.h"

namespace
{
bool pathMatches (const BuilderGraph::Node& node, const char* segment)
{
    return node.sbuilderPath.containsIgnoreCase (segment);
}

bool matchesEvaluationId (const BuilderGraph::Node& node)
{
    if (node.builtinId.equalsIgnoreCase ("EVALUATION MONITOR")
        || node.builtinId.equalsIgnoreCase ("ML EVALUATION MONITOR"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("MlEvaluationMonitor"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Evaluation Monitor"))
        return true;
    return pathMatches (node, "evaluation-monitor");
}
} // namespace

bool BuilderGraphConfusionMatrixMonitor::isEvaluationMonitorToolNode (const BuilderGraph::Node& node)
{
    return isConfusionMatrixMonitorToolNode (node) || matchesEvaluationId (node);
}

bool BuilderGraphConfusionMatrixMonitor::isConfusionMatrixMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (matchesEvaluationId (node))
        return true;
    if (node.builtinId.equalsIgnoreCase ("CONFUSION MATRIX MONITOR")
        || node.builtinId.equalsIgnoreCase ("CONFUSION_MATRIX_MONITOR"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Confusion Matrix"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("ConfusionMatrixMonitor"))
        return true;
    return pathMatches (node, "confusion-matrix-monitor");
}

int BuilderGraphConfusionMatrixMonitor::paramRowCount() { return cmLastParamIndex + 1; }

int BuilderGraphConfusionMatrixMonitor::paramsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < paramRowCount(); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

int BuilderGraphConfusionMatrixMonitor::plotAreaHeight()
{
    return BuilderMonitorPlotRender::universalMonitorPlotLayoutHeightPx;
}

int BuilderGraphConfusionMatrixMonitor::bodyPlotHeight (const BuilderGraph::Node& node)
{
    return paramsPixelHeight (node) + plotAreaHeight();
}

std::vector<std::pair<juce::String, juce::String>> BuilderGraphConfusionMatrixMonitor::paramsRows (
    const BuilderGraph::Node& node)
{
    return {
        { paramLabel (cmPredLinkParamIndex), node.mlPredInputFromNodeId >= 0 ? "Linked" : "-" },
        { paramLabel (cmTruthLinkParamIndex), node.mlTargetInputFromNodeId >= 0 ? "Linked" : "-" },
        { paramLabel (cmThresholdParamIndex), juce::String (node.dlEvalDecisionThreshold, 2) },
        { paramLabel (cmDisplayFormatParamIndex), node.dlEvalShowPercent ? "Percentages" : "Counts" },
        { paramLabel (cmAccuracyParamIndex), node.dlEvalShowAccuracy ? "Show" : "Hide" },
        { paramLabel (cmF1ParamIndex), node.dlEvalShowF1 ? "Show" : "Hide" },
        { paramLabel (cmKappaParamIndex), node.dlEvalShowKappa ? "Show" : "Hide" },
    };
}

juce::String BuilderGraphConfusionMatrixMonitor::paramLabel (const int paramIndex)
{
    if (paramIndex == cmPredLinkParamIndex)
        return "PRED IN";
    if (paramIndex == cmTruthLinkParamIndex)
        return "TARGET IN";
    if (paramIndex == cmThresholdParamIndex)
        return "Decision Threshold";
    if (paramIndex == cmDisplayFormatParamIndex)
        return "Display Format";
    if (paramIndex == cmAccuracyParamIndex)
        return "Accuracy";
    if (paramIndex == cmF1ParamIndex)
        return "F1-Score";
    if (paramIndex == cmKappaParamIndex)
        return "Kappa";
    return {};
}

bool BuilderGraphConfusionMatrixMonitor::paramIsLinkStatus (const int paramIndex)
{
    return paramIndex == cmPredLinkParamIndex || paramIndex == cmTruthLinkParamIndex;
}

bool BuilderGraphConfusionMatrixMonitor::paramIsToggle (const int paramIndex)
{
    return paramIndex >= cmDisplayFormatParamIndex && paramIndex <= cmKappaParamIndex;
}

bool BuilderGraphConfusionMatrixMonitor::paramIsSlider (const int paramIndex)
{
    return paramIndex == cmThresholdParamIndex;
}

float BuilderGraphConfusionMatrixMonitor::sliderNormalised (const BuilderGraph::Node& node)
{
    return (node.dlEvalDecisionThreshold - 0.1f) / 0.8f;
}

void BuilderGraphConfusionMatrixMonitor::setThresholdFromSlider (BuilderGraph::Node& node, const float t)
{
    node.dlEvalDecisionThreshold = 0.1f + juce::jlimit (0.0f, 1.0f, t) * 0.8f;
    node.dlEvalMonitorJsonPath.clear();
    node.confusionMatrixMonitorJsonPath.clear();
}

juce::Rectangle<int> BuilderGraphConfusionMatrixMonitor::toggleBounds (const BuilderGraph::Node& node,
                                                                       const int paramIndex)
{
    if (! paramIsToggle (paramIndex))
        return {};
    return BuilderGraph::paramControlBounds (node, paramIndex);
}

BuilderGraph::NotchParamHitResult BuilderGraphConfusionMatrixMonitor::findParamHit (const BuilderGraph::Node& node,
                                                                                    const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (node.collapsed)
        return result;

    for (int i = 0; i < paramRowCount(); ++i)
    {
        if (paramIsSlider (i) && BuilderGraph::paramControlBounds (node, i).contains (p))
        {
            result.paramIndex = i;
            result.kind = BuilderGraph::NotchParamHitKind::slider;
            return result;
        }
        if (paramIsToggle (i) && toggleBounds (node, i).contains (p))
        {
            result.paramIndex = i;
            result.kind = BuilderGraph::NotchParamHitKind::toggle;
            return result;
        }
        if (paramIsLinkStatus (i))
        {
            if (BuilderParamUi::tryAssignParamControlHit (result, node, i, p, false))
                return result;
        }
    }
    return result;
}

void BuilderGraphConfusionMatrixMonitor::stepParam (BuilderGraph::Node& node, const int paramIndex, const bool)
{
    if (paramIndex == cmDisplayFormatParamIndex)
        node.dlEvalShowPercent = ! node.dlEvalShowPercent;
    else if (paramIndex == cmAccuracyParamIndex)
        node.dlEvalShowAccuracy = ! node.dlEvalShowAccuracy;
    else if (paramIndex == cmF1ParamIndex)
        node.dlEvalShowF1 = ! node.dlEvalShowF1;
    else if (paramIndex == cmKappaParamIndex)
        node.dlEvalShowKappa = ! node.dlEvalShowKappa;
    node.dlEvalMonitorJsonPath.clear();
    node.confusionMatrixMonitorJsonPath.clear();
}

BuilderConfusionMatrixRenderer::RenderOptions BuilderGraphConfusionMatrixMonitor::renderOptionsForNode (
    const BuilderGraph::Node& node)
{
    BuilderConfusionMatrixRenderer::RenderOptions opts;
    opts.showPercentInCells = node.dlEvalShowPercent;
    opts.overlayAccuracy = node.dlEvalShowAccuracy;
    opts.overlayF1 = node.dlEvalShowF1;
    opts.overlayKappa = node.dlEvalShowKappa;
    return opts;
}

void BuilderGraphConfusionMatrixMonitor::syncConfusionMatrixMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isConfusionMatrixMonitorToolNode (node))
        return;
    if (matchesEvaluationId (node))
    {
        node.builtinId = "EVALUATION MONITOR";
        node.toolInstance.name = "Evaluation Monitor";
        node.toolInstance.filterType = "MlEvaluationMonitor";
    }
    else
    {
        node.builtinId = "EVALUATION MONITOR";
        node.toolInstance.name = "Evaluation Monitor";
        node.toolInstance.filterType = "MlEvaluationMonitor";
    }
    node.toolInstance.linked = true;
}

void BuilderGraphConfusionMatrixMonitor::syncEvaluationMonitorNodeState (BuilderGraph::Node& node)
{
    syncConfusionMatrixMonitorNodeState (node);
}
