#pragma once

#include "BuilderGraph.h"
#include "BuilderEpochsImageRenderer.h"

/** Epochs image monitor (mne.viz.plot_epochs_image style heatmap). */
struct BuilderGraphEpochingMonitor
{
    static bool isEpochingMonitorToolNode (const BuilderGraph::Node& node);

    static constexpr int eiWindowParamIndex = 0;
    static constexpr int eiChannelsParamIndex = 1;
    static constexpr int eiChannelIndexParamIndex = 2;
    static constexpr int eiColormapParamIndex = 3;
    static constexpr int eiScaleParamIndex = 4;
    static constexpr int eiSortParamIndex = 5;
    static constexpr int eiMeanRowParamIndex = 6;
    static constexpr int eiLastParamIndex = eiMeanRowParamIndex;

    static int epochingMonitorParamRowCount();
    static int epochingMonitorParamsPixelHeight (const BuilderGraph::Node& node);

    static BuilderEpochsImageRenderer::RenderOptions renderOptionsForNode (const BuilderGraph::Node& node,
                                                                           const BuilderGraph* graph = nullptr);

    static std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node,
                                                                          const BuilderGraph* graph = nullptr);

    static juce::String paramLabel (int paramIndex);
    static bool paramIsToggle (int paramIndex);
    static bool paramIsDropdown (int paramIndex);
    static juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

    static BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
    static void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

    static void syncEpochingMonitorNodeState (BuilderGraph::Node& node);
};
