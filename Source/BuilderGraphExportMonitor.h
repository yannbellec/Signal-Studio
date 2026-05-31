#pragma once

#include "BuilderExportRenderer.h"
#include "BuilderGraph.h"

struct BuilderGraphExportMonitor
{
    static bool isExportSummaryMonitorToolNode (const BuilderGraph::Node& node);

    static BuilderExportRenderer::RenderOptions renderOptionsForNode (const BuilderGraph::Node& node);

    static int exportSummaryMonitorPlotAreaHeight();
    static int exportSummaryMonitorParamRowCount();
    static int exportSummaryMonitorParamsPixelHeight (const BuilderGraph::Node& node);
    static int exportSummaryMonitorBodyPlotHeight (const BuilderGraph::Node& node);

    static std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
    static juce::String paramLabel (int paramIndex);
    static bool paramIsToggle (int paramIndex);
    static juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

    static BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
    static void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);
    static void syncExportSummaryMonitorNodeState (BuilderGraph::Node& node);
};
