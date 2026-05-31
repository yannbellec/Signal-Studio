#pragma once

#include "BuilderManualInterpolationRenderer.h"
#include "BuilderGraph.h"

struct BuilderGraphManualInterpolationMonitor
{
    static bool isManualInterpolationTopoMonitorToolNode (const BuilderGraph::Node& node);

    static BuilderManualInterpolationRenderer::RenderOptions renderOptionsForNode (const BuilderGraph::Node& node);

    static int manualInterpolationTopoMonitorPlotAreaHeight();
    static int manualInterpolationTopoMonitorParamRowCount();
    static int manualInterpolationTopoMonitorParamsPixelHeight (const BuilderGraph::Node& node);
    static int manualInterpolationTopoMonitorBodyPlotHeight (const BuilderGraph::Node& node);

    static std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
    static juce::String paramLabel (int paramIndex);
    static bool paramIsToggle (int paramIndex);
    static juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

    static BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
    static void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);
    static void syncManualInterpolationTopoMonitorNodeState (BuilderGraph::Node& node);
};
