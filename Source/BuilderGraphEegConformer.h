#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>

namespace BuilderGraphEegConformer
{
bool isEegConformerToolNode (const BuilderGraph::Node& node);
bool emitsUntrainedModel (const BuilderGraph::Node& node);

void syncNodeState (BuilderGraph::Node& node);

static constexpr int paramTemporalKernel = 0;
static constexpr int paramSpatialFilters = 1;
static constexpr int paramEmbedDim = 2;
static constexpr int paramHeads = 3;
static constexpr int paramLayers = 4;
static constexpr int paramPoolKernel = 5;
static constexpr int paramPoolStride = 6;
static constexpr int paramDropout = 7;
static constexpr int lastParamIndex = paramDropout;

int temporalKernel (const BuilderGraph::Node& node);
int spatialFilters (const BuilderGraph::Node& node);
int embedDim (const BuilderGraph::Node& node);
int heads (const BuilderGraph::Node& node);
int layers (const BuilderGraph::Node& node);
int poolKernel (const BuilderGraph::Node& node);
int poolStride (const BuilderGraph::Node& node);
float dropout (const BuilderGraph::Node& node);

void setTemporalKernel (BuilderGraph::Node& node, int v);
void setSpatialFilters (BuilderGraph::Node& node, int v);
void setEmbedDim (BuilderGraph::Node& node, int v);
void setHeads (BuilderGraph::Node& node, int v);
void setLayers (BuilderGraph::Node& node, int v);
void setPoolKernel (BuilderGraph::Node& node, int v);
void setPoolStride (BuilderGraph::Node& node, int v);
void setDropout (BuilderGraph::Node& node, float v);

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
int paramRowCount (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramIsSlider (int paramIndex);

juce::Rectangle<int> sliderBounds (const BuilderGraph::Node& node, int paramIndex);
float sliderNormalised (const BuilderGraph::Node& node, int paramIndex);
void setSliderFromNormalised (BuilderGraph::Node& node, int paramIndex, float t);
BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

juce::Point<int> modelOutPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
} // namespace BuilderGraphEegConformer
