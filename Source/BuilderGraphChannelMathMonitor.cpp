#include "BuilderGraphChannelMathMonitor.h"
#include "BuilderGraphChannelMath.h"

bool BuilderGraphChannelMathMonitor::isChannelMathJointMonitorToolNode (const BuilderGraph::Node& node)
{
    return BuilderGraphChannelMath::isChannelMathJointMonitorToolNode (node);
}

BuilderAveragingJointRenderer::RenderOptions BuilderGraphChannelMathMonitor::renderOptionsForNode (
    const BuilderGraph::Node& node)
{
    BuilderAveragingJointRenderer::RenderOptions o;
    o.preferJointPng = true;
    o.drawButterflyFallback = node.toolInstance.zeroPhase;
    o.zoomPercent = juce::jmax (50, (int) std::lround (node.toolInstance.gain));
    return o;
}

int BuilderGraphChannelMathMonitor::channelMathJointMonitorPlotAreaHeight()
{
    return BuilderGraphChannelMath::channelMathPlotAreaHeight();
}

int BuilderGraphChannelMathMonitor::channelMathJointMonitorParamRowCount()
{
    return BuilderGraphChannelMath::cmMonLastParamIndex + 1;
}

int BuilderGraphChannelMathMonitor::channelMathJointMonitorParamsPixelHeight (const BuilderGraph::Node& node)
{
    return BuilderGraphChannelMath::channelMathParamsPixelHeight (node);
}

int BuilderGraphChannelMathMonitor::channelMathJointMonitorBodyPlotHeight (const BuilderGraph::Node& node)
{
    return BuilderGraphChannelMath::channelMathBodyPlotHeight (node);
}

std::vector<std::pair<juce::String, juce::String>> BuilderGraphChannelMathMonitor::paramsRows (
    const BuilderGraph::Node& node)
{
    return BuilderGraphChannelMath::paramsRows (node);
}

juce::String BuilderGraphChannelMathMonitor::paramLabel (const int paramIndex)
{
    return BuilderGraphChannelMath::paramLabel (paramIndex);
}

bool BuilderGraphChannelMathMonitor::paramIsToggle (const int paramIndex)
{
    return BuilderGraphChannelMath::paramIsToggle (paramIndex);
}

juce::Rectangle<int> BuilderGraphChannelMathMonitor::toggleBounds (const BuilderGraph::Node& node,
                                                                     const int paramIndex)
{
    return BuilderGraph::paramControlBounds (node, paramIndex);
}

BuilderGraph::NotchParamHitResult BuilderGraphChannelMathMonitor::findParamHit (const BuilderGraph::Node& node,
                                                                                 juce::Point<int> p)
{
    return BuilderGraphChannelMath::findParamHit (node, p);
}

void BuilderGraphChannelMathMonitor::stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    BuilderGraphChannelMath::stepParam (node, paramIndex, next);
}

void BuilderGraphChannelMathMonitor::syncChannelMathJointMonitorNodeState (BuilderGraph::Node& node)
{
    BuilderGraphChannelMath::syncChannelMathJointMonitorNodeState (node);
}
