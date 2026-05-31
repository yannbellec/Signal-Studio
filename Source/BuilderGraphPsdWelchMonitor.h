#pragma once

#include "BuilderGraph.h"
#include "BuilderPsdWelchRenderer.h"

/** PSD Welch 2D monitor (MNE compute_psd / frequency vs power). */
struct BuilderGraphPsdWelchMonitor
{
    static bool isPsdWelchPlotMonitorToolNode (const BuilderGraph::Node& node);

    static BuilderPsdWelchRenderer::RenderOptions renderOptionsForNode (const BuilderGraph::Node& node);

    static int psdWelchMonitorPlotAreaHeight();
    static int psdWelchMonitorParamRowCount();
    static int psdWelchMonitorParamsPixelHeight (const BuilderGraph::Node& node);
    static int psdWelchMonitorBodyPlotHeight (const BuilderGraph::Node& node);

    static std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
    static juce::String paramLabel (int paramIndex);
    static bool paramIsToggle (int paramIndex);
    static juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

    static BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
    static void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

    static void syncPsdWelchPlotMonitorNodeState (BuilderGraph::Node& node);
};
