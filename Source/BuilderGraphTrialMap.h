#pragma once

#include "BuilderGraph.h"
#include "BuilderTrialMapRenderer.h"

/** ERP trial-map / heatmap monitor (BUILDER). */
struct BuilderGraphTrialMap
{
    static bool isTrialMapMonitorToolNode (const BuilderGraph::Node& node);

    static constexpr int tmTPreParamIndex = 0;
    static constexpr int tmTPostParamIndex = 1;
    static constexpr int tmBaseStartParamIndex = 2;
    static constexpr int tmBaseEndParamIndex = 3;
    static constexpr int tmTagParamIndex = 4;
    static constexpr int tmChannelsParamIndex = 5;
    static constexpr int tmChannelIndexParamIndex = 6;
    static constexpr int tmColormapParamIndex = 7;
    static constexpr int tmScaleParamIndex = 8;
    static constexpr int tmSortParamIndex = 9;
    static constexpr int tmMeanRowParamIndex = 10;
    static constexpr int tmLastParamIndex = tmMeanRowParamIndex;

    static int trialMapParamRowCount();
    static int trialMapParamsPixelHeight (const BuilderGraph::Node& node);

    static BuilderTrialMapRenderer::RenderOptions renderOptionsForNode (const BuilderGraph::Node& node);

    static std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
    static juce::String paramLabel (int paramIndex);

    static bool paramIsToggle (int paramIndex);
    static bool paramIsDropdown (int paramIndex);
    static juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

    static BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
    static void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

    static void syncTrialMapMonitorNodeState (BuilderGraph::Node& node);
};
