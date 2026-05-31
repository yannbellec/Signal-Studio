#include "BuilderGraphClassificationReportMonitor.h"
#include "BuilderMonitorPlotRender.h"

namespace
{
bool pathMatches (const BuilderGraph::Node& node, const char* segment)
{
    return node.sbuilderPath.containsIgnoreCase (segment);
}
} // namespace

bool BuilderGraphClassificationReportMonitor::isClassificationReportMonitorToolNode (
    const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("CLASSIFICATION REPORT")
        || node.builtinId.equalsIgnoreCase ("CLASSIFICATION REPORT MONITOR")
        || node.builtinId.equalsIgnoreCase ("CLASSIFICATION_REPORT_MONITOR"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Classification Report"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("ClassificationReportMonitor"))
        return true;
    return pathMatches (node, "classification-report-monitor");
}

int BuilderGraphClassificationReportMonitor::paramRowCount() { return 0; }

int BuilderGraphClassificationReportMonitor::paramsPixelHeight (const BuilderGraph::Node& node)
{
    juce::ignoreUnused (node);
    return 0;
}

int BuilderGraphClassificationReportMonitor::plotAreaHeight()
{
    return BuilderMonitorPlotRender::universalMonitorPlotLayoutHeightPx;
}

int BuilderGraphClassificationReportMonitor::bodyPlotHeight (const BuilderGraph::Node& node)
{
    return paramsPixelHeight (node) + plotAreaHeight();
}

std::vector<std::pair<juce::String, juce::String>> BuilderGraphClassificationReportMonitor::paramsRows (
    const BuilderGraph::Node& node)
{
    juce::ignoreUnused (node);
    return {};
}

juce::String BuilderGraphClassificationReportMonitor::paramLabel (const int paramIndex)
{
    juce::ignoreUnused (paramIndex);
    return {};
}

bool BuilderGraphClassificationReportMonitor::paramIsLinkStatus (const int paramIndex)
{
    juce::ignoreUnused (paramIndex);
    return false;
}

BuilderGraph::NotchParamHitResult BuilderGraphClassificationReportMonitor::findParamHit (
    const BuilderGraph::Node& node,
    const juce::Point<int> p)
{
    juce::ignoreUnused (node, p);
    return {};
}

void BuilderGraphClassificationReportMonitor::syncClassificationReportMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isClassificationReportMonitorToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "CLASSIFICATION REPORT";
    node.toolInstance.name = "Classification Report";
    node.toolInstance.filterType = "ClassificationReportMonitor";
    node.toolInstance.linked = true;
}
