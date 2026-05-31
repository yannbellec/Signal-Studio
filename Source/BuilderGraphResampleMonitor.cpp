#include "BuilderGraphResampleMonitor.h"
#include "BuilderGraphResample.h"

bool BuilderGraphResampleMonitor::isResampleSummaryMonitorToolNode (const BuilderGraph::Node& node)
{
    return BuilderGraphResample::isResampleSummaryMonitorToolNode (node);
}

BuilderResampleRenderer::RenderOptions BuilderGraphResampleMonitor::renderOptionsForNode (
    const BuilderGraph::Node& node)
{
    BuilderResampleRenderer::RenderOptions o;
    o.preferCachedPng = node.toolInstance.zeroPhase;
    o.showStatsOverlay = node.toolInstance.linked;
    juce::ignoreUnused (node.toolInstance.gain);
    return o;
}

int BuilderGraphResampleMonitor::resampleSummaryMonitorPlotAreaHeight()
{
    return BuilderGraphResample::resamplePlotAreaHeight();
}

int BuilderGraphResampleMonitor::resampleSummaryMonitorParamRowCount()
{
    return BuilderGraphResample::rsMonLastParamIndex + 1;
}

int BuilderGraphResampleMonitor::resampleSummaryMonitorParamsPixelHeight (const BuilderGraph::Node& node)
{
    return BuilderGraphResample::resampleParamsPixelHeight (node);
}

int BuilderGraphResampleMonitor::resampleSummaryMonitorBodyPlotHeight (const BuilderGraph::Node& node)
{
    return BuilderGraphResample::resampleBodyPlotHeight (node);
}

std::vector<std::pair<juce::String, juce::String>> BuilderGraphResampleMonitor::paramsRows (
    const BuilderGraph::Node& node)
{
    return BuilderGraphResample::paramsRows (node);
}

juce::String BuilderGraphResampleMonitor::paramLabel (const int paramIndex)
{
    return BuilderGraphResample::paramLabel (paramIndex);
}

bool BuilderGraphResampleMonitor::paramIsToggle (const int paramIndex)
{
    return BuilderGraphResample::paramIsToggle (paramIndex);
}

bool BuilderGraphResampleMonitor::paramIsDropdown (const int paramIndex)
{
    return BuilderGraphResample::paramIsDropdown (paramIndex);
}

juce::Rectangle<int> BuilderGraphResampleMonitor::toggleBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    return BuilderGraphResample::toggleBounds (node, paramIndex);
}

BuilderGraph::NotchParamHitResult BuilderGraphResampleMonitor::findParamHit (const BuilderGraph::Node& node,
                                                                             const juce::Point<int> p)
{
    return BuilderGraphResample::findParamHit (node, p);
}

void BuilderGraphResampleMonitor::stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    BuilderGraphResample::stepParam (node, paramIndex, next);
}

void BuilderGraphResampleMonitor::syncResampleSummaryMonitorNodeState (BuilderGraph::Node& node)
{
    BuilderGraphResample::syncResampleSummaryMonitorNodeState (node);
}
