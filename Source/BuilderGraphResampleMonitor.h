#pragma once

#include "BuilderGraph.h"
#include "BuilderResampleRenderer.h"

struct BuilderGraphResampleMonitor
{
    static bool isResampleSummaryMonitorToolNode (const BuilderGraph::Node& node);
    static BuilderResampleRenderer::RenderOptions renderOptionsForNode (const BuilderGraph::Node& node);
    static int resampleSummaryMonitorPlotAreaHeight();
    static int resampleSummaryMonitorParamRowCount();
    static int resampleSummaryMonitorParamsPixelHeight (const BuilderGraph::Node& node);
    static int resampleSummaryMonitorBodyPlotHeight (const BuilderGraph::Node& node);
    static std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
    static juce::String paramLabel (int paramIndex);
    static bool paramIsToggle (int paramIndex);
    static bool paramIsDropdown (int paramIndex);
    static juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);
    static BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
    static void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);
    static void syncResampleSummaryMonitorNodeState (BuilderGraph::Node& node);
};
