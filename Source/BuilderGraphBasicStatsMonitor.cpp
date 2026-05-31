#include "BuilderGraphBasicStatsMonitor.h"
#include "BuilderGraphBasicStats.h"

bool BuilderGraphBasicStatsMonitor::isBasicStatsReportMonitorToolNode (const BuilderGraph::Node& node)
{
    return BuilderGraphBasicStats::isBasicStatsReportMonitorToolNode (node);
}

BuilderBasicStatsReportRenderer::RenderOptions BuilderGraphBasicStatsMonitor::renderOptionsForNode (
    const BuilderGraph::Node& node)
{
    BuilderBasicStatsReportRenderer::RenderOptions opts;
    opts.showGauge = node.toolInstance.linked;
    return opts;
}

int BuilderGraphBasicStatsMonitor::basicStatsReportMonitorPlotAreaHeight()
{
    return BuilderGraphBasicStats::basicStatsPlotAreaHeight();
}

int BuilderGraphBasicStatsMonitor::basicStatsReportMonitorParamRowCount()
{
    return BuilderGraphBasicStats::bsMonLastParamIndex + 1;
}

int BuilderGraphBasicStatsMonitor::basicStatsReportMonitorParamsPixelHeight (const BuilderGraph::Node& node)
{
    return BuilderGraphBasicStats::basicStatsParamsPixelHeight (node);
}

int BuilderGraphBasicStatsMonitor::basicStatsReportMonitorBodyPlotHeight (const BuilderGraph::Node& node)
{
    return BuilderGraphBasicStats::basicStatsBodyPlotHeight (node);
}

std::vector<std::pair<juce::String, juce::String>> BuilderGraphBasicStatsMonitor::paramsRows (
    const BuilderGraph::Node& node)
{
    return BuilderGraphBasicStats::paramsRows (node);
}

juce::String BuilderGraphBasicStatsMonitor::paramLabel (const int paramIndex)
{
    return BuilderGraphBasicStats::paramLabel (paramIndex);
}

bool BuilderGraphBasicStatsMonitor::paramIsToggle (const int paramIndex)
{
    return BuilderGraphBasicStats::paramIsToggle (paramIndex);
}

juce::Rectangle<int> BuilderGraphBasicStatsMonitor::toggleBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    return BuilderGraphBasicStats::toggleBounds (node, paramIndex);
}

BuilderGraph::NotchParamHitResult BuilderGraphBasicStatsMonitor::findParamHit (const BuilderGraph::Node& node,
                                                                               const juce::Point<int> p)
{
    return BuilderGraphBasicStats::findParamHit (node, p);
}

void BuilderGraphBasicStatsMonitor::stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    BuilderGraphBasicStats::stepParam (node, paramIndex, next);
}

void BuilderGraphBasicStatsMonitor::syncBasicStatsReportMonitorNodeState (BuilderGraph::Node& node)
{
    BuilderGraphBasicStats::syncBasicStatsReportMonitorNodeState (node);
}
