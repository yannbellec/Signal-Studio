#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>

namespace BuilderGraphGnn
{
// --- Graph Adjacency Builder ---
bool isGraphAdjacencyBuilderToolNode (const BuilderGraph::Node& node);
bool acceptsEpochsPipelineInput (const BuilderGraph::Node& node);
bool canEmitMlGraphOut (const BuilderGraph::Node& node);
void syncGraphAdjacencyBuilderNodeState (BuilderGraph::Node& node);

static constexpr int gaEdgeMethodParamIndex = 0;
static constexpr int gaSparsityParamIndex = 1;
static constexpr int gaLastParamIndex = gaSparsityParamIndex;

int graphAdjacencyParamRowCount (const BuilderGraph::Node& node);
std::vector<std::pair<juce::String, juce::String>> graphAdjacencyParamsRows (const BuilderGraph::Node& node);
juce::String graphAdjacencyParamLabel (int paramIndex);
bool graphAdjacencyParamIsDropdown (int paramIndex);
bool graphAdjacencyParamIsSlider (int paramIndex);
float graphAdjacencySliderNormalised (const BuilderGraph::Node& node, int paramIndex);
void graphAdjacencySetSliderFromNormalised (BuilderGraph::Node& node, int paramIndex, float t);
void graphAdjacencyStepParam (BuilderGraph::Node& node, int paramIndex, bool next);
BuilderGraph::NotchParamHitResult graphAdjacencyFindParamHit (const BuilderGraph::Node& node, juce::Point<int> p);

juce::String pythonStepGraphAdjacency();
juce::var buildGraphAdjacencyRunParams (const BuilderGraph& graph, const BuilderGraph::Node& node);
void setGraphArtifactPath (BuilderGraph::Node& node, const juce::File& manifestPath);
int graphAdjacencyStatusBannerHeight (const BuilderGraph::Node& node);
bool graphAdjacencyHasStatusBanner (const BuilderGraph::Node& node);
juce::String graphAdjacencyStatusBannerText (const BuilderGraph::Node& node);
juce::Rectangle<int> graphAdjacencyStatusBannerBounds (const BuilderGraph::Node& node);

// --- GNN Architecture ---
bool isGnnArchitectureToolNode (const BuilderGraph::Node& node);
bool emitsUntrainedGnnModel (const BuilderGraph::Node& node);
void syncGnnArchitectureNodeState (BuilderGraph::Node& node);

static constexpr int gnnLayerTypeParamIndex = 0;
static constexpr int gnnHiddenLayersParamIndex = 1;
static constexpr int gnnPoolParamIndex = 2;
static constexpr int gnnArchLastParamIndex = gnnPoolParamIndex;

std::vector<std::pair<juce::String, juce::String>> gnnArchitectureParamsRows (const BuilderGraph::Node& node);
int gnnArchitectureParamRowCount (const BuilderGraph::Node& node);
juce::String gnnArchitectureParamLabel (int paramIndex);
bool gnnArchitectureParamIsDropdown (int paramIndex);
bool gnnArchitectureParamIsSlider (int paramIndex);
float gnnArchitectureSliderNormalised (const BuilderGraph::Node& node, int paramIndex);
void gnnArchitectureSetSliderFromNormalised (BuilderGraph::Node& node, int paramIndex, float t);
void gnnArchitectureStepParam (BuilderGraph::Node& node, int paramIndex, bool next);
BuilderGraph::NotchParamHitResult gnnArchitectureFindParamHit (const BuilderGraph::Node& node, juce::Point<int> p);

juce::Point<int> gnnModelOutPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
void setGnnModelExportArtifacts (BuilderGraph::Node& node, const juce::File& specPath, const juce::File& manifestPath);

// --- GNN Brain 3D monitor (polymorphic with Source Estimate brain) ---
bool isGnnBrainMonitorToolNode (const BuilderGraph::Node& node);
bool isGnnBrainMonitorMode (const BuilderGraph::Node& node);
bool acceptsGnnBrainModelInput (const BuilderGraph::Node& node);
bool acceptsGnnBrainGraphInput (const BuilderGraph::Node& node);
void syncGnnBrainMonitorNodeState (BuilderGraph::Node& node);

static constexpr int gnnMonPhaseParamIndex = 0;
static constexpr int gnnMonPulseParamIndex = 1;
static constexpr int gnnMonModelLinkParamIndex = 2;
static constexpr int gnnMonGraphLinkParamIndex = 3;
static constexpr int gnnMonLastParamIndex = gnnMonGraphLinkParamIndex;

int gnnBrainMonitorPlotAreaHeight();
int gnnBrainMonitorParamRowCount (const BuilderGraph::Node& node);
int gnnBrainMonitorParamsPixelHeight (const BuilderGraph::Node& node);
int gnnBrainMonitorBodyPlotHeight (const BuilderGraph::Node& node);
std::vector<std::pair<juce::String, juce::String>> gnnBrainMonitorParamsRows (const BuilderGraph::Node& node);
juce::String gnnBrainMonitorParamLabel (int paramIndex);
bool gnnBrainMonitorParamIsDropdown (int paramIndex);
bool gnnBrainMonitorParamIsToggle (int paramIndex);
juce::Rectangle<int> gnnBrainMonitorToggleBounds (const BuilderGraph::Node& node, int paramIndex);
BuilderGraph::NotchParamHitResult gnnBrainMonitorFindParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void gnnBrainMonitorStepParam (BuilderGraph::Node& node, int paramIndex, bool next);

juce::Point<int> gnnBrainModelInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
void setGnnBrainMonitorArtifacts (BuilderGraph::Node& node,
                                 const juce::File& jsonPath,
                                 const juce::File& pngPath);

bool isGnnPipelineNode (const BuilderGraph::Node& node);
bool isGnnRunnableStepNode (const BuilderGraph::Node& node);
} // namespace BuilderGraphGnn
