#include "BuilderGraphForwardModelMonitor.h"
#include "BuilderGraphForwardModel.h"

bool BuilderGraphForwardModelMonitor::isForwardModelSummaryMonitorToolNode (const BuilderGraph::Node& node)
{
    return BuilderGraphForwardModel::isForwardModelSummaryMonitorToolNode (node);
}

BuilderForwardModelRenderer::RenderOptions BuilderGraphForwardModelMonitor::renderOptionsForNode (
    const BuilderGraph::Node& node)
{
    BuilderForwardModelRenderer::RenderOptions o;
    o.preferCachedPng = node.toolInstance.zeroPhase;
    o.showStatsOverlay = node.toolInstance.linked;
    return o;
}

int BuilderGraphForwardModelMonitor::forwardModelSummaryMonitorPlotAreaHeight()
{
    return BuilderGraphForwardModel::forwardModelPlotAreaHeight();
}

int BuilderGraphForwardModelMonitor::forwardModelSummaryMonitorParamRowCount()
{
    return BuilderGraphForwardModel::fmMonLastParamIndex + 1;
}

int BuilderGraphForwardModelMonitor::forwardModelSummaryMonitorParamsPixelHeight (const BuilderGraph::Node& node)
{
    return BuilderGraphForwardModel::forwardModelParamsPixelHeight (node);
}

int BuilderGraphForwardModelMonitor::forwardModelSummaryMonitorBodyPlotHeight (const BuilderGraph::Node& node)
{
    return BuilderGraphForwardModel::forwardModelBodyPlotHeight (node);
}

std::vector<std::pair<juce::String, juce::String>> BuilderGraphForwardModelMonitor::paramsRows (
    const BuilderGraph::Node& node)
{
    return BuilderGraphForwardModel::paramsRows (node);
}

juce::String BuilderGraphForwardModelMonitor::paramLabel (const int paramIndex)
{
    return BuilderGraphForwardModel::paramLabel (paramIndex);
}

bool BuilderGraphForwardModelMonitor::paramIsToggle (const int paramIndex)
{
    return BuilderGraphForwardModel::paramIsToggle (paramIndex);
}

bool BuilderGraphForwardModelMonitor::paramIsDropdown (const int paramIndex)
{
    return BuilderGraphForwardModel::paramIsDropdown (paramIndex);
}

juce::Rectangle<int> BuilderGraphForwardModelMonitor::toggleBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    return BuilderGraphForwardModel::toggleBounds (node, paramIndex);
}

BuilderGraph::NotchParamHitResult BuilderGraphForwardModelMonitor::findParamHit (const BuilderGraph::Node& node,
                                                                                  const juce::Point<int> p)
{
    return BuilderGraphForwardModel::findParamHit (node, p);
}

void BuilderGraphForwardModelMonitor::stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    BuilderGraphForwardModel::stepParam (node, paramIndex, next);
}

void BuilderGraphForwardModelMonitor::syncForwardModelSummaryMonitorNodeState (BuilderGraph::Node& node)
{
    BuilderGraphForwardModel::syncForwardModelSummaryMonitorNodeState (node);
}
