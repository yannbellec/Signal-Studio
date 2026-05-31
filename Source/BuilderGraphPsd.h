#pragma once

#include "BuilderGraph.h"
#include "BuilderPsdRenderer.h"

/** PSD monitor card parameters + layout helpers. */
struct BuilderGraphPsd
{
    static bool isPsdMonitorToolNode (const BuilderGraph::Node& node);

    static constexpr int psdScaleParamIndex = 0;
    static constexpr int psdChannelsParamIndex = 1;
    static constexpr int psdChannelIndexParamIndex = 2;
    static constexpr int psdFftSizeParamIndex = 3;
    static constexpr int psdOverlapParamIndex = 4;
    static constexpr int psdFmaxParamIndex = 5;
    static constexpr int psdWindowParamIndex = 6;
    static constexpr int psdAggregateParamIndex = 7;
    static constexpr int psdMarkersParamIndex = 8;
    static constexpr int psdLastParamIndex = psdMarkersParamIndex;

    static int psdParamRowCount();
    static int psdParamsPixelHeight (const BuilderGraph::Node& node);

    static BuilderPsdRenderer::RenderOptions renderOptionsForNode (const BuilderGraph::Node& node);

    static std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
    static juce::String paramLabel (int paramIndex);

    static bool paramIsToggle (int paramIndex);
    static bool paramIsDropdown (int paramIndex);
    static juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

    static BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
    static void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

    static void syncPsdMonitorNodeState (BuilderGraph::Node& node);
};
