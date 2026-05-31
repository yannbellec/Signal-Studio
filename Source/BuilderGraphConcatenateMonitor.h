#pragma once

#include "BuilderGraph.h"
#include "BuilderConcatenateRenderer.h"

struct BuilderGraphConcatenateMonitor
{
    static bool isConcatenateSummaryMonitorToolNode (const BuilderGraph::Node& node);
    static BuilderConcatenateRenderer::RenderOptions renderOptionsForNode (const BuilderGraph::Node& node);
    static int concatenateSummaryMonitorPlotAreaHeight();
    static int concatenateSummaryMonitorParamRowCount();
    static int concatenateSummaryMonitorParamsPixelHeight (const BuilderGraph::Node& node);
    static int concatenateSummaryMonitorBodyPlotHeight (const BuilderGraph::Node& node);
    static std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
    static juce::String paramLabel (int paramIndex);
    static bool paramIsToggle (int paramIndex);
    static bool paramIsDropdown (int paramIndex);
    static juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);
    static BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
    static void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);
    static void syncConcatenateSummaryMonitorNodeState (BuilderGraph::Node& node);
};
