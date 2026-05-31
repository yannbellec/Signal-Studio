#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>
#include <utility>
#include <vector>

namespace BuilderGraphDl
{
enum class CardKind
{
    none,
    epochsTensorizer,
    neuralNetFit,
    neuralNetPredict,
    lossAccuracyMonitor,
    dlEvalMonitor
};

CardKind cardKind (const BuilderGraph::Node& node);
bool isDlPipelineNode (const BuilderGraph::Node& node);
/** DL cards executed by dl_pipeline_run.py (excludes Loss / Eval monitors). */
bool isDlRunnableStepNode (const BuilderGraph::Node& node);

void syncNodeState (BuilderGraph::Node& node);

bool acceptsEpochsInput (const BuilderGraph::Node& node);
bool acceptsMlDataInput (const BuilderGraph::Node& node);
bool acceptsMlTargetInput (const BuilderGraph::Node& node);
bool acceptsModelInput (const BuilderGraph::Node& node);
bool acceptsMlHistoryInput (const BuilderGraph::Node& node);
bool acceptsMlPredInput (const BuilderGraph::Node& node);
bool acceptsMlGraphInput (const BuilderGraph::Node& node);
bool acceptsMlSpikesInput (const BuilderGraph::Node& node);
bool acceptsMlDomainTargetDataInput (const BuilderGraph::Node& node);
juce::Point<int> mlDomainTargetDataInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);

bool canEmitMlDataOut (const BuilderGraph::Node& node);
bool canEmitMlTargetOut (const BuilderGraph::Node& node);
bool canEmitModelOut (const BuilderGraph::Node& node);
bool canEmitMlHistoryOut (const BuilderGraph::Node& node);

int mlDataOutPortCount (const BuilderGraph::Node& node);
int mlTargetOutPortCount (const BuilderGraph::Node& node);

int paramRowCount (const BuilderGraph::Node& node);
int paramRowCount (const BuilderGraph* graph, const BuilderGraph::Node& node);
std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph* graph,
                                                                 const BuilderGraph::Node& node);
juce::String paramLabel (const BuilderGraph::Node& node, int paramIndex);
bool paramIsSlider (const BuilderGraph::Node& node, int paramIndex);
bool paramIsDropdown (const BuilderGraph::Node& node, int paramIndex);
bool paramIsToggle (const BuilderGraph::Node& node, int paramIndex);
bool paramIsLinkStatus (const BuilderGraph::Node& node, int paramIndex);
bool paramIsReadOnlyInfo (const BuilderGraph::Node& node, int paramIndex);
bool paramIsStopButton (const BuilderGraph::Node& node, int paramIndex);
juce::Rectangle<int> stopButtonBounds (const BuilderGraph::Node& node);
juce::Rectangle<int> sliderBounds (const BuilderGraph::Node& node, int paramIndex);
float sliderNormalised (const BuilderGraph::Node& node, int paramIndex);
juce::String sliderDisplayValue (const BuilderGraph::Node& node, int paramIndex);
void setSliderFromNormalised (BuilderGraph::Node& node, int paramIndex, float t);
BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

int statusBannerHeight (const BuilderGraph::Node& node);
bool hasStatusBanner (const BuilderGraph::Node& node);
juce::String statusBannerText (const BuilderGraph::Node& node);
juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node);
void setRunStatus (BuilderGraph::Node& node, const juce::String& message, int nSamples = -1, int nFeatures = -1);
void setRunWarning (BuilderGraph::Node& node,
                    const juce::String& warningMessage,
                    const juce::String& summary,
                    int nSamples = -1,
                    int nFeatures = -1);
void setRunError (BuilderGraph::Node& node, const juce::String& error);
void clearStatusBanner (BuilderGraph::Node& node);
void setArtifactPath (BuilderGraph::Node& node, const juce::File& manifestPath);
void setHistoryJsonPath (BuilderGraph::Node& node, const juce::File& path);

juce::Colour dataWireColour();
juce::Colour targetWireColour();
juce::Colour historyWireColour();

int mlPortStripHeight (const BuilderGraph::Node& node, const Recording* recording = nullptr);
bool usesDlStylePortLayout (const BuilderGraph::Node& node);
int plotAreaHeight (const BuilderGraph::Node& node);
int monitorParamsPixelHeight (const BuilderGraph::Node& node);
int historyMonitorStopStripHeight();

juce::Point<int> mlDataOutPortPosition (const BuilderGraph::Node& node, int portIndex, const Recording* recording = nullptr);
juce::Point<int> mlDataInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> mlTargetOutPortPosition (const BuilderGraph::Node& node, int portIndex, const Recording* recording = nullptr);
juce::Point<int> mlTargetInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> mlGraphInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> mlSpikesInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::String linkBlockedReasonSpikes (const BuilderGraph& graph, int targetId, int sourceId, int sourceOutPort);
juce::Point<int> modelOutPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> modelInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> historyOutPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> historyInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> predInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> truthInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);

juce::String pythonStepName (const BuilderGraph::Node& node);
juce::var buildRunParamsJson (const BuilderGraph& graph, const BuilderGraph::Node& node);

juce::String linkBlockedReasonData (const BuilderGraph& graph, int targetId, int sourceId, int sourceOutPort);
juce::String linkBlockedReasonTarget (const BuilderGraph& graph, int targetId, int sourceId, int sourceOutPort);
juce::String linkBlockedReasonModel (const BuilderGraph& graph, int targetId, int sourceId);
juce::String linkBlockedReasonHistory (const BuilderGraph& graph, int targetId, int sourceId, int sourceOutPort);
juce::String linkBlockedReasonPred (const BuilderGraph& graph, int targetId, int sourceId, int sourceOutPort);
juce::String linkBlockedReasonTruth (const BuilderGraph& graph, int targetId, int sourceId, int sourceOutPort);

bool isDlHistoryMonitorToolNode (const BuilderGraph::Node& node);
bool isTrainingHistoryMonitorToolNode (const BuilderGraph::Node& node);
bool isDlEvalMonitorToolNode (const BuilderGraph::Node& node);
void syncDlHistoryMonitorNodeState (BuilderGraph::Node& node);
void syncDlEvalMonitorNodeState (BuilderGraph::Node& node);
} // namespace BuilderGraphDl
