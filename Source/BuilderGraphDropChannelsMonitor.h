#pragma once

#include "BuilderGraph.h"
#include "BuilderDropChannelsRenderer.h"

struct BuilderGraphDropChannelsMonitor
{
    static bool isDropChannelsSummaryMonitorToolNode (const BuilderGraph::Node& node);
    static BuilderDropChannelsRenderer::RenderOptions renderOptionsForNode (const BuilderGraph::Node& node);
    static int dropChannelsSummaryMonitorPlotAreaHeight();
    static int dropChannelsSummaryMonitorParamRowCount();
    static int dropChannelsSummaryMonitorParamsPixelHeight (const BuilderGraph::Node& node);
    static int dropChannelsSummaryMonitorBodyPlotHeight (const BuilderGraph::Node& node);
    static std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
    static juce::String paramLabel (int paramIndex);
    static bool paramIsToggle (int paramIndex);
    static bool paramIsDropdown (int paramIndex);
    static bool paramIsChannelPicker (int paramIndex);
    static juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);
    static BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
    static void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);
    static void syncDropChannelsSummaryMonitorNodeState (BuilderGraph::Node& node);
};
