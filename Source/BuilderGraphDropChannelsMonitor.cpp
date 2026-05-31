#include "BuilderGraphDropChannelsMonitor.h"
#include "BuilderGraphDropChannels.h"

bool BuilderGraphDropChannelsMonitor::isDropChannelsSummaryMonitorToolNode (const BuilderGraph::Node& node)
{
    return BuilderGraphDropChannels::isDropChannelsSummaryMonitorToolNode (node);
}

BuilderDropChannelsRenderer::RenderOptions BuilderGraphDropChannelsMonitor::renderOptionsForNode (
    const BuilderGraph::Node& node)
{
    BuilderDropChannelsRenderer::RenderOptions o;
    o.preferCachedPng = node.toolInstance.zeroPhase;
    o.showStatsOverlay = node.toolInstance.linked;
    return o;
}

int BuilderGraphDropChannelsMonitor::dropChannelsSummaryMonitorPlotAreaHeight()
{
    return BuilderGraphDropChannels::dropChannelsPlotAreaHeight();
}

int BuilderGraphDropChannelsMonitor::dropChannelsSummaryMonitorParamRowCount()
{
    return BuilderGraphDropChannels::dcMonLastParamIndex + 1;
}

int BuilderGraphDropChannelsMonitor::dropChannelsSummaryMonitorParamsPixelHeight (const BuilderGraph::Node& node)
{
    return BuilderGraphDropChannels::dropChannelsParamsPixelHeight (node);
}

int BuilderGraphDropChannelsMonitor::dropChannelsSummaryMonitorBodyPlotHeight (const BuilderGraph::Node& node)
{
    return BuilderGraphDropChannels::dropChannelsBodyPlotHeight (node);
}

std::vector<std::pair<juce::String, juce::String>> BuilderGraphDropChannelsMonitor::paramsRows (
    const BuilderGraph::Node& node)
{
    return BuilderGraphDropChannels::paramsRows (node);
}

juce::String BuilderGraphDropChannelsMonitor::paramLabel (const int paramIndex)
{
    return BuilderGraphDropChannels::paramLabel (paramIndex);
}

bool BuilderGraphDropChannelsMonitor::paramIsToggle (const int paramIndex)
{
    return BuilderGraphDropChannels::paramIsToggle (paramIndex);
}

bool BuilderGraphDropChannelsMonitor::paramIsDropdown (const int paramIndex)
{
    return BuilderGraphDropChannels::paramIsDropdown (paramIndex);
}

bool BuilderGraphDropChannelsMonitor::paramIsChannelPicker (const int paramIndex)
{
    return BuilderGraphDropChannels::paramIsChannelPicker (paramIndex);
}

juce::Rectangle<int> BuilderGraphDropChannelsMonitor::toggleBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    return BuilderGraphDropChannels::toggleBounds (node, paramIndex);
}

BuilderGraph::NotchParamHitResult BuilderGraphDropChannelsMonitor::findParamHit (const BuilderGraph::Node& node,
                                                                                  const juce::Point<int> p)
{
    return BuilderGraphDropChannels::findParamHit (node, p);
}

void BuilderGraphDropChannelsMonitor::stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    BuilderGraphDropChannels::stepParam (node, paramIndex, next);
}

void BuilderGraphDropChannelsMonitor::syncDropChannelsSummaryMonitorNodeState (BuilderGraph::Node& node)
{
    BuilderGraphDropChannels::syncDropChannelsSummaryMonitorNodeState (node);
}
