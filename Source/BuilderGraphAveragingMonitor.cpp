#include "BuilderGraphAveragingMonitor.h"
#include "BuilderGraphAveraging.h"

bool BuilderGraphAveragingMonitor::isAveragingJointMonitorToolNode (const BuilderGraph::Node& node)
{
    return BuilderGraphAveraging::isAveragingJointMonitorToolNode (node);
}

BuilderAveragingJointRenderer::RenderOptions BuilderGraphAveragingMonitor::renderOptionsForNode (
    const BuilderGraph::Node& node)
{
    BuilderAveragingJointRenderer::RenderOptions o;
    o.preferJointPng = true;
    o.drawButterflyFallback = node.toolInstance.zeroPhase;
    o.zoomPercent = juce::jmax (50, (int) std::lround (node.toolInstance.gain));
    return o;
}

int BuilderGraphAveragingMonitor::averagingJointMonitorPlotAreaHeight()
{
    return BuilderGraphAveraging::averagingPlotAreaHeight();
}

int BuilderGraphAveragingMonitor::averagingJointMonitorParamRowCount()
{
    return BuilderGraphAveraging::avgMonLastParamIndex + 1;
}

int BuilderGraphAveragingMonitor::averagingJointMonitorParamsPixelHeight (const BuilderGraph::Node& node)
{
    return BuilderGraphAveraging::averagingParamsPixelHeight (node);
}

int BuilderGraphAveragingMonitor::averagingJointMonitorBodyPlotHeight (const BuilderGraph::Node& node)
{
    return BuilderGraphAveraging::averagingBodyPlotHeight (node);
}

std::vector<std::pair<juce::String, juce::String>> BuilderGraphAveragingMonitor::paramsRows (
    const BuilderGraph::Node& node)
{
    return BuilderGraphAveraging::paramsRows (node);
}

juce::String BuilderGraphAveragingMonitor::paramLabel (const int paramIndex)
{
    return BuilderGraphAveraging::paramLabel (paramIndex);
}

bool BuilderGraphAveragingMonitor::paramIsToggle (const int paramIndex)
{
    return BuilderGraphAveraging::paramIsToggle (paramIndex);
}

bool BuilderGraphAveragingMonitor::paramIsDropdown (const int paramIndex)
{
    return BuilderGraphAveraging::paramIsDropdown (paramIndex);
}

juce::Rectangle<int> BuilderGraphAveragingMonitor::toggleBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    return BuilderGraphAveraging::toggleBounds (node, paramIndex);
}

BuilderGraph::NotchParamHitResult BuilderGraphAveragingMonitor::findParamHit (const BuilderGraph::Node& node,
                                                                               juce::Point<int> p)
{
    return BuilderGraphAveraging::findParamHit (node, p);
}

void BuilderGraphAveragingMonitor::stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    BuilderGraphAveraging::stepParam (node, paramIndex, next);
}

void BuilderGraphAveragingMonitor::syncAveragingJointMonitorNodeState (BuilderGraph::Node& node)
{
    BuilderGraphAveraging::syncAveragingJointMonitorNodeState (node);
}
