#pragma once

#include "BuilderGraph.h"
#include "BuilderAveragingJointRenderer.h"

/** Averaging joint plot monitor (MNE plot_joint / butterfly fallback). */
struct BuilderGraphAveragingMonitor
{
    static bool isAveragingJointMonitorToolNode (const BuilderGraph::Node& node);

    static BuilderAveragingJointRenderer::RenderOptions renderOptionsForNode (const BuilderGraph::Node& node);

    static int averagingJointMonitorPlotAreaHeight();
    static int averagingJointMonitorParamRowCount();
    static int averagingJointMonitorParamsPixelHeight (const BuilderGraph::Node& node);
    static int averagingJointMonitorBodyPlotHeight (const BuilderGraph::Node& node);

    static std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
    static juce::String paramLabel (int paramIndex);
    static bool paramIsToggle (int paramIndex);
    static bool paramIsDropdown (int paramIndex);
    static juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

    static BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
    static void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

    static void syncAveragingJointMonitorNodeState (BuilderGraph::Node& node);
};
