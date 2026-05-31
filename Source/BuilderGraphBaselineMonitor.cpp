#include "BuilderGraphBaselineMonitor.h"
#include "BuilderGraphBaseline.h"

bool BuilderGraphBaselineMonitor::isBaselineCorrectionSummaryMonitorToolNode (const BuilderGraph::Node& node)
{
    return BuilderGraphBaseline::isBaselineCorrectionSummaryMonitorToolNode (node);
}

BuilderBaselineRenderer::RenderOptions BuilderGraphBaselineMonitor::renderOptionsForNode (
    const BuilderGraph::Node& node)
{
    BuilderBaselineRenderer::RenderOptions o;
    o.preferCachedPng = node.toolInstance.zeroPhase;
    o.showStatsOverlay = node.toolInstance.linked;
    return o;
}

int BuilderGraphBaselineMonitor::baselineCorrectionSummaryMonitorPlotAreaHeight()
{
    return BuilderGraphBaseline::baselineCorrectionPlotAreaHeight();
}

int BuilderGraphBaselineMonitor::baselineCorrectionSummaryMonitorParamRowCount()
{
    return BuilderGraphBaseline::blMonLastParamIndex + 1;
}

int BuilderGraphBaselineMonitor::baselineCorrectionSummaryMonitorParamsPixelHeight (const BuilderGraph::Node& node)
{
    return BuilderGraphBaseline::baselineCorrectionParamsPixelHeight (node);
}

int BuilderGraphBaselineMonitor::baselineCorrectionSummaryMonitorBodyPlotHeight (const BuilderGraph::Node& node)
{
    return BuilderGraphBaseline::baselineCorrectionBodyPlotHeight (node);
}

std::vector<std::pair<juce::String, juce::String>> BuilderGraphBaselineMonitor::paramsRows (
    const BuilderGraph::Node& node)
{
    return BuilderGraphBaseline::paramsRows (node);
}

juce::String BuilderGraphBaselineMonitor::paramLabel (const int paramIndex)
{
    return BuilderGraphBaseline::paramLabel (paramIndex);
}

bool BuilderGraphBaselineMonitor::paramIsToggle (const int paramIndex)
{
    return BuilderGraphBaseline::paramIsToggle (paramIndex);
}

juce::Rectangle<int> BuilderGraphBaselineMonitor::toggleBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    return BuilderGraphBaseline::toggleBounds (node, paramIndex);
}

BuilderGraph::NotchParamHitResult BuilderGraphBaselineMonitor::findParamHit (const BuilderGraph::Node& node,
                                                                               const juce::Point<int> p)
{
    return BuilderGraphBaseline::findParamHit (node, p);
}

void BuilderGraphBaselineMonitor::stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    BuilderGraphBaseline::stepParam (node, paramIndex, next, nullptr);
}

void BuilderGraphBaselineMonitor::syncBaselineCorrectionSummaryMonitorNodeState (BuilderGraph::Node& node)
{
    BuilderGraphBaseline::syncBaselineCorrectionSummaryMonitorNodeState (node);
}
