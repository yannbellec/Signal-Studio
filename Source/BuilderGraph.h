#pragma once

#include "Tools/Recording.h"
#include <JuceHeader.h>
#include <vector>

// UI strings: English ASCII only - see Source/Builder/BUILDER_UI_LOCALE.md

/** BUILDER pipeline graph on the 2D canvas (content coordinates, like HOME). */
class BuilderGraph
{
public:
    enum class NodeKind { eeg, dataset, tool };

    struct Node
    {
        // ── Identity & Layout ───────────────────────────────────────────
        int id = 0;
        NodeKind kind = NodeKind::eeg;
        juce::Point<int> position;
        juce::String title;
        int recordingIndex = -1;
        /** Virtual FILES folder id (sidebarFolderNames_ index) for dataset source cards. */
        int datasetFolderId = -1;
        /** Recording indices belonging to datasetFolderId (refreshed before Run). */
        std::vector<int> datasetRecordingIndices;
        int datasetBatchSucceeded = 0;
        int datasetBatchFailed = 0;
        juce::String datasetLastRunSummary;
        /** 0 = per-file ML/DL, 1 = pooled merged epochs for ML/DL. */
        int datasetProcessingMode = 0;
        juce::String sbuilderPath;
        juce::String builtinId;
        Recording::ToolInstance toolInstance;

        // ── Port Connections (graph topology) ───────────────────────────
        int inputFromNodeId = -2;
        int secondInputFromNodeId = -2;
        double secondInputConnectedAtSec = -1.0;
        int viewInputFromNodeId = -2;
        int modelInputFromNodeId = -2;
        double modelInputConnectedAtSec = -1.0;
        // ── SVM / Riemannian ML ──────────────────────────────────────────
        juce::String svmModelSpecJsonPath;
        juce::String svmTrainedModelPath;
        bool svmModelTrained = false;
        /** Riemannian classifier: pyriemann spec JSON (MODEL OUT -> Model Fit). */
        juce::String riemannModelSpecJsonPath;
        bool riemannModelTrained = false;
        /** Covariance Estimator: 0=SCM, 1=Ledoit-Wolf, 2=OAS, 3=MCD. */
        int mlCovarianceEstimator = 1;
        bool mlCovarianceFilterBank = false;
        /** Riemannian Classifier params. */
        int riemannAlgorithm = 1;
        int riemannMetric = 0;
        /** Riemannian Manifold Viewer. */
        int riemannManifoldViewMode = 0;
        bool riemannManifoldShowMeans = true;
        /** Riemannian Autoencoder architecture (unsupervised DL). */
        int aeBackboneType = 0;
        int aeLatentDimIndex = 1;
        bool aeDenoisingMode = false;
        juce::String aeModelSpecJsonPath;
        bool aeModelTrained = false;
        /** Signal Reconstruction Monitor. */
        int aeReconChannelIndex = 0;
        int aeReconOverlayMode = 0;
        int aeReconTrialIndex = 0;
        juce::String aeReconMonitorJsonPath;
        /** Latent Space Explorer. */
        int aeLatentProjection = 0;
        juce::String aeLatentExplorerJsonPath;
        // ── SNN (Spiking Neural Network) ────────────────────────────────
        int snnEncodingMethod = 0;
        int snnTimeStepIndex = 2;
        float snnFiringThreshold = 0.5f;
        juce::String snnSpikesManifestPath;
        /** SNN Architecture. */
        int snnNeuronDynamics = 0;
        int snnTauIndex = 2;
        bool snnSoftReset = false;
        juce::String snnModelSpecJsonPath;
        bool snnModelTrained = false;
        /** Raster Plot & Membrane Viewer. */
        int snnRasterLayerIndex = 1;
        bool snnRasterMembraneMode = false;
        int snnRasterTrialIndex = 0;
        juce::String snnRasterMonitorJsonPath;
        /** SPIKES port (green) — discrete spike trains. */
        int mlSpikesInputFromNodeId = -2;
        int mlSpikesInputSourceOutPort = 0;
        double mlSpikesInputConnectedAtSec = -1.0;
        // ── Domain Adaptation / Transfer Learning ─────────────────────
        int daTargetSubjectIndex = 0;
        float daTargetLabelRatio = 0.0f;
        int daAlignmentStrategy = 0;
        int daBackboneType = 0;
        juce::String daSourceManifestPath;
        juce::String daTargetManifestPath;
        juce::String daModelSpecJsonPath;
        bool daModelTrained = false;
        int daProjectionMethod = 0;
        bool daColorizeByDomain = true;
        juce::String daAlignmentMonitorJsonPath;
        /** TARGET domain DATA IN (teal) — second data stream for DA Fit / monitor. */
        int mlDomainTargetDataInputFromNodeId = -2;
        int mlDomainTargetDataInputSourceOutPort = 0;
        double mlDomainTargetDataInputConnectedAtSec = -1.0;
        // ── Generative (GAN / Diffusion) ────────────────────────────────
        int genAlgorithmType = 0;
        int genBackboneType = 0;
        int genLatentDimIndex = 1;
        bool genConditioning = false;
        juce::String genModelSpecJsonPath;
        bool genModelTrained = false;
        int genAdvDiscriminatorSteps = 5;
        float genAdvGradientPenalty = 10.0f;
        int genTargetTrialCount = 10000;
        float genSyntheticRealRatio = 3.0f;
        bool genClassBalancing = false;
        juce::String genSyntheticManifestPath;
        juce::String genAugmentedManifestPath;
        int genInspectorViewMode = 0;
        bool genInspectorComputeFid = false;
        float genInspectorFidScore = -1.0f;
        juce::String genInspectorJsonPath;
        // ── FBCSP / xDAWN ────────────────────────────────────────────────
        juce::String fbBandsText;
        int fbFilterDesign = 0;
        int fbFilterOrder = 4;
        /** FBCSP Classifier. */
        juce::String fbcspModelSpecJsonPath;
        bool fbcspModelTrained = false;
        int fbcspMComponents = 4;
        int fbcspFeatureSelection = 0;
        int fbcspFeaturesToKeep = 10;
        int fbcspFinalClassifier = 0;
        /** FBCSP Selection Viewer. */
        int fbcspViewerSortMode = 0;
        juce::String fbcspSelectionJsonPath;
        /** xDAWN Spatial Filter (P300 / ERP). */
        int xdawnNFilters = 4;
        int xdawnSignalEstimator = 0;
        juce::String xdawnModelManifestPath;
        bool xdawnSpatialFilterDone = false;
        /** xDAWN Classifier (BLDA / SVM spec). */
        juce::String xdawnClassifierSpecJsonPath;
        bool xdawnClassifierTrained = false;
        int xdawnClassifierType = 0;
        /** ERP / xDAWN Enhancer Viewer. */
        int xdawnErpDisplayMode = 0;
        bool xdawnErpShowBaseline = true;
        juce::String xdawnErpJsonPath;
        /** SYNTHETIC DATA IN (magenta) — fake trials for inspector. */
        int mlSyntheticDataInputFromNodeId = -2;
        int mlSyntheticDataInputSourceOutPort = 0;
        double mlSyntheticDataInputConnectedAtSec = -1.0;
        // ── Deep Learning Architectures ──────────────────────────────────
        juce::String eegNetModelSpecJsonPath;
        juce::String eegNetTrainedModelPath;
        bool eegNetModelTrained = false;
        /** DeepConvNet: untrained spec + trained checkpoint paths after Run. */
        juce::String deepConvNetModelSpecJsonPath;
        bool deepConvNetModelTrained = false;
        int dcnTemporalKernel = 25;
        int dcnFirstFilters = 25;
        int dcnDeepBlocks = 3;
        int dcnActivationIndex = 0;   // 0=ELU, 1=ReLU, 2=LeakyReLU
        int dcnPoolingIndex = 0;      // 0=Max, 1=Average
        float dcnDropout = 0.5f;
        /** ShallowConvNet: untrained spec + trained checkpoint paths after Run. */
        juce::String shallowConvNetModelSpecJsonPath;
        bool shallowConvNetModelTrained = false;
        int scnTemporalKernel = 25;
        int scnNFilters = 40;
        int scnPoolWindow = 75;
        float scnDropout = 0.5f;
        /** EEG-TCNet: untrained spec + trained checkpoint paths after Run. */
        juce::String eegTcNetModelSpecJsonPath;
        bool eegTcNetModelTrained = false;
        int tcnF1 = 8;
        int tcnKernelSize = 4;
        int tcnNumBlocks = 2;
        int tcnDilationMultIndex = 0;  // 0=x2, 1=x3
        bool tcnCausal = true;
        float tcnDropout = 0.3f;
        /** EEG-Conformer: untrained spec + trained checkpoint paths after Run. */
        juce::String eegConformerModelSpecJsonPath;
        bool eegConformerModelTrained = false;
        int cfmTemporalKernel = 25;
        int cfmSpatialFilters = 40;
        int cfmEmbedDim = 40;
        int cfmHeads = 10;
        int cfmLayers = 6;
        int cfmPoolKernel = 75;
        int cfmPoolStride = 15;
        float cfmDropout = 0.5f;
        /** TSCeption: untrained spec + trained checkpoint paths after Run. */
        juce::String tscModelSpecJsonPath;
        bool tscModelTrained = false;
        int tscTemporalFilters = 15;
        int tscAsymKernels = 4;
        int tscGlobalKernels = 4;
        float tscDropout = 0.5f;
        /** EEG-Transformer: untrained spec + trained checkpoint paths after Run. */
        juce::String eegTransformerModelSpecJsonPath;
        bool eegTransformerModelTrained = false;
        /** Epochs Tensorizer: 0 = Standard (3D), 1 = Tokens / Patches. */
        int dlTensorMode = 0;
        float dlPatchSizeMs = 50.0f;
        float dlPatchOverlapPercent = 25.0f;
        bool dlPositionalEncoding = true;
        int dlNumHeads = 8;
        int dlNumLayers = 4;
        int dlEmbedDim = 64;
        float dlTransformerDropout = 0.25f;
        int dlMlpExpansionRate = 4;
        /** Neural Net Fit: 0 = fixed LR, 1 = warmup + cosine decay. */
        int dlLrScheduler = 1;
        bool dlUseAdamW = true;
        /** FC Matrix (MODEL / attention XAI). */
        int dlFcAttnLayer = -1;
        int dlFcAttnHead = 0;
        float dlFcAttnThresholdPct = 15.0f;
        int dlF1 = 8;
        int dlDepthMultiplier = 2;
        float dlDropout = 0.5f;
        int dlBatchSize = 16;
        int dlMaxEpochs = 100;
        float dlLearningRate = 0.001f;
        juce::String dlHistoryJsonPath;
        juce::String dlEvalMonitorJsonPath;
        bool dlTrainingStopRequested = false;
        /** TOPO / PSD dual-port monitor: cached Python plot + result.json. */
        juce::String viewerInspectJsonPath;
        juce::String viewerInspectPlotPath;
        juce::String viewerInspectLastError;
        int viewerInspectColormapIndex = 0;
        int viewerInspectContourCount = 6;
        /** Loss monitor: 0 = loss only, 1 = accuracy only, 2 = both. */
        int dlHistCurveDisplay = 2;
        float dlHistSmoothing = 0.0f;
        bool dlHistXAxisIterations = false;
        /** ROC monitor: 0 = ROC, 1 = precision-recall. */
        int dlRocCurveKind = 0;
        bool dlRocConfidenceBand = false;
        /** Universal Evaluation Monitor: decision threshold on proba; report toggles. */
        float dlEvalDecisionThreshold = 0.5f;
        bool dlEvalShowPercent = false;
        bool dlEvalShowF1 = true;
        bool dlEvalShowAccuracy = true;
        bool dlEvalShowKappa = true;
        bool dlEvalShowPrecision = false;
        bool dlEvalShowRecall = false;
        /** Training History: 0 = linear Y, 1 = log Y. */
        bool dlHistLogScale = false;
        /** Universal Model Inspector sliders. */
        int mlInspectorDepth = 1;
        int mlInspectorFeature = 1;
        int mlInspectorDepthMax = 1;
        int mlInspectorFeatureMax = 1;
        bool mlInspectorDepthSliderEnabled = true;
        float mlInspectorSparsityPct = 15.0f;
        /** Model Inspector: GNN XAI mode (from inspector JSON). */
        bool mlInspectorGnnMode = false;
        bool mlInspectorFeatureGatEnabled = false;
        // ── GNN (Graph Neural Network) ────────────────────────────────
        int gnnGraphLayoutMode = 0;
        float gnnGraphEdgeThreshold = 0.35f;
        bool gnnGraphShowLabels = true;
        juce::String gnnGraphStructureJsonPath;
        /** Graph Adjacency Builder: edge definition + physical radius (cm). */
        int gnnEdgeMethod = 0;
        float gnnSparsityRadiusCm = 3.0f;
        juce::String gnnGraphManifestPath;
        /** GNN Architecture: layer type, depth, pooling. */
        int gnnLayerType = 0;
        int gnnHiddenLayers = 3;
        int gnnGlobalPool = 0;
        juce::String gnnModelSpecJsonPath;
        bool gnnModelTrained = false;
        /** GNN Brain monitor: MODEL + GRAPH XAI. */
        int mlGraphInputFromNodeId = -2;
        int mlGraphInputSourceOutPort = 0;
        double mlGraphInputConnectedAtSec = -1.0;
        int gnnVisualizePhase = 0;
        bool gnnPulseAnimation = true;
        juce::String gnnBrainMonitorJsonPath;
        juce::String gnnBrainMonitorPngPath;
        /** Loss & Accuracy Monitor: HISTORY IN from Neural Net Fit (-2 disconnected). */
        int mlHistoryInputFromNodeId = -2;
        int mlHistoryInputSourceOutPort = 0;
        double mlHistoryInputConnectedAtSec = -1.0;
        // ── ML Pipeline & Evaluation ─────────────────────────────────────
        juce::String mlArtifactPath;
        /** Epoching node that supplies epochs.fif for this ML card (-2 = unset). Not the green IN port. */
        int mlEpochingSourceNodeId = -2;
        /** ML DATA IN (-2 disconnected). */
        int mlDataInputFromNodeId = -2;
        int mlDataInputSourceOutPort = 0;
        double mlDataInputConnectedAtSec = -1.0;
        /** ML TEST DATA IN (second cyan port on Leakage Auditor; -2 disconnected). */
        int mlTestDataInputFromNodeId = -2;
        int mlTestDataInputSourceOutPort = 0;
        double mlTestDataInputConnectedAtSec = -1.0;
        /** ML TARGET IN (-2 disconnected). */
        int mlTargetInputFromNodeId = -2;
        int mlTargetInputSourceOutPort = 0;
        double mlTargetInputConnectedAtSec = -1.0;
        /** Leakage & Integrity Auditor — sensitivity and last-run status (-1 unknown, 0 green, 1 orange, 2 red). */
        float leakageTemporalMarginSec = 5.0f;
        bool leakageStrictScalerCheck = true;
        bool leakageBlockOnRed = true;
        bool leakageCheckTemporal = true;
        bool leakageCheckScaler = true;
        bool leakageCheckDuplicates = true;
        bool leakageCheckClassBalance = true;
        float leakageClassImbalanceThreshold = 0.70f;
        float leakageScalerMeanTol = 0.08f;
        float leakageScalerVarTol = 0.12f;
        int leakageDuplicateMaxRows = 8000;
        int leakageStatusTemporal = -1;
        int leakageStatusScaler = -1;
        int leakageStatusDuplicates = -1;
        int leakageStatusClasses = -1;
        bool leakageAuditPassed = false;
        juce::String leakageReportJsonPath;
        /** Confusion Matrix Monitor: PRED IN (y_pred) (-2 disconnected). */
        int mlPredInputFromNodeId = -2;
        int mlPredInputSourceOutPort = 0;
        double mlPredInputConnectedAtSec = -1.0;
        /** Confusion Matrix Monitor: show row-normalized % in heatmap cells. */
        bool mlConfusionNormalize = false;
        /** Cached sklearn confusion_matrix JSON after compute. */
        juce::String confusionMatrixMonitorJsonPath;
        /** Cached sklearn classification_report JSON after compute. */
        juce::String classificationReportMonitorJsonPath;
        /** Cached sklearn ROC/AUC monitor JSON after compute. */
        juce::String rocAucMonitorJsonPath;
        /** MODEL IN source output port (split/fit). */
        int modelInputSourceOutPort = 0;
        /** Label Extractor: class labels (event_id keys); class 0/1 mirrored for ML scripts. */
        juce::StringArray mlClassLabels;
        juce::String mlClass0Label;
        juce::String mlClass1Label;
        /** Cached event_id keys from epochs (JSON string array). */
        juce::String mlEventLabelsJson;
        /** Train/Test Split: fraction held out for test. */
        float mlTestSize = 0.2f;
        bool mlShuffle = true;
        /** Label Extractor: pick class0/class1 from epochs file (markers / events) before Run. */
        bool mlAutoClassFromFile = false;
        /** Label Extractor: user typed classes — never overwrite from epochs unless Auto from file is on. */
        bool mlClassLabelsUserEdited = false;
        /** Standard Scaler: DATA IN from Train/Test Split (fit on train, transform test). */
        bool mlScalerSplitUpstream = false;
        /** SVM RBF: 0 = scale, 1 = auto. */
        int mlGammaIndex = 0;
        /** ML status: samples/features after Run (-1 hidden). */
        int mlLastSampleCount = -1;
        int mlLastFeatureCount = -1;
        // ── Card Display State ───────────────────────────────────────────
        double inputConnectedAtSec = -1.0;
        bool collapsed = false;
        /** 0 = default category colour. */
        juce::uint32 customAccentArgb = 0;
        juce::uint32 customCardBgArgb = 0;
        /** Greyed-out card, skipped by BUILDER pipeline Run. */
        bool bypassed = false;
        /** Declarative plugin card id (signalstudio.*). Empty = legacy resolution. */
        juce::String cardId;
        /** JSON object string of param values keyed by manifest param key. */
        juce::String paramsJson = "{}";
        // ── Event Mapping & Behavioral ────────────────────────────────
        juce::String externalMarkerFilePath;
        /** READ EVENTS: >= 0 shows success banner with marker count; -1 = hidden. */
        int eventsImportConfirmCount = -1;
        /** EVENT MAPPER: JSON rules [{"codes":"1,2","label":"Fixation"}, ...]. */
        juce::String eventMapperRulesJson;
        /** EVENT MAPPER: true = keep unmapped codes; false = remove from timeline. */
        bool eventMapperKeepUnmapped = true;
        /** EVENT MAPPER: match suffix after last space (BrainVision-style); default exact match. */
        bool eventMapperBrainVisionTrim = false;
        /** EVENT MAPPER: >= 0 status banner after Run; -1 hidden. */
        int eventMapperLastCount = -1;
        /** EVENT MAPPER: show embedded before/after histogram under params. */
        bool eventMapperVisualizeOpen = false;
        /** EVENT MAPPER: frozen input markers for sanity chart (JSON array). */
        juce::String eventMapperSanityBeforeMarkersJson;
        /** LATENCY SHIFTER: marker label to shift, or "All". */
        juce::String latencyShifterTarget;
        /** LATENCY SHIFTER: temporal offset in milliseconds (+ = later). */
        float latencyShifterOffsetMs = 0.0f;
        /** LATENCY SHIFTER: >= 0 status banner after Run; -1 hidden. */
        int latencyShifterLastCount = -1;
        /** LATENCY SHIFTER: embedded before/after timeline preview. */
        bool latencyShifterVisualizeOpen = false;
        /** LATENCY SHIFTER: frozen input markers for timeline preview (JSON). */
        juce::String latencyShifterSanityBeforeMarkersJson;
        /** BEHAVIORAL LINKER: trigger pattern (label or comma-separated aliases). */
        juce::String behavioralLinkerEventA;
        /** BEHAVIORAL LINKER: condition pattern. */
        juce::String behavioralLinkerEventB;
        /** BEHAVIORAL LINKER: meta-event label to append. */
        juce::String behavioralLinkerOutputName;
        double behavioralLinkerWindowMinMs = 200.0;
        double behavioralLinkerWindowMaxMs = 800.0;
        bool behavioralLinkerPlaceAtA = true;
        bool behavioralLinkerConditionNot = false;
        bool behavioralLinkerBrainVisionTrim = false;
        /** BEHAVIORAL LINKER: >= 0 status banner after Run; -1 hidden. */
        int behavioralLinkerLastCreatedCount = -1;
        bool behavioralLinkerVisualizeOpen = false;
        juce::String behavioralLinkerSanityBeforeMarkersJson;
        // ── Epoching & Rejection ─────────────────────────────────────────
        float rejectEpochTmin = -0.2f;
        float rejectEpochTmax = 0.8f;
        /** EPOCHING: apply baseline in mne.Epochs() at creation. Off → use Baseline Correction card after cleaning. */
        bool rejectEpochBaselineOn = false;
        float rejectEpochBaselineBmin = -0.2f;
        float rejectEpochBaselineBmax = 0.0f;
        /** EPOCHING: drop epochs overlapping raw BAD annotations. */
        bool rejectEpochRejectByAnnotation = true;
        /** EPOCHING: MNE event_repeated — 0=drop, 1=merge, 2=error. */
        int rejectEpochEventRepeatedIndex = 0;
        /** AUTO_REJECT: consensus 0..1, per-channel ML thresholds. */
        float rejectConsensus = 0.5f;
        bool rejectInterpolate = true;
        /** Cross-validation folds (autoreject cv, default 10). */
        int rejectAutoRejectCv = 10;
        /** Index into n_interpolate presets ([1,4,8], [1,2,4], …). */
        int rejectNInterpolatePresetIndex = 0;
        /** 0 = fast (random search), 1 = exhaustive (Bayesian). */
        int rejectModeIndex = 0;
        /** MNE threshold: peak / flat per channel type (microvolts), MNE drop_bad keys. */
        float rejectPeakEegUv = 150.0f;
        float rejectPeakEogUv = 250.0f;
        float rejectFlatEegUv = 1.0f;
        float rejectFlatEogUv = 1.0f;
        /** 0 = epochs (drop_bad), 1 = raw (annotate_amplitude). */
        int rejectTargetIndex = 0;
        /** Status banner after Run (-1 hidden). */
        int rejectEpochsBefore = -1;
        int rejectEpochsAfter = -1;
        juce::String rejectLastError;
        juce::String rejectLastMessage;
        /** ML Label Extractor: auto-fallback warning (yellow banner). */
        bool mlRunWarning = false;
        juce::String rejectLastWarning;
        /** AUTO_REJECT: cached reject_log.json after Run (for Reject Log monitor). */
        juce::String rejectLogJsonPath;
        /** MNE THRESHOLD: cached threshold_monitor.json after Run. */
        juce::String rejectThresholdMonitorJsonPath;
        /** AVERAGING: cached averaging_monitor.json + plot_joint PNG after Run. */
        juce::String rejectAveragingMonitorJsonPath;
        juce::String rejectAveragingJointPngPath;
        /** CHANNEL MATH: cached channel_math_monitor.json + plot_joint PNG after Run. */
        juce::String rejectChannelMathMonitorJsonPath;
        juce::String rejectChannelMathJointPngPath;
        /** PSD WELCH: cached psd_welch_monitor.json + 2D plot PNG after Run. */
        juce::String rejectPsdWelchMonitorJsonPath;
        juce::String rejectPsdWelchPlotPngPath;
        /** MORLET TFR: cached morlet_tfr_monitor.json + heatmap PNG after Run. */
        juce::String rejectMorletTfrMonitorJsonPath;
        juce::String rejectMorletTfrHeatmapPngPath;
        /** RESAMPLE: cached resample_monitor.json + summary PNG after Run. */
        juce::String rejectResampleMonitorJsonPath;
        juce::String rejectResampleSummaryPngPath;
        /** DROP CHANNELS: cached drop_channels_monitor.json + summary PNG after Run. */
        juce::String rejectDropChannelsMonitorJsonPath;
        juce::String rejectDropChannelsSummaryPngPath;
        /** BASELINE CORRECTION: cached baseline_correction_monitor.json + summary PNG after Run. */
        juce::String rejectBaselineCorrectionMonitorJsonPath;
        juce::String rejectBaselineCorrectionSummaryPngPath;
        /** CONCATENATE: cached concatenate_epochs_monitor.json + summary PNG after Run. */
        juce::String rejectConcatenateMonitorJsonPath;
        juce::String rejectConcatenateSummaryPngPath;
        /** FORWARD MODEL: cached forward_model_monitor.json + summary PNG + forward.fif after Run. */
        juce::String rejectForwardModelMonitorJsonPath;
        juce::String rejectForwardModelSummaryPngPath;
        juce::String rejectForwardSolutionFifPath;
        /** SOURCE ESTIMATE: cached monitor JSON + brain PNG + STC after Run. */
        juce::String rejectSourceEstimateMonitorJsonPath;
        juce::String rejectSourceEstimateBrainPngPath;
        juce::String rejectSourceEstimateStcLhPath;
        /** CLUSTER PERMUTATION: cached monitor JSON (diff ERP + stat mask) after Run. */
        juce::String rejectClusterPermutationMonitorJsonPath;
        /** EXPORT DATA: user-chosen output file path (Browse). */
        juce::String builderExportOutputPath;
        /** EXPORT DATA: cached export_data_monitor.json after Run. */
        juce::String rejectExportMonitorJsonPath;
        /** MANUAL INTERPOLATION: cached monitor JSON + topoplot PNG after Run. */
        juce::String rejectManualInterpolationMonitorJsonPath;
        juce::String rejectManualInterpolationTopoPngPath;
        /** BASIC STATS T-TEST: channel + time window (ms). */
        juce::String builderBasicStatsChannel;
        float builderBasicStatsTminMs = 250.0f;
        float builderBasicStatsTmaxMs = 350.0f;
        /** BASIC STATS: cached basic_stats_monitor.json after Run. */
        juce::String rejectBasicStatsMonitorJsonPath;
        /** FUNCTIONAL CONNECTIVITY: cached monitor JSON + heatmap/chord PNG after Run. */
        juce::String rejectFunctionalConnectivityMonitorJsonPath;
        juce::String rejectFunctionalConnectivityHeatmapPngPath;
        juce::String rejectFunctionalConnectivityChordPngPath;
    };

    struct NodeColourPreset
    {
        const char* label = "";
        juce::uint32 accentArgb = 0;
        juce::uint32 cardBgArgb = 0;
    };

    static int nodeColourPresetCount();
    static const NodeColourPreset& nodeColourPreset (int index);
    static juce::Colour accentColourForNode (const Node& node);
    static juce::Colour cardBgColourForNode (const Node& node);
    static void applyNodeColourPreset (Node& node, int presetIndex);
    void toggleNodeBypass (int nodeId);

    static constexpr int cardWidth = 320;
    /** Coloured category header strip (top corners of card). */
    static constexpr int headerHeight = 16;
    /** Coloured category footer strip (bottom corners of card). */
    static constexpr int footerHeight = 16;
    /** Row below header where OUT port is anchored (right side). */
    static constexpr int outPortRowHeight = 20;
    static constexpr int bodyTopGap = 8;
    static constexpr int paramRowHeight = 26;
    /** Taller row for poly band-pass band lines (stacked Low/High steppers). */
    static constexpr int polyBandPassBandRowHeight = 44;
    /** Reserved body area on viewer cards (plots from libraries, no param rows). */
    static constexpr int viewerPlotAreaHeight = 180;
    static int paramRowHeightAtIndex (const Node& node, int paramIndex);
    static int paramRowYOffsetAtIndex (const Node& node, int paramIndex);
    static int paramBodyHeightForNode (const Node& node, const Recording* recording);
    static constexpr int cardPaddingBottom = 6;
    /** Bottom row for VIEW OUT / VIEW IN ports. */
    static constexpr int viewPortRowHeight = 18;
    static constexpr int collapseChevronSize = 11;
    /** Horizontal lane reserved for OUT port (params do not overlap). */
    static constexpr int outPortLaneWidth = 36;
    /** Horizontal lane reserved for IN port (tools). */
    static constexpr int inPortLaneWidth = 32;
    static constexpr int portEdgeInset = 10;

    /** Total card height from visible parameter row count. */
    static int cardHeightForParamCount (int paramCount, bool collapsed);
    static int cardHeightForNode (const Node& node, const Recording* recording);
    /** Scrollable BUILDER plane size from laid-out nodes (at least minWidth x minHeight). */
    juce::Point<int> requiredCanvasContentSize (int minWidth, int minHeight,
                                                const Recording* recording = nullptr) const;
    /** Axis-aligned bounds of all node cards (empty graph → default drop zone at canvas centre). */
    juce::Rectangle<int> nodesContentBounds (const Recording* recording = nullptr) const;
    /** ML/SVM port band above footer (0 for other tools). */
    static int mlStylePortStripHeight (const Node& node, const Recording* recording = nullptr);
    /** True when the card shows ML/DL-style port band (DATA, MODEL, HIST, …). */
    static bool usesMlPortBand (const Node& node, const Recording* recording = nullptr);
    static bool usesStandardPipelineOutPort (const Node& node);
    static int paramCountForNode (const Node& node, const Recording* recording);
    static juce::Rectangle<int> collapseChevronBounds (const Node& node);
    static int headerRowCentreY (const Node& node);
    static int outPortCentreY (const Node& node);
    static juce::Point<int> outPortPosition (const Node& node);
    static juce::Point<int> inPortPosition (const Node& node);
    static juce::Point<int> viewOutPortPosition (const Node& node, const Recording* recording = nullptr);
    static juce::Point<int> viewInPortPosition (const Node& node, const Recording* recording = nullptr);
    static int bodyContentStartY (const Node& node);
    static juce::Rectangle<int> paramBodyBounds (const Node& node, const Recording* recording);
    /** Inner card padding for param rows (labels left, controls right). */
    static constexpr int bodyContentEdgePad = 8;
    static float bodyContentLeftX (const Node& node);
    static float bodyContentRightX (const Node& node);
    static float bodyContentWidth (float cardWidth, const Node& node);
    static juce::Rectangle<int> viewerPlotAreaBounds (const Node& node);

    void toggleNodeCollapsed (int nodeId);

    /** @deprecated Use cardHeightForNode; kept for minimum height bounds. */
    static constexpr int cardHeight = 96;

    bool hasEegNode() const;
    /** True if canvas has an EEG Source or Dataset source card. */
    bool hasPipelineSourceNode() const;
    static bool isDatasetNode (const Node& node);
    static bool isPipelineSourceNode (const Node& node);
    const Node* findNode (int nodeId) const;
    Node* findNode (int nodeId);

    int addEegNode (int recordingIndex, juce::Point<int> position, juce::String title);
    int addDatasetNode (int folderId,
                        const std::vector<int>& recordingIndices,
                        juce::Point<int> position,
                        juce::String title);
    void setDatasetRecordingIndices (int datasetNodeId, const std::vector<int>& recordingIndices);
    void setDatasetBatchRunSummary (int datasetNodeId, int succeeded, int failed, const juce::String& summary);
    void setBatchRunPooledDatasetNode (int datasetNodeId);
    void clearBatchRunPooledDatasetNode();
    int batchRunPooledDatasetNodeId() const { return batchRunPooledDatasetNodeId_; }
    /** First Dataset card in pooled mode on the canvas (-1 if none). */
    int findPooledDatasetNodeId() const;
    /** Best pooled dataset for the given recording indices (falls back to findPooledDatasetNodeId). */
    int findPooledDatasetNodeIdForRecordings (const std::vector<int>& recordingIndices) const;
    void setBatchRunRecordingOverride (int recordingIndex);
    void clearBatchRunRecordingOverride();
    int batchRunRecordingOverride() const { return batchRunRecordingOverride_; }
    int addToolNode (juce::Point<int> position,
                     juce::String title,
                     juce::String builtinId,
                     juce::String sbuilderPath,
                     Recording::ToolInstance toolDefaults,
                     int inputFromNodeId);

    bool removeNode (int nodeId);
    void clearAllNodes();
    void setNodePosition (int nodeId, juce::Point<int> position);
    void setNodeInput (int nodeId, int sourceNodeId);
    void clearInput (int nodeId);
    void setNodeSecondInput (int nodeId, int sourceNodeId);
    void clearSecondInput (int nodeId);
    static bool hasDualEpochInputs (const Node& node);
    static juce::Point<int> in2PortPosition (const Node& node);
    void setNodeViewInput (int nodeId, int sourceNodeId);
    void clearViewInput (int nodeId);
    void setNodeModelInput (int nodeId, int sourceNodeId, int sourceOutPort = 0);
    void clearModelInput (int nodeId);
    void setNodeMlDataInput (int nodeId, int sourceNodeId, int sourceOutPort);
    void clearMlDataInput (int nodeId);
    void setNodeMlTestDataInput (int nodeId, int sourceNodeId, int sourceOutPort);
    void clearMlTestDataInput (int nodeId);
    void setNodeMlTargetInput (int nodeId, int sourceNodeId, int sourceOutPort);
    void clearMlTargetInput (int nodeId);
    void setNodeMlPredInput (int nodeId, int sourceNodeId, int sourceOutPort);
    void clearMlPredInput (int nodeId);
    void setNodeMlHistoryInput (int nodeId, int sourceNodeId, int sourceOutPort);
    void clearMlHistoryInput (int nodeId);
    void setNodeMlGraphInput (int nodeId, int sourceNodeId, int sourceOutPort = 0);
    void clearMlGraphInput (int nodeId);
    void setNodeMlSpikesInput (int nodeId, int sourceNodeId, int sourceOutPort = 0);
    void clearMlSpikesInput (int nodeId);
    void setNodeMlDomainTargetDataInput (int nodeId, int sourceNodeId, int sourceOutPort = 0);
    void clearMlDomainTargetDataInput (int nodeId);
    void setNodeMlSyntheticDataInput (int nodeId, int sourceNodeId, int sourceOutPort = 0);
    void clearMlSyntheticDataInput (int nodeId);
    /** Bind ML feature cards to an Epoching node (Model Library / epochs.fif resolution). */
    void setMlEpochingSource (int nodeId, int epochingNodeId);
    void clearMlEpochingSource (int nodeId);
    int findEegNodeIdForRecording (int recordingIndex) const;
    /** Dataset card whose member list contains recordingIndex (-1 if none). */
    int findDatasetNodeIdContainingRecording (int recordingIndex) const;
    int findEpochingNodeIdInEegChain (int eegNodeId) const;
    /** Epoching serving a recording (EEG or Dataset batch member). */
    int findEpochingNodeIdForRecording (int recordingIndex) const;
    static bool canEmitModelOut (const Node& node);
    static bool acceptsModelInput (const Node& node);
    static bool canEmitMlDataOut (const Node& node);
    static bool canEmitMlTargetOut (const Node& node);
    static bool acceptsMlDataInput (const Node& node);
    static bool acceptsMlTestDataInput (const Node& node);
    static bool acceptsMlTargetInput (const Node& node);
    static bool acceptsMlPredInput (const Node& node);
    static bool canEmitMlHistoryOut (const Node& node);
    static bool acceptsMlHistoryInput (const Node& node);
    static bool canEmitMlGraphOut (const Node& node);
    static bool acceptsMlGraphInput (const Node& node);
    static int mlDataOutPortCount (const Node& node);
    static int mlTargetOutPortCount (const Node& node);
    static juce::String mlDataOutPortLabel (const Node& node, int portIndex);
    static juce::String mlTargetOutPortLabel (const Node& node, int portIndex);
    static juce::Point<int> modelOutPortPosition (const Node& node, const Recording* recording = nullptr);
    static juce::Point<int> modelInPortPosition (const Node& node, const Recording* recording = nullptr);
    static juce::Point<int> mlDataOutPortPosition (const Node& node, int portIndex, const Recording* recording = nullptr);
    static juce::Point<int> mlDataInPortPosition (const Node& node, const Recording* recording = nullptr);
    static juce::Point<int> mlTestDataInPortPosition (const Node& node, const Recording* recording = nullptr);
    static juce::Point<int> mlTargetOutPortPosition (const Node& node, int portIndex, const Recording* recording = nullptr);
    static juce::Point<int> mlTargetInPortPosition (const Node& node, const Recording* recording = nullptr);
    static juce::Point<int> mlPredInPortPosition (const Node& node, const Recording* recording = nullptr);
    static juce::Point<int> historyOutPortPosition (const Node& node, const Recording* recording = nullptr);
    static juce::Point<int> historyInPortPosition (const Node& node, const Recording* recording = nullptr);
    static juce::Point<int> mlGraphOutPortPosition (const Node& node, const Recording* recording = nullptr);
    static juce::Point<int> mlGraphInPortPosition (const Node& node, const Recording* recording = nullptr);
    static bool canEmitMlSpikesOut (const Node& node);
    static bool acceptsMlSpikesInput (const Node& node);
    static bool acceptsMlDomainTargetDataInput (const Node& node);
    static bool acceptsMlSyntheticDataInput (const Node& node);
    static juce::Point<int> mlSpikesOutPortPosition (const Node& node, const Recording* recording = nullptr);
    static juce::Point<int> mlSpikesInPortPosition (const Node& node, const Recording* recording = nullptr);
    static juce::Point<int> mlDomainTargetDataInPortPosition (const Node& node, const Recording* recording = nullptr);
    static juce::Point<int> mlSyntheticDataInPortPosition (const Node& node, const Recording* recording = nullptr);
    juce::String toolMlSpikesLinkBlockedReason (int targetNodeId, int sourceNodeId, int sourceOutPort) const;
    juce::String toolMlDomainTargetDataLinkBlockedReason (int targetNodeId, int sourceNodeId, int sourceOutPort) const;
    juce::String toolMlSyntheticDataLinkBlockedReason (int targetNodeId, int sourceNodeId, int sourceOutPort) const;
    juce::String toolModelLinkBlockedReason (int targetNodeId, int sourceNodeId) const;
    juce::String toolMlDataLinkBlockedReason (int targetNodeId, int sourceNodeId, int sourceOutPort) const;
    juce::String toolMlTestDataLinkBlockedReason (int targetNodeId, int sourceNodeId, int sourceOutPort) const;
    juce::String toolMlTargetLinkBlockedReason (int targetNodeId, int sourceNodeId, int sourceOutPort) const;
    juce::String toolMlPredLinkBlockedReason (int targetNodeId, int sourceNodeId, int sourceOutPort) const;
    juce::String toolMlGraphLinkBlockedReason (int targetNodeId, int sourceNodeId) const;
    static bool isGnnBrainMonitorToolNode (const Node& node);
    static bool canProvideTopoView (const Node& node);
    static bool canProvideSpectrogramView (const Node& node);
    static bool canProvideScatterView (const Node& node);
    static bool canProvideViewOut (const Node& node);
    static bool acceptsViewInput (const Node& node);
    int viewSourceNodeIdForMonitor (const Node& node) const;
    int findSourceNodeIdUpstream (int nodeId) const;
    /** @deprecated Use findSourceNodeIdUpstream */
    int findEegNodeIdUpstream (int nodeId) const;
    const std::vector<Recording::Channel>* channelsAtNodeForViewSource (
        int sourceNodeId,
        const std::vector<int>& toolChainFromEeg,
        const std::vector<std::vector<Recording::Channel>>* pipelineStages,
        const std::vector<Recording::Channel>* originalChannels) const;

    const std::vector<Node>& getNodes() const { return nodes_; }

    /** First recording index linked to an EEG card on the canvas. */
    int getPrimaryRecordingIndex() const;

    /** One BUILDER run: source card (EEG or Dataset member) plus connected tool chain. */
    struct ConnectedPipeline
    {
        int eegNodeId = -1;
        int recordingIndex = -1;
        std::vector<int> toolNodeIds;
        bool fromDatasetBatch = false;
        int datasetMemberIndex = 0;
    };

    /** All valid EEG-to-tool chains (multiple EEG cards supported). */
    std::vector<ConnectedPipeline> getConnectedPipelineRuns() const;
    /** Tool chain from first input wired to an EEG (topological order). */
    std::vector<int> getEffectiveToolNodeOrder() const;
    /** Tool chain starting from a given EEG or Dataset source card. */
    std::vector<int> getToolChainFromSourceNode (int sourceNodeId) const;
    /** @deprecated Use getToolChainFromSourceNode */
    std::vector<int> getToolChainFromEegNode (int eegNodeId) const;
    /** Tool ids from EEG up to terminalNodeId (inclusive), in pipeline order. */
    std::vector<int> getUpstreamToolChainToNode (int terminalNodeId) const;

    void remapRecordingIndexAfterDelete (int deletedIndex);
    void permuteRecordingIndices (const std::vector<int>& oldToNew);
    bool isNodeConnected (int nodeId) const;
    bool isNodeInPipeline (const Node& node) const;

    /** Notch / High Pass / Low Pass / Band Pass / Poly Band Pass — must run on continuous raw before epoching. */
    static bool isContinuousFrequencyFilterToolNode (const Node& node);
    bool hasRejectNodeUpstream (int nodeId) const;
    bool canConnectToolInput (int targetNodeId, int sourceNodeId) const;
    juce::String toolInputLinkBlockedReason (int targetNodeId, int sourceNodeId) const;
    /** OUT may feed several IN links (e.g. Epoching -> Bandpower + Label Extractor). */
    static bool outputAllowsMultipleInLinks (const Node& sourceNode);
    /** True if any frequency filter appears after Epoching / Reject in the EEG tool chain. */
    bool pipelineHasFrequencyFilterAfterReject (int eegNodeId) const;

    static juce::String categoryForBuiltinId (const juce::String& builtinId);
    static std::vector<std::pair<juce::String, juce::String>> paramsForNode (const Node& node);

    static bool isNotchToolNode (const Node& node);
    static bool isHighPassToolNode (const Node& node);
    static constexpr int highPassFcParamIndex = 0;
    static constexpr int highPassOrderParamIndex = 1;
    static constexpr int highPassTransitionBwParamIndex = 2;
    static constexpr int highPassArchitectureParamIndex = 3;
    static constexpr int highPassPhaseParamIndex = 4;
    static constexpr int highPassArchitectureOptionCount = 2;
    static constexpr float highPassFcMinHz = 0.1f;
    static constexpr float highPassFcMaxHz = 1.0f;
    static constexpr float highPassFcStepHz = 0.05f;
    static constexpr float highPassTransitionBwMinHz = 0.02f;
    static constexpr float highPassTransitionBwMaxCapHz = 0.5f;
    static constexpr float highPassTransitionBwStepHz = 0.02f;
    static constexpr int highPassFilterOrderMin = 1;
    static constexpr int highPassFilterOrderMax = 8;
    static float highPassTransitionBwMaxHz (float fcHz);
    static float clampedHighPassFcHz (const Node& node);
    static void setHighPassFcHz (Node& node, float hz);
    static void stepHighPassFc (Node& node, bool next);
    static int clampedHighPassFilterOrder (const Node& node);
    static void setHighPassFilterOrder (Node& node, int order);
    static void stepHighPassFilterOrder (Node& node, bool next);
    static float clampedHighPassTransitionBwHz (const Node& node);
    static void setHighPassTransitionBwHz (Node& node, float hz);
    static void stepHighPassTransitionBw (Node& node, bool next);
    static bool highPassParamIsDropdown (int paramIndex);
    static bool highPassUsesFir (const Node& node);
    static int highPassArchitectureIndex (const Node& node);
    static juce::String highPassArchitectureDisplayName (const Node& node);
    static void setHighPassArchitectureByIndex (Node& node, int index);
    static void syncHighPassNodeState (Node& node);
    static bool highPassUsesZeroPhase (const Node& node);
    static juce::String highPassPhaseDisplayName (const Node& node);
    static void setHighPassZeroPhase (Node& node, bool zeroPhase);

    static bool isLowPassToolNode (const Node& node);
    static constexpr int lowPassFcParamIndex = 0;
    static constexpr int lowPassOrderParamIndex = 1;
    static constexpr int lowPassTransitionBwParamIndex = 2;
    static constexpr int lowPassArchitectureParamIndex = 3;
    static constexpr int lowPassPhaseParamIndex = 4;
    static constexpr int lowPassArchitectureOptionCount = 2;
    static constexpr float lowPassFcMinHz = 1.0f;
    static constexpr float lowPassFcMaxHz = 100.0f;
    static constexpr float lowPassFcStepHz = 1.0f;
    static constexpr float lowPassTransitionBwMinHz = 0.5f;
    static constexpr float lowPassTransitionBwMaxCapHz = 25.0f;
    static constexpr float lowPassTransitionBwStepHz = 0.5f;
    static constexpr int lowPassFilterOrderMin = 1;
    static constexpr int lowPassFilterOrderMax = 8;
    static float lowPassTransitionBwMaxHz (float fcHz);
    static float clampedLowPassFcHz (const Node& node);
    static void setLowPassFcHz (Node& node, float hz);
    static void stepLowPassFc (Node& node, bool next);
    static int clampedLowPassFilterOrder (const Node& node);
    static void setLowPassFilterOrder (Node& node, int order);
    static void stepLowPassFilterOrder (Node& node, bool next);
    static float clampedLowPassTransitionBwHz (const Node& node);
    static void setLowPassTransitionBwHz (Node& node, float hz);
    static void stepLowPassTransitionBw (Node& node, bool next);
    static bool lowPassParamIsDropdown (int paramIndex);
    static bool lowPassUsesFir (const Node& node);
    static int lowPassArchitectureIndex (const Node& node);
    static juce::String lowPassArchitectureDisplayName (const Node& node);
    static void setLowPassArchitectureByIndex (Node& node, int index);
    static void syncLowPassNodeState (Node& node);
    static bool lowPassUsesZeroPhase (const Node& node);
    static juce::String lowPassPhaseDisplayName (const Node& node);
    static void setLowPassZeroPhase (Node& node, bool zeroPhase);

    static bool isBandPassToolNode (const Node& node);
    static constexpr int bandPassPresetCount = 5;
    static constexpr int bandPassPresetParamIndex = 0;
    static constexpr int bandPassLowParamIndex = 1;
    static constexpr int bandPassHighParamIndex = 2;
    static constexpr int bandPassOrderParamIndex = 3;
    static constexpr int bandPassArchitectureParamIndex = 4;
    static constexpr int bandPassPhaseParamIndex = 5;
    static constexpr int bandPassArchitectureOptionCount = 2;
    static constexpr float bandPassFreqMinHz = 0.1f;
    static constexpr float bandPassFreqMaxHz = 200.0f;
    static constexpr float bandPassMinBandwidthHz = 0.5f;
    static constexpr int bandPassFilterOrderMin = 1;
    static constexpr int bandPassFilterOrderMax = 8;
    static int bandPassPresetIndexFromNode (const Node& node);
    static juce::String bandPassPresetDisplayName (const Node& node);
    static juce::String bandPassPresetMenuLabel (int presetIndex);
    static void setBandPassPresetByIndex (Node& node, int presetIndex);
    static float clampedBandPassLowHz (const Node& node);
    static float clampedBandPassHighHz (const Node& node);
    static void setBandPassLowHz (Node& node, float hz);
    static void setBandPassHighHz (Node& node, float hz);
    static void stepBandPassLowHz (Node& node, bool next);
    static void stepBandPassHighHz (Node& node, bool next);
    static int clampedBandPassFilterOrder (const Node& node);
    static void setBandPassFilterOrder (Node& node, int order);
    static void stepBandPassFilterOrder (Node& node, bool next);
    static bool bandPassParamIsDropdown (int paramIndex);
    static bool bandPassUsesFir (const Node& node);
    static int bandPassArchitectureIndex (const Node& node);
    static juce::String bandPassArchitectureDisplayName (const Node& node);
    static void setBandPassArchitectureByIndex (Node& node, int index);
    static void syncBandPassNodeState (Node& node);
    static bool bandPassUsesZeroPhase (const Node& node);
    static juce::String bandPassPhaseDisplayName (const Node& node);
    static void setBandPassZeroPhase (Node& node, bool zeroPhase);

    static bool isPolyBandPassToolNode (const Node& node);
    /** Poly band-pass: one row per EEG band (toggle + Low/High Hz), then shared filter rows. */
    static constexpr int polyBandPassEegBandCount = 5;
    static constexpr int polyBandPassDeltaRowParamIndex = 0;
    static constexpr int polyBandPassThetaRowParamIndex = 1;
    static constexpr int polyBandPassAlphaRowParamIndex = 2;
    static constexpr int polyBandPassBetaRowParamIndex = 3;
    static constexpr int polyBandPassGammaRowParamIndex = 4;
    static constexpr int polyBandPassCombineParamIndex = 5;
    static constexpr int polyBandPassOrderParamIndex = 6;
    static constexpr int polyBandPassArchitectureParamIndex = 7;
    static constexpr int polyBandPassPhaseParamIndex = 8;
    static int polyBandPassBandIndexFromRowParam (int paramIndex);
    static bool polyBandPassIsBandRowParam (int paramIndex);
    static constexpr int polyBandPassCombineOptionCount = 2;
    static constexpr int polyBandPassArchitectureOptionCount = 2;
    static constexpr int polyBandPassFilterOrderMin = 1;
    static constexpr int polyBandPassFilterOrderMax = 8;
    static int polyBandPassBandMask (const Node& node);
    static bool polyBandPassIsBandEnabled (const Node& node, int bandIndex);
    static void setPolyBandPassBandEnabled (Node& node, int bandIndex, bool enabled);
    static void stepPolyBandPassBandEnabled (Node& node, int bandIndex);
    static juce::String polyBandPassBandRowLabel (int bandIndex);
    static juce::String polyBandPassBandsSummary (const Node& node);
    static void polyBandPassCanonicalRangeForBand (int bandIndex, float& fLowOut, float& fHighOut);
    static float clampedPolyBandPassLowHz (const Node& node, int bandIndex);
    static float clampedPolyBandPassHighHz (const Node& node, int bandIndex);
    static void setPolyBandPassLowHz (Node& node, int bandIndex, float hz);
    static void setPolyBandPassHighHz (Node& node, int bandIndex, float hz);
    static void stepPolyBandPassLowHz (Node& node, int bandIndex, bool next);
    static void stepPolyBandPassHighHz (Node& node, int bandIndex, bool next);
    static void writePolyBandPassFreqCsv (Node& node);
    static bool readPolyBandPassFreqCsv (const Node& node, float* fLowOut, float* fHighOut);
    enum class PolyBandPassRowHitKind { none, toggle, lowStepper, highStepper };
    struct PolyBandPassRowHit
    {
        int bandIndex = -1;
        PolyBandPassRowHitKind kind = PolyBandPassRowHitKind::none;
        bool valid() const noexcept { return bandIndex >= 0 && kind != PolyBandPassRowHitKind::none; }
    };
    static PolyBandPassRowHit findPolyBandPassBandRowHit (const Node& node, int rowParamIndex, juce::Point<int> p);
    static int polyBandPassCombineIndex (const Node& node);
    static juce::String polyBandPassCombineDisplayName (const Node& node);
    static juce::String polyBandPassCombineMenuLabel (int combineIndex);
    static void setPolyBandPassCombineByIndex (Node& node, int combineIndex);
    static int clampedPolyBandPassFilterOrder (const Node& node);
    static void setPolyBandPassFilterOrder (Node& node, int order);
    static void stepPolyBandPassFilterOrder (Node& node, bool next);
    static bool polyBandPassParamIsDropdown (int paramIndex);
    static bool polyBandPassUsesFir (const Node& node);
    static int polyBandPassArchitectureIndex (const Node& node);
    static juce::String polyBandPassArchitectureDisplayName (const Node& node);
    static void setPolyBandPassArchitectureByIndex (Node& node, int index);
    static void syncPolyBandPassNodeState (Node& node);
    static bool polyBandPassUsesZeroPhase (const Node& node);
    static juce::String polyBandPassPhaseDisplayName (const Node& node);
    static void setPolyBandPassZeroPhase (Node& node, bool zeroPhase);

    static bool isCarToolNode (const Node& node);
    static constexpr int carActiveParamIndex = 0;
    static constexpr int carMinChannelsParamIndex = 1;
    static constexpr int carIncludeExcludedParamIndex = 2;
    static constexpr int carMinChannelsMin = 1;
    static constexpr int carMinChannelsMax = 512;
    static bool carIsActive (const Node& node);
    static void setCarActive (Node& node, bool active);
    static void stepCarActive (Node& node);
    static int clampedCarMinChannels (const Node& node);
    static void setCarMinChannels (Node& node, int count);
    static void stepCarMinChannels (Node& node, bool next);
    static bool carIncludesExcludedInMean (const Node& node);
    static void setCarIncludeExcludedInMean (Node& node, bool includeExcluded);
    static void stepCarIncludeExcludedInMean (Node& node);
    static bool carParamIsToggle (int paramIndex);
    static constexpr int carToggleTrackWidth = 36;
    static constexpr int carToggleTrackHeight = 16;
    static juce::Rectangle<int> carToggleBounds (const Node& node, int paramIndex);
    static void syncCarNodeState (Node& node);
    static void syncAllCarNodes (std::vector<Node>& nodes);
    void syncAllCarNodesInGraph();

    static bool isViewerToolNode (const Node& node);
    /** Events/Read — imports markers from source file on BUILDER Run (no signal processing). */
    static bool isEventsReadToolNode (const Node& node);
    static void syncEventsReadNodeState (Node& node);
    static bool isEventMapperToolNode (const Node& node);
    static void syncEventMapperNodeState (Node& node);
    static bool isLatencyShifterToolNode (const Node& node);
    static void syncLatencyShifterNodeState (Node& node);
    static bool isBehavioralLinkerToolNode (const Node& node);
    static void syncBehavioralLinkerNodeState (Node& node);
    static bool isEventsMarkerProviderNode (const Node& node);
    static bool isTopoMonitorToolNode (const Node& node);
    static bool isSpectrogramMonitorToolNode (const Node& node);
    static bool isScatterMonitorToolNode (const Node& node);
    static bool isPsdMonitorToolNode (const Node& node);
    static bool isErpMonitorToolNode (const Node& node);
    static bool isTrialMapMonitorToolNode (const Node& node);
    static bool isEpochingMonitorToolNode (const Node& node);
    static bool isAutoRejectLogMonitorToolNode (const Node& node);
    static bool isMneThresholdMonitorToolNode (const Node& node);
    static bool isAveragingJointMonitorToolNode (const Node& node);
    static bool isChannelMathJointMonitorToolNode (const Node& node);
    static bool isPsdWelchPlotMonitorToolNode (const Node& node);
    static bool isMorletTfrHeatmapMonitorToolNode (const Node& node);
    static bool isResampleSummaryMonitorToolNode (const Node& node);
    static bool isDropChannelsSummaryMonitorToolNode (const Node& node);
    static bool isBaselineCorrectionSummaryMonitorToolNode (const Node& node);
    static bool isConcatenateSummaryMonitorToolNode (const Node& node);
    static bool isForwardModelSummaryMonitorToolNode (const Node& node);
    static bool isSourceEstimateBrainMonitorToolNode (const Node& node);
    static bool isExportSummaryMonitorToolNode (const Node& node);
    static bool isManualInterpolationTopoMonitorToolNode (const Node& node);
    static bool isBasicStatsTtestToolNode (const Node& node);
    static bool isBasicStatsReportMonitorToolNode (const Node& node);
    static bool isFunctionalConnectivityToolNode (const Node& node);
    static bool isFunctionalConnectivityMatrixMonitorToolNode (const Node& node);
    static bool isConfusionMatrixMonitorToolNode (const Node& node);
    static void syncConfusionMatrixMonitorNodeState (Node& node);
    static bool isClassificationReportMonitorToolNode (const Node& node);
    static void syncClassificationReportMonitorNodeState (Node& node);
    static bool isRocAucMonitorToolNode (const Node& node);
    static void syncRocAucMonitorNodeState (Node& node);
    static bool isMlPredTruthMonitorToolNode (const Node& node);
    /** Evaluation / Probability / Training History / Model Inspector / Manifold — plot + control rows. */
    static bool isUniversalEmbeddedMonitorPlotNode (const Node& node);
    static int universalEmbeddedMonitorPlotParamsPixelHeight (const Node& node);
    static bool isDlHistoryMonitorToolNode (const Node& node);
    static void syncDlHistoryMonitorNodeState (Node& node);
    static bool isDlEvalMonitorToolNode (const Node& node);
    static void syncDlEvalMonitorNodeState (Node& node);
    static bool isEventsStemMonitorToolNode (const Node& node);
    static void syncViewerNodeState (Node& node);
    static void syncTopoMonitorNodeState (Node& node);
    static void syncSpectrogramMonitorNodeState (Node& node);
    static void syncScatterMonitorNodeState (Node& node);
    static void syncPsdMonitorNodeState (Node& node);
    static void syncErpMonitorNodeState (Node& node);
    static void syncTrialMapMonitorNodeState (Node& node);
    static void syncEpochingMonitorNodeState (Node& node);
    static void syncAutoRejectLogMonitorNodeState (Node& node);
    static void syncMneThresholdMonitorNodeState (Node& node);
    static void syncAveragingJointMonitorNodeState (Node& node);
    static void syncChannelMathJointMonitorNodeState (Node& node);
    static void syncPsdWelchPlotMonitorNodeState (Node& node);
    static void syncMorletTfrHeatmapMonitorNodeState (Node& node);
    static void syncResampleSummaryMonitorNodeState (Node& node);
    static void syncDropChannelsSummaryMonitorNodeState (Node& node);
    static void syncBaselineCorrectionSummaryMonitorNodeState (Node& node);
    static void syncConcatenateSummaryMonitorNodeState (Node& node);
    static void syncForwardModelSummaryMonitorNodeState (Node& node);
    static void syncSourceEstimateBrainMonitorNodeState (Node& node);
    static void syncExportSummaryMonitorNodeState (Node& node);
    static void syncManualInterpolationTopoMonitorNodeState (Node& node);
    static void syncBasicStatsTtestNodeState (Node& node);
    static void syncBasicStatsReportMonitorNodeState (Node& node);
    static void syncFunctionalConnectivityNodeState (Node& node);
    static void syncFunctionalConnectivityMatrixMonitorNodeState (Node& node);
    static void syncEventsStemMonitorNodeState (Node& node);
    static void syncAllViewerNodes (std::vector<Node>& nodes);
    void syncAllViewerNodesInGraph();

    static bool isCsdToolNode (const Node& node);
    static constexpr int csdActiveParamIndex = 0;
    static constexpr int csdLambdaParamIndex = 1;
    static constexpr int csdSplineOrderParamIndex = 2;
    static constexpr int csdHeadRadiusParamIndex = 3;
    static constexpr int csdSplineOrderMin = 3;
    static constexpr int csdSplineOrderMax = 6;
    static constexpr float csdHeadRadiusMinCm = 5.0f;
    static constexpr float csdHeadRadiusMaxCm = 25.0f;
    static constexpr float csdHeadRadiusStepCm = 1.0f;
    static bool csdIsActive (const Node& node);
    static void setCsdActive (Node& node, bool active);
    static void stepCsdActive (Node& node);
    static float clampedCsdLambda (const Node& node);
    static void setCsdLambda (Node& node, float lambda);
    static void stepCsdLambda (Node& node, bool next);
    static juce::String csdLambdaDisplayValue (const Node& node);
    static int clampedCsdSplineOrder (const Node& node);
    static void setCsdSplineOrder (Node& node, int order);
    static void stepCsdSplineOrder (Node& node, bool next);
    static float clampedCsdHeadRadiusCm (const Node& node);
    static void setCsdHeadRadiusCm (Node& node, float radiusCm);
    static void stepCsdHeadRadiusCm (Node& node, bool next);
    static bool csdParamIsToggle (int paramIndex);
    static juce::Rectangle<int> csdToggleBounds (const Node& node, int paramIndex);
    static void syncCsdNodeState (Node& node);
    static void syncAllCsdNodes (std::vector<Node>& nodes);
    void syncAllCsdNodesInGraph();

    static bool isCspToolNode (const Node& node);
    static constexpr int cspActiveParamIndex = 0;
    static constexpr int cspNComponentsParamIndex = 1;
    static constexpr int cspCovarianceParamIndex = 2;
    static constexpr int cspShrinkageParamIndex = 3;
    static constexpr int cspCovEstParamIndex = 4;
    static constexpr int cspLogParamIndex = 5;
    static constexpr int cspNormTraceParamIndex = 6;
    static constexpr int cspEpochLenParamIndex = 7;
    static constexpr int cspOverlapParamIndex = 8;
    static constexpr int cspLabelModeParamIndex = 9;
    static constexpr int cspClassTagsParamIndex = 10;
    static constexpr int cspCompOrderParamIndex = 11;
    static constexpr int cspCovarianceOptionCount = 4;
    static constexpr int cspCovEstOptionCount = 2;
    static constexpr int cspLabelModeOptionCount = 3;
    static constexpr int cspCompOrderOptionCount = 2;
    static constexpr int cspNComponentsMin = 2;
    static constexpr int cspNComponentsMax = 32;
    static constexpr float cspEpochLenMinSec = 0.25f;
    static constexpr float cspEpochLenMaxSec = 30.0f;
    static constexpr float cspOverlapMinPercent = 0.0f;
    static constexpr float cspOverlapMaxPercent = 90.0f;
    static bool cspIsActive (const Node& node);
    static void setCspActive (Node& node, bool active);
    static void stepCspActive (Node& node);
    static int clampedCspNComponents (const Node& node);
    static void setCspNComponents (Node& node, int n);
    static void stepCspNComponents (Node& node, bool next);
    static int cspCovarianceIndex (const Node& node);
    static juce::String cspCovarianceDisplayName (const Node& node);
    static juce::String cspCovarianceMenuLabel (int index);
    static void setCspCovarianceByIndex (Node& node, int index);
    static void stepCspCovariance (Node& node, bool next);
    static float clampedCspShrinkage (const Node& node);
    static void setCspShrinkage (Node& node, float alpha);
    static void stepCspShrinkage (Node& node, bool next);
    static int cspCovEstIndex (const Node& node);
    static juce::String cspCovEstDisplayName (const Node& node);
    static juce::String cspCovEstMenuLabel (int index);
    static void setCspCovEstByIndex (Node& node, int index);
    static void stepCspCovEst (Node& node, bool next);
    static bool cspLogTransform (const Node& node);
    static void setCspLogTransform (Node& node, bool on);
    static void stepCspLogTransform (Node& node);
    static bool cspNormTrace (const Node& node);
    static void setCspNormTrace (Node& node, bool on);
    static void stepCspNormTrace (Node& node);
    static float clampedCspEpochLenSec (const Node& node);
    static void setCspEpochLenSec (Node& node, float sec);
    static void stepCspEpochLenSec (Node& node, bool next);
    static float clampedCspOverlapPercent (const Node& node);
    static void setCspOverlapPercent (Node& node, float pct);
    static void stepCspOverlapPercent (Node& node, bool next);
    static int cspLabelModeIndex (const Node& node);
    static juce::String cspLabelModeDisplayName (const Node& node);
    static juce::String cspLabelModeMenuLabel (int index);
    static void setCspLabelModeByIndex (Node& node, int index);
    static void stepCspLabelMode (Node& node, bool next);
    static juce::String cspClassTagsDisplay (const Node& node);
    static void stepCspClassTagA (Node& node, bool next);
    static void stepCspClassTagB (Node& node, bool next);
    static int cspCompOrderIndex (const Node& node);
    static juce::String cspCompOrderDisplayName (const Node& node);
    static juce::String cspCompOrderMenuLabel (int index);
    static void setCspCompOrderByIndex (Node& node, int index);
    static void stepCspCompOrder (Node& node, bool next);
    static bool cspParamIsToggle (int paramIndex);
    static bool cspParamIsDropdown (int paramIndex);
    static juce::Rectangle<int> cspToggleBounds (const Node& node, int paramIndex);
    static void syncCspNodeState (Node& node);
    static void syncAllCspNodes (std::vector<Node>& nodes);
    void syncAllCspNodesInGraph();

    void syncAllIcaNodesInGraph();

    static constexpr int notchCutoffParamIndex = 1;
    static constexpr int notchHarmonicsParamIndex = 2;
    static constexpr int notchBandwidthParamIndex = 3;
    static constexpr int notchQParamIndex = 4;
    static constexpr int notchFilterOrderParamIndex = 5;
    static constexpr int notchTopologyParamIndex = 6;
    static constexpr int notchTopologyOptionCount = 4;
    static constexpr int notchPhaseParamIndex = 7;
    static constexpr int notchPhaseOptionCount = 2;
    static constexpr int notchHarmonicsMin = 1;
    static constexpr int notchHarmonicsMax = 10;
    static constexpr int notchFilterOrderMin = 1;
    static constexpr int notchFilterOrderMax = 8;
    static constexpr float notchQMin = 1.0f;
    static constexpr float notchQMax = 100.0f;
    static constexpr float notchBandwidthStepHz = 0.25f;
    static constexpr float notchQStep = 0.5f;

    static constexpr int paramLabelColumnWidth = 72;

    static juce::Rectangle<int> paramRowBounds (const Node& node, int paramIndex);
    static juce::Rectangle<int> paramLabelBounds (const Node& node, int paramIndex);
    static juce::Rectangle<int> paramControlBounds (const Node& node, int paramIndex);
    static bool notchParamIsDropdown (int paramIndex);
    static juce::Rectangle<int> notchParamStepperPrevBounds (const Node& node, int paramIndex);
    static juce::Rectangle<int> notchParamStepperNextBounds (const Node& node, int paramIndex);
    enum class NotchStepperHit { none, prev, next };
    enum class NotchParamHitKind { none, stepperPrev, stepperNext, dropdown, toggle, slider, addClass, textField, removeClass };
    struct NotchParamHitResult
    {
        int paramIndex = -1;
        NotchParamHitKind kind = NotchParamHitKind::none;
        bool valid() const noexcept { return paramIndex >= 0 && kind != NotchParamHitKind::none; }
    };
    static NotchParamHitResult findNotchParamHit (const Node& node, juce::Point<int> p);
    static NotchParamHitResult findHighPassParamHit (const Node& node, juce::Point<int> p);
    static NotchParamHitResult findLowPassParamHit (const Node& node, juce::Point<int> p);
    static NotchParamHitResult findBandPassParamHit (const Node& node, juce::Point<int> p);
    static NotchParamHitResult findPolyBandPassParamHit (const Node& node, juce::Point<int> p);
    static NotchParamHitResult findCarParamHit (const Node& node, juce::Point<int> p);
    static NotchParamHitResult findCsdParamHit (const Node& node, juce::Point<int> p);
    static NotchParamHitResult findCspParamHit (const Node& node, juce::Point<int> p);
    static bool polyBandPassAnyParamHit (const Node& node, juce::Point<int> p);
    static bool carAnyParamHit (const Node& node, juce::Point<int> p);
    static bool csdAnyParamHit (const Node& node, juce::Point<int> p);
    static bool cspAnyParamHit (const Node& node, juce::Point<int> p);
    static juce::Rectangle<int> polyBandPassRowToggleBounds (const Node& node, int rowParamIndex);
    static juce::Rectangle<int> polyBandPassRowLowStepperBounds (const Node& node, int rowParamIndex);
    static juce::Rectangle<int> polyBandPassRowHighStepperBounds (const Node& node, int rowParamIndex);
    static bool polyBandPassStepperClickIsNext (juce::Rectangle<int> stepperBounds, juce::Point<int> p);
    static void setNotchFrequencyHz (Node& node, double hz);
    static int clampedNotchHarmonics (const Node& node);
    static void setNotchHarmonics (Node& node, int count);
    static float notchCenterFrequencyHz (const Node& node);
    static float clampedNotchQ (const Node& node);
    static float notchBandwidthHz (const Node& node);
    static void setNotchBandwidthHz (Node& node, float bandwidthHz);
    static void setNotchQ (Node& node, float q);
    static int clampedNotchFilterOrder (const Node& node);
    static void setNotchFilterOrder (Node& node, int order);
    static int notchTopologyIndex (const Node& node);
    static juce::String notchTopologyCode (const Node& node);
    static juce::String notchTopologyDisplayName (const Node& node);
    static void stepNotchTopology (Node& node, bool next);
    static void setNotchTopologyByIndex (Node& node, int index);
    static bool notchUsesZeroPhase (const Node& node);
    static juce::String notchPhaseDisplayName (const Node& node);
    static void stepNotchPhase (Node& node, bool next);
    /** Recording reached by walking upstream links only (no epoching graph search). */
    int recordingIndexUpstreamWalkOnly (int toolNodeId) const;
    /** Recording reached by walking upstream links from a tool. */
    int recordingIndexUpstreamOfTool (int toolNodeId) const;

    /** Clears EVENT MAPPER / LATENCY SHIFTER preview snapshots on this recording. */
    void invalidateEventMapperSanityForRecording (int recordingIndex);

    static juce::Point<int> defaultCardPositionForNewNode (int index);

    struct Snapshot
    {
        std::vector<Node> nodes;
        int nextNodeId = 1;
    };
    Snapshot capture() const;
    void restore (const Snapshot& snapshot);
    static void syncAllHighPassNodes (std::vector<Node>& nodes);
    void syncAllHighPassNodesInGraph();
    static void syncAllLowPassNodes (std::vector<Node>& nodes);
    void syncAllLowPassNodesInGraph();
    static void syncAllBandPassNodes (std::vector<Node>& nodes);
    void syncAllBandPassNodesInGraph();
    static void syncAllPolyBandPassNodes (std::vector<Node>& nodes);
    void syncAllPolyBandPassNodesInGraph();

private:
    std::vector<Node> nodes_;
    int nextNodeId_ = 1;
    int batchRunRecordingOverride_ = -1;
    int batchRunPooledDatasetNodeId_ = -1;
};
