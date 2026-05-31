#pragma once

#include "BuilderFunctionalConnectivityRenderer.h"
#include "BuilderGraph.h"

struct BuilderGraphFunctionalConnectivityMonitor
{
    static bool isFunctionalConnectivityMatrixMonitorToolNode (const BuilderGraph::Node& node);
    static BuilderFunctionalConnectivityRenderer::RenderOptions renderOptionsForNode (const BuilderGraph::Node& node);

    static int functionalConnectivityMatrixMonitorPlotAreaHeight();
    static int functionalConnectivityMatrixMonitorParamRowCount (const BuilderGraph::Node& node);
    static int functionalConnectivityMatrixMonitorParamsPixelHeight (const BuilderGraph::Node& node);
    static int functionalConnectivityMatrixMonitorBodyPlotHeight (const BuilderGraph::Node& node);

    static std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
    static juce::String paramLabel (int paramIndex);
    static bool paramIsToggle (int paramIndex);
    static bool paramIsSlider (const BuilderGraph::Node& node, int paramIndex);
    static bool paramIsDropdown (const BuilderGraph::Node& node, int paramIndex);
    static juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);
    static BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
    static void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);
    static float thresholdSliderNormalised (const BuilderGraph::Node& node);
    static void setThresholdFromSlider (BuilderGraph::Node& node, float t);
    static void syncFunctionalConnectivityMatrixMonitorNodeState (BuilderGraph::Node& node);
};
