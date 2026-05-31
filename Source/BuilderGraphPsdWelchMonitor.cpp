#include "BuilderGraphPsdWelchMonitor.h"
#include "BuilderGraphPsdWelch.h"

bool BuilderGraphPsdWelchMonitor::isPsdWelchPlotMonitorToolNode (const BuilderGraph::Node& node)
{
    return BuilderGraphPsdWelch::isPsdWelchPlotMonitorToolNode (node);
}

BuilderPsdWelchRenderer::RenderOptions BuilderGraphPsdWelchMonitor::renderOptionsForNode (
    const BuilderGraph::Node& node)
{
    BuilderPsdWelchRenderer::RenderOptions o;
    o.scaleDb = (node.toolInstance.orderLow == 0);
    o.allChannels = node.toolInstance.linked;
    o.channelIndex = juce::jmax (0, (int) std::lround (node.toolInstance.freqLow));
    o.fMaxHz = node.toolInstance.value > 0.0f ? node.toolInstance.value : 50.0f;
    o.showLineNoiseMarkers = node.toolInstance.zeroPhase;
    o.preferCachedPng = false;
    return o;
}

int BuilderGraphPsdWelchMonitor::psdWelchMonitorPlotAreaHeight()
{
    return BuilderGraphPsdWelch::psdWelchPlotAreaHeight();
}

int BuilderGraphPsdWelchMonitor::psdWelchMonitorParamRowCount()
{
    return BuilderGraphPsdWelch::pwMonLastParamIndex + 1;
}

int BuilderGraphPsdWelchMonitor::psdWelchMonitorParamsPixelHeight (const BuilderGraph::Node& node)
{
    return BuilderGraphPsdWelch::psdWelchParamsPixelHeight (node);
}

int BuilderGraphPsdWelchMonitor::psdWelchMonitorBodyPlotHeight (const BuilderGraph::Node& node)
{
    return BuilderGraphPsdWelch::psdWelchBodyPlotHeight (node);
}

std::vector<std::pair<juce::String, juce::String>> BuilderGraphPsdWelchMonitor::paramsRows (
    const BuilderGraph::Node& node)
{
    return BuilderGraphPsdWelch::paramsRows (node);
}

juce::String BuilderGraphPsdWelchMonitor::paramLabel (const int paramIndex)
{
    return BuilderGraphPsdWelch::paramLabel (paramIndex);
}

bool BuilderGraphPsdWelchMonitor::paramIsToggle (const int paramIndex)
{
    return BuilderGraphPsdWelch::paramIsToggle (paramIndex);
}

juce::Rectangle<int> BuilderGraphPsdWelchMonitor::toggleBounds (const BuilderGraph::Node& node,
                                                                  const int paramIndex)
{
    return BuilderGraph::paramControlBounds (node, paramIndex);
}

BuilderGraph::NotchParamHitResult BuilderGraphPsdWelchMonitor::findParamHit (const BuilderGraph::Node& node,
                                                                               juce::Point<int> p)
{
    return BuilderGraphPsdWelch::findParamHit (node, p);
}

void BuilderGraphPsdWelchMonitor::stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    BuilderGraphPsdWelch::stepParam (node, paramIndex, next);
}

void BuilderGraphPsdWelchMonitor::syncPsdWelchPlotMonitorNodeState (BuilderGraph::Node& node)
{
    BuilderGraphPsdWelch::syncPsdWelchPlotMonitorNodeState (node);
}
