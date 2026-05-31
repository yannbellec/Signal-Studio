#pragma once

#include "BuilderGraph.h"
#include "BuilderBaselineRenderer.h"

struct BuilderGraphBaselineMonitor
{
    static bool isBaselineCorrectionSummaryMonitorToolNode (const BuilderGraph::Node& node);
    static BuilderBaselineRenderer::RenderOptions renderOptionsForNode (const BuilderGraph::Node& node);
    static int baselineCorrectionSummaryMonitorPlotAreaHeight();
    static int baselineCorrectionSummaryMonitorParamRowCount();
    static int baselineCorrectionSummaryMonitorParamsPixelHeight (const BuilderGraph::Node& node);
    static int baselineCorrectionSummaryMonitorBodyPlotHeight (const BuilderGraph::Node& node);
    static std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
    static juce::String paramLabel (int paramIndex);
    static bool paramIsToggle (int paramIndex);
    static juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);
    static BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
    static void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);
    static void syncBaselineCorrectionSummaryMonitorNodeState (BuilderGraph::Node& node);
};
