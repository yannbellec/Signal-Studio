#pragma once

#include "BuilderGraph.h"
#include "BuilderAveragingJointRenderer.h"

/** Channel Math difference monitor (MNE plot_joint / butterfly). */
struct BuilderGraphChannelMathMonitor
{
    static bool isChannelMathJointMonitorToolNode (const BuilderGraph::Node& node);

    static BuilderAveragingJointRenderer::RenderOptions renderOptionsForNode (const BuilderGraph::Node& node);

    static int channelMathJointMonitorPlotAreaHeight();
    static int channelMathJointMonitorParamRowCount();
    static int channelMathJointMonitorParamsPixelHeight (const BuilderGraph::Node& node);
    static int channelMathJointMonitorBodyPlotHeight (const BuilderGraph::Node& node);

    static std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
    static juce::String paramLabel (int paramIndex);
    static bool paramIsToggle (int paramIndex);
    static juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

    static BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
    static void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

    static void syncChannelMathJointMonitorNodeState (BuilderGraph::Node& node);
};
