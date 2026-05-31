#pragma once

#include "BuilderGraph.h"
#include "BuilderForwardModelRenderer.h"

struct BuilderGraphForwardModelMonitor
{
    static bool isForwardModelSummaryMonitorToolNode (const BuilderGraph::Node& node);
    static BuilderForwardModelRenderer::RenderOptions renderOptionsForNode (const BuilderGraph::Node& node);
    static int forwardModelSummaryMonitorPlotAreaHeight();
    static int forwardModelSummaryMonitorParamRowCount();
    static int forwardModelSummaryMonitorParamsPixelHeight (const BuilderGraph::Node& node);
    static int forwardModelSummaryMonitorBodyPlotHeight (const BuilderGraph::Node& node);
    static std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
    static juce::String paramLabel (int paramIndex);
    static bool paramIsToggle (int paramIndex);
    static bool paramIsDropdown (int paramIndex);
    static juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);
    static BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
    static void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);
    static void syncForwardModelSummaryMonitorNodeState (BuilderGraph::Node& node);
};
