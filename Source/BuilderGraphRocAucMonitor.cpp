#include "BuilderGraphRocAucMonitor.h"
#include "BuilderMonitorPlotRender.h"
#include "BuilderParamUi.h"

namespace
{
bool pathMatches (const BuilderGraph::Node& node, const char* segment)
{
    return node.sbuilderPath.containsIgnoreCase (segment);
}

juce::String curveKindLabel (const BuilderGraph::Node& node)
{
    return node.dlRocCurveKind != 0 ? "Precision-Recall" : "ROC";
}
} // namespace

bool BuilderGraphRocAucMonitor::isProbabilityMonitorToolNode (const BuilderGraph::Node& node)
{
    return isRocAucMonitorToolNode (node);
}

bool BuilderGraphRocAucMonitor::isRocAucMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("PROBABILITY MONITOR")
        || node.builtinId.equalsIgnoreCase ("ML PROBABILITY MONITOR"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("MlProbabilityMonitor"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Probability Monitor"))
        return true;
    if (node.builtinId.equalsIgnoreCase ("ROC AUC MONITOR")
        || node.builtinId.equalsIgnoreCase ("ROC & AUC MONITOR")
        || node.builtinId.equalsIgnoreCase ("ROC_AUC_MONITOR"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("ROC")
        && (node.toolInstance.name.containsIgnoreCase ("AUC") || node.toolInstance.name.containsIgnoreCase ("Monitor")))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("RocAucMonitor"))
        return true;
    return pathMatches (node, "roc-auc-monitor") || pathMatches (node, "probability-monitor");
}

int BuilderGraphRocAucMonitor::paramRowCount() { return rocLastParamIndex + 1; }

int BuilderGraphRocAucMonitor::paramsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < paramRowCount(); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

int BuilderGraphRocAucMonitor::plotAreaHeight()
{
    return BuilderMonitorPlotRender::universalMonitorPlotLayoutHeightPx;
}

int BuilderGraphRocAucMonitor::bodyPlotHeight (const BuilderGraph::Node& node)
{
    return paramsPixelHeight (node) + plotAreaHeight();
}

std::vector<std::pair<juce::String, juce::String>> BuilderGraphRocAucMonitor::paramsRows (
    const BuilderGraph::Node& node)
{
    return {
        { paramLabel (rocPredLinkParamIndex), node.mlPredInputFromNodeId >= 0 ? "Linked" : "-" },
        { paramLabel (rocTruthLinkParamIndex), node.mlTargetInputFromNodeId >= 0 ? "Linked" : "-" },
        { paramLabel (rocCurveKindParamIndex), curveKindLabel (node) },
        { paramLabel (rocConfidenceParamIndex), node.dlRocConfidenceBand ? "On" : "Off" },
    };
}

juce::String BuilderGraphRocAucMonitor::paramLabel (const int paramIndex)
{
    if (paramIndex == rocPredLinkParamIndex)
        return "PRED IN";
    if (paramIndex == rocTruthLinkParamIndex)
        return "TARGET IN";
    if (paramIndex == rocCurveKindParamIndex)
        return "Curve Type";
    if (paramIndex == rocConfidenceParamIndex)
        return "Bootstrap CI";
    return {};
}

bool BuilderGraphRocAucMonitor::paramIsLinkStatus (const int paramIndex)
{
    return paramIndex == rocPredLinkParamIndex || paramIndex == rocTruthLinkParamIndex;
}

bool BuilderGraphRocAucMonitor::paramIsToggle (const int paramIndex)
{
    return paramIndex == rocConfidenceParamIndex;
}

bool BuilderGraphRocAucMonitor::paramIsCycle (const int paramIndex)
{
    return paramIndex == rocCurveKindParamIndex;
}

juce::Rectangle<int> BuilderGraphRocAucMonitor::toggleBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    if (! paramIsToggle (paramIndex))
        return {};
    return BuilderGraph::paramControlBounds (node, paramIndex);
}

BuilderGraph::NotchParamHitResult BuilderGraphRocAucMonitor::findParamHit (const BuilderGraph::Node& node,
                                                                           const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (node.collapsed)
        return result;

    for (int i = 0; i < paramRowCount(); ++i)
    {
        if (paramIsToggle (i) && toggleBounds (node, i).contains (p))
        {
            result.paramIndex = i;
            result.kind = BuilderGraph::NotchParamHitKind::toggle;
            return result;
        }
        if (paramIsCycle (i) || paramIsLinkStatus (i))
        {
            if (BuilderParamUi::tryAssignParamControlHit (result, node, i, p, paramIsCycle (i)))
                return result;
        }
    }
    return result;
}

void BuilderGraphRocAucMonitor::stepParam (BuilderGraph::Node& node, const int paramIndex, const bool)
{
    if (paramIndex == rocCurveKindParamIndex)
        node.dlRocCurveKind = 1 - juce::jlimit (0, 1, node.dlRocCurveKind);
    else if (paramIndex == rocConfidenceParamIndex)
        node.dlRocConfidenceBand = ! node.dlRocConfidenceBand;
    if (paramIndex == rocCurveKindParamIndex || paramIndex == rocConfidenceParamIndex)
        node.rocAucMonitorJsonPath.clear();
}

void BuilderGraphRocAucMonitor::syncRocAucMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isRocAucMonitorToolNode (node))
        return;
    node.builtinId = "PROBABILITY MONITOR";
    node.toolInstance.name = "Probability Monitor";
    node.toolInstance.filterType = "MlProbabilityMonitor";
    node.toolInstance.linked = true;
    node.dlRocCurveKind = juce::jlimit (0, 1, node.dlRocCurveKind);
}

BuilderGraphRocAucMonitor::RenderOptions BuilderGraphRocAucMonitor::renderOptionsForNode (
    const BuilderGraph::Node& node)
{
    RenderOptions o;
    o.curveKind = node.dlRocCurveKind;
    o.confidenceBand = node.dlRocConfidenceBand;
    return o;
}
