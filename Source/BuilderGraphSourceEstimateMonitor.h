#pragma once

#include "BuilderGraph.h"
#include "BuilderSourceEstimateBrainRenderer.h"

struct BuilderGraphSourceEstimateMonitor
{
    static bool isSourceEstimateBrainMonitorToolNode (const BuilderGraph::Node& node);
    static BuilderSourceEstimateBrainRenderer::RenderOptions renderOptionsForNode (const BuilderGraph::Node& node);
    static int sourceEstimateBrainMonitorPlotAreaHeight();
    static int sourceEstimateBrainMonitorParamRowCount();
    static int sourceEstimateBrainMonitorParamsPixelHeight (const BuilderGraph::Node& node);
    static int sourceEstimateBrainMonitorBodyPlotHeight (const BuilderGraph::Node& node);
    static std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
    static juce::String paramLabel (int paramIndex);
    static bool paramIsToggle (int paramIndex);
    static bool paramIsDropdown (int paramIndex);
    static juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);
    static BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
    static void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);
    static void syncSourceEstimateBrainMonitorNodeState (BuilderGraph::Node& node);
};
