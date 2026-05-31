#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>

namespace BuilderGraphShallowConvNet
{
bool isShallowConvNetToolNode (const BuilderGraph::Node& node);
bool emitsUntrainedModel (const BuilderGraph::Node& node);

void syncNodeState (BuilderGraph::Node& node);

static constexpr int paramTemporalKernel = 0;
static constexpr int paramNFilters = 1;
static constexpr int paramPoolWindow = 2;
static constexpr int paramDropout = 3;
static constexpr int lastParamIndex = paramDropout;

int temporalKernel (const BuilderGraph::Node& node);
int nFilters (const BuilderGraph::Node& node);
int poolWindow (const BuilderGraph::Node& node);
float dropout (const BuilderGraph::Node& node);

void setTemporalKernel (BuilderGraph::Node& node, int v);
void setNFilters (BuilderGraph::Node& node, int v);
void setPoolWindow (BuilderGraph::Node& node, int v);
void setDropout (BuilderGraph::Node& node, float v);

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
int paramRowCount (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramIsSlider (int paramIndex);

int statusBannerHeight (const BuilderGraph::Node& node);
bool hasStatusBanner (const BuilderGraph::Node& node);
juce::String statusBannerText (const BuilderGraph::Node& node);
juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node);
void setRunStatus (BuilderGraph::Node& node, const juce::String& message);
void setRunError (BuilderGraph::Node& node, const juce::String& error);
void setModelExportArtifacts (BuilderGraph::Node& node, const juce::File& specPath, const juce::File& manifestPath);

juce::Rectangle<int> sliderBounds (const BuilderGraph::Node& node, int paramIndex);
float sliderNormalised (const BuilderGraph::Node& node, int paramIndex);
void setSliderFromNormalised (BuilderGraph::Node& node, int paramIndex, float t);
BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

juce::Point<int> modelOutPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
} // namespace BuilderGraphShallowConvNet
