#pragma once

#include "BuilderConfusionMatrixRenderer.h"
#include "BuilderGraph.h"

/** Universal Evaluation Monitor (confusion matrix + Accuracy / F1 / Kappa). */
struct BuilderGraphConfusionMatrixMonitor
{
    static constexpr int cmPredLinkParamIndex = 0;
    static constexpr int cmTruthLinkParamIndex = 1;
    static constexpr int cmThresholdParamIndex = 2;
    static constexpr int cmDisplayFormatParamIndex = 3;
    static constexpr int cmAccuracyParamIndex = 4;
    static constexpr int cmF1ParamIndex = 5;
    static constexpr int cmKappaParamIndex = 6;
    static constexpr int cmLastParamIndex = cmKappaParamIndex;

    static bool isConfusionMatrixMonitorToolNode (const BuilderGraph::Node& node);
    static bool isEvaluationMonitorToolNode (const BuilderGraph::Node& node);

    static int paramRowCount();
    static int paramsPixelHeight (const BuilderGraph::Node& node);
    static int bodyPlotHeight (const BuilderGraph::Node& node);
    static int plotAreaHeight();

    static std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
    static juce::String paramLabel (int paramIndex);
    static bool paramIsLinkStatus (int paramIndex);
    static bool paramIsToggle (int paramIndex);
    static bool paramIsSlider (int paramIndex);
    static float sliderNormalised (const BuilderGraph::Node& node);
    static void setThresholdFromSlider (BuilderGraph::Node& node, float normalised);
    static juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);
    static BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
    static void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

    static BuilderConfusionMatrixRenderer::RenderOptions renderOptionsForNode (const BuilderGraph::Node& node);
    static void syncConfusionMatrixMonitorNodeState (BuilderGraph::Node& node);
    static void syncEvaluationMonitorNodeState (BuilderGraph::Node& node);
};
