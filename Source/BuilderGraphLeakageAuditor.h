#pragma once

#include "BuilderGraph.h"

namespace BuilderGraphLeakageAuditor
{
bool isLeakageAuditorToolNode (const BuilderGraph::Node& node);

bool acceptsMlDataInput (const BuilderGraph::Node& node);
bool acceptsMlTestDataInput (const BuilderGraph::Node& node);
bool acceptsMlTargetInput (const BuilderGraph::Node& node);

bool canEmitMlDataOut (const BuilderGraph::Node& node);
bool canEmitMlTargetOut (const BuilderGraph::Node& node);
int mlDataOutPortCount (const BuilderGraph::Node& node);
int mlTargetOutPortCount (const BuilderGraph::Node& node);
juce::String mlDataOutPortLabel (int portIndex);
juce::String mlTargetOutPortLabel (int portIndex);

int mlPortStripHeight (const BuilderGraph::Node& node, const Recording* recording = nullptr);

void syncLeakageAuditorNodeState (BuilderGraph::Node& node);

int paramRowCount (const BuilderGraph::Node& node);
std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramIsSlider (int paramIndex);
bool paramIsToggle (int paramIndex);
float sliderNormalised (const BuilderGraph::Node& node, int paramIndex);
void setSliderFromNormalised (BuilderGraph::Node& node, int paramIndex, float t);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);
BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
juce::Rectangle<int> sliderBounds (const BuilderGraph::Node& node, int paramIndex);
juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

int statusBannerHeight (const BuilderGraph::Node& node);
bool hasStatusBanner (const BuilderGraph::Node& node);
juce::String statusBannerText (const BuilderGraph::Node& node);
juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node);
void setRunStatus (BuilderGraph::Node& node, const juce::String& message);
void setRunError (BuilderGraph::Node& node, const juce::String& error);
void clearStatusBanner (BuilderGraph::Node& node);
void applyAuditResult (BuilderGraph::Node& node, const juce::var& resultObj);
void setArtifactPath (BuilderGraph::Node& node, const juce::File& manifestPath);

juce::Point<int> trainDataInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> testDataInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> targetInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> dataOutPortPosition (const BuilderGraph::Node& node, int portIndex, const Recording* recording = nullptr);
juce::Point<int> targetOutPortPosition (const BuilderGraph::Node& node, int portIndex, const Recording* recording = nullptr);

juce::String pythonStepName();
juce::var buildRunParamsJson (const BuilderGraph& graph, const BuilderGraph::Node& node);

juce::String linkBlockedReasonTrainData (const BuilderGraph& graph, int targetId, int sourceId, int sourceOutPort);
juce::String linkBlockedReasonTestData (const BuilderGraph& graph, int targetId, int sourceId, int sourceOutPort);
juce::String linkBlockedReasonTarget (const BuilderGraph& graph, int targetId, int sourceId, int sourceOutPort);

/** True if an upstream leakage auditor failed with block-on-red enabled. */
bool upstreamLeakageBlocksModelFit (const BuilderGraph& graph, int modelFitNodeId);
} // namespace BuilderGraphLeakageAuditor
