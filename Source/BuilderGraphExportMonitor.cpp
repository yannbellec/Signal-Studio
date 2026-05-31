#include "BuilderGraphExportMonitor.h"
#include "BuilderGraphExportData.h"

bool BuilderGraphExportMonitor::isExportSummaryMonitorToolNode (const BuilderGraph::Node& node)
{
    return BuilderGraphExportData::isExportSummaryMonitorToolNode (node);
}

BuilderExportRenderer::RenderOptions BuilderGraphExportMonitor::renderOptionsForNode (
    const BuilderGraph::Node& node)
{
    BuilderExportRenderer::RenderOptions opts;
    opts.showStatsOverlay = node.toolInstance.linked;
    return opts;
}

int BuilderGraphExportMonitor::exportSummaryMonitorPlotAreaHeight()
{
    return BuilderGraphExportData::exportPlotAreaHeight();
}

int BuilderGraphExportMonitor::exportSummaryMonitorParamRowCount()
{
    return BuilderGraphExportData::exMonLastParamIndex + 1;
}

int BuilderGraphExportMonitor::exportSummaryMonitorParamsPixelHeight (const BuilderGraph::Node& node)
{
    return BuilderGraphExportData::exportParamsPixelHeight (node);
}

int BuilderGraphExportMonitor::exportSummaryMonitorBodyPlotHeight (const BuilderGraph::Node& node)
{
    return BuilderGraphExportData::exportBodyPlotHeight (node);
}

std::vector<std::pair<juce::String, juce::String>> BuilderGraphExportMonitor::paramsRows (
    const BuilderGraph::Node& node)
{
    return BuilderGraphExportData::paramsRows (node);
}

juce::String BuilderGraphExportMonitor::paramLabel (const int paramIndex)
{
    return BuilderGraphExportData::paramLabel (paramIndex);
}

bool BuilderGraphExportMonitor::paramIsToggle (const int paramIndex)
{
    return BuilderGraphExportData::paramIsToggle (paramIndex);
}

juce::Rectangle<int> BuilderGraphExportMonitor::toggleBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    return BuilderGraphExportData::toggleBounds (node, paramIndex);
}

BuilderGraph::NotchParamHitResult BuilderGraphExportMonitor::findParamHit (const BuilderGraph::Node& node,
                                                                           const juce::Point<int> p)
{
    return BuilderGraphExportData::findParamHit (node, p);
}

void BuilderGraphExportMonitor::stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    BuilderGraphExportData::stepParam (node, paramIndex, next);
}

void BuilderGraphExportMonitor::syncExportSummaryMonitorNodeState (BuilderGraph::Node& node)
{
    BuilderGraphExportData::syncExportSummaryMonitorNodeState (node);
}
