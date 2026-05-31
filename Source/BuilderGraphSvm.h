#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>
#include <utility>
#include <vector>

namespace BuilderGraphSvm
{
bool isSvmToolNode (const BuilderGraph::Node& node);
bool isSvmTrainToolNode (const BuilderGraph::Node& node);
bool emitsUntrainedModel (const BuilderGraph::Node& node);
bool acceptsModelInput (const BuilderGraph::Node& node);

void syncSvmNodeState (BuilderGraph::Node& node);
void syncSvmTrainNodeState (BuilderGraph::Node& node);

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph* graph = nullptr);

static constexpr int svmKernelParamIndex = 0;
static constexpr int svmCPenaltyParamIndex = 1;
static constexpr int svmGammaParamIndex = 2;
static constexpr int svmLastParamIndex = svmGammaParamIndex;

int gammaIndex (const BuilderGraph::Node& node);
void stepGamma (BuilderGraph::Node& node, bool next);
juce::String gammaLabel (int index);

static constexpr float kCMin = 0.1f;
static constexpr float kCMax = 10.0f;
static constexpr float kCStep = 0.1f;

int kernelIndex (const BuilderGraph::Node& node);
void stepKernel (BuilderGraph::Node& node, bool next);
juce::String kernelLabel (int index);

float penaltyC (const BuilderGraph::Node& node);
void setPenaltyC (BuilderGraph::Node& node, float c);
void stepPenaltyC (BuilderGraph::Node& node, bool next);
void setPenaltyCFromSliderNormalised (BuilderGraph::Node& node, float normalised01);

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
int paramRowCount (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramIsDropdown (int paramIndex);
bool paramIsSlider (int paramIndex);

int statusBannerHeight (const BuilderGraph::Node& node);
bool hasStatusBanner (const BuilderGraph::Node& node);
juce::String statusBannerText (const BuilderGraph::Node& node);
juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node);
void setRunStatus (BuilderGraph::Node& node, const juce::String& message);
void setRunError (BuilderGraph::Node& node, const juce::String& error);
void clearStatusBanner (BuilderGraph::Node& node);
void setModelSpecPath (BuilderGraph::Node& node, const juce::File& jsonPath);
void setTrainedModelPath (BuilderGraph::Node& node, const juce::File& joblibPath);

juce::Rectangle<int> sliderBounds (const BuilderGraph::Node& node, int paramIndex);
float sliderNormalised (const BuilderGraph::Node& node);

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

/** Yellow MODEL OUT port (footer, right of card). */
juce::Point<int> modelOutPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
/** MODEL IN port for SVM Train (footer, left). */
juce::Point<int> modelInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);

juce::Colour modelWireColour();
} // namespace BuilderGraphSvm
