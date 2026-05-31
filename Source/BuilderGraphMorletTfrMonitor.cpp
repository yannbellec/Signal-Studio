#include "BuilderGraphMorletTfrMonitor.h"
#include "BuilderGraphMorletTfr.h"

bool BuilderGraphMorletTfrMonitor::isMorletTfrHeatmapMonitorToolNode (const BuilderGraph::Node& node)
{
    return BuilderGraphMorletTfr::isMorletTfrHeatmapMonitorToolNode (node);
}

BuilderMorletTfrRenderer::RenderOptions BuilderGraphMorletTfrMonitor::renderOptionsForNode (
    const BuilderGraph::Node& node)
{
    BuilderMorletTfrRenderer::RenderOptions o;
    o.colormap = juce::jlimit (0, 2, (int) std::lround (node.toolInstance.freqLow));
    o.showTimeZeroLine = node.toolInstance.zeroPhase;
    o.zoomPercent = juce::jmax (50, (int) std::lround (node.toolInstance.gain));
    return o;
}

int BuilderGraphMorletTfrMonitor::morletTfrHeatmapMonitorPlotAreaHeight()
{
    return BuilderGraphMorletTfr::morletTfrPlotAreaHeight();
}

int BuilderGraphMorletTfrMonitor::morletTfrHeatmapMonitorParamRowCount()
{
    return BuilderGraphMorletTfr::mtMonLastParamIndex + 1;
}

int BuilderGraphMorletTfrMonitor::morletTfrHeatmapMonitorParamsPixelHeight (const BuilderGraph::Node& node)
{
    return BuilderGraphMorletTfr::morletTfrParamsPixelHeight (node);
}

int BuilderGraphMorletTfrMonitor::morletTfrHeatmapMonitorBodyPlotHeight (const BuilderGraph::Node& node)
{
    return BuilderGraphMorletTfr::morletTfrBodyPlotHeight (node);
}

std::vector<std::pair<juce::String, juce::String>> BuilderGraphMorletTfrMonitor::paramsRows (
    const BuilderGraph::Node& node)
{
    return BuilderGraphMorletTfr::paramsRows (node);
}

juce::String BuilderGraphMorletTfrMonitor::paramLabel (const int paramIndex)
{
    return BuilderGraphMorletTfr::paramLabel (paramIndex);
}

bool BuilderGraphMorletTfrMonitor::paramIsToggle (const int paramIndex)
{
    return BuilderGraphMorletTfr::paramIsToggle (paramIndex);
}

bool BuilderGraphMorletTfrMonitor::paramIsDropdown (const int paramIndex)
{
    return BuilderGraphMorletTfr::paramIsDropdown (paramIndex);
}

juce::Rectangle<int> BuilderGraphMorletTfrMonitor::toggleBounds (const BuilderGraph::Node& node,
                                                                   const int paramIndex)
{
    return BuilderGraph::paramControlBounds (node, paramIndex);
}

BuilderGraph::NotchParamHitResult BuilderGraphMorletTfrMonitor::findParamHit (const BuilderGraph::Node& node,
                                                                               juce::Point<int> p)
{
    return BuilderGraphMorletTfr::findParamHit (node, p);
}

void BuilderGraphMorletTfrMonitor::stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    BuilderGraphMorletTfr::stepParam (node, paramIndex, next);
}

void BuilderGraphMorletTfrMonitor::syncMorletTfrHeatmapMonitorNodeState (BuilderGraph::Node& node)
{
    BuilderGraphMorletTfr::syncMorletTfrHeatmapMonitorNodeState (node);
}
