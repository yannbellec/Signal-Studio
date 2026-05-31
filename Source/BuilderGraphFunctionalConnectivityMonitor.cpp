#include "BuilderGraphFunctionalConnectivityMonitor.h"
#include "BuilderGraphFunctionalConnectivity.h"

bool BuilderGraphFunctionalConnectivityMonitor::isFunctionalConnectivityMatrixMonitorToolNode (
    const BuilderGraph::Node& node)
{
    return BuilderGraphFunctionalConnectivity::isFunctionalConnectivityMatrixMonitorToolNode (node);
}

BuilderFunctionalConnectivityRenderer::RenderOptions BuilderGraphFunctionalConnectivityMonitor::renderOptionsForNode (
    const BuilderGraph::Node& node)
{
    BuilderFunctionalConnectivityRenderer::RenderOptions opts;
    opts.viewMode = BuilderGraphFunctionalConnectivity::monitorViewMode (node);
    opts.colormap = node.toolInstance.zeroPhase ? 0 : 1;
    opts.preferCachedPng = false;
    return opts;
}

int BuilderGraphFunctionalConnectivityMonitor::functionalConnectivityMatrixMonitorPlotAreaHeight()
{
    return BuilderGraphFunctionalConnectivity::functionalConnectivityPlotAreaHeight();
}

int BuilderGraphFunctionalConnectivityMonitor::functionalConnectivityMatrixMonitorParamRowCount (
    const BuilderGraph::Node& node)
{
    return BuilderGraphFunctionalConnectivity::fcMatrixMonitorParamRowCount (node);
}

int BuilderGraphFunctionalConnectivityMonitor::functionalConnectivityMatrixMonitorParamsPixelHeight (
    const BuilderGraph::Node& node)
{
    return BuilderGraphFunctionalConnectivity::functionalConnectivityParamsPixelHeight (node);
}

int BuilderGraphFunctionalConnectivityMonitor::functionalConnectivityMatrixMonitorBodyPlotHeight (
    const BuilderGraph::Node& node)
{
    return BuilderGraphFunctionalConnectivity::functionalConnectivityBodyPlotHeight (node);
}

std::vector<std::pair<juce::String, juce::String>> BuilderGraphFunctionalConnectivityMonitor::paramsRows (
    const BuilderGraph::Node& node)
{
    return BuilderGraphFunctionalConnectivity::paramsRows (node);
}

juce::String BuilderGraphFunctionalConnectivityMonitor::paramLabel (const int paramIndex)
{
    return BuilderGraphFunctionalConnectivity::paramLabel (paramIndex);
}

bool BuilderGraphFunctionalConnectivityMonitor::paramIsToggle (const int paramIndex)
{
    return BuilderGraphFunctionalConnectivity::paramIsToggle (paramIndex);
}

bool BuilderGraphFunctionalConnectivityMonitor::paramIsSlider (const BuilderGraph::Node& node, const int paramIndex)
{
    return BuilderGraphFunctionalConnectivity::isFunctionalConnectivityMatrixMonitorToolNode (node)
           && BuilderGraphFunctionalConnectivity::fcMatrixMonitorUsesModelInput (node)
           && BuilderGraphFunctionalConnectivity::paramIsSlider (paramIndex);
}

bool BuilderGraphFunctionalConnectivityMonitor::paramIsDropdown (const BuilderGraph::Node& node, const int paramIndex)
{
    if (! BuilderGraphFunctionalConnectivity::isFunctionalConnectivityMatrixMonitorToolNode (node))
        return false;
    if (BuilderGraphFunctionalConnectivity::fcMatrixMonitorUsesModelInput (node))
        return BuilderGraphFunctionalConnectivity::paramIsDropdown (paramIndex);
    return paramIndex == 0;
}

juce::Rectangle<int> BuilderGraphFunctionalConnectivityMonitor::toggleBounds (const BuilderGraph::Node& node,
                                                                              const int paramIndex)
{
    return BuilderGraphFunctionalConnectivity::toggleBounds (node, paramIndex);
}

BuilderGraph::NotchParamHitResult BuilderGraphFunctionalConnectivityMonitor::findParamHit (const BuilderGraph::Node& node,
                                                                                           const juce::Point<int> p)
{
    return BuilderGraphFunctionalConnectivity::findParamHit (node, p);
}

void BuilderGraphFunctionalConnectivityMonitor::stepParam (BuilderGraph::Node& node,
                                                           const int paramIndex,
                                                           const bool next)
{
    BuilderGraphFunctionalConnectivity::stepParam (node, paramIndex, next);
}

float BuilderGraphFunctionalConnectivityMonitor::thresholdSliderNormalised (const BuilderGraph::Node& node)
{
    return BuilderGraphFunctionalConnectivity::thresholdSliderNormalised (node);
}

void BuilderGraphFunctionalConnectivityMonitor::setThresholdFromSlider (BuilderGraph::Node& node, const float t)
{
    BuilderGraphFunctionalConnectivity::setThresholdFromSlider (node, t);
}

void BuilderGraphFunctionalConnectivityMonitor::syncFunctionalConnectivityMatrixMonitorNodeState (BuilderGraph::Node& node)
{
    BuilderGraphFunctionalConnectivity::syncFunctionalConnectivityMatrixMonitorNodeState (node);
}
