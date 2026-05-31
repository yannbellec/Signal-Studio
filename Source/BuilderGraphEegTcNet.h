#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>

namespace BuilderGraphEegTcNet
{
bool isEegTcNetToolNode (const BuilderGraph::Node& node);
bool emitsUntrainedModel (const BuilderGraph::Node& node);

void syncNodeState (BuilderGraph::Node& node);

static constexpr int paramSpatialFilters = 0;
static constexpr int paramTcnKernel = 1;
static constexpr int paramTcnBlocks = 2;
static constexpr int paramDilationMult = 3;  // cycle: x2, x3
static constexpr int paramCausal = 4;        // toggle
static constexpr int paramDropout = 5;
static constexpr int lastParamIndex = paramDropout;

int spatialFilters (const BuilderGraph::Node& node);
int tcnKernel (const BuilderGraph::Node& node);
int tcnBlocks (const BuilderGraph::Node& node);
int dilationMultIndex (const BuilderGraph::Node& node);
int dilationMultValue (const BuilderGraph::Node& node);
bool causal (const BuilderGraph::Node& node);
float dropout (const BuilderGraph::Node& node);

void setSpatialFilters (BuilderGraph::Node& node, int v);
void setTcnKernel (BuilderGraph::Node& node, int v);
void setTcnBlocks (BuilderGraph::Node& node, int v);
void setDilationMultIndex (BuilderGraph::Node& node, int v);
void setCausal (BuilderGraph::Node& node, bool v);
void setDropout (BuilderGraph::Node& node, float v);

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
int paramRowCount (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramIsSlider (int paramIndex);
bool paramIsDropdown (int paramIndex);
bool paramIsToggle (int paramIndex);

juce::Rectangle<int> sliderBounds (const BuilderGraph::Node& node, int paramIndex);
float sliderNormalised (const BuilderGraph::Node& node, int paramIndex);
void setSliderFromNormalised (BuilderGraph::Node& node, int paramIndex, float t);
BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

juce::Point<int> modelOutPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
} // namespace BuilderGraphEegTcNet
