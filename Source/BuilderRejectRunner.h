#pragma once

#include "BuilderGraph.h"
#include "BuilderRejectLogData.h"
#include "BuilderThresholdMonitorData.h"
#include "BuilderAveragingMonitorData.h"
#include "BuilderPsdWelchMonitorData.h"
#include "BuilderMorletTfrMonitorData.h"
#include "BuilderResampleMonitorData.h"
#include "BuilderDropChannelsMonitorData.h"
#include "BuilderBaselineMonitorData.h"
#include "BuilderConcatenateMonitorData.h"
#include "BuilderForwardModelMonitorData.h"
#include "BuilderSourceEstimateMonitorData.h"
#include "BuilderClusterPermutationMonitorData.h"
#include "BuilderExportMonitorData.h"
#include "BuilderManualInterpolationMonitorData.h"
#include "BuilderBasicStatsMonitorData.h"
#include "BuilderFunctionalConnectivityMonitorData.h"
#include "Tools/Recording.h"
#include <JuceHeader.h>

/** Runs MNE / autoreject Python scripts for BUILDER reject pipeline cards. */
namespace BuilderRejectRunner
{
enum class ScriptKind
{
    epoching,
    autoReject,
    mneThreshold,
    averaging,
    channelMath,
    psdWelch,
    morletTfr,
    resample,
    dropChannels,
    baselineCorrection,
    concatenateEpochs,
    datasetPoolEpochs,
    forwardModel,
    sourceEstimateLoreta,
    clusterPermutation,
    exportData,
    manualInterpolation,
    basicStatsTtest,
    functionalConnectivity
};

struct RunResult
{
    bool ok = false;
    juce::String message;
    juce::String error;
    int epochsBefore = -1;
    int epochsAfter = -1;
};

juce::File resolveScript (ScriptKind kind);
juce::File resolveScriptPath (const juce::String& fileName);

/** Root temp dir: …/SignalStudio/builder_reject/ */
juce::File pipelineWorkDirRoot();

/** Per-recording work dir (rec_{N}/). Never redirected to a pooled dataset dir. */
juce::File recordingWorkDir (int recordingIndex);

/** Active run work dir: pooled dataset dir when a pooled ML run is active, else recordingWorkDir. */
juce::File createPipelineWorkDir (int recordingIndex);

juce::File createPooledDatasetWorkDir (int datasetNodeId);
juce::File pooledDatasetWorkDirPath (int datasetNodeId);
bool isPooledDatasetWorkDir (const juce::File& dir);

void setActivePooledDatasetNode (int datasetNodeId);
void clearActivePooledDatasetNode();

/** Merge epochs.fif from each recording into dataset_pool_{id}/epochs.fif (MNE concatenate). */
bool mergeDatasetEpochsForPooledRun (int datasetNodeId,
                                     const std::vector<int>& recordingIndices,
                                     const juce::StringArray& fileLabels,
                                     juce::String& errorOut,
                                     juce::String* partialWarningOut = nullptr);

juce::String formatPooledMergeSummary (const juce::File& poolDir);

/** Clears rec_{N}/ only (never dataset_pool_*). */
void resetPipelineWorkDir (int recordingIndex);

bool writeWorkDirFromChannels (const juce::File& workDir,
                               const std::vector<Recording::Channel>& channels,
                               double sampleRate,
                               const std::vector<Recording::Marker>& markers);

bool readChannelsFromWorkDir (const juce::File& workDir,
                              std::vector<Recording::Channel>& channels,
                              double sampleRate);

bool readWorkDirSampleRate (const juce::File& workDir, double& outSampleRate);

bool hasEpochsBundle (const juce::File& workDir);

/** False + missingModule set if autoreject (or mne) unavailable in configured Python. */
bool rejectPythonReady (juce::String& missingModule);

/** Shown when a card needs epochs.fif but Epoching did not run upstream in this pipeline. */
juce::String missingEpochsUpstreamError();

/** True when Run must not start without epochs.fif already in workDir. */
bool scriptKindRequiresEpochsBundle (ScriptKind kind, const juce::var& paramsJson);

RunResult runScript (const juce::File& workDir, ScriptKind kind, const juce::var& paramsJson);

RunResult runRejectNode (const BuilderGraph& graph,
                         const BuilderGraph::Node& node,
                         const juce::File& workDir,
                         ScriptKind kind,
                         const juce::var& paramsJson);

juce::File rejectLogCacheDirectory();
juce::File persistRejectLog (const juce::File& workDir, int recordingIndex, int nodeId);
BuilderRejectLogData loadRejectLog (const juce::File& path);

juce::File persistThresholdMonitor (const juce::File& workDir, int recordingIndex, int nodeId);
BuilderThresholdMonitorData loadThresholdMonitor (const juce::File& path);

juce::File persistAveragingMonitor (const juce::File& workDir, int recordingIndex, int nodeId);
BuilderAveragingMonitorData loadAveragingMonitor (const juce::File& path);
juce::File averagingJointPngInCache (int recordingIndex, int nodeId);

juce::File persistChannelMathMonitor (const juce::File& workDir, int recordingIndex, int nodeId);
BuilderAveragingMonitorData loadChannelMathMonitor (const juce::File& path);
juce::File channelMathJointPngInCache (int recordingIndex, int nodeId);

juce::File persistPsdWelchMonitor (const juce::File& workDir, int recordingIndex, int nodeId);
BuilderPsdWelchMonitorData loadPsdWelchMonitor (const juce::File& path);
juce::File psdWelchPlotPngInCache (int recordingIndex, int nodeId);

juce::File persistMorletTfrMonitor (const juce::File& workDir, int recordingIndex, int nodeId);
BuilderMorletTfrMonitorData loadMorletTfrMonitor (const juce::File& path);
juce::File morletTfrHeatmapPngInCache (int recordingIndex, int nodeId);

juce::File persistResampleMonitor (const juce::File& workDir, int recordingIndex, int nodeId);
BuilderResampleMonitorData loadResampleMonitor (const juce::File& path);
juce::File resampleSummaryPngInCache (int recordingIndex, int nodeId);

juce::File persistDropChannelsMonitor (const juce::File& workDir, int recordingIndex, int nodeId);
BuilderDropChannelsMonitorData loadDropChannelsMonitor (const juce::File& path);
juce::File dropChannelsSummaryPngInCache (int recordingIndex, int nodeId);

juce::File persistBaselineCorrectionMonitor (const juce::File& workDir, int recordingIndex, int nodeId);
BuilderBaselineMonitorData loadBaselineCorrectionMonitor (const juce::File& path);
juce::File baselineCorrectionSummaryPngInCache (int recordingIndex, int nodeId);

juce::File persistEpochsSnapshot (const juce::File& workDir, int recordingIndex, int nodeId);
juce::File epochsSnapshotInCache (int recordingIndex, int nodeId);

/** Copy primary + side epoch FIFs into workDir/epochs_inputs for concatenate_epochs_run.py */
bool prepareConcatenateEpochInputs (const juce::File& workDir,
                                    const juce::File& primaryEpochsFif,
                                    const juce::File& sideEpochsFif,
                                    juce::String& error);

juce::File persistConcatenateMonitor (const juce::File& workDir, int recordingIndex, int nodeId);
BuilderConcatenateMonitorData loadConcatenateMonitor (const juce::File& path);
juce::File concatenateSummaryPngInCache (int recordingIndex, int nodeId);

juce::File persistForwardModelMonitor (const juce::File& workDir, int recordingIndex, int nodeId);
BuilderForwardModelMonitorData loadForwardModelMonitor (const juce::File& path);
juce::File forwardModelSummaryPngInCache (int recordingIndex, int nodeId);
juce::File forwardSolutionInCache (int recordingIndex, int nodeId);

juce::File persistEvokedSnapshot (const juce::File& workDir, int recordingIndex, int nodeId);
juce::File evokedSnapshotInCache (int recordingIndex, int nodeId);

bool prepareSourceEstimateInputs (const juce::File& workDir,
                                    const juce::File& evokedFif,
                                    const juce::File& forwardFif,
                                    juce::String& error);

juce::File persistSourceEstimateMonitor (const juce::File& workDir, int recordingIndex, int nodeId);
BuilderSourceEstimateMonitorData loadSourceEstimateMonitor (const juce::File& path);
juce::File sourceEstimateBrainPngInCache (int recordingIndex, int nodeId);
juce::File sourceEstimateStcLhInCache (int recordingIndex, int nodeId);

juce::File persistClusterPermutationMonitor (const juce::File& workDir, int recordingIndex, int nodeId);
BuilderClusterPermutationMonitorData loadClusterPermutationMonitor (const juce::File& path);
juce::File clusterPermutationMonitorInCache (int recordingIndex, int nodeId);

juce::File persistExportDataMonitor (const juce::File& workDir, int recordingIndex, int nodeId);
BuilderExportMonitorData loadExportDataMonitor (const juce::File& path);

juce::File persistManualInterpolationMonitor (const juce::File& workDir, int recordingIndex, int nodeId);
BuilderManualInterpolationMonitorData loadManualInterpolationMonitor (const juce::File& path);
juce::File manualInterpolationTopoPngInCache (int recordingIndex, int nodeId);

juce::File persistBasicStatsMonitor (const juce::File& workDir, int recordingIndex, int nodeId);
BuilderBasicStatsMonitorData loadBasicStatsMonitor (const juce::File& path);

juce::File persistFunctionalConnectivityMonitor (const juce::File& workDir, int recordingIndex, int nodeId);
BuilderFunctionalConnectivityMonitorData loadFunctionalConnectivityMonitor (const juce::File& path);
juce::File functionalConnectivityHeatmapPngInCache (int recordingIndex, int nodeId);
juce::File functionalConnectivityChordPngInCache (int recordingIndex, int nodeId);
} // namespace BuilderRejectRunner
