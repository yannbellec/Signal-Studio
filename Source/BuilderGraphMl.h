#pragma once

#include "BuilderGraph.h"
#include "Tools/Recording.h"
#include <JuceHeader.h>
#include <utility>
#include <vector>

namespace BuilderGraphMl
{
enum class CardKind
{
    none,
    epochsVectorizer,
    labelExtractor,
    standardScaler,
    bandpowerExtractor,
    covarianceEstimator,
    trainTestSplit,
    modelFit,
    modelPredict
};

CardKind cardKind (const BuilderGraph::Node& node);
bool isMlPipelineNode (const BuilderGraph::Node& node);

void syncNodeState (BuilderGraph::Node& node);

/** Cutoff « Drop other » (orderLow=0) — ToolInstance::orderLow vaut 2 par défaut (ordre filtre BAND). */
void applyLabelExtractorCreationDefaults (Recording::ToolInstance& tool);

bool acceptsEpochsInput (const BuilderGraph::Node& node);
bool acceptsMlDataInput (const BuilderGraph::Node& node);
bool acceptsMlTargetInput (const BuilderGraph::Node& node);
bool acceptsModelInput (const BuilderGraph::Node& node);

bool canEmitMlDataOut (const BuilderGraph::Node& node);
bool canEmitMlTargetOut (const BuilderGraph::Node& node);
bool canEmitModelOut (const BuilderGraph::Node& node);
/** True when node emits data_matrix on DATA OUT (manifest or legacy feature extractors). */
bool emitsDataMatrixFeatures (const BuilderGraph::Node& node);

int mlDataOutPortCount (const BuilderGraph::Node& node);
int mlTargetOutPortCount (const BuilderGraph::Node& node);
juce::String mlDataOutPortLabel (const BuilderGraph::Node& node, int portIndex);
juce::String mlTargetOutPortLabel (const BuilderGraph::Node& node, int portIndex);

int paramRowCount (const BuilderGraph::Node& node);
std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
juce::String paramLabel (const BuilderGraph::Node& node, int paramIndex);
bool paramIsDropdown (const BuilderGraph::Node& node, int paramIndex);
bool paramIsTextField (const BuilderGraph::Node& node, int paramIndex);
void setLabelExtractorClassText (BuilderGraph::Node& node, int paramIndex, const juce::String& text);
bool paramIsLabelExtractorAddClassRow (const BuilderGraph::Node& node, int paramIndex);
bool paramIsLabelExtractorCutoffRow (const BuilderGraph::Node& node, int paramIndex);
/** Param index -> class label index, or -1 for add/cutoff rows. */
int labelExtractorClassIndexForParam (const BuilderGraph::Node& node, int paramIndex);
juce::Rectangle<int> labelExtractorAddRowBounds (const BuilderGraph::Node& node);
void ensureMlClassLabels (BuilderGraph::Node& node);
void syncMlClassLabelsToLegacyFields (BuilderGraph::Node& node);
void syncMlClassLabelsToParamsJson (BuilderGraph::Node& node);
bool addLabelExtractorClass (BuilderGraph::Node& node);
bool canRemoveLabelExtractorClass (const BuilderGraph::Node& node, int paramIndex);
bool removeLabelExtractorClass (BuilderGraph::Node& node, int paramIndex);
juce::Rectangle<int> labelExtractorClassTextBounds (const BuilderGraph::Node& node, int paramIndex);
juce::Rectangle<int> labelExtractorClassRemoveButtonBounds (const BuilderGraph::Node& node, int paramIndex);
bool paramIsSlider (const BuilderGraph::Node& node, int paramIndex);
bool paramIsToggle (const BuilderGraph::Node& node, int paramIndex);
bool paramIsLinkStatus (const BuilderGraph::Node& node, int paramIndex);
juce::Rectangle<int> mlToggleBounds (const BuilderGraph::Node& node, int paramIndex);

void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);
BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
juce::Rectangle<int> sliderBounds (const BuilderGraph::Node& node, int paramIndex);
float sliderNormalised (const BuilderGraph::Node& node, int paramIndex);
juce::String sliderDisplayValue (const BuilderGraph::Node& node, int paramIndex);
void setSliderFromNormalised (BuilderGraph::Node& node, int paramIndex, float t);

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

juce::Colour dataWireColour();
juce::Colour targetWireColour();

/** Dedicated port band above footer (replaces view row for ML cards). */
int mlPortStripHeight (const BuilderGraph::Node& node, const Recording* recording = nullptr);
bool usesMlStylePortLayout (const BuilderGraph::Node& node);
bool usesStandardPipelineOutPort (const BuilderGraph::Node& node);

juce::Point<int> mlDataOutPortPosition (const BuilderGraph::Node& node, int portIndex, const Recording* recording = nullptr);
juce::Point<int> mlDataInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> mlTargetOutPortPosition (const BuilderGraph::Node& node, int portIndex, const Recording* recording = nullptr);
juce::Point<int> mlTargetInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> modelOutPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> modelInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);

juce::String pythonStepName (const BuilderGraph::Node& node);
juce::var buildRunParamsJson (const BuilderGraph& graph, const BuilderGraph::Node& node);

juce::String linkBlockedReasonData (const BuilderGraph& graph, int targetId, int sourceId, int sourceOutPort);
juce::String linkBlockedReasonTarget (const BuilderGraph& graph, int targetId, int sourceId, int sourceOutPort);
juce::String linkBlockedReasonModel (const BuilderGraph& graph, int targetId, int sourceId);

/** Resolve epochs.fif directory from EEG IN chain (epoching upstream). */
juce::File resolveEpochsDirForNode (const BuilderGraph& graph, int nodeId, const juce::File& pipelineWorkDir);

struct BinaryClassLabels
{
    juce::String class0;
    juce::String class1;
    bool valid = false;
};

/** Label Extractor paired with this feature (via Split DATA link or same Epoching). */
const BuilderGraph::Node* findLinkedLabelExtractorForFeatureNode (const BuilderGraph& graph, int featureNodeId);

/** class0/class1 from paired Label Extractor on the same Split, or node fields. */
BinaryClassLabels resolveBinaryClassLabelsForFeatureNode (const BuilderGraph& graph, int featureNodeId);

/** Cutoff mode string for paired Label Extractor (must match Tensorizer filtering). */
juce::String resolveLabelCutoffForFeatureNode (const BuilderGraph& graph, int featureNodeId);

/** True when a linked Label Extractor uses Auto from file (classes resolved at run time). */
bool linkedLabelExtractorUsesAutoClasses (const BuilderGraph& graph, int featureNodeId);

/** class0/class1 + cutoff (+ auto flag) for Bandpower, Vectorizer, Covariance, DL Tensorizer. */
void appendBinaryClassRunParamsToObject (juce::DynamicObject& o,
                                         const BuilderGraph& graph,
                                         int featureNodeId,
                                         const juce::File& epochsDir);

int findEpochingNodeIdForMlNode (const BuilderGraph& graph, int mlNodeId);

/** event_id keys from epochs_meta.json (after Epoching). */
juce::StringArray loadEventLabelsFromEpochsMeta (const juce::File& epochsDir);

/** After Epoching: cache event list + fix default class0/class1 (1/2) to real marker codes. */
void syncMlNodesFromEpochsBundle (BuilderGraph& graph, int recordingIndex, const juce::File& epochsDir);
void syncScalerSplitUpstreamFromConnections (BuilderGraph& graph);

/** recordingIndex < 0 syncs all ML feature cards (pooled merged dataset). */
void syncMlNodesFromEpochsBundle (BuilderGraph& graph, const juce::File& epochsDir, int recordingIndexFilter);

/** Recording index whose rec_{N}/ work dir supplies epochs for this ML/DL card. */
int resolveRecordingForEpochsNode (const BuilderGraph& graph, int nodeId);

/** Label Extractor (auto mode): set class0/class1 from epochs_meta / markers. Returns false if unresolved. */
bool applyAutoClassesFromEpochsForNode (BuilderGraph& graph, int labelNodeId, const juce::File& epochsDir);

/** After Run: show the class codes actually used (e.g. auto-fallback picks). */
void applyRunClassLabels (BuilderGraph::Node& node, const juce::String& class0, const juce::String& class1);

struct BinaryClassRunOutcome
{
    juce::String summary;
    juce::String warning;
    juce::String resolvedClass0;
    juce::String resolvedClass1;
    int nSamples = -1;
    int nFeatures = -1;
};

bool usesBinaryClassResolution (CardKind k);
bool isBinaryClassPipelineNode (const BuilderGraph::Node& node);

/** Sync class UI, warnings, and status across Label Extractor and linked feature nodes. */
void applyBinaryClassRunOutcome (BuilderGraph& graph,
                                 BuilderGraph::Node& node,
                                 const BinaryClassRunOutcome& outcome,
                                 bool skipStatusUpdate = false);

/** Before Run: resolve placeholder/invalid manual classes on Label Extractor from epochs. */
bool ensureResolvableLabelClassesBeforeRun (BuilderGraph& graph, int labelNodeId, const juce::File& epochsDir);
} // namespace BuilderGraphMl
