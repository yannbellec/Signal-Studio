#include "BuilderGraphConcatenateMonitor.h"
#include "BuilderGraphConcatenate.h"

bool BuilderGraphConcatenateMonitor::isConcatenateSummaryMonitorToolNode (const BuilderGraph::Node& node)
{
    return BuilderGraphConcatenate::isConcatenateSummaryMonitorToolNode (node);
}

BuilderConcatenateRenderer::RenderOptions BuilderGraphConcatenateMonitor::renderOptionsForNode (
    const BuilderGraph::Node& node)
{
    BuilderConcatenateRenderer::RenderOptions o;
    o.preferCachedPng = node.toolInstance.zeroPhase;
    o.showStatsOverlay = node.toolInstance.linked;
    return o;
}

int BuilderGraphConcatenateMonitor::concatenateSummaryMonitorPlotAreaHeight()
{
    return BuilderGraphConcatenate::concatenatePlotAreaHeight();
}

int BuilderGraphConcatenateMonitor::concatenateSummaryMonitorParamRowCount()
{
    return BuilderGraphConcatenate::catMonLastParamIndex + 1;
}

int BuilderGraphConcatenateMonitor::concatenateSummaryMonitorParamsPixelHeight (const BuilderGraph::Node& node)
{
    return BuilderGraphConcatenate::concatenateParamsPixelHeight (node);
}

int BuilderGraphConcatenateMonitor::concatenateSummaryMonitorBodyPlotHeight (const BuilderGraph::Node& node)
{
    return BuilderGraphConcatenate::concatenateBodyPlotHeight (node);
}

std::vector<std::pair<juce::String, juce::String>> BuilderGraphConcatenateMonitor::paramsRows (
    const BuilderGraph::Node& node)
{
    return BuilderGraphConcatenate::paramsRows (node, nullptr);
}

juce::String BuilderGraphConcatenateMonitor::paramLabel (const int paramIndex)
{
    return BuilderGraphConcatenate::paramLabel (paramIndex);
}

bool BuilderGraphConcatenateMonitor::paramIsToggle (const int paramIndex)
{
    return BuilderGraphConcatenate::paramIsToggle (paramIndex);
}

bool BuilderGraphConcatenateMonitor::paramIsDropdown (const int paramIndex)
{
    return BuilderGraphConcatenate::paramIsDropdown (paramIndex);
}

juce::Rectangle<int> BuilderGraphConcatenateMonitor::toggleBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    return BuilderGraphConcatenate::toggleBounds (node, paramIndex);
}

BuilderGraph::NotchParamHitResult BuilderGraphConcatenateMonitor::findParamHit (const BuilderGraph::Node& node,
                                                                                const juce::Point<int> p)
{
    return BuilderGraphConcatenate::findParamHit (node, p);
}

void BuilderGraphConcatenateMonitor::stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    BuilderGraphConcatenate::stepParam (node, paramIndex, next);
}

void BuilderGraphConcatenateMonitor::syncConcatenateSummaryMonitorNodeState (BuilderGraph::Node& node)
{
    BuilderGraphConcatenate::syncConcatenateSummaryMonitorNodeState (node);
}
