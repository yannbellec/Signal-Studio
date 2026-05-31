#include "BuilderGraphManualInterpolationMonitor.h"
#include "BuilderGraphManualInterpolation.h"

bool BuilderGraphManualInterpolationMonitor::isManualInterpolationTopoMonitorToolNode (const BuilderGraph::Node& node)
{
    return BuilderGraphManualInterpolation::isManualInterpolationTopoMonitorToolNode (node);
}

BuilderManualInterpolationRenderer::RenderOptions BuilderGraphManualInterpolationMonitor::renderOptionsForNode (
    const BuilderGraph::Node& node)
{
    BuilderManualInterpolationRenderer::RenderOptions opts;
    opts.preferCachedPng = node.toolInstance.zeroPhase;
    opts.showStatsOverlay = node.toolInstance.linked;
    return opts;
}

int BuilderGraphManualInterpolationMonitor::manualInterpolationTopoMonitorPlotAreaHeight()
{
    return BuilderGraphManualInterpolation::manualInterpolationPlotAreaHeight();
}

int BuilderGraphManualInterpolationMonitor::manualInterpolationTopoMonitorParamRowCount()
{
    return BuilderGraphManualInterpolation::miMonLastParamIndex + 1;
}

int BuilderGraphManualInterpolationMonitor::manualInterpolationTopoMonitorParamsPixelHeight (const BuilderGraph::Node& node)
{
    return BuilderGraphManualInterpolation::manualInterpolationParamsPixelHeight (node);
}

int BuilderGraphManualInterpolationMonitor::manualInterpolationTopoMonitorBodyPlotHeight (const BuilderGraph::Node& node)
{
    return BuilderGraphManualInterpolation::manualInterpolationBodyPlotHeight (node);
}

std::vector<std::pair<juce::String, juce::String>> BuilderGraphManualInterpolationMonitor::paramsRows (
    const BuilderGraph::Node& node)
{
    return BuilderGraphManualInterpolation::paramsRows (node);
}

juce::String BuilderGraphManualInterpolationMonitor::paramLabel (const int paramIndex)
{
    return BuilderGraphManualInterpolation::paramLabel (paramIndex);
}

bool BuilderGraphManualInterpolationMonitor::paramIsToggle (const int paramIndex)
{
    return BuilderGraphManualInterpolation::paramIsToggle (paramIndex);
}

juce::Rectangle<int> BuilderGraphManualInterpolationMonitor::toggleBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    return BuilderGraphManualInterpolation::toggleBounds (node, paramIndex);
}

BuilderGraph::NotchParamHitResult BuilderGraphManualInterpolationMonitor::findParamHit (const BuilderGraph::Node& node,
                                                                                       const juce::Point<int> p)
{
    return BuilderGraphManualInterpolation::findParamHit (node, p);
}

void BuilderGraphManualInterpolationMonitor::stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    BuilderGraphManualInterpolation::stepParam (node, paramIndex, next);
}

void BuilderGraphManualInterpolationMonitor::syncManualInterpolationTopoMonitorNodeState (BuilderGraph::Node& node)
{
    BuilderGraphManualInterpolation::syncManualInterpolationTopoMonitorNodeState (node);
}
