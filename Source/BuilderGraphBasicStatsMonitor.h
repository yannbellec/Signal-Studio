#pragma once

#include "BuilderBasicStatsReportRenderer.h"
#include "BuilderGraph.h"

struct BuilderGraphBasicStatsMonitor
{
    static bool isBasicStatsReportMonitorToolNode (const BuilderGraph::Node& node);
    static BuilderBasicStatsReportRenderer::RenderOptions renderOptionsForNode (const BuilderGraph::Node& node);

    static int basicStatsReportMonitorPlotAreaHeight();
    static int basicStatsReportMonitorParamRowCount();
    static int basicStatsReportMonitorParamsPixelHeight (const BuilderGraph::Node& node);
    static int basicStatsReportMonitorBodyPlotHeight (const BuilderGraph::Node& node);

    static std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
    static juce::String paramLabel (int paramIndex);
    static bool paramIsToggle (int paramIndex);
    static juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);
    static BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
    static void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);
    static void syncBasicStatsReportMonitorNodeState (BuilderGraph::Node& node);
};
