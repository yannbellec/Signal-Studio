#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>

namespace BuilderGraphTSCeption
{
bool isTSCeptionToolNode (const BuilderGraph::Node& node);
bool emitsUntrainedModel (const BuilderGraph::Node& node);

void syncNodeState (BuilderGraph::Node& node);

static constexpr int paramTemporalFilters = 0;
static constexpr int paramAsymKernels = 1;
static constexpr int paramGlobalKernels = 2;
static constexpr int paramDropout = 3;
static constexpr int lastParamIndex = paramDropout;

int temporalFilters (const BuilderGraph::Node& node);
int asymKernels (const BuilderGraph::Node& node);
int globalKernels (const BuilderGraph::Node& node);
float dropout (const BuilderGraph::Node& node);

void setTemporalFilters (BuilderGraph::Node& node, int v);
void setAsymKernels (BuilderGraph::Node& node, int v);
void setGlobalKernels (BuilderGraph::Node& node, int v);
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
} // namespace BuilderGraphTSCeption
