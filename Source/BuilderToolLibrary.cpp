// BUILDER UI: English ASCII only - Source/Builder/BUILDER_UI_LOCALE.md
#include "BuilderToolLibrary.h"

namespace
{
constexpr const char* kToolExtension = ".sbuilder";

/** Numbered BUILDER card library (Cards panel tree). */
constexpr const char* kCat01DataEvents = "01_Data_&_Events";
constexpr const char* kCat02PreprocTemporal = "02_Preprocessing/1_Temporal_Filters";
constexpr const char* kCat02PreprocSpatial = "02_Preprocessing/2_Spatial_Filters";
constexpr const char* kCat02PreprocArtifacts = "02_Preprocessing/3_Artifacts";
constexpr const char* kCat03EpochingReject = "03_Epoching_&_Rejection";
constexpr const char* kCat04AnalysisTime = "04_Analysis_Features/1_Time_Domain_(ERP)";
constexpr const char* kCat04AnalysisFreq = "04_Analysis_Features/2_Frequency_Domain";
constexpr const char* kCat04AnalysisSpatial = "04_Analysis_Features/3_Spatial_&_Source";
constexpr const char* kCat04AnalysisConn = "04_Analysis_Features/4_Connectivity";
constexpr const char* kCat05Statistics = "05_Statistics";
constexpr const char* kCat06MachineLearning = "06_Machine_Learning";
constexpr const char* kCat06MachineLearningSvm = "06_Machine_Learning/svm";
constexpr const char* kCat06MachineLearningRiemann = "06_Machine_Learning/riemann";
constexpr const char* kCat06MachineLearningFbcsp = "06_Machine_Learning/fbcsp";
constexpr const char* kCat06MachineLearningXdawn = "06_Machine_Learning/xdawn";
constexpr const char* kCat08DeepLearningEegnet = "08_Deep_Learning/eegnet";
constexpr const char* kCat08DeepLearningDeepConvNet = "08_Deep_Learning/deepconvnet";
constexpr const char* kCat08DeepLearningShallowConvNet = "08_Deep_Learning/shallowconvnet";
constexpr const char* kCat08DeepLearningEegTcNet = "08_Deep_Learning/eeg_tcnet";
constexpr const char* kCat08DeepLearningEegConformer = "08_Deep_Learning/eeg_conformer";
constexpr const char* kCat08DeepLearningTSCeption = "08_Deep_Learning/tsception";
constexpr const char* kCat08DeepLearningEegTransformer = "08_Deep_Learning/eeg_transformer";
constexpr const char* kCat08DeepLearningGnn = "08_Deep_Learning/gnn";
constexpr const char* kCat08DeepLearningRiemannAe = "08_Deep_Learning/riemann_ae";
constexpr const char* kCat08DeepLearningSnn = "08_Deep_Learning/snn";
constexpr const char* kCat08DeepLearningDomainAdapt = "08_Deep_Learning/domain_adapt";
constexpr const char* kCat08DeepLearningGenerative = "08_Deep_Learning/generative";
constexpr const char* kCat06Export = "06_Export";
constexpr const char* kCat07ViewersRealtime = "07_Viewers/1_Realtime_&_Raw";
constexpr const char* kCat07ViewersQC = "07_Viewers/2_Quality_Control";
constexpr const char* kCat07Viewers2D = "07_Viewers/3_Results_2D";
constexpr const char* kCat07Viewers3D = "07_Viewers/4_Results_3D";


bool nameContainsInsensitive (const juce::String& haystack, const juce::String& needle)
{
    if (haystack.isEmpty() || needle.isEmpty())
        return false;
    return haystack.toLowerCase().contains (needle.trim().toLowerCase());
}

void populateToolMetadataFromSbuilder (BuilderToolLibrary::ToolFile& tool)
{
    tool.displayName = tool.file.getFileNameWithoutExtension();
    tool.builtinId.clear();
    tool.filterType.clear();

    if (! tool.file.existsAsFile())
        return;

    juce::var parsed;
    if (! juce::JSON::parse (tool.file.loadFileAsString(), parsed).wasOk())
        return;

    const auto dn = parsed.getProperty ("displayName", juce::var()).toString().trim();
    if (dn.isNotEmpty())
        tool.displayName = dn;

    tool.builtinId = parsed.getProperty ("builtinId", juce::var()).toString().trim();

    if (auto* def = parsed.getProperty ("defaults", juce::var()).getDynamicObject())
        tool.filterType = def->getProperty ("filterType").toString().trim();
}

bool toolMatchesSearchQuery (const BuilderToolLibrary::ToolFile& t, const juce::String& q)
{
    if (q.isEmpty())
        return true;

    if (nameContainsInsensitive (t.displayName, q)
        || nameContainsInsensitive (t.builtinId, q)
        || nameContainsInsensitive (t.filterType, q)
        || nameContainsInsensitive (t.category, q)
        || nameContainsInsensitive (t.file.getFileNameWithoutExtension(), q))
        return true;

    const auto tokens = juce::StringArray::fromTokens (q, " ", "");
    if (tokens.size() <= 1)
        return false;

    for (const auto& token : tokens)
    {
        if (token.trim().isEmpty())
            continue;
        if (! nameContainsInsensitive (t.displayName, token)
            && ! nameContainsInsensitive (t.builtinId, token)
            && ! nameContainsInsensitive (t.filterType, token)
            && ! nameContainsInsensitive (t.category, token)
            && ! nameContainsInsensitive (t.file.getFileNameWithoutExtension(), token))
            return false;
    }
    return true;
}


void migrateBuilderToolFile (const juce::File& source, const juce::File& destDir)
{
    if (! source.existsAsFile())
        return;
    destDir.createDirectory();
    const auto dest = destDir.getChildFile (source.getFileName());
    if (! dest.existsAsFile())
        source.moveFileTo (dest);
    else
        source.deleteFile();
}


void removeEmptyLegacyRootFolders (const juce::File& root)
{
    for (const char* name : { "Blueprints", "3D", "Audio", "Image", "Text", "Video" })
    {
        const auto dir = root.getChildFile (name);
        if (! dir.isDirectory())
            continue;

        bool hasTools = false;
        for (const auto& entry : juce::RangedDirectoryIterator (dir, true, "*.sbuilder", juce::File::findFiles))
        {
            juce::ignoreUnused (entry);
            hasTools = true;
            break;
        }

        if (! hasTools)
            dir.deleteRecursively();
    }
}


void migrateCardFile (const juce::File& root, const char* fromRel, const char* toRel)
{
    const auto from = root.getChildFile (fromRel);
    if (! from.existsAsFile())
        return;
    const auto to = root.getChildFile (toRel);
    to.getParentDirectory().createDirectory();
    if (! to.existsAsFile())
        from.moveFileTo (to);
    else
        from.deleteFile();
}

void migrateNumberedCardLibraryLayout (const juce::File& root)
{
    migrateCardFile (root, "Events/read.sbuilder", "01_Data_&_Events/read.sbuilder");
    migrateCardFile (root, "Events/mapper.sbuilder", "01_Data_&_Events/mapper.sbuilder");
    migrateCardFile (root, "Events/timeshift.sbuilder", "01_Data_&_Events/timeshift.sbuilder");
    migrateCardFile (root, "Events/sequence-linker.sbuilder", "01_Data_&_Events/sequence-linker.sbuilder");
    migrateCardFile (root, "reject/concatenate.sbuilder", "01_Data_&_Events/concatenate.sbuilder");
    migrateCardFile (root, "filters/Frequency Filters/notch.sbuilder", "02_Preprocessing/1_Temporal_Filters/notch.sbuilder");
    migrateCardFile (root, "filters/Frequency Filters/high-pass.sbuilder", "02_Preprocessing/1_Temporal_Filters/high-pass.sbuilder");
    migrateCardFile (root, "filters/Frequency Filters/low-pass.sbuilder", "02_Preprocessing/1_Temporal_Filters/low-pass.sbuilder");
    migrateCardFile (root, "filters/Frequency Filters/band-pass.sbuilder", "02_Preprocessing/1_Temporal_Filters/band-pass.sbuilder");
    migrateCardFile (root, "filters/Frequency Filters/poly-band-pass.sbuilder", "02_Preprocessing/1_Temporal_Filters/poly-band-pass.sbuilder");
    migrateCardFile (root, "Traitement Spatial/common-average-reference.sbuilder", "02_Preprocessing/2_Spatial_Filters/common-average-reference.sbuilder");
    migrateCardFile (root, "filters/Spatial Filters/laplacian-csd.sbuilder", "02_Preprocessing/2_Spatial_Filters/laplacian-csd.sbuilder");
    migrateCardFile (root, "reject/drop-channels.sbuilder", "02_Preprocessing/2_Spatial_Filters/drop-channels.sbuilder");
    migrateCardFile (root, "reject/resample.sbuilder", "02_Preprocessing/3_Artifacts/resample.sbuilder");
    migrateCardFile (root, "Traitement Spatial/independent-component-analysis.sbuilder", "02_Preprocessing/3_Artifacts/independent-component-analysis.sbuilder");
    migrateCardFile (root, "reject/epoching.sbuilder", "03_Epoching_&_Rejection/epoching.sbuilder");
    migrateCardFile (root, "reject/baseline-correction.sbuilder", "03_Epoching_&_Rejection/baseline-correction.sbuilder");
    migrateCardFile (root, "reject/mne-threshold.sbuilder", "03_Epoching_&_Rejection/mne-threshold.sbuilder");
    migrateCardFile (root, "reject/autoreject.sbuilder", "03_Epoching_&_Rejection/autoreject.sbuilder");
    migrateCardFile (root, "reject/averaging.sbuilder", "04_Analysis_Features/1_Time_Domain_(ERP)/averaging.sbuilder");
    migrateCardFile (root, "reject/channel-math.sbuilder", "04_Analysis_Features/1_Time_Domain_(ERP)/channel-math.sbuilder");
    migrateCardFile (root, "reject/psd-welch.sbuilder", "04_Analysis_Features/2_Frequency_Domain/psd-welch.sbuilder");
    migrateCardFile (root, "reject/morlet-tfr.sbuilder", "04_Analysis_Features/2_Frequency_Domain/morlet-tfr.sbuilder");
    migrateCardFile (root, "filters/Spatial Filters/common-spatial-pattern.sbuilder", "04_Analysis_Features/3_Spatial_&_Source/common-spatial-pattern.sbuilder");
    migrateCardFile (root, "source/forward-model.sbuilder", "04_Analysis_Features/3_Spatial_&_Source/forward-model.sbuilder");
    migrateCardFile (root, "source/source-estimate-loreta.sbuilder", "04_Analysis_Features/3_Spatial_&_Source/source-estimate-loreta.sbuilder");
    migrateCardFile (root, "reject/cluster-permutation.sbuilder", "05_Statistics/cluster-permutation.sbuilder");
    migrateCardFile (root, "viewers/plots/monitor.sbuilder", "07_Viewers/1_Realtime_&_Raw/monitor.sbuilder");
    migrateCardFile (root, "viewers/plots/topo-monitor.sbuilder", "07_Viewers/1_Realtime_&_Raw/topo-monitor.sbuilder");
    migrateCardFile (root, "viewers/plots/spectrogram-monitor.sbuilder", "07_Viewers/1_Realtime_&_Raw/spectrogram-monitor.sbuilder");
    migrateCardFile (root, "viewers/plots/psd-monitor.sbuilder", "07_Viewers/1_Realtime_&_Raw/psd-monitor.sbuilder");
    migrateCardFile (root, "viewers/events/events-stem-monitor.sbuilder", "07_Viewers/1_Realtime_&_Raw/events-stem-monitor.sbuilder");
    migrateCardFile (root, "viewers/plots/mne-threshold-monitor.sbuilder", "07_Viewers/2_Quality_Control/mne-threshold-monitor.sbuilder");
    migrateCardFile (root, "viewers/plots/reject-log-monitor.sbuilder", "07_Viewers/2_Quality_Control/reject-log-monitor.sbuilder");
    migrateCardFile (root, "viewers/plots/resample-monitor.sbuilder", "07_Viewers/2_Quality_Control/resample-monitor.sbuilder");
    migrateCardFile (root, "viewers/plots/concatenate-monitor.sbuilder", "07_Viewers/2_Quality_Control/concatenate-monitor.sbuilder");
    migrateCardFile (root, "viewers/plots/drop-channels-monitor.sbuilder", "07_Viewers/2_Quality_Control/drop-channels-monitor.sbuilder");
    migrateCardFile (root, "viewers/plots/baseline-correction-monitor.sbuilder", "07_Viewers/2_Quality_Control/baseline-correction-monitor.sbuilder");
    migrateCardFile (root, "viewers/plots/forward-model-monitor.sbuilder", "07_Viewers/2_Quality_Control/forward-model-monitor.sbuilder");
    migrateCardFile (root, "viewers/plots/epochs-image-monitor.sbuilder", "07_Viewers/3_Results_2D/epochs-image-monitor.sbuilder");
    migrateCardFile (root, "viewers/plots/erp-trial-map.sbuilder", "07_Viewers/3_Results_2D/erp-trial-map.sbuilder");
    migrateCardFile (root, "viewers/plots/erp-monitor.sbuilder", "07_Viewers/3_Results_2D/erp-monitor.sbuilder");
    migrateCardFile (root, "viewers/plots/averaging-joint-monitor.sbuilder", "07_Viewers/3_Results_2D/averaging-joint-monitor.sbuilder");
    migrateCardFile (root, "viewers/plots/channel-math-joint-monitor.sbuilder", "07_Viewers/3_Results_2D/channel-math-joint-monitor.sbuilder");
    migrateCardFile (root, "viewers/plots/psd-welch-monitor.sbuilder", "07_Viewers/3_Results_2D/psd-welch-monitor.sbuilder");
    migrateCardFile (root, "viewers/plots/morlet-tfr-monitor.sbuilder", "07_Viewers/3_Results_2D/morlet-tfr-monitor.sbuilder");
    migrateCardFile (root, "viewers/plots/scatter-monitor.sbuilder", "07_Viewers/3_Results_2D/scatter-monitor.sbuilder");
    migrateCardFile (root, "viewers/plots/source-estimate-brain-monitor.sbuilder", "07_Viewers/4_Results_3D/source-estimate-brain-monitor.sbuilder");
    migrateCardFile (root, "3D/source-estimate-brain-monitor.sbuilder", "07_Viewers/4_Results_3D/source-estimate-brain-monitor.sbuilder");
    migrateCardFile (root, "viewers/plots/export-monitor.sbuilder", "07_Viewers/2_Quality_Control/export-monitor.sbuilder");

    for (const char* legacy : { "filters", "Events", "reject", "source", "viewers",
                                 "Traitement Spatial", "3D", "Blueprints", "Audio",
                                 "Image", "Text", "Video" })
    {
        const auto dir = root.getChildFile (legacy);
        if (! dir.isDirectory())
            continue;
        bool hasTools = false;
        for (const auto& entry : juce::RangedDirectoryIterator (dir, true, "*.sbuilder", juce::File::findFiles))
        {
            juce::ignoreUnused (entry);
            hasTools = true;
            break;
        }
        if (! hasTools)
            dir.deleteRecursively();
    }
}

void ensureAllCategoryDirs (const juce::File& root)
{
    for (const char* cat : { kCat01DataEvents, kCat02PreprocTemporal, kCat02PreprocSpatial,
                             kCat02PreprocArtifacts, kCat03EpochingReject, kCat04AnalysisTime,
                             kCat04AnalysisFreq, kCat04AnalysisSpatial, kCat04AnalysisConn,
                             kCat05Statistics, kCat06MachineLearning, kCat06Export, kCat07ViewersRealtime,
                             kCat07ViewersQC, kCat07Viewers2D, kCat07Viewers3D })
        root.getChildFile (cat).createDirectory();
}

} // namespace

juce::File BuilderToolLibrary::getDefaultRootDirectory()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Signal Studio")
        .getChildFile ("BuilderTools");
}

void BuilderToolLibrary::ensureDefaultLibraryOnDisk()
{
    const auto root = getDefaultRootDirectory();
    root.createDirectory();
    migrateNumberedCardLibraryLayout (root);
    ensureAllCategoryDirs (root);

    const auto dataEventsDir = root.getChildFile (kCat01DataEvents);
    const auto preprocTemporalDir = root.getChildFile (kCat02PreprocTemporal);
    const auto preprocSpatialDir = root.getChildFile (kCat02PreprocSpatial);
    const auto preprocArtifactsDir = root.getChildFile (kCat02PreprocArtifacts);
    const auto epochingRejectDir = root.getChildFile (kCat03EpochingReject);
    const auto analysisTimeDir = root.getChildFile (kCat04AnalysisTime);
    const auto analysisFreqDir = root.getChildFile (kCat04AnalysisFreq);
    const auto analysisSpatialDir = root.getChildFile (kCat04AnalysisSpatial);
    const auto analysisConnDir = root.getChildFile (kCat04AnalysisConn);
    const auto statisticsDir = root.getChildFile (kCat05Statistics);
    const auto machineLearningDir = root.getChildFile (kCat06MachineLearning);
    const auto machineLearningSvmDir = root.getChildFile (kCat06MachineLearningSvm);
    machineLearningSvmDir.createDirectory();
    const auto machineLearningRiemannDir = root.getChildFile (kCat06MachineLearningRiemann);
    machineLearningRiemannDir.createDirectory();
    const auto machineLearningFbcspDir = root.getChildFile (kCat06MachineLearningFbcsp);
    machineLearningFbcspDir.createDirectory();
    const auto machineLearningXdawnDir = root.getChildFile (kCat06MachineLearningXdawn);
    machineLearningXdawnDir.createDirectory();
    const auto deepLearningEegnetDir = root.getChildFile (kCat08DeepLearningEegnet);
    deepLearningEegnetDir.createDirectory();
    const auto deepLearningDeepConvNetDir = root.getChildFile (kCat08DeepLearningDeepConvNet);
    deepLearningDeepConvNetDir.createDirectory();
    const auto deepLearningShallowConvNetDir = root.getChildFile (kCat08DeepLearningShallowConvNet);
    deepLearningShallowConvNetDir.createDirectory();
    const auto deepLearningEegTcNetDir = root.getChildFile (kCat08DeepLearningEegTcNet);
    deepLearningEegTcNetDir.createDirectory();
    const auto deepLearningEegConformerDir = root.getChildFile (kCat08DeepLearningEegConformer);
    deepLearningEegConformerDir.createDirectory();
    const auto deepLearningTSCeptionDir = root.getChildFile (kCat08DeepLearningTSCeption);
    deepLearningTSCeptionDir.createDirectory();
    const auto deepLearningEegTransformerDir = root.getChildFile (kCat08DeepLearningEegTransformer);
    deepLearningEegTransformerDir.createDirectory();
    const auto deepLearningGnnDir = root.getChildFile (kCat08DeepLearningGnn);
    deepLearningGnnDir.createDirectory();
    const auto deepLearningRiemannAeDir = root.getChildFile (kCat08DeepLearningRiemannAe);
    deepLearningRiemannAeDir.createDirectory();
    const auto deepLearningSnnDir = root.getChildFile (kCat08DeepLearningSnn);
    deepLearningSnnDir.createDirectory();
    const auto deepLearningDomainAdaptDir = root.getChildFile (kCat08DeepLearningDomainAdapt);
    deepLearningDomainAdaptDir.createDirectory();
    const auto deepLearningGenerativeDir = root.getChildFile (kCat08DeepLearningGenerative);
    deepLearningGenerativeDir.createDirectory();
    for (const char* svmCard : { "svm.sbuilder", "svm-train.sbuilder", "epochs-vectorizer.sbuilder",
                                  "bandpower-extractor.sbuilder", "label-extractor.sbuilder",
                                  "standard-scaler.sbuilder", "train-test-split.sbuilder",
                                  "model-fit.sbuilder", "model-predict.sbuilder" })
    {
        const juce::String fromRel = juce::String (kCat06MachineLearning) + "/" + svmCard;
        const juce::String toRel = juce::String (kCat06MachineLearningSvm) + "/" + svmCard;
        migrateCardFile (root, fromRel.toRawUTF8(), toRel.toRawUTF8());
    }
    const auto exportDir = root.getChildFile (kCat06Export);
    const auto viewersRealtimeDir = root.getChildFile (kCat07ViewersRealtime);
    const auto viewersQcDir = root.getChildFile (kCat07ViewersQC);
    const auto viewers2dDir = root.getChildFile (kCat07Viewers2D);
    const auto viewers3dDir = root.getChildFile (kCat07Viewers3D);

    const auto carTool = preprocSpatialDir.getChildFile ("common-average-reference.sbuilder");
    carTool.replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"spatial.car\",\n"
        "  \"displayName\": \"Common Average Reference\",\n"
        "  \"category\": \"02_Preprocessing/2_Spatial_Filters\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"CAR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"CAR\",\n"
        "    \"value\": -1,\n"
        "    \"order\": 1,\n"
        "    \"freqLow\": 1,\n"
        "    \"includeExcludedInMean\": 0\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"spatial\",\n"
        "    \"description\": \"CAR: subtract mean across channels (V_i = x_i - mean)\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    const auto csdTool = preprocSpatialDir.getChildFile ("laplacian-csd.sbuilder");
    csdTool.replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"filters.csd\",\n"
        "  \"displayName\": \"Surface Laplacian (CSD)\",\n"
        "  \"category\": \"02_Preprocessing/2_Spatial_Filters\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"CSD\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"CSD\",\n"
        "    \"order\": 1,\n"
        "    \"q\": 1e-5,\n"
        "    \"freqHigh\": 4,\n"
        "    \"freqLow\": 10\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"spatial\",\n"
        "    \"description\": \"Spherical spline CSD (Perrin): lambda, spline order m, head radius R\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    const auto cspTool = analysisSpatialDir.getChildFile ("common-spatial-pattern.sbuilder");
    cspTool.replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"filters.csp\",\n"
        "  \"displayName\": \"Common Spatial Pattern\",\n"
        "  \"category\": \"04_Analysis_Features/3_Spatial_&_Source\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"CSP\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"CSP\",\n"
        "    \"order\": 1,\n"
        "    \"harmonics\": 4,\n"
        "    \"value\": 0,\n"
        "    \"q\": 0.1,\n"
        "    \"linked\": false,\n"
        "    \"zeroPhase\": false,\n"
        "    \"solo\": false,\n"
        "    \"freqLow\": 1.0,\n"
        "    \"freqHigh\": 50,\n"
        "    \"gain\": 0,\n"
        "    \"orderLow\": 0,\n"
        "    \"polyBandFreqCsv\": \"1|2\"\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"spatial\",\n"
        "    \"description\": \"Two-class CSP: covariance (empirical/Ledoit-Wolf/OAS), epochs, marker labels\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    const auto spatialReadme = analysisSpatialDir.getChildFile ("README.txt");
    if (! spatialReadme.existsAsFile())
    {
        spatialReadme.replaceWithText (
            "04_Analysis_Features/3_Spatial_&_Source - CSP, forward model, LORETA.\n"
            "- common-spatial-pattern.sbuilder\n"
            "- forward-model.sbuilder\n"
            "- source-estimate-loreta.sbuilder\n");
    }

    const auto icaTool = preprocArtifactsDir.getChildFile ("independent-component-analysis.sbuilder");
    icaTool.replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"spatial.ica\",\n"
        "  \"displayName\": \"Independent Component Analysis (ICA)\",\n"
        "  \"category\": \"02_Preprocessing/3_Artifacts\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"ICA\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"\",\n"
        "    \"order\": 1\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"decomposition\",\n"
        "    \"description\": \"ICA (FastICA/Infomax/Picard/...): same parameters as NEURICA Kestrel ICA\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    const auto spatialTreatmentReadme = preprocSpatialDir.getChildFile ("README.txt");
    if (! spatialTreatmentReadme.existsAsFile())
    {
        spatialTreatmentReadme.replaceWithText (
            "02_Preprocessing/2_Spatial_Filters - CAR, CSD, drop channels.\n"
            "- common-average-reference.sbuilder\n"
            "- laplacian-csd.sbuilder\n"
            "- drop-channels.sbuilder\n"
            "- manual-interpolation.sbuilder\n"
            "- manual-interpolation-topo-monitor.sbuilder (VIEW IN)\n");
    }

    for (const auto& testFile : { preprocTemporalDir.getChildFile ("test.sbuilder") })
    {
        if (testFile.existsAsFile())
            testFile.deleteFile();
    }

    const auto notchTool = preprocTemporalDir.getChildFile ("notch.sbuilder");
    if (! notchTool.existsAsFile())
    {
        notchTool.replaceWithText (
            "{\n"
            "  \"format\": \"signal-studio.builder-tool\",\n"
            "  \"version\": 1,\n"
            "  \"id\": \"filters.notch\",\n"
            "  \"displayName\": \"Notch\",\n"
            "  \"category\": \"02_Preprocessing/1_Temporal_Filters\",\n"
            "  \"kind\": \"builtin\",\n"
            "  \"builtinId\": \"NOTCH\",\n"
            "  \"execution\": \"manual\",\n"
            "  \"defaults\": {\n"
            "    \"value\": 50.0,\n"
            "    \"filterType\": \"Notch\",\n"
            "    \"order\": 2,\n"
            "    \"q\": 30.0,\n"
            "    \"harmonics\": 1,\n"
            "    \"filterDesign\": \"BUT\",\n"
            "    \"zeroPhase\": true\n"
            "  },\n"
            "  \"ui\": {\n"
            "    \"icon\": \"notch\",\n"
            "    \"description\": \"Line notch 50/60 Hz\"\n"
            "  }\n"
            "}\n",
            false, false, "\n");
    }

    for (const auto& legacyName : { "filtre-passe-haut.sbuilder", "filtre-passe-bas.sbuilder",
                                    "filtre-passe-bande.sbuilder" })
    {
        preprocTemporalDir.getChildFile (legacyName).deleteFile();
    }

    const auto highPassTool = preprocTemporalDir.getChildFile ("high-pass.sbuilder");
    highPassTool.replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"filters.highpass\",\n"
        "  \"displayName\": \"High Pass\",\n"
        "  \"category\": \"02_Preprocessing/1_Temporal_Filters\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"HIGH PASS\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"value\": 0.5,\n"
        "    \"filterType\": \"HighPass\",\n"
        "    \"order\": 2,\n"
        "    \"transitionBandwidth\": 0.15,\n"
        "    \"filterArchitecture\": \"IIR\",\n"
        "    \"zeroPhase\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"filter\",\n"
        "    \"description\": \"EEG high-pass (fc typically 0.1-1 Hz)\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    const auto lowPassTool = preprocTemporalDir.getChildFile ("low-pass.sbuilder");
    lowPassTool.replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"filters.lowpass\",\n"
        "  \"displayName\": \"Low Pass\",\n"
        "  \"category\": \"02_Preprocessing/1_Temporal_Filters\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"LOW PASS\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"value\": 40,\n"
        "    \"filterType\": \"LowPass\",\n"
        "    \"order\": 2,\n"
        "    \"transitionBandwidth\": 6,\n"
        "    \"filterArchitecture\": \"IIR\",\n"
        "    \"zeroPhase\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"filter\",\n"
        "    \"description\": \"EEG low-pass (fc typically 30-70 Hz)\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    const auto bandPassTool = preprocTemporalDir.getChildFile ("band-pass.sbuilder");
    bandPassTool.replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"filters.bandpass\",\n"
        "  \"displayName\": \"Band Pass\",\n"
        "  \"category\": \"02_Preprocessing/1_Temporal_Filters\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"BAND PASS\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"BandPass\",\n"
        "    \"freqLow\": 8,\n"
        "    \"freqHigh\": 13,\n"
        "    \"bandPreset\": 2,\n"
        "    \"order\": 2,\n"
        "    \"filterArchitecture\": \"IIR\",\n"
        "    \"zeroPhase\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"filter\",\n"
        "    \"description\": \"EEG band-pass: Delta/Theta/Alpha/Beta/Gamma presets\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    const auto polyBandPassTool = preprocTemporalDir.getChildFile ("poly-band-pass.sbuilder");
    polyBandPassTool.replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"filters.polybandpass\",\n"
        "  \"displayName\": \"Poly Band Pass\",\n"
        "  \"category\": \"02_Preprocessing/1_Temporal_Filters\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"POLY BAND PASS\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"PolyBandPass\",\n"
        "    \"bandMask\": 12,\n"
        "    \"polyBandFreqCsv\": \"0.5,4,4,8,8,13,13,30,30,100\",\n"
        "    \"combineMode\": 0,\n"
        "    \"order\": 2,\n"
        "    \"filterArchitecture\": \"IIR\",\n"
        "    \"zeroPhase\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"filter\",\n"
        "    \"description\": \"Extract multiple EEG bands (fixed ranges), shared filter design\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    const auto eventsReadTool = dataEventsDir.getChildFile ("read.sbuilder");
    eventsReadTool.replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"events.read\",\n"
        "  \"displayName\": \"Read\",\n"
        "  \"category\": \"01_Data_&_Events\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"READ EVENTS\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"EventRead\",\n"
        "    \"name\": \"READ EVENTS\",\n"
        "    \"order\": 1\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"event\",\n"
        "    \"description\": \"Read events from EEG file (Run) or external marker file (Import). Supports PhysioNet .edf.event sidecars.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    const auto eventsMapperTool = dataEventsDir.getChildFile ("mapper.sbuilder");
    eventsMapperTool.replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"events.mapper\",\n"
        "  \"displayName\": \"Event Mapper\",\n"
        "  \"category\": \"01_Data_&_Events\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"EVENT MAPPER\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"EventMapper\",\n"
        "    \"name\": \"EVENT MAPPER\",\n"
        "    \"order\": 2\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"event\",\n"
        "    \"description\": \"Map trigger codes to semantic labels; merge codes; keep or drop unmapped\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    const auto eventsLatencyTool = dataEventsDir.getChildFile ("timeshift.sbuilder");
    eventsLatencyTool.replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"events.timeshift\",\n"
        "  \"displayName\": \"Latency Shifter\",\n"
        "  \"category\": \"01_Data_&_Events\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"LATENCY SHIFTER\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"LatencyShifter\",\n"
        "    \"name\": \"LATENCY SHIFTER\",\n"
        "    \"order\": 3\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"event\",\n"
        "    \"description\": \"Shift selected event onsets in ms (LCD / audio delay correction for ERP)\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    const auto eventsSequenceTool = dataEventsDir.getChildFile ("sequence-linker.sbuilder");
    eventsSequenceTool.replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"events.sequence-linker\",\n"
        "  \"displayName\": \"Behavioral Linker\",\n"
        "  \"category\": \"01_Data_&_Events\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"BEHAVIORAL LINKER\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"BehavioralLinker\",\n"
        "    \"name\": \"BEHAVIORAL LINKER\",\n"
        "    \"order\": 4\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"event\",\n"
        "    \"description\": \"Meta-event generator: A then B within T_min–T_max ms (or NOT for omissions)\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    dataEventsDir.getChildFile ("README.txt").replaceWithText (
        "Events - marker and trigger import for BUILDER pipelines.\n"
        "- read.sbuilder: READ EVENTS — Run reads embedded events; Import loads external marker files.\n"
        "- mapper.sbuilder: EVENT MAPPER — remap / merge codes on Run (Edit mapping table on card).\n"
        "- timeshift.sbuilder: LATENCY SHIFTER — shift event onsets in ms (target + timeline preview).\n"
        "- sequence-linker.sbuilder: BEHAVIORAL LINKER — sequence / meta-event rule (A + B window, NOT, preview).\n");

    preprocArtifactsDir.getChildFile ("resample.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"reject.resample\",\n"
        "  \"displayName\": \"Resampling (Downsample)\",\n"
        "  \"category\": \"02_Preprocessing/3_Artifacts\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"RESAMPLE\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"Resample\",\n"
        "    \"name\": \"Resampling\",\n"
        "    \"order\": 12,\n"
        "    \"value\": 250,\n"
        "    \"orderLow\": 0,\n"
        "    \"linked\": true,\n"
        "    \"solo\": true,\n"
        "    \"zeroPhase\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"filter\",\n"
        "    \"description\": \"MNE resample: reduce sample rate (default 250 Hz) on raw EEG and optional epochs. Place early before ICA. Link Resample Monitor to VIEW IN after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    preprocSpatialDir.getChildFile ("drop-channels.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"reject.drop-channels\",\n"
        "  \"displayName\": \"Drop Channels\",\n"
        "  \"category\": \"02_Preprocessing/2_Spatial_Filters\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"DROP CHANNELS\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"DropChannels\",\n"
        "    \"name\": \"Drop Channels\",\n"
        "    \"order\": 11,\n"
        "    \"linked\": true,\n"
        "    \"solo\": true,\n"
        "    \"zeroPhase\": true,\n"
        "    \"gain\": 1\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"filter\",\n"
        "    \"description\": \"MNE Raw.drop_channels: permanently remove non-EEG sensors (ECG, EMG, EOG, etc.) before ICA/source analysis. Multi-select channel names; optional epoch drop. Link Drop Channels Monitor to VIEW IN after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    analysisSpatialDir.getChildFile ("forward-model.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"source.forward-model\",\n"
        "  \"displayName\": \"Forward Model (Head Model)\",\n"
        "  \"category\": \"04_Analysis_Features/3_Spatial_&_Source\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"FORWARD MODEL\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"ForwardModel\",\n"
        "    \"name\": \"Forward Model\",\n"
        "    \"order\": 0,\n"
        "    \"orderLow\": 0,\n"
        "    \"gain\": 1,\n"
        "    \"zeroPhase\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"filter\",\n"
        "    \"description\": \"MNE make_forward_solution: head model + source space (fsaverage template). Input: EEG with 3D sensor positions. Output: forward.fif transfer matrix. BEM (realistic) or Sphere (fast). Link Forward Model Monitor after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    analysisSpatialDir.getChildFile ("source-estimate-loreta.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"source.source-estimate-loreta\",\n"
        "  \"displayName\": \"Source Estimate (LORETA)\",\n"
        "  \"category\": \"04_Analysis_Features/3_Spatial_&_Source\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"SOURCE ESTIMATE\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"SourceEstimateLoreta\",\n"
        "    \"name\": \"Source Estimate\",\n"
        "    \"order\": 0,\n"
        "    \"gain\": 3,\n"
        "    \"zeroPhase\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"filter\",\n"
        "    \"description\": \"MNE apply_inverse: LORETA/dSPM source imaging on evoked ERP. IN A: Averaging (evoked). IN B: Forward Model (forward.fif). Output: STC. Link Brain 3D Monitor after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    epochingRejectDir.getChildFile ("baseline-correction.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"reject.baseline-correction\",\n"
        "  \"displayName\": \"Baseline Correction\",\n"
        "  \"category\": \"03_Epoching_&_Rejection\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"BASELINE CORRECTION\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"BaselineCorrection\",\n"
        "    \"name\": \"Baseline Correction\",\n"
        "    \"order\": 12,\n"
        "    \"value\": -0.2,\n"
        "    \"q\": 0,\n"
        "    \"linked\": true,\n"
        "    \"zeroPhase\": true,\n"
        "    \"gain\": 1\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"filter\",\n"
        "    \"description\": \"MNE Epochs.apply_baseline: subtract pre-stimulus mean (T_min…T_max, e.g. -0.2…0 s) so ERPs start at 0 µV at t=0. Place after Epoching. Link Baseline Correction Monitor after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    statisticsDir.getChildFile ("cluster-permutation.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"reject.cluster-permutation\",\n"
        "  \"displayName\": \"Cluster Permutation Stats\",\n"
        "  \"category\": \"05_Statistics\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"CLUSTER PERMUTATION\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"ClusterPermutation\",\n"
        "    \"name\": \"Cluster Permutation\",\n"
        "    \"order\": 14,\n"
        "    \"value\": 0.05,\n"
        "    \"gain\": 1000,\n"
        "    \"linked\": true,\n"
        "    \"solo\": true,\n"
        "    \"zeroPhase\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"filter\",\n"
        "    \"description\": \"MNE spatio_temporal_cluster_test: non-parametric cluster permutation (A vs B). IN A/B: Epochs per condition. Output: binary stat_mask. Link ERP Monitor VIEW IN to overlay significance (color=sig, gray=ns).\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    dataEventsDir.getChildFile ("concatenate.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"reject.concatenate\",\n"
        "  \"displayName\": \"Concatenate Epochs\",\n"
        "  \"category\": \"01_Data_&_Events\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"CONCATENATE\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"ConcatenateEpochs\",\n"
        "    \"name\": \"Concatenate\",\n"
        "    \"order\": 13,\n"
        "    \"orderLow\": 0,\n"
        "    \"linked\": true,\n"
        "    \"solo\": true,\n"
        "    \"zeroPhase\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"filter\",\n"
        "    \"description\": \"MNE concatenate_epochs: merge epochs from two runs (IN A + IN B). Connect Epoching on each branch. Output: single combined Epochs for ICA/stats. Link Concatenate Monitor after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    epochingRejectDir.getChildFile ("epoching.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"reject.epoching\",\n"
        "  \"displayName\": \"Epoching\",\n"
        "  \"category\": \"03_Epoching_&_Rejection\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"EPOCHING\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"Epoching\",\n"
        "    \"name\": \"Epoching\",\n"
        "    \"order\": 10\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"filter\",\n"
        "    \"description\": \"MNE Epochs: tmin/tmax, baseline correction, reject_by_annotation (BAD). Required before AutoReject.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    epochingRejectDir.getChildFile ("autoreject.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"reject.autoreject\",\n"
        "  \"displayName\": \"AutoReject (Smart Cleaning)\",\n"
        "  \"category\": \"03_Epoching_&_Rejection\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"AUTO_REJECT\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"AutoReject\",\n"
        "    \"name\": \"AutoReject (Smart Cleaning)\",\n"
        "    \"order\": 11\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"filter\",\n"
        "    \"description\": \"autoreject ML: consensus, CV folds, n_interpolate, interpolation, fast/Bayesian mode\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    epochingRejectDir.getChildFile ("mne-threshold.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"reject.mne-threshold\",\n"
        "  \"displayName\": \"MNE Threshold Reject\",\n"
        "  \"category\": \"03_Epoching_&_Rejection\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"MNE THRESHOLD REJECT\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"MneThreshold\",\n"
        "    \"name\": \"MNE Threshold Reject\",\n"
        "    \"order\": 12\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"filter\",\n"
        "    \"description\": \"Per-type peak/flat (EEG vs EOG): MNE drop_bad or Raw BAD annotations\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    analysisTimeDir.getChildFile ("averaging.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"reject.averaging\",\n"
        "  \"displayName\": \"Averaging (Evoked ERP)\",\n"
        "  \"category\": \"04_Analysis_Features/1_Time_Domain_(ERP)\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"AVERAGING\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"Averaging\",\n"
        "    \"name\": \"Averaging (Evoked)\",\n"
        "    \"order\": 13,\n"
        "    \"polyBandFreqCsv\": \"target\",\n"
        "    \"gain\": 1,\n"
        "    \"linked\": true,\n"
        "    \"solo\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"filter\",\n"
        "    \"description\": \"MNE epochs.average(): grand-average ERP for one event (e.g. target). Link Averaging Joint monitor to VIEW IN after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    analysisFreqDir.getChildFile ("psd-welch.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"reject.psd-welch\",\n"
        "  \"displayName\": \"PSD Welch (Resting / Sleep)\",\n"
        "  \"category\": \"04_Analysis_Features/2_Frequency_Domain\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"PSD WELCH\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"PsdWelch\",\n"
        "    \"name\": \"PSD Welch\",\n"
        "    \"order\": 15,\n"
        "    \"polyBandFreqCsv\": \"\",\n"
        "    \"gain\": 1,\n"
        "    \"linked\": true,\n"
        "    \"solo\": true,\n"
        "    \"value\": 50,\n"
        "    \"harmonics\": 1024,\n"
        "    \"freqHigh\": 50,\n"
        "    \"freqLow\": 0\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"filter\",\n"
        "    \"description\": \"MNE epochs.compute_psd(Welch): global power vs frequency (ideal resting state). Link PSD Welch Monitor to VIEW IN after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    analysisFreqDir.getChildFile ("morlet-tfr.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"reject.morlet-tfr\",\n"
        "  \"displayName\": \"Morlet TFR (Spectrogram)\",\n"
        "  \"category\": \"04_Analysis_Features/2_Frequency_Domain\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"MORLET TFR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"MorletTfr\",\n"
        "    \"name\": \"Morlet TFR\",\n"
        "    \"order\": 0,\n"
        "    \"polyBandFreqCsv\": \"\",\n"
        "    \"gain\": 1,\n"
        "    \"linked\": true,\n"
        "    \"solo\": true,\n"
        "    \"value\": 40,\n"
        "    \"harmonics\": 20,\n"
        "    \"freqHigh\": 7,\n"
        "    \"freqLow\": 4,\n"
        "    \"rejectAutoRejectCv\": 1\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"filter\",\n"
        "    \"description\": \"MNE tfr_morlet: time x frequency power heatmap (e.g. alpha drop after stimulus). Link Morlet TFR Monitor to VIEW IN after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    analysisTimeDir.getChildFile ("channel-math.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"reject.channel-math\",\n"
        "  \"displayName\": \"Channel Math (Wave Difference)\",\n"
        "  \"category\": \"04_Analysis_Features/1_Time_Domain_(ERP)\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"CHANNEL MATH\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"ChannelMath\",\n"
        "    \"name\": \"Channel Math (Wave Diff)\",\n"
        "    \"order\": 14,\n"
        "    \"polyBandFreqCsv\": \"target|standard\",\n"
        "    \"gain\": 5,\n"
        "    \"linked\": true,\n"
        "    \"solo\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"filter\",\n"
        "    \"description\": \"MNE combine_evoked([target, standard], weights=[1,-1]). Difference ERP (P300, MMN). Link Channel Math Joint monitor to VIEW IN after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    const auto monitorTool = viewersRealtimeDir.getChildFile ("monitor.sbuilder");
    monitorTool.replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"viewers.monitor\",\n"
        "  \"displayName\": \"Monitor\",\n"
        "  \"category\": \"07_Viewers/1_Realtime_&_Raw\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"MONITOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"Monitor\",\n"
        "    \"order\": 1\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"viewer\",\n"
        "    \"description\": \"Monitor viewport for library charts (PSD, topo, etc.)\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    root.getChildFile ("07_Viewers").getChildFile ("README.txt").replaceWithText (
        "07_Viewers - BUILDER visualization cards.\n"
        "1_Realtime_&_Raw - Monitor, Topo, Spectrogram, PSD, Events Stem\n"
        "2_Quality_Control - reject logs, resample/concat/drop/baseline/forward summaries\n"
        "3_Results_2D - ERP, trial map, joint plots, Welch/TFR heatmaps, CSP scatter\n"
        "4_Results_3D - Brain 3D source estimate\n");
    const auto topoMonitorTool = viewersRealtimeDir.getChildFile ("topo-monitor.sbuilder");
    topoMonitorTool.replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"viewers.topo-monitor\",\n"
        "  \"displayName\": \"Topo Monitor\",\n"
        "  \"category\": \"07_Viewers/1_Realtime_&_Raw\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"TOPO MONITOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"TopoMonitor\",\n"
        "    \"order\": 1\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"viewer\",\n"
        "    \"description\": \"Topographic map monitor: connect VIEW OUT from CSD or EEG\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    const auto spectroMonitorTool = viewersRealtimeDir.getChildFile ("spectrogram-monitor.sbuilder");
    spectroMonitorTool.replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"viewers.spectrogram-monitor\",\n"
        "  \"displayName\": \"Spectrogram Monitor\",\n"
        "  \"category\": \"07_Viewers/1_Realtime_&_Raw\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"SPECTROGRAM MONITOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"SpectrogramMonitor\",\n"
        "    \"order\": 1\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"viewer\",\n"
        "    \"description\": \"ERSP / time-frequency map: connect VIEW OUT from EEG or filters\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    const auto trialMapTool = viewers2dDir.getChildFile ("erp-trial-map.sbuilder");
    trialMapTool.replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"viewers.trial-map\",\n"
        "  \"displayName\": \"Trial Map (ERP Image)\",\n"
        "  \"category\": \"07_Viewers/3_Results_2D\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"TRIAL MAP\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"TrialMapMonitor\",\n"
        "    \"order\": 1,\n"
        "    \"orderLow\": 0,\n"
        "    \"linked\": false,\n"
        "    \"freqLow\": -200,\n"
        "    \"freqHigh\": 800,\n"
        "    \"value\": -200,\n"
        "    \"q\": 0,\n"
        "    \"harmonics\": 0,\n"
        "    \"gain\": 0,\n"
        "    \"solo\": true,\n"
        "    \"zeroPhase\": false,\n"
        "    \"polyBandFreqCsv\": \"1\"\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"viewer\",\n"
        "    \"description\": \"Trial heatmap: time (ms) x trial x amplitude (red + / blue -) for ICA cleaning\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    const auto epochsImageTool = viewers2dDir.getChildFile ("epochs-image-monitor.sbuilder");
    epochsImageTool.replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"viewers.epochs-image\",\n"
        "  \"displayName\": \"Epochs Image (Epoching)\",\n"
        "  \"category\": \"07_Viewers/3_Results_2D\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"EPOCHS IMAGE\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"EpochingMonitor\",\n"
        "    \"order\": 1,\n"
        "    \"orderLow\": 0,\n"
        "    \"linked\": false,\n"
        "    \"freqLow\": -200,\n"
        "    \"freqHigh\": 800,\n"
        "    \"value\": -200,\n"
        "    \"q\": 0,\n"
        "    \"harmonics\": 0,\n"
        "    \"gain\": 0,\n"
        "    \"solo\": true,\n"
        "    \"zeroPhase\": false\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"viewer\",\n"
        "    \"description\": \"MNE plot_epochs_image style: time (ms) x epoch, amplitude colormap. Link VIEW IN to Epoching or EEG+markers.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    const auto rejectLogTool = viewersQcDir.getChildFile ("reject-log-monitor.sbuilder");
    rejectLogTool.replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"viewers.reject-log\",\n"
        "  \"displayName\": \"Reject Log Matrix (AutoReject)\",\n"
        "  \"category\": \"07_Viewers/2_Quality_Control\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"REJECT LOG\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"AutoRejectLogMonitor\",\n"
        "    \"order\": 1,\n"
        "    \"zeroPhase\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"viewer\",\n"
        "    \"description\": \"autoreject reject_log.plot: channels x epochs grid (good / bad / interpolated). Link VIEW IN to AutoReject after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    const auto mneThresholdViewTool = viewersQcDir.getChildFile ("mne-threshold-monitor.sbuilder");
    mneThresholdViewTool.replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"viewers.mne-threshold-view\",\n"
        "  \"displayName\": \"MNE Threshold Raw View\",\n"
        "  \"category\": \"07_Viewers/2_Quality_Control\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"MNE THRESHOLD VIEW\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"MneThresholdMonitor\",\n"
        "    \"order\": 1,\n"
        "    \"orderLow\": 1,\n"
        "    \"gain\": 0,\n"
        "    \"harmonics\": 0\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"viewer\",\n"
        "    \"description\": \"Stacked continuous EEG + BAD overlays (raw.plot). Inspect by epoch or channel. Link VIEW IN to MNE Threshold after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    viewers2dDir.getChildFile ("averaging-joint-monitor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"viewers.averaging-joint\",\n"
        "  \"displayName\": \"Averaging Joint (plot_joint)\",\n"
        "  \"category\": \"07_Viewers/3_Results_2D\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"AVERAGING JOINT\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"AveragingJointMonitor\",\n"
        "    \"order\": 1,\n"
        "    \"gain\": 100,\n"
        "    \"zeroPhase\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"viewer\",\n"
        "    \"description\": \"MNE plot_joint butterfly + topomaps. VIEW IN from Averaging card after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    viewers2dDir.getChildFile ("psd-welch-monitor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"viewers.psd-welch-monitor\",\n"
        "  \"displayName\": \"PSD Welch Monitor (2D)\",\n"
        "  \"category\": \"07_Viewers/3_Results_2D\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"PSD WELCH MONITOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"PsdWelchMonitor\",\n"
        "    \"order\": 1,\n"
        "    \"gain\": 100,\n"
        "    \"value\": 50,\n"
        "    \"linked\": true,\n"
        "    \"orderLow\": 0,\n"
        "    \"zeroPhase\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"viewer\",\n"
        "    \"description\": \"Frequency (Hz) vs power line plot from MNE Welch PSD. VIEW IN from PSD Welch card after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    viewersQcDir.getChildFile ("resample-monitor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"viewers.resample-monitor\",\n"
        "  \"displayName\": \"Resample Monitor (Summary)\",\n"
        "  \"category\": \"07_Viewers/2_Quality_Control\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"RESAMPLE MONITOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"ResampleMonitor\",\n"
        "    \"order\": 1,\n"
        "    \"gain\": 100,\n"
        "    \"zeroPhase\": true,\n"
        "    \"linked\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"viewer\",\n"
        "    \"description\": \"Before/after sample rate and length from MNE resample. VIEW IN from Resampling card after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    viewersQcDir.getChildFile ("concatenate-monitor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"viewers.concatenate-monitor\",\n"
        "  \"displayName\": \"Concatenate Monitor (Summary)\",\n"
        "  \"category\": \"07_Viewers/2_Quality_Control\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"CONCATENATE MONITOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"ConcatenateMonitor\",\n"
        "    \"order\": 1,\n"
        "    \"gain\": 100,\n"
        "    \"zeroPhase\": true,\n"
        "    \"linked\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"viewer\",\n"
        "    \"description\": \"Per-input and merged epoch counts from concatenate_epochs. VIEW IN from Concatenate card after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    viewersQcDir.getChildFile ("drop-channels-monitor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"viewers.drop-channels-monitor\",\n"
        "  \"displayName\": \"Drop Channels Monitor (Summary)\",\n"
        "  \"category\": \"07_Viewers/2_Quality_Control\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"DROP CHANNELS MONITOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"DropChannelsMonitor\",\n"
        "    \"order\": 1,\n"
        "    \"gain\": 100,\n"
        "    \"zeroPhase\": true,\n"
        "    \"linked\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"viewer\",\n"
        "    \"description\": \"Before/after channel list and dropped sensors from MNE drop_channels. VIEW IN from Drop Channels card after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    viewersQcDir.getChildFile ("forward-model-monitor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"viewers.forward-model-monitor\",\n"
        "  \"displayName\": \"Forward Model Monitor (Summary)\",\n"
        "  \"category\": \"07_Viewers/2_Quality_Control\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"FORWARD MODEL MONITOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"ForwardModelMonitor\",\n"
        "    \"order\": 1,\n"
        "    \"gain\": 100,\n"
        "    \"zeroPhase\": true,\n"
        "    \"linked\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"viewer\",\n"
        "    \"description\": \"Sensor layout, source/channel counts, and forward operator summary from make_forward_solution. VIEW IN from Forward Model card after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    viewers3dDir.getChildFile ("source-estimate-brain-monitor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"viewers.source-estimate-brain-monitor\",\n"
        "  \"displayName\": \"Brain 3D Monitor (Source Estimate)\",\n"
        "  \"category\": \"07_Viewers/4_Results_3D\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"BRAIN 3D MONITOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"SourceEstimateBrainMonitor\",\n"
        "    \"name\": \"BRAIN 3D MONITOR\",\n"
        "    \"order\": 1,\n"
        "    \"gain\": 100,\n"
        "    \"zeroPhase\": true,\n"
        "    \"linked\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"monitor\",\n"
        "    \"description\": \"3D brain heat map from Source Estimate STC (peak time slice). VIEW IN from Source Estimate card after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    viewersQcDir.getChildFile ("baseline-correction-monitor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"viewers.baseline-correction-monitor\",\n"
        "  \"displayName\": \"Baseline Correction Monitor (Summary)\",\n"
        "  \"category\": \"07_Viewers/2_Quality_Control\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"BASELINE CORRECTION MONITOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"BaselineCorrectionMonitor\",\n"
        "    \"order\": 1,\n"
        "    \"gain\": 100,\n"
        "    \"zeroPhase\": true,\n"
        "    \"linked\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"viewer\",\n"
        "    \"description\": \"Grand-mean ERP before/after apply_baseline and offset in the baseline window. VIEW IN from Baseline Correction card after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    viewers2dDir.getChildFile ("morlet-tfr-monitor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"viewers.morlet-tfr-monitor\",\n"
        "  \"displayName\": \"Morlet TFR Monitor (Heatmap)\",\n"
        "  \"category\": \"07_Viewers/3_Results_2D\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"MORLET TFR MONITOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"MorletTfrMonitor\",\n"
        "    \"order\": 1,\n"
        "    \"gain\": 100,\n"
        "    \"zeroPhase\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"viewer\",\n"
        "    \"description\": \"Time (s) x frequency (Hz) power heatmap from MNE Morlet TFR. VIEW IN from Morlet TFR card after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    viewers2dDir.getChildFile ("channel-math-joint-monitor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"viewers.channel-math-joint\",\n"
        "  \"displayName\": \"Channel Math Joint (plot_joint)\",\n"
        "  \"category\": \"07_Viewers/3_Results_2D\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"CHANNEL MATH JOINT\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"ChannelMathJointMonitor\",\n"
        "    \"order\": 1,\n"
        "    \"gain\": 100,\n"
        "    \"zeroPhase\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"viewer\",\n"
        "    \"description\": \"MNE plot_joint for target-standard difference. VIEW IN from Channel Math card after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    const auto erpMonitorTool = viewers2dDir.getChildFile ("erp-monitor.sbuilder");
    erpMonitorTool.replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"viewers.erp-monitor\",\n"
        "  \"displayName\": \"Evoked Potentials (ERP)\",\n"
        "  \"category\": \"07_Viewers/3_Results_2D\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"ERP MONITOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"ErpMonitor\",\n"
        "    \"order\": 5,\n"
        "    \"orderLow\": 0,\n"
        "    \"linked\": false,\n"
        "    \"freqLow\": -200,\n"
        "    \"freqHigh\": 800,\n"
        "    \"value\": -200,\n"
        "    \"q\": 0,\n"
        "    \"harmonics\": 0,\n"
        "    \"gain\": 10,\n"
        "    \"solo\": true,\n"
        "    \"zeroPhase\": false,\n"
        "    \"polyBandFreqCsv\": \"1|2\"\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"viewer\",\n"
        "    \"description\": \"ERP average (-200..+800 ms): markers, baseline, SEM, dual conditions\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    const auto psdMonitorTool = viewersRealtimeDir.getChildFile ("psd-monitor.sbuilder");
    psdMonitorTool.replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"viewers.psd-monitor\",\n"
        "  \"displayName\": \"Power Spectral Density (PSD)\",\n"
        "  \"category\": \"07_Viewers/1_Realtime_&_Raw\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"PSD MONITOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"PsdMonitor\",\n"
        "    \"order\": 1,\n"
        "    \"orderLow\": 0,\n"
        "    \"linked\": false,\n"
        "    \"freqLow\": 0,\n"
        "    \"harmonics\": 1024,\n"
        "    \"freqHigh\": 50,\n"
        "    \"value\": 80,\n"
        "    \"gain\": 0,\n"
        "    \"zeroPhase\": false,\n"
        "    \"solo\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"viewer\",\n"
        "    \"description\": \"Welch PSD: frequency (Hz) vs power (dB or uV^2/Hz); tune notch/band-pass\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    const auto scatterMonitorTool = viewers2dDir.getChildFile ("scatter-monitor.sbuilder");
    scatterMonitorTool.replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"viewers.scatter-monitor\",\n"
        "  \"displayName\": \"CSP Feature Scatter\",\n"
        "  \"category\": \"07_Viewers/3_Results_2D\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"SCATTER MONITOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"ScatterMonitor\",\n"
        "    \"harmonics\": 0,\n"
        "    \"orderLow\": 1,\n"
        "    \"zeroPhase\": true,\n"
        "    \"solo\": true,\n"
        "    \"order\": 1,\n"
        "    \"polyBandFreqCsv\": \"1|2\"\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"viewer\",\n"
        "    \"description\": \"2D scatter: log10 variance per CSP virtual channel (1 epoch = 1 point); VIEW from CSP\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    const auto eventsStemTool = viewersRealtimeDir.getChildFile ("events-stem-monitor.sbuilder");
    eventsStemTool.replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"viewers.events-stem\",\n"
        "  \"displayName\": \"Events Stem Plot\",\n"
        "  \"category\": \"07_Viewers/1_Realtime_&_Raw\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"EVENTS STEM MONITOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"EventsStemMonitor\",\n"
        "    \"order\": 1\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"viewer\",\n"
        "    \"description\": \"MNE-style stem plot (time vs trigger ID). Connect VIEW IN to READ EVENTS.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    auto writePlaceholderCard = [] (const juce::File& path, const char* category,
                                    const char* id, const char* displayName,
                                    const char* builtinId, const char* description)
    {
        path.getParentDirectory().createDirectory();
        path.replaceWithText (
            juce::String (
                "{\n"
                "  \"format\": \"signal-studio.builder-tool\",\n"
                "  \"version\": 2,\n"
                "  \"id\": \"") + id + "\",\n"
            "  \"displayName\": \"" + displayName + "\",\n"
            "  \"category\": \"" + category + "\",\n"
            "  \"kind\": \"builtin\",\n"
            "  \"builtinId\": \"" + builtinId + "\",\n"
            "  \"execution\": \"manual\",\n"
            "  \"defaults\": { \"filterType\": \"Placeholder\", \"name\": \"" + displayName + "\" },\n"
            "  \"ui\": { \"icon\": \"filter\", \"description\": \"" + description + "\" }\n"
            "}\n",
            false, false, "\n");
    };

    preprocSpatialDir.getChildFile ("manual-interpolation.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"preprocessing.manual-interpolation\",\n"
        "  \"displayName\": \"Manual Interpolation\",\n"
        "  \"category\": \"02_Preprocessing/2_Spatial_Filters\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"MANUAL INTERPOLATION\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"ManualInterpolation\",\n"
        "    \"name\": \"MANUAL INTERPOLATION\",\n"
        "    \"order\": 12,\n"
        "    \"linked\": true,\n"
        "    \"solo\": true,\n"
        "    \"zeroPhase\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"spatial\",\n"
        "    \"description\": \"MNE interpolate_bads: spherical spline repair for selected bad channels (3D montage). Link Manual Interpolation Topo monitor to VIEW IN after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    viewersQcDir.getChildFile ("manual-interpolation-topo-monitor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"viewers.manual-interpolation-topo\",\n"
        "  \"displayName\": \"Manual Interpolation Topo (Repaired)\",\n"
        "  \"category\": \"07_Viewers/2_Quality_Control\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"MANUAL INTERPOLATION TOPO\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"ManualInterpolationTopoMonitor\",\n"
        "    \"order\": 1,\n"
        "    \"gain\": 100,\n"
        "    \"linked\": true,\n"
        "    \"zeroPhase\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"viewer\",\n"
        "    \"description\": \"Mini topoplot: repaired channels highlighted (red). VIEW IN from Manual Interpolation after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    migrateCardFile (root, "viewers/plots/manual-interpolation-topo-monitor.sbuilder",
                     "07_Viewers/2_Quality_Control/manual-interpolation-topo-monitor.sbuilder");
    analysisConnDir.getChildFile ("functional-connectivity.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"analysis.functional-connectivity\",\n"
        "  \"displayName\": \"Functional Connectivity\",\n"
        "  \"category\": \"04_Analysis_Features/4_Connectivity\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"FUNCTIONAL CONNECTIVITY\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"FunctionalConnectivity\",\n"
        "    \"name\": \"Functional Connectivity\",\n"
        "    \"order\": 0,\n"
        "    \"linked\": true,\n"
        "    \"solo\": true,\n"
        "    \"zeroPhase\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"filter\",\n"
        "    \"description\": \"mne_connectivity spectral_connectivity_epochs (PLV, wPLI, correlation) on Theta/Alpha/Beta. Requires Epoching upstream. Link FC Matrix / Chord monitor VIEW IN after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    viewers2dDir.getChildFile ("functional-connectivity-monitor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"viewers.functional-connectivity-matrix\",\n"
        "  \"displayName\": \"Connectivity Matrix / Chord\",\n"
        "  \"category\": \"07_Viewers/3_Results_2D\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"FUNCTIONAL CONNECTIVITY MATRIX\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"FunctionalConnectivityMonitor\",\n"
        "    \"order\": 1,\n"
        "    \"gain\": 100,\n"
        "    \"linked\": true,\n"
        "    \"zeroPhase\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"viewer\",\n"
        "    \"description\": \"N×N coupling heatmap or chord diagram (green=strong). VIEW IN from Functional Connectivity after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    migrateCardFile (root, "analysis/functional-connectivity.sbuilder",
                     "04_Analysis_Features/4_Connectivity/functional-connectivity.sbuilder");
    migrateCardFile (root, "viewers/plots/functional-connectivity-monitor.sbuilder",
                     "07_Viewers/3_Results_2D/functional-connectivity-monitor.sbuilder");
    statisticsDir.getChildFile ("basic-stats-ttest.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"statistics.basic-ttest\",\n"
        "  \"displayName\": \"Basic Stats (T-Test / ANOVA)\",\n"
        "  \"category\": \"05_Statistics\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"BASIC STATS TTEST\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"BasicStatsTtest\",\n"
        "    \"name\": \"Basic Stats (T-Test)\",\n"
        "    \"order\": 0,\n"
        "    \"linked\": true,\n"
        "    \"solo\": true,\n"
        "    \"zeroPhase\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"filter\",\n"
        "    \"description\": \"scipy ttest_ind / ttest_rel on trial mean amplitude (channel + time window ms). IN A/B: Epochs per condition. Link Basic Stats Report monitor VIEW IN after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    viewersQcDir.getChildFile ("basic-stats-report-monitor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"viewers.basic-stats-report\",\n"
        "  \"displayName\": \"Basic Stats Report (t, p, df)\",\n"
        "  \"category\": \"07_Viewers/2_Quality_Control\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"BASIC STATS REPORT\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"BasicStatsReportMonitor\",\n"
        "    \"order\": 1,\n"
        "    \"gain\": 100,\n"
        "    \"linked\": true,\n"
        "    \"zeroPhase\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"viewer\",\n"
        "    \"description\": \"Text report: t, p, df with significance gauge (green p<0.05). VIEW IN from Basic Stats after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    migrateCardFile (root, "statistics/basic-stats-ttest.sbuilder",
                     "05_Statistics/basic-stats-ttest.sbuilder");
    migrateCardFile (root, "viewers/plots/basic-stats-report-monitor.sbuilder",
                     "07_Viewers/2_Quality_Control/basic-stats-report-monitor.sbuilder");
    root.getChildFile (kCat06Export).getChildFile ("export-data.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"export.data\",\n"
        "  \"displayName\": \"Export Data (CSV/EDF)\",\n"
        "  \"category\": \"06_Export\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"EXPORT DATA\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"ExportData\",\n"
        "    \"name\": \"EXPORT DATA\",\n"
        "    \"order\": 3,\n"
        "    \"linked\": true,\n"
        "    \"solo\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"filter\",\n"
        "    \"description\": \"Export MNE Raw, Epochs, or Evoked at this pipeline point (.csv, .edf, .set, .fif). Browse for output path, then Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    viewersQcDir.getChildFile ("export-monitor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"viewers.export-monitor\",\n"
        "  \"displayName\": \"Export Monitor (Summary)\",\n"
        "  \"category\": \"07_Viewers/2_Quality_Control\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"EXPORT MONITOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"ExportMonitor\",\n"
        "    \"order\": 1,\n"
        "    \"gain\": 100,\n"
        "    \"linked\": true,\n"
        "    \"zeroPhase\": true\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"viewer\",\n"
        "    \"description\": \"Text summary: channels, duration, file size, format. VIEW IN from Export Data after Run.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    machineLearningSvmDir.getChildFile ("svm.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"ml.svm\",\n"
        "  \"displayName\": \"SVM (Support Vector Machine)\",\n"
        "  \"category\": \"06_Machine_Learning/svm\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"SVM\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"SvmClassifier\",\n"
        "    \"orderLow\": 0,\n"
        "    \"gain\": 1.0\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"classifier\",\n"
        "    \"description\": \"Hyperparameter panel only: leave IN empty. MODEL OUT (yellow) -> Model Fit MODEL IN. No EEG on this card.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    machineLearningSvmDir.getChildFile ("epochs-vectorizer.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"ml.epochs_vectorizer\",\n"
        "  \"displayName\": \"Epochs Vectorizer\",\n"
        "  \"category\": \"06_Machine_Learning/svm\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"EPOCHS VECTORIZER\",\n"
        "  \"execution\": \"pipeline\",\n"
        "  \"defaults\": { \"filterType\": \"MlEpochsVectorizer\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"Flattens each epoch to one row (n_channels x n_times). High risk of overfitting on typical EEG - use only for very short or heavily downsampled epochs. Prefer Bandpower Extractor.\" }\n"
        "}\n",
        false, false, "\n");

    machineLearningSvmDir.getChildFile ("bandpower-extractor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"ml.bandpower_extractor\",\n"
        "  \"displayName\": \"Bandpower Extractor\",\n"
        "  \"category\": \"06_Machine_Learning/svm\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"BANDPOWER EXTRACTOR\",\n"
        "  \"execution\": \"pipeline\",\n"
        "  \"defaults\": { \"filterType\": \"MlBandpowerExtractor\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"Recommended for SVM: Welch bandpower (delta/theta/alpha/beta/gamma) per channel - compact features vs raw vectorizer.\" }\n"
        "}\n",
        false, false, "\n");

    machineLearningSvmDir.getChildFile ("label-extractor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"ml.label_extractor\",\n"
        "  \"displayName\": \"Label Extractor\",\n"
        "  \"category\": \"06_Machine_Learning/svm\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"LABEL EXTRACTOR\",\n"
        "  \"execution\": \"pipeline\",\n"
        "  \"defaults\": { \"filterType\": \"MlLabelExtractor\", \"orderLow\": 0 },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"Binary labels y from epoch events (TARGET OUT).\" }\n"
        "}\n",
        false, false, "\n");

    machineLearningSvmDir.getChildFile ("standard-scaler.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"ml.standard_scaler\",\n"
        "  \"displayName\": \"Standard Scaler\",\n"
        "  \"category\": \"06_Machine_Learning/svm\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"STANDARD SCALER\",\n"
        "  \"execution\": \"pipeline\",\n"
        "  \"defaults\": { \"filterType\": \"MlStandardScaler\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"StandardScaler: fit on X_train after Split, transform X_test (no leakage).\" }\n"
        "}\n",
        false, false, "\n");

    machineLearningDir.getChildFile ("bandpower-extractor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"ml.bandpower_extractor\",\n"
        "  \"displayName\": \"Bandpower Extractor\",\n"
        "  \"category\": \"06_Machine_Learning\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"BANDPOWER EXTRACTOR\",\n"
        "  \"execution\": \"pipeline\",\n"
        "  \"defaults\": { \"filterType\": \"MlBandpowerExtractor\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"Welch bandpower per channel (5 bands). Default feature step before Split/SVM - use instead of raw Epochs Vectorizer on long epochs.\" }\n"
        "}\n",
        false, false, "\n");

    machineLearningSvmDir.getChildFile ("train-test-split.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"ml.train_test_split\",\n"
        "  \"displayName\": \"Train / Test Split\",\n"
        "  \"category\": \"06_Machine_Learning/svm\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"TRAIN TEST SPLIT\",\n"
        "  \"execution\": \"pipeline\",\n"
        "  \"defaults\": { \"filterType\": \"MlTrainTestSplit\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"sklearn train_test_split - 4 DATA/TARGET outs.\" }\n"
        "}\n",
        false, false, "\n");

    machineLearningSvmDir.getChildFile ("leakage-auditor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"ml.leakage_auditor\",\n"
        "  \"displayName\": \"Leakage & Integrity Auditor\",\n"
        "  \"category\": \"06_Machine_Learning/svm\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"LEAKAGE AUDITOR\",\n"
        "  \"execution\": \"pipeline\",\n"
        "  \"defaults\": { \"filterType\": \"MlLeakageAuditor\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"Temporal, scaler, duplicate, and class-balance checks before Model Fit.\" }\n"
        "}\n",
        false, false, "\n");

    machineLearningSvmDir.getChildFile ("model-fit.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"ml.model_fit\",\n"
        "  \"displayName\": \"Model Fit\",\n"
        "  \"category\": \"06_Machine_Learning/svm\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"MODEL FIT\",\n"
        "  \"execution\": \"pipeline\",\n"
        "  \"defaults\": { \"filterType\": \"MlModelFit\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"Fit MODEL on X_train + y_train (MODEL OUT trained).\" }\n"
        "}\n",
        false, false, "\n");

    machineLearningSvmDir.getChildFile ("model-predict.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"ml.model_predict\",\n"
        "  \"displayName\": \"Model Predict\",\n"
        "  \"category\": \"06_Machine_Learning/svm\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"MODEL PREDICT\",\n"
        "  \"execution\": \"pipeline\",\n"
        "  \"defaults\": { \"filterType\": \"MlModelPredict\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"Predict labels on X_test (TARGET OUT).\" }\n"
        "}\n",
        false, false, "\n");

    machineLearningSvmDir.getChildFile ("confusion-matrix-monitor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"ml.evaluation_monitor\",\n"
        "  \"displayName\": \"Evaluation Monitor\",\n"
        "  \"category\": \"06_Machine_Learning/svm\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"EVALUATION MONITOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"MlEvaluationMonitor\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"Universal eval: confusion matrix + Accuracy / F1 / Kappa. PRED + TRUTH, decision threshold.\" }\n"
        "}\n",
        false, false, "\n");
    machineLearningSvmDir.getChildFile ("evaluation-monitor.sbuilder").replaceWithText (
        machineLearningSvmDir.getChildFile ("confusion-matrix-monitor.sbuilder").loadFileAsString(),
        false, false, "\n");
    machineLearningSvmDir.getChildFile ("classification-report-monitor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"ml.classification_report_monitor\",\n"
        "  \"displayName\": \"Classification Report\",\n"
        "  \"category\": \"06_Machine_Learning/svm\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"CLASSIFICATION REPORT\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"ClassificationReportMonitor\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"Brutalist metrics: sklearn classification_report — Accuracy, macro F1, Precision/Recall per class. PRED + TRUTH.\" }\n"
        "}\n",
        false, false, "\n");
    machineLearningSvmDir.getChildFile ("roc-auc-monitor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"ml.probability_monitor\",\n"
        "  \"displayName\": \"Probability Monitor\",\n"
        "  \"category\": \"06_Machine_Learning/svm\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"PROBABILITY MONITOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"MlProbabilityMonitor\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"ROC or Precision-Recall curves with optional bootstrap confidence band. PRED + TRUTH.\" }\n"
        "}\n",
        false, false, "\n");
    machineLearningSvmDir.getChildFile ("probability-monitor.sbuilder").replaceWithText (
        machineLearningSvmDir.getChildFile ("roc-auc-monitor.sbuilder").loadFileAsString(),
        false, false, "\n");
    machineLearningSvmDir.getChildFile ("model-inspector.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"ml.model_inspector\",\n"
        "  \"displayName\": \"Universal Model Inspector\",\n"
        "  \"category\": \"06_Machine_Learning/svm\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"UNIVERSAL MODEL INSPECTOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"MlModelInspector\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"XAI view adapted to SVM / Riemann / EEGNet / Transformer from model_spec. MODEL IN required, DATA IN optional.\" }\n"
        "}\n",
        false, false, "\n");
    migrateCardFile (root, "06_Machine_Learning/confusion-matrix-monitor.sbuilder",
                     "06_Machine_Learning/svm/confusion-matrix-monitor.sbuilder");

    machineLearningSvmDir.getChildFile ("svm-train.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"ml.svm_train\",\n"
        "  \"displayName\": \"SVM Train\",\n"
        "  \"category\": \"06_Machine_Learning/svm\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"SVM TRAIN\",\n"
        "  \"execution\": \"pipeline\",\n"
        "  \"defaults\": {\n"
        "    \"filterType\": \"SvmTrain\"\n"
        "  },\n"
        "  \"ui\": {\n"
        "    \"icon\": \"classifier\",\n"
        "    \"description\": \"Fit SVM from MODEL IN (untrained spec) + epoch features on IN.\"\n"
        "  }\n"
        "}\n",
        false, false, "\n");

    machineLearningRiemannDir.getChildFile ("covariance-estimator.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"ml.covariance_estimator\",\n"
        "  \"displayName\": \"Covariance Estimator\",\n"
        "  \"category\": \"06_Machine_Learning/riemann\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"COVARIANCE ESTIMATOR\",\n"
        "  \"execution\": \"pipeline\",\n"
        "  \"defaults\": { \"filterType\": \"MlCovarianceEstimator\", \"orderLow\": 1 },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"Trial covariance matrices (pyriemann). SCM/Ledoit-Wolf/OAS/MCD; optional filter bank. DATA OUT -> Split.\" }\n"
        "}\n",
        false, false, "\n");

    machineLearningRiemannDir.getChildFile ("riemannian-classifier.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"ml.riemannian_classifier\",\n"
        "  \"displayName\": \"Riemannian Classifier\",\n"
        "  \"category\": \"06_Machine_Learning/riemann\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"RIEMANNIAN CLASSIFIER\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"RiemannClassifier\", \"orderLow\": 1, \"gain\": 0 },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"MDM / Tangent+LR / Tangent+SVM spec (pyriemann). MODEL OUT -> Model Fit. No EEG IN.\" }\n"
        "}\n",
        false, false, "\n");

    machineLearningRiemannDir.getChildFile ("riemannian-manifold-viewer.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"ml.riemann_manifold\",\n"
        "  \"displayName\": \"Riemannian Manifold Viewer\",\n"
        "  \"category\": \"06_Machine_Learning/riemann\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"RIEMANNIAN MANIFOLD VIEWER\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"RiemannManifoldMonitor\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"Covariance heatmaps + tangent PCA scatter. DATA IN (train cov) + MODEL IN (Fit).\" }\n"
        "}\n",
        false, false, "\n");

    for (const char* sharedMl : { "label-extractor.sbuilder", "train-test-split.sbuilder",
                                    "model-fit.sbuilder", "model-predict.sbuilder",
                                    "confusion-matrix-monitor.sbuilder", "evaluation-monitor.sbuilder",
                                    "classification-report-monitor.sbuilder",
                                    "roc-auc-monitor.sbuilder", "probability-monitor.sbuilder",
                                    "model-inspector.sbuilder" })
    {
        const auto src = machineLearningSvmDir.getChildFile (sharedMl);
        const auto dst = machineLearningRiemannDir.getChildFile (sharedMl);
        if (src.existsAsFile() && ! dst.existsAsFile())
            src.copyFileTo (dst);
    }

    machineLearningFbcspDir.getChildFile ("filter-bank-extractor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"ml.filter_bank_extractor\",\n"
        "  \"displayName\": \"Filter Bank Extractor\",\n"
        "  \"category\": \"06_Machine_Learning/fbcsp\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"FILTER BANK EXTRACTOR\",\n"
        "  \"execution\": \"pipeline\",\n"
        "  \"defaults\": { \"filterType\": \"MlFilterBankExtractor\" },\n"
        "  \"ui\": { \"icon\": \"filter\", \"description\": \"Multi-band EEG filter bank (trials x bands x ch x time). DATA OUT -> Split. Epoching or Tensorizer on DATA IN.\" }\n"
        "}\n",
        false, false, "\n");

    machineLearningFbcspDir.getChildFile ("fbcsp-classifier.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"ml.fbcsp_classifier\",\n"
        "  \"displayName\": \"FBCSP Classifier\",\n"
        "  \"category\": \"06_Machine_Learning/fbcsp\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"FBCSP CLASSIFIER\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"FbcspClassifier\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"Filter-bank CSP + MIBIF/ANOVA/Lasso feature selection + SVM/LDA/XGBoost. MODEL OUT -> Model Fit.\" }\n"
        "}\n",
        false, false, "\n");

    machineLearningFbcspDir.getChildFile ("fbcsp-selection-viewer.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"ml.fbcsp_selection_viewer\",\n"
        "  \"displayName\": \"FBCSP Selection Viewer\",\n"
        "  \"category\": \"06_Machine_Learning/fbcsp\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"FBCSP SELECTION VIEWER\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"FbcspSelectionViewer\" },\n"
        "  \"ui\": { \"icon\": \"viewer\", \"description\": \"Band importance bars + CSP spatial patterns for top band. MODEL IN from trained Model Fit.\" }\n"
        "}\n",
        false, false, "\n");

    for (const char* sharedFbcsp : { "label-extractor.sbuilder", "train-test-split.sbuilder",
                                      "model-fit.sbuilder", "model-predict.sbuilder",
                                      "confusion-matrix-monitor.sbuilder", "evaluation-monitor.sbuilder",
                                      "classification-report-monitor.sbuilder",
                                      "roc-auc-monitor.sbuilder", "probability-monitor.sbuilder",
                                      "model-inspector.sbuilder", "epochs-vectorizer.sbuilder" })
    {
        const auto src = machineLearningSvmDir.getChildFile (sharedFbcsp);
        if (! src.existsAsFile())
            continue;
        const auto dstR = machineLearningFbcspDir.getChildFile (sharedFbcsp);
        if (! dstR.existsAsFile())
            src.copyFileTo (dstR);
    }

    machineLearningXdawnDir.getChildFile ("xdawn-spatial-filter.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"ml.xdawn_spatial_filter\",\n"
        "  \"displayName\": \"xDAWN Spatial Filter\",\n"
        "  \"category\": \"06_Machine_Learning/xdawn\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"XDAWN SPATIAL FILTER\",\n"
        "  \"execution\": \"pipeline\",\n"
        "  \"defaults\": { \"filterType\": \"XdawnSpatialFilter\" },\n"
        "  \"ui\": { \"icon\": \"filter\", \"description\": \"P300 SSNR spatial filter. Epoching + TARGET IN. MODEL OUT (weights) + DATA OUT (enhanced epochs).\" }\n"
        "}\n",
        false, false, "\n");

    machineLearningXdawnDir.getChildFile ("xdawn-classifier.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"ml.xdawn_classifier\",\n"
        "  \"displayName\": \"xDAWN Classifier\",\n"
        "  \"category\": \"06_Machine_Learning/xdawn\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"XDAWN CLASSIFIER\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"XdawnClassifier\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"BLDA or linear SVM after vectorized xDAWN features. MODEL OUT -> Model Fit.\" }\n"
        "}\n",
        false, false, "\n");

    machineLearningXdawnDir.getChildFile ("xdawn-erp-viewer.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"ml.xdawn_erp_viewer\",\n"
        "  \"displayName\": \"ERP / xDAWN Enhancer Viewer\",\n"
        "  \"category\": \"06_Machine_Learning/xdawn\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"XDAWN ERP VIEWER\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"XdawnErpViewer\" },\n"
        "  \"ui\": { \"icon\": \"viewer\", \"description\": \"Target vs non-target ERP (-100..600 ms). MODEL + DATA IN from xDAWN Spatial Filter.\" }\n"
        "}\n",
        false, false, "\n");

    for (const char* sharedXdawn : { "label-extractor.sbuilder", "train-test-split.sbuilder",
                                      "epochs-vectorizer.sbuilder", "model-fit.sbuilder", "model-predict.sbuilder",
                                      "evaluation-monitor.sbuilder", "probability-monitor.sbuilder",
                                      "classification-report-monitor.sbuilder" })
    {
        const auto src = machineLearningSvmDir.getChildFile (sharedXdawn);
        if (! src.existsAsFile())
            continue;
        const auto dst = machineLearningXdawnDir.getChildFile (sharedXdawn);
        if (! dst.existsAsFile())
            src.copyFileTo (dst);
    }

    deepLearningEegnetDir.getChildFile ("epochs-tensorizer.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.epochs_tensorizer\",\n"
        "  \"displayName\": \"Epochs Tensorizer\",\n"
        "  \"category\": \"08_Deep_Learning/eegnet\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"EPOCHS TENSORIZER\",\n"
        "  \"execution\": \"pipeline\",\n"
        "  \"defaults\": { \"filterType\": \"DlEpochsTensorizer\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"3D tensor (trials x channels x time) for EEGNet. Wire Epoching via epochs.fif bind, not green IN.\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningEegnetDir.getChildFile ("eegnet-architecture.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.eegnet_architecture\",\n"
        "  \"displayName\": \"EEGNet (Architecture)\",\n"
        "  \"category\": \"08_Deep_Learning/eegnet\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"EEGNET\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"DlEegNetArchitecture\", \"dlF1\": 8, \"dlDepthMultiplier\": 2, \"dlDropout\": 0.5 },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"Hyperparameters only. MODEL OUT (yellow) -> Neural Net Fit. No EEG IN.\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningEegnetDir.getChildFile ("neural-net-fit.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.neural_net_fit\",\n"
        "  \"displayName\": \"Neural Net Fit\",\n"
        "  \"category\": \"08_Deep_Learning/eegnet\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"NEURAL NET FIT\",\n"
        "  \"execution\": \"pipeline\",\n"
        "  \"defaults\": { \"filterType\": \"DlNeuralNetFit\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"PyTorch training loop. MODEL + DATA + TGT IN. HISTORY OUT for Loss monitor.\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningEegnetDir.getChildFile ("neural-net-predict.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.neural_net_predict\",\n"
        "  \"displayName\": \"Neural Net Predict\",\n"
        "  \"category\": \"08_Deep_Learning/eegnet\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"NEURAL NET PREDICT\",\n"
        "  \"execution\": \"pipeline\",\n"
        "  \"defaults\": { \"filterType\": \"DlNeuralNetPredict\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"Inference on X_test. PRED OUT (magenta).\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningEegnetDir.getChildFile ("loss-accuracy-monitor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.training_history\",\n"
        "  \"displayName\": \"Training History\",\n"
        "  \"category\": \"08_Deep_Learning/eegnet\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"TRAINING HISTORY\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"MlTrainingHistoryMonitor\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"Training curves (loss/accuracy). N/A for instant models (SVM, Riemann). HISTORY IN from Neural Net Fit.\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningEegnetDir.getChildFile ("dl-eval-monitor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.evaluation_monitor\",\n"
        "  \"displayName\": \"Evaluation Monitor\",\n"
        "  \"category\": \"08_Deep_Learning/eegnet\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"EVALUATION MONITOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"MlEvaluationMonitor\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"Universal evaluation: confusion matrix + Accuracy / F1 / Kappa. PRED + TRUTH.\" }\n"
        "}\n",
        false, false, "\n");
    deepLearningEegnetDir.getChildFile ("training-history.sbuilder").replaceWithText (
        deepLearningEegnetDir.getChildFile ("loss-accuracy-monitor.sbuilder").loadFileAsString(),
        false, false, "\n");

    deepLearningEegnetDir.getChildFile ("topo-monitor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.topo_monitor\",\n"
        "  \"displayName\": \"Topo Monitor\",\n"
        "  \"category\": \"08_Deep_Learning/eegnet\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"TOPO MONITOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"TopoMonitor\", \"order\": 1 },\n"
        "  \"ui\": { \"icon\": \"viewer\", \"description\": \"Topomap: MODEL IN (yellow) = EEGNet spatial weights; DATA IN (cyan) = signal mean. One cable at a time.\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningEegnetDir.getChildFile ("psd-monitor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.psd_monitor\",\n"
        "  \"displayName\": \"PSD Monitor\",\n"
        "  \"category\": \"08_Deep_Learning/eegnet\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"PSD MONITOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"PsdMonitor\", \"order\": 1, \"freqHigh\": 50, \"harmonics\": 1024, \"solo\": true },\n"
        "  \"ui\": { \"icon\": \"viewer\", \"description\": \"PSD curve: MODEL IN (yellow) = EEGNet temporal filter FFT; DATA IN (cyan) = Welch on EEG. One cable at a time.\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningDeepConvNetDir.getChildFile ("deepconvnet-architecture.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.deepconvnet_architecture\",\n"
        "  \"displayName\": \"DeepConvNet (Architecture)\",\n"
        "  \"category\": \"08_Deep_Learning/deepconvnet\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"DEEPCONVNET\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"DlDeepConvNetArchitecture\", \"dcnTemporalKernel\": 10, \"dcnFirstFilters\": 25, \"dcnDeepBlocks\": 3, \"dcnDropout\": 0.5 },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"Deep CNN (Schirrmeister 2017). Temporal+Spatial block + N deep blocks. MODEL OUT (yellow) -> Neural Net Fit.\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningDeepConvNetDir.getChildFile ("neural-net-fit.sbuilder").replaceWithText (
        deepLearningEegnetDir.getChildFile ("neural-net-fit.sbuilder").loadFileAsString(),
        false, false, "\n");
    deepLearningDeepConvNetDir.getChildFile ("neural-net-predict.sbuilder").replaceWithText (
        deepLearningEegnetDir.getChildFile ("neural-net-predict.sbuilder").loadFileAsString(),
        false, false, "\n");
    deepLearningDeepConvNetDir.getChildFile ("training-history.sbuilder").replaceWithText (
        deepLearningEegnetDir.getChildFile ("training-history.sbuilder").loadFileAsString(),
        false, false, "\n");
    deepLearningDeepConvNetDir.getChildFile ("evaluation-monitor.sbuilder").replaceWithText (
        deepLearningEegnetDir.getChildFile ("dl-eval-monitor.sbuilder").loadFileAsString(),
        false, false, "\n");
    deepLearningDeepConvNetDir.getChildFile ("model-inspector.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.deepconvnet_model_inspector\",\n"
        "  \"displayName\": \"Universal Model Inspector\",\n"
        "  \"category\": \"08_Deep_Learning/deepconvnet\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"UNIVERSAL MODEL INSPECTOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"MlModelInspector\" },\n"
        "  \"ui\": { \"icon\": \"viewer\", \"description\": \"Tensor inspector for DeepConvNet. MODEL IN (yellow). Target Depth + Feature Index.\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningShallowConvNetDir.getChildFile ("shallowconvnet-architecture.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.shallowconvnet_architecture\",\n"
        "  \"displayName\": \"ShallowConvNet (Architecture)\",\n"
        "  \"category\": \"08_Deep_Learning/shallowconvnet\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"SHALLOWCONVNET\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"DlShallowConvNetArchitecture\", \"scnTemporalKernel\": 25, \"scnNFilters\": 40, \"scnPoolWindow\": 75, \"scnDropout\": 0.5 },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"Shallow FBCSP-Net (Schirrmeister 2017). square->avgpool->log bandpower. MODEL OUT (yellow) -> Neural Net Fit.\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningShallowConvNetDir.getChildFile ("neural-net-fit.sbuilder").replaceWithText (
        deepLearningEegnetDir.getChildFile ("neural-net-fit.sbuilder").loadFileAsString(),
        false, false, "\n");
    deepLearningShallowConvNetDir.getChildFile ("neural-net-predict.sbuilder").replaceWithText (
        deepLearningEegnetDir.getChildFile ("neural-net-predict.sbuilder").loadFileAsString(),
        false, false, "\n");
    deepLearningShallowConvNetDir.getChildFile ("training-history.sbuilder").replaceWithText (
        deepLearningEegnetDir.getChildFile ("training-history.sbuilder").loadFileAsString(),
        false, false, "\n");
    deepLearningShallowConvNetDir.getChildFile ("evaluation-monitor.sbuilder").replaceWithText (
        deepLearningEegnetDir.getChildFile ("dl-eval-monitor.sbuilder").loadFileAsString(),
        false, false, "\n");
    deepLearningShallowConvNetDir.getChildFile ("model-inspector.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.shallowconvnet_model_inspector\",\n"
        "  \"displayName\": \"Universal Model Inspector\",\n"
        "  \"category\": \"08_Deep_Learning/shallowconvnet\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"UNIVERSAL MODEL INSPECTOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"MlModelInspector\" },\n"
        "  \"ui\": { \"icon\": \"viewer\", \"description\": \"Spatio-frequency inspector for ShallowConvNet. MODEL IN (yellow). Inspect Layer + Filter Index.\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningEegTcNetDir.getChildFile ("eeg-tcnet-architecture.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.eeg_tcnet_architecture\",\n"
        "  \"displayName\": \"EEG-TCNet (Architecture)\",\n"
        "  \"category\": \"08_Deep_Learning/eeg_tcnet\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"EEGTCNET\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"DlEegTcNetArchitecture\", \"tcnF1\": 8, \"tcnKernelSize\": 4, \"tcnNumBlocks\": 2, \"tcnDilationMultIndex\": 0, \"tcnCausal\": true, \"tcnDropout\": 0.3 },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"EEG-TCNet (Ingolfsson 2020). Dilated causal convolutions for exponential receptive field. MODEL OUT (yellow) -> Neural Net Fit.\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningEegTcNetDir.getChildFile ("neural-net-fit.sbuilder").replaceWithText (
        deepLearningEegnetDir.getChildFile ("neural-net-fit.sbuilder").loadFileAsString(),
        false, false, "\n");
    deepLearningEegTcNetDir.getChildFile ("neural-net-predict.sbuilder").replaceWithText (
        deepLearningEegnetDir.getChildFile ("neural-net-predict.sbuilder").loadFileAsString(),
        false, false, "\n");
    deepLearningEegTcNetDir.getChildFile ("training-history.sbuilder").replaceWithText (
        deepLearningEegnetDir.getChildFile ("training-history.sbuilder").loadFileAsString(),
        false, false, "\n");
    deepLearningEegTcNetDir.getChildFile ("evaluation-monitor.sbuilder").replaceWithText (
        deepLearningEegnetDir.getChildFile ("dl-eval-monitor.sbuilder").loadFileAsString(),
        false, false, "\n");
    deepLearningEegTcNetDir.getChildFile ("model-inspector.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.eeg_tcnet_model_inspector\",\n"
        "  \"displayName\": \"Universal Model Inspector\",\n"
        "  \"category\": \"08_Deep_Learning/eeg_tcnet\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"UNIVERSAL MODEL INSPECTOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"MlModelInspector\" },\n"
        "  \"ui\": { \"icon\": \"viewer\", \"description\": \"Receptive field explorer for EEG-TCNet. MODEL IN (yellow). Inspect dilated convolution coverage per block.\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningEegConformerDir.getChildFile ("eeg-conformer-architecture.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.eeg_conformer_architecture\",\n"
        "  \"displayName\": \"EEG-Conformer (Architecture)\",\n"
        "  \"category\": \"08_Deep_Learning/eeg_conformer\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"EEGCONFORMER\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"DlEegConformerArchitecture\", \"cfmTemporalKernel\": 25, \"cfmSpatialFilters\": 40, \"cfmEmbedDim\": 40, \"cfmHeads\": 10, \"cfmLayers\": 6, \"cfmPoolKernel\": 75, \"cfmPoolStride\": 15, \"cfmDropout\": 0.5 },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"EEG-Conformer (Song 2022). CNN tokenizer + Transformer encoder hybrid. MODEL OUT (yellow) -> Neural Net Fit.\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningEegConformerDir.getChildFile ("neural-net-fit.sbuilder").replaceWithText (
        deepLearningEegnetDir.getChildFile ("neural-net-fit.sbuilder").loadFileAsString(), false, false, "\n");
    deepLearningEegConformerDir.getChildFile ("neural-net-predict.sbuilder").replaceWithText (
        deepLearningEegnetDir.getChildFile ("neural-net-predict.sbuilder").loadFileAsString(), false, false, "\n");
    deepLearningEegConformerDir.getChildFile ("training-history.sbuilder").replaceWithText (
        deepLearningEegnetDir.getChildFile ("training-history.sbuilder").loadFileAsString(), false, false, "\n");
    deepLearningEegConformerDir.getChildFile ("evaluation-monitor.sbuilder").replaceWithText (
        deepLearningEegnetDir.getChildFile ("dl-eval-monitor.sbuilder").loadFileAsString(), false, false, "\n");
    deepLearningEegConformerDir.getChildFile ("model-inspector.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.eeg_conformer_model_inspector\",\n"
        "  \"displayName\": \"Universal Model Inspector\",\n"
        "  \"category\": \"08_Deep_Learning/eeg_conformer\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"UNIVERSAL MODEL INSPECTOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"MlModelInspector\" },\n"
        "  \"ui\": { \"icon\": \"viewer\", \"description\": \"Hybrid inspector for EEG-Conformer. MODEL IN (yellow). Toggle CNN Spatial Maps / Transformer Attention Matrix.\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningTSCeptionDir.getChildFile ("tsception-architecture.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.tsception_architecture\",\n"
        "  \"displayName\": \"TSCeption (Architecture)\",\n"
        "  \"category\": \"08_Deep_Learning/tsception\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"TSCEPTION\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"DlTSCeptionArchitecture\", \"tscTemporalFilters\": 15, \"tscAsymKernels\": 4, \"tscGlobalKernels\": 4, \"tscDropout\": 0.5 },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"TSCeption (Ding 2022). Multi-scale temporal + asymmetric spatial CNN for emotion EEG. MODEL OUT (yellow) -> Neural Net Fit.\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningTSCeptionDir.getChildFile ("neural-net-fit.sbuilder").replaceWithText (
        deepLearningEegnetDir.getChildFile ("neural-net-fit.sbuilder").loadFileAsString(), false, false, "\n");
    deepLearningTSCeptionDir.getChildFile ("neural-net-predict.sbuilder").replaceWithText (
        deepLearningEegnetDir.getChildFile ("neural-net-predict.sbuilder").loadFileAsString(), false, false, "\n");
    deepLearningTSCeptionDir.getChildFile ("training-history.sbuilder").replaceWithText (
        deepLearningEegnetDir.getChildFile ("training-history.sbuilder").loadFileAsString(), false, false, "\n");
    deepLearningTSCeptionDir.getChildFile ("evaluation-monitor.sbuilder").replaceWithText (
        deepLearningEegnetDir.getChildFile ("dl-eval-monitor.sbuilder").loadFileAsString(), false, false, "\n");
    deepLearningTSCeptionDir.getChildFile ("model-inspector.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.tsception_model_inspector\",\n"
        "  \"displayName\": \"Universal Model Inspector\",\n"
        "  \"category\": \"08_Deep_Learning/tsception\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"UNIVERSAL MODEL INSPECTOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"MlModelInspector\" },\n"
        "  \"ui\": { \"icon\": \"viewer\", \"description\": \"Asymmetry explorer for TSCeption. MODEL IN (yellow). Toggle Temporal Multi-Scale / Spatial Asymmetry views.\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningEegTransformerDir.getChildFile ("eeg-transformer-architecture.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.eeg_transformer_architecture\",\n"
        "  \"displayName\": \"EEG-Transformer (Architecture)\",\n"
        "  \"category\": \"08_Deep_Learning/eeg_transformer\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"EEG TRANSFORMER\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"DlEegTransformerArchitecture\", \"dlNumHeads\": 8, \"dlNumLayers\": 4, \"dlEmbedDim\": 64 },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"Same layout as EEGNet. Attention Heads, Layers, Embed Dim. MODEL OUT -> Neural Net Fit.\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningGnnDir.getChildFile ("graph-adjacency-builder.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"ml.graph_adjacency_builder\",\n"
        "  \"displayName\": \"Graph Adjacency Builder\",\n"
        "  \"category\": \"08_Deep_Learning/gnn\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"GRAPH ADJACENCY BUILDER\",\n"
        "  \"execution\": \"pipeline\",\n"
        "  \"defaults\": { \"filterType\": \"MlGraphAdjacencyBuilder\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"Electrode graph (physical distance, correlation, or learnable). GRAPH OUT (orange) -> Fit + Brain XAI.\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningGnnDir.getChildFile ("gnn-architecture.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.gnn_architecture\",\n"
        "  \"displayName\": \"GNN Architecture\",\n"
        "  \"category\": \"08_Deep_Learning/gnn\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"GNN ARCHITECTURE\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"DlGnnArchitecture\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"GCN / GAT / ChebConv + depth + pooling. MODEL OUT -> Neural Net Fit.\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningGnnDir.getChildFile ("graph-structure-viewer.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"gnn.graph_structure_viewer\",\n"
        "  \"displayName\": \"Graph Structure Viewer\",\n"
        "  \"category\": \"08_Deep_Learning/gnn\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"GRAPH STRUCTURE VIEWER\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"GraphStructureViewer\" },\n"
        "  \"ui\": { \"icon\": \"viewer\", \"description\": \"Adjacency inspector before training. GRAPH IN (orange). Layout, edge threshold, labels.\" }\n"
        "}\n",
        false, false, "\n");

    for (const char* sharedDl : { "epochs-tensorizer.sbuilder", "label-extractor.sbuilder", "train-test-split.sbuilder",
                                    "neural-net-fit.sbuilder", "neural-net-predict.sbuilder",
                                    "training-history.sbuilder", "evaluation-monitor.sbuilder",
                                    "probability-monitor.sbuilder", "model-inspector.sbuilder" })
    {
        const auto src = deepLearningEegnetDir.getChildFile (sharedDl);
        const auto dst = deepLearningGnnDir.getChildFile (sharedDl);
        if (src.existsAsFile() && ! dst.existsAsFile())
            src.copyFileTo (dst);
    }

    deepLearningRiemannAeDir.getChildFile ("autoencoder-architecture.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.autoencoder_architecture\",\n"
        "  \"displayName\": \"Autoencoder Architecture\",\n"
        "  \"category\": \"08_Deep_Learning/riemann_ae\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"AUTOENCODER ARCHITECTURE\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"DlAutoencoderArchitecture\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"Riemannian geometry — unsupervised bottleneck (CNN/LSTM/Transformer). MODEL OUT -> Neural Net Fit (MSE, no labels).\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningRiemannAeDir.getChildFile ("signal-reconstruction-monitor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.signal_reconstruction_monitor\",\n"
        "  \"displayName\": \"Signal Reconstruction Monitor\",\n"
        "  \"category\": \"08_Deep_Learning/riemann_ae\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"SIGNAL RECONSTRUCTION MONITOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"SignalReconstructionMonitor\" },\n"
        "  \"ui\": { \"icon\": \"viewer\", \"description\": \"PRED + TARGET from Predict. Overlay / residual per channel.\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningRiemannAeDir.getChildFile ("latent-space-explorer.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.latent_space_explorer\",\n"
        "  \"displayName\": \"Latent Space Explorer\",\n"
        "  \"category\": \"08_Deep_Learning/riemann_ae\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"LATENT SPACE EXPLORER\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"LatentSpaceExplorer\" },\n"
        "  \"ui\": { \"icon\": \"viewer\", \"description\": \"MODEL + DATA (+ optional LABELS for coloring). PCA / UMAP / t-SNE on latent vectors.\" }\n"
        "}\n",
        false, false, "\n");

    for (const char* sharedAe : { "epochs-tensorizer.sbuilder", "label-extractor.sbuilder",
                                   "neural-net-fit.sbuilder", "neural-net-predict.sbuilder",
                                   "training-history.sbuilder" })
    {
        const auto src = deepLearningEegnetDir.getChildFile (sharedAe);
        const auto dst = deepLearningRiemannAeDir.getChildFile (sharedAe);
        if (src.existsAsFile() && ! dst.existsAsFile())
            src.copyFileTo (dst);
    }

    deepLearningSnnDir.getChildFile ("spike-encoder.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.spike_encoder\",\n"
        "  \"displayName\": \"Spike Encoder\",\n"
        "  \"category\": \"08_Deep_Learning/snn\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"SPIKE ENCODER\",\n"
        "  \"execution\": \"pipeline\",\n"
        "  \"defaults\": { \"filterType\": \"DlSpikeEncoder\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"EEG tensor -> binary spike train. DATA IN, SPIKES OUT (green).\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningSnnDir.getChildFile ("snn-architecture.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.snn_architecture\",\n"
        "  \"displayName\": \"SNN Architecture\",\n"
        "  \"category\": \"08_Deep_Learning/snn\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"SNN ARCHITECTURE\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"DlSnnArchitecture\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"LIF / Izhikevich neuromorphic classifier. MODEL OUT -> Fit (SPIKES IN + labels).\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningSnnDir.getChildFile ("snn-raster-monitor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.snn_raster_monitor\",\n"
        "  \"displayName\": \"Raster Plot & Membrane Viewer\",\n"
        "  \"category\": \"08_Deep_Learning/snn\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"SNN RASTER MONITOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"SnnRasterMonitor\" },\n"
        "  \"ui\": { \"icon\": \"viewer\", \"description\": \"MODEL + SPIKES IN. Raster dots or membrane potential trace.\" }\n"
        "}\n",
        false, false, "\n");

    for (const char* sharedSnn : { "epochs-tensorizer.sbuilder", "label-extractor.sbuilder",
                                     "train-test-split.sbuilder", "neural-net-fit.sbuilder",
                                     "neural-net-predict.sbuilder", "training-history.sbuilder" })
    {
        const auto src = deepLearningEegnetDir.getChildFile (sharedSnn);
        const auto dst = deepLearningSnnDir.getChildFile (sharedSnn);
        if (src.existsAsFile() && ! dst.existsAsFile())
            src.copyFileTo (dst);
    }

    deepLearningDomainAdaptDir.getChildFile ("domain-splitter.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.domain_splitter\",\n"
        "  \"displayName\": \"Domain Splitter\",\n"
        "  \"category\": \"08_Deep_Learning/domain_adapt\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"DOMAIN SPLITTER\",\n"
        "  \"execution\": \"pipeline\",\n"
        "  \"defaults\": { \"filterType\": \"DlDomainSplitter\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"Source vs target domains. SOURCE/TARGET DATA outs (pseudo-subject split).\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningDomainAdaptDir.getChildFile ("transfer-learning-architecture.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.transfer_learning_architecture\",\n"
        "  \"displayName\": \"Transfer Learning Architecture\",\n"
        "  \"category\": \"08_Deep_Learning/domain_adapt\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"TRANSFER LEARNING ARCHITECTURE\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"DlTransferLearningArchitecture\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"DANN / CORAL / Riemannian Procrustes + EEGNet/Shallow/Transformer backbone.\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningDomainAdaptDir.getChildFile ("domain-alignment-monitor.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.domain_alignment_monitor\",\n"
        "  \"displayName\": \"Domain Alignment Monitor\",\n"
        "  \"category\": \"08_Deep_Learning/domain_adapt\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"DOMAIN ALIGNMENT MONITOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"DlDomainAlignmentMonitor\" },\n"
        "  \"ui\": { \"icon\": \"viewer\", \"description\": \"MODEL + SOURCE + TARGET DATA. PCA/UMAP/t-SNE — overlap = aligned brains.\" }\n"
        "}\n",
        false, false, "\n");

    for (const char* sharedDa : { "epochs-tensorizer.sbuilder", "label-extractor.sbuilder",
                                   "neural-net-fit.sbuilder", "training-history.sbuilder" })
    {
        const auto src = deepLearningEegnetDir.getChildFile (sharedDa);
        const auto dst = deepLearningDomainAdaptDir.getChildFile (sharedDa);
        if (src.existsAsFile() && ! dst.existsAsFile())
            src.copyFileTo (dst);
    }

    deepLearningGenerativeDir.getChildFile ("generative-architecture.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.generative_architecture\",\n"
        "  \"displayName\": \"Generative Architecture (GAN / Diffusion)\",\n"
        "  \"category\": \"08_Deep_Learning/generative\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"GENERATIVE ARCHITECTURE\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"DlGenerativeArchitecture\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"WGAN-GP or DDPM. CNN/LSTM generator, latent dim, conditioning. MODEL OUT -> Adversarial Fit.\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningGenerativeDir.getChildFile ("adversarial-fit.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.adversarial_fit\",\n"
        "  \"displayName\": \"Adversarial Fit\",\n"
        "  \"category\": \"08_Deep_Learning/generative\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"ADVERSARIAL FIT\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"DlAdversarialFit\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"Train generator vs discriminator. DATA + generator MODEL IN -> trained MODEL OUT.\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningGenerativeDir.getChildFile ("synthetic-injector.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.synthetic_injector\",\n"
        "  \"displayName\": \"Synthetic Data Injector\",\n"
        "  \"category\": \"08_Deep_Learning/generative\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"SYNTHETIC DATA INJECTOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"DlSyntheticInjector\" },\n"
        "  \"ui\": { \"icon\": \"classifier\", \"description\": \"Generate trials; AUGMENTED + SYNTHETIC DATA outs for classifier / inspector.\" }\n"
        "}\n",
        false, false, "\n");

    deepLearningGenerativeDir.getChildFile ("synthetic-inspector.sbuilder").replaceWithText (
        "{\n"
        "  \"format\": \"signal-studio.builder-tool\",\n"
        "  \"version\": 2,\n"
        "  \"id\": \"dl.synthetic_inspector\",\n"
        "  \"displayName\": \"Synthetic EEG Inspector\",\n"
        "  \"category\": \"08_Deep_Learning/generative\",\n"
        "  \"kind\": \"builtin\",\n"
        "  \"builtinId\": \"SYNTHETIC EEG INSPECTOR\",\n"
        "  \"execution\": \"manual\",\n"
        "  \"defaults\": { \"filterType\": \"DlSyntheticEegInspector\" },\n"
        "  \"ui\": { \"icon\": \"viewer\", \"description\": \"REAL + SYNTHETIC DATA. Time/PSD/UMAP views and Frechet Inception Distance.\" }\n"
        "}\n",
        false, false, "\n");

    for (const char* sharedGen : { "epochs-tensorizer.sbuilder", "label-extractor.sbuilder", "training-history.sbuilder" })
    {
        const auto src = deepLearningEegnetDir.getChildFile (sharedGen);
        const auto dst = deepLearningGenerativeDir.getChildFile (sharedGen);
        if (src.existsAsFile() && ! dst.existsAsFile())
            src.copyFileTo (dst);
    }

    const auto readme = root.getChildFile ("README.txt");
    if (! readme.existsAsFile())
    {
        readme.replaceWithText (
            "Signal Studio - BUILDER tool library (numbered layout)\n"
            "01_Data_&_Events - markers, merge runs\n"
            "02_Preprocessing - temporal/spatial filters, artifacts (ICA, resample)\n"
            "03_Epoching_&_Rejection - epochs, baseline, autoreject\n"
            "04_Analysis_Features - ERP, spectral, source, connectivity\n"
            "05_Statistics - cluster permutation, t-tests\n"
            "06_Machine_Learning/svm - SVM workflow (bandpower, labels, split, scaler, fit, predict)\n"
            "06_Machine_Learning/fbcsp - Filter Bank CSP (motor imagery bands, MIBIF selection, fast sklearn fit)\n"
            "06_Machine_Learning/xdawn - xDAWN P300/ERP (spatial SSNR filter, BLDA, ERP viewer)\n"
            "06_Machine_Learning/riemann - Riemannian geometry classifiers (covariance, MDM/tangent)\n"
            "08_Deep_Learning/eegnet - EEGNet workflow (tensorizer, labels, split, fit, predict, loss/eval/topo/psd monitors)\n"
            "08_Deep_Learning/eeg_transformer - EEG-Transformer architecture card only (reuse eegnet DL tools)\n"
            "08_Deep_Learning/riemann_ae - Riemannian Autoencoder (unsupervised MSE, reconstruction + latent viewers)\n"
            "08_Deep_Learning/snn - Spiking Neural Network (spike encoder, surrogate gradient, raster viewer)\n"
            "08_Deep_Learning/domain_adapt - Domain Adaptation (splitter, DANN/CORAL/Procrustes, alignment monitor)\n"
            "08_Deep_Learning/generative - Synthetic EEG (WGAN-GP/DDPM, adversarial fit, inject, Turing inspector)\n"
            "06_Export - CSV/EDF export\n"
            "07_Viewers - realtime, QC, 2D/3D result monitors\n");
    }
}

bool BuilderToolLibrary::isBuilderToolFile (const juce::File& file)
{
    return file.existsAsFile() && file.hasFileExtension (kToolExtension);
}

void BuilderToolLibrary::setRootDirectory (const juce::File& root)
{
    rootDirectory_ = root;
    refresh();
}

void BuilderToolLibrary::refresh()
{
    tools_.clear();
    categoryFolderPaths_.clear();
    ensureDefaultLibraryOnDisk();
    if (! rootDirectory_.isDirectory())
        rootDirectory_ = getDefaultRootDirectory();
    if (rootDirectory_.isDirectory())
    {
        collectCategoryFoldersFromDisk (rootDirectory_, {});
        std::sort (categoryFolderPaths_.begin(), categoryFolderPaths_.end(),
                   [] (const juce::String& a, const juce::String& b)
                   {
                       return a.compareIgnoreCase (b) < 0;
                   });
        scanDirectory (rootDirectory_, {});
    }
}

void BuilderToolLibrary::collectCategoryFoldersFromDisk (const juce::File& dir, const juce::String& prefix)
{
    for (const auto& entry : juce::RangedDirectoryIterator (dir, false, "*", juce::File::findDirectories))
    {
        if (entry.isHidden() || entry.getFile().getFileName().startsWithChar ('.'))
            continue;

        juce::String path = prefix;
        if (path.isNotEmpty())
            path << "/";
        path << entry.getFile().getFileName();

        categoryFolderPaths_.push_back (path);
        collectCategoryFoldersFromDisk (entry.getFile(), path);
    }
}

void BuilderToolLibrary::scanDirectory (const juce::File& dir, const juce::String& categoryPrefix)
{
    for (const auto& entry : juce::RangedDirectoryIterator (dir, false, "*",
                                                            juce::File::findFilesAndDirectories))
    {
        const auto f = entry.getFile();
        if (entry.isHidden() || f.getFileName().startsWithChar ('.'))
            continue;

        if (entry.isDirectory())
        {
            juce::String subCat = categoryPrefix;
            if (subCat.isNotEmpty())
                subCat << "/";
            subCat << f.getFileName();
            scanDirectory (f, subCat);
            continue;
        }

        if (! isBuilderToolFile (f))
            continue;

        ToolFile tool;
        tool.file = f;
        tool.category = categoryPrefix;
        tool.isBlueprint = categoryPrefix.equalsIgnoreCase ("Blueprints")
                        || categoryPrefix.startsWithIgnoreCase ("Blueprints/");
        populateToolMetadataFromSbuilder (tool);
        tools_.push_back (std::move (tool));
    }

    std::sort (tools_.begin(), tools_.end(),
               [] (const ToolFile& a, const ToolFile& b)
               {
                   const int c = a.category.compareIgnoreCase (b.category);
                   if (c != 0)
                       return c < 0;
                   return a.displayName.compareIgnoreCase (b.displayName) < 0;
               });
}

std::vector<int> BuilderToolLibrary::getFilteredToolIndices (int filterIndex,
                                                             const juce::String& searchQuery) const
{
    std::vector<int> out;
    out.reserve (tools_.size());
    const juce::String q = searchQuery.trim();

    for (int i = 0; i < (int) tools_.size(); ++i)
    {
        const auto& t = tools_[(size_t) i];
        if (filterIndex == 1 && ! t.isBlueprint)
            continue;
        if (! toolMatchesSearchQuery (t, q))
            continue;
        out.push_back (i);
    }
    return out;
}

juce::File BuilderToolLibrary::fileForCategoryPath (const juce::String& categoryPath) const
{
    if (categoryPath.isEmpty())
        return rootDirectory_;
#if JUCE_WINDOWS
    return rootDirectory_.getChildFile (categoryPath.replaceCharacter ('/', '\\'));
#else
    return rootDirectory_.getChildFile (categoryPath);
#endif
}

juce::String BuilderToolLibrary::sanitizeFolderSegment (juce::String name)
{
    name = name.trim();
    if (name.isEmpty())
        return {};
    name = name.replaceCharacter ('/', '-').replaceCharacter ('\\', '-');
    while (name.contains ("  "))
        name = name.replace ("  ", " ");
    return name;
}

bool BuilderToolLibrary::createCategoryFolder (const juce::String& parentCategoryPath,
                                               const juce::String& folderName,
                                               juce::String& errorOut)
{
    const auto segment = sanitizeFolderSegment (folderName);
    if (segment.isEmpty())
    {
        errorOut = "Folder name is empty.";
        return false;
    }
    const auto parent = fileForCategoryPath (parentCategoryPath);
    if (! parent.isDirectory())
    {
        errorOut = "Parent folder not found.";
        return false;
    }
    const auto dest = parent.getChildFile (segment);
    if (dest.exists())
    {
        errorOut = "A folder with that name already exists.";
        return false;
    }
    if (! dest.createDirectory())
    {
        errorOut = "Could not create folder.";
        return false;
    }
    return true;
}

bool BuilderToolLibrary::renameCategoryFolder (const juce::String& categoryPath,
                                               const juce::String& newFolderName,
                                               juce::String& errorOut)
{
    if (categoryPath.isEmpty())
    {
        errorOut = "Cannot rename the library root.";
        return false;
    }
    const auto segment = sanitizeFolderSegment (newFolderName);
    if (segment.isEmpty())
    {
        errorOut = "Folder name is empty.";
        return false;
    }
    const auto source = fileForCategoryPath (categoryPath);
    if (! source.isDirectory())
    {
        errorOut = "Folder not found.";
        return false;
    }
    const auto dest = source.getParentDirectory().getChildFile (segment);
    if (dest == source)
        return true;
    if (dest.exists())
    {
        errorOut = "A folder with that name already exists.";
        return false;
    }
    if (! source.moveFileTo (dest))
    {
        errorOut = "Could not rename folder.";
        return false;
    }
    return true;
}

bool BuilderToolLibrary::moveCategoryFolder (const juce::String& categoryPath,
                                           const juce::String& destParentCategoryPath,
                                           juce::String& errorOut)
{
    if (categoryPath.isEmpty())
    {
        errorOut = "Cannot move the library root.";
        return false;
    }
    const auto source = fileForCategoryPath (categoryPath);
    if (! source.isDirectory())
    {
        errorOut = "Folder not found.";
        return false;
    }
    const auto destParent = fileForCategoryPath (destParentCategoryPath);
    if (! destParent.isDirectory())
    {
        errorOut = "Destination folder not found.";
        return false;
    }
    const juce::String destParentNorm = destParentCategoryPath.trim();
    if (destParentNorm == categoryPath || destParentNorm.startsWith (categoryPath + "/"))
    {
        errorOut = "Cannot move a folder into itself.";
        return false;
    }
    const auto dest = destParent.getChildFile (source.getFileName());
    if (dest == source)
        return true;
    if (dest.exists())
    {
        errorOut = "Destination folder already exists.";
        return false;
    }
    if (! source.moveFileTo (dest))
    {
        errorOut = "Could not move folder.";
        return false;
    }
    return true;
}

bool BuilderToolLibrary::deleteCategoryFolder (const juce::String& categoryPath,
                                               const bool recursive,
                                               juce::String& errorOut)
{
    if (categoryPath.isEmpty())
    {
        errorOut = "Cannot delete the library root.";
        return false;
    }
    const auto dir = fileForCategoryPath (categoryPath);
    if (! dir.isDirectory())
    {
        errorOut = "Folder not found.";
        return false;
    }
    if (recursive)
    {
        if (! dir.deleteRecursively())
        {
            errorOut = "Could not delete folder.";
            return false;
        }
        return true;
    }

    juce::Array<juce::File> children;
    dir.findChildFiles (children, juce::File::findFilesAndDirectories, false);
    for (const auto& child : children)
    {
        if (child.isDirectory())
        {
            errorOut = "Folder is not empty. Delete recursively or remove contents first.";
            return false;
        }
        if (BuilderToolLibrary::isBuilderToolFile (child))
        {
            errorOut = "Folder contains card files. Delete recursively or move files first.";
            return false;
        }
    }
    if (! dir.deleteFile())
    {
        errorOut = "Could not delete folder.";
        return false;
    }
    return true;
}

bool BuilderToolLibrary::moveToolFile (const juce::File& sourceFile,
                                       const juce::String& destCategoryPath,
                                       juce::String& errorOut)
{
    if (! isBuilderToolFile (sourceFile))
    {
        errorOut = "Not a .sbuilder card file.";
        return false;
    }
    const auto destDir = fileForCategoryPath (destCategoryPath);
    if (! destDir.isDirectory())
    {
        errorOut = "Destination folder not found.";
        return false;
    }
    const auto dest = destDir.getChildFile (sourceFile.getFileName());
    if (dest == sourceFile)
        return true;
    if (dest.existsAsFile())
    {
        errorOut = "A card with that file name already exists in the destination folder.";
        return false;
    }
    if (! sourceFile.moveFileTo (dest))
    {
        errorOut = "Could not move card file.";
        return false;
    }
    return true;
}

bool BuilderToolLibrary::deleteToolFile (const juce::File& file, juce::String& errorOut)
{
    if (! isBuilderToolFile (file))
    {
        errorOut = "Not a .sbuilder card file.";
        return false;
    }
    if (! file.deleteFile())
    {
        errorOut = "Could not delete card file.";
        return false;
    }
    return true;
}

bool BuilderToolLibrary::importToolFile (const juce::File& sourceFile,
                                         const juce::String& destCategoryPath,
                                         juce::String& errorOut)
{
    if (! isBuilderToolFile (sourceFile))
    {
        errorOut = "Only .sbuilder files can be imported.";
        return false;
    }
    const auto destDir = fileForCategoryPath (destCategoryPath);
    if (! destDir.isDirectory())
    {
        errorOut = "Destination folder not found.";
        return false;
    }
    const auto dest = destDir.getChildFile (sourceFile.getFileName());
    if (dest.existsAsFile())
    {
        errorOut = "A card with that file name already exists in the destination folder.";
        return false;
    }
    if (! sourceFile.copyFileTo (dest))
    {
        errorOut = "Could not import card file.";
        return false;
    }
    return true;
}

bool BuilderToolLibrary::renameToolDisplayName (const juce::File& file,
                                                const juce::String& newDisplayName,
                                                juce::String& errorOut)
{
    if (! isBuilderToolFile (file))
    {
        errorOut = "Not a .sbuilder card file.";
        return false;
    }
    const auto trimmed = newDisplayName.trim();
    if (trimmed.isEmpty())
    {
        errorOut = "Display name is empty.";
        return false;
    }

    juce::var parsed;
    if (! juce::JSON::parse (file.loadFileAsString(), parsed).wasOk() || ! parsed.isObject())
    {
        errorOut = "Invalid .sbuilder JSON.";
        return false;
    }

    if (auto* obj = parsed.getDynamicObject())
        obj->setProperty ("displayName", trimmed);

    if (! file.replaceWithText (juce::JSON::toString (parsed, true)))
    {
        errorOut = "Could not save card file.";
        return false;
    }
    return true;
}

void BuilderToolLibrary::revealInFinder (const juce::File& file) const
{
    if (file.exists())
        file.revealToUser();
}
