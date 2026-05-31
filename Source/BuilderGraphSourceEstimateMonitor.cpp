#include "BuilderGraphSourceEstimateMonitor.h"
#include "BuilderGraphSourceEstimate.h"

bool BuilderGraphSourceEstimateMonitor::isSourceEstimateBrainMonitorToolNode (const BuilderGraph::Node& node)
{
    return BuilderGraphSourceEstimate::isSourceEstimateBrainMonitorToolNode (node);
}

BuilderSourceEstimateBrainRenderer::RenderOptions BuilderGraphSourceEstimateMonitor::renderOptionsForNode (
    const BuilderGraph::Node& node)
{
    BuilderSourceEstimateBrainRenderer::RenderOptions o;
    o.preferCachedPng = node.toolInstance.zeroPhase;
    o.showStatsOverlay = node.toolInstance.linked;
    return o;
}

int BuilderGraphSourceEstimateMonitor::sourceEstimateBrainMonitorPlotAreaHeight()
{
    return BuilderGraphSourceEstimate::sourceEstimatePlotAreaHeight();
}

int BuilderGraphSourceEstimateMonitor::sourceEstimateBrainMonitorParamRowCount()
{
    return BuilderGraphSourceEstimate::seMonLastParamIndex + 1;
}

int BuilderGraphSourceEstimateMonitor::sourceEstimateBrainMonitorParamsPixelHeight (const BuilderGraph::Node& node)
{
    return BuilderGraphSourceEstimate::sourceEstimateParamsPixelHeight (node);
}

int BuilderGraphSourceEstimateMonitor::sourceEstimateBrainMonitorBodyPlotHeight (const BuilderGraph::Node& node)
{
    return BuilderGraphSourceEstimate::sourceEstimateBodyPlotHeight (node);
}

std::vector<std::pair<juce::String, juce::String>> BuilderGraphSourceEstimateMonitor::paramsRows (
    const BuilderGraph::Node& node)
{
    return BuilderGraphSourceEstimate::paramsRows (node);
}

juce::String BuilderGraphSourceEstimateMonitor::paramLabel (const int paramIndex)
{
    return BuilderGraphSourceEstimate::paramLabel (paramIndex);
}

bool BuilderGraphSourceEstimateMonitor::paramIsToggle (const int paramIndex)
{
    return BuilderGraphSourceEstimate::paramIsToggle (paramIndex);
}

bool BuilderGraphSourceEstimateMonitor::paramIsDropdown (const int paramIndex)
{
    return BuilderGraphSourceEstimate::paramIsDropdown (paramIndex);
}

juce::Rectangle<int> BuilderGraphSourceEstimateMonitor::toggleBounds (const BuilderGraph::Node& node,
                                                                      const int paramIndex)
{
    return BuilderGraphSourceEstimate::toggleBounds (node, paramIndex);
}

BuilderGraph::NotchParamHitResult BuilderGraphSourceEstimateMonitor::findParamHit (const BuilderGraph::Node& node,
                                                                                  const juce::Point<int> p)
{
    return BuilderGraphSourceEstimate::findParamHit (node, p);
}

void BuilderGraphSourceEstimateMonitor::stepParam (BuilderGraph::Node& node,
                                                   const int paramIndex,
                                                   const bool next)
{
    BuilderGraphSourceEstimate::stepParam (node, paramIndex, next);
}

void BuilderGraphSourceEstimateMonitor::syncSourceEstimateBrainMonitorNodeState (BuilderGraph::Node& node)
{
    BuilderGraphSourceEstimate::syncSourceEstimateBrainMonitorNodeState (node);
}
