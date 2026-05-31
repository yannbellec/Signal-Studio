#pragma once

#include "BuilderGraph.h"
#include "BuilderMorletTfrRenderer.h"

struct BuilderGraphMorletTfrMonitor
{
    static bool isMorletTfrHeatmapMonitorToolNode (const BuilderGraph::Node& node);
    static BuilderMorletTfrRenderer::RenderOptions renderOptionsForNode (const BuilderGraph::Node& node);
    static int morletTfrHeatmapMonitorPlotAreaHeight();
    static int morletTfrHeatmapMonitorParamRowCount();
    static int morletTfrHeatmapMonitorParamsPixelHeight (const BuilderGraph::Node& node);
    static int morletTfrHeatmapMonitorBodyPlotHeight (const BuilderGraph::Node& node);
    static std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
    static juce::String paramLabel (int paramIndex);
    static bool paramIsToggle (int paramIndex);
    static bool paramIsDropdown (int paramIndex);
    static juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);
    static BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
    static void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);
    static void syncMorletTfrHeatmapMonitorNodeState (BuilderGraph::Node& node);
};
