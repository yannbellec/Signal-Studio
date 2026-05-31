#pragma once

#include "BuilderGraph.h"
#include "BuilderRejectLogRenderer.h"

/** Reject log matrix monitor (autoreject reject_log.plot). */
struct BuilderGraphAutoRejectMonitor
{
    static bool isAutoRejectLogMonitorToolNode (const BuilderGraph::Node& node);

    static constexpr int rlNamesParamIndex = 0;
    static constexpr int rlLastParamIndex = rlNamesParamIndex;

    static int autoRejectLogParamRowCount();
    static int autoRejectLogParamsPixelHeight (const BuilderGraph::Node& node);

    static BuilderRejectLogRenderer::RenderOptions renderOptionsForNode (const BuilderGraph::Node& node);

    static std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);

    static juce::String paramLabel (int paramIndex);
    static bool paramIsToggle (int paramIndex);
    static bool paramIsDropdown (int paramIndex);
    static juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

    static BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
    static void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

    static void syncAutoRejectLogMonitorNodeState (BuilderGraph::Node& node);
};
