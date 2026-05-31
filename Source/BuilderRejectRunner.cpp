#include "BuilderRejectRunner.h"
#include "BuilderGraphReject.h"
#include "CardRunner.h"
#include "CardRegistry.h"
#include "SignalStudioPython.h"
#include "Utf8Literal.h"
#include <atomic>
#include <limits>

namespace BuilderRejectRunner
{
namespace
{
juce::File resolveScriptInTree (const char* fileName)
{
#if JUCE_MAC || JUCE_IOS
    const auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    const juce::File bundleScripts = exe.getParentDirectory().getParentDirectory().getChildFile ("Resources/scripts");
    const juce::File bundleScript = bundleScripts.getChildFile (fileName);
    if (bundleScript.existsAsFile() && exe.getFullPathName().containsIgnoreCase (".app/"))
        return bundleScript;
#endif

    const juce::File cwdScript = juce::File::getCurrentWorkingDirectory().getChildFile ("scripts").getChildFile (fileName);
    if (cwdScript.existsAsFile())
        return cwdScript;

#if JUCE_MAC || JUCE_IOS
    if (bundleScript.existsAsFile())
        return bundleScript;
#endif

    return {};
}

juce::var ensureAutoRejectParamsShape (juce::var params)
{
    if (auto* dyn = params.getDynamicObject())
    {
        auto consensusVar = dyn->getProperty ("consensus");
        if (! consensusVar.isArray())
        {
            juce::Array<juce::var> arr;
            arr.add (consensusVar.isVoid() ? juce::var (0.5) : consensusVar);
            dyn->setProperty ("consensus", arr);
        }

        auto nInterpVar = dyn->getProperty ("nInterpolate");
        if (! nInterpVar.isVoid() && ! nInterpVar.isArray())
        {
            juce::Array<juce::var> arr;
            arr.add (nInterpVar);
            dyn->setProperty ("nInterpolate", arr);
        }
    }
    return params;
}

juce::var parseResultJson (const juce::File& path, juce::String& err)
{
    if (! path.existsAsFile())
    {
        err = "Missing result.json";
        return {};
    }
    const auto parsed = juce::JSON::parse (path.loadFileAsString());
    if (parsed.isVoid())
    {
        err = "Invalid result.json";
        return {};
    }
    return parsed;
}

RunResult fillRejectRunResult (const juce::File& workDir, const ScriptKind kind, const juce::var& result, const juce::String& pyLog, const juce::String& parseErr = {})
{
    RunResult out;
    if (result.isVoid())
    {
        out.error = parseErr.isNotEmpty() ? parseErr : "Missing result.json";
        if (pyLog.isNotEmpty())
            out.error += "\n" + pyLog;
        return out;
    }

    if (! (bool) result.getProperty ("ok", false))
    {
        out.error = result.getProperty ("error", "Python reject failed").toString();
        if (pyLog.isNotEmpty())
            out.error += "\n" + pyLog;
        return out;
    }

    out.ok = true;
    out.message = result.getProperty ("message", result.getProperty ("summary", juce::var())).toString();
    out.epochsBefore = (int) result.getProperty ("n_epochs_before", result.getProperty ("n_epochs", -1));
    out.epochsAfter = (int) result.getProperty ("n_epochs_after", result.getProperty ("n_epochs", -1));
    if (kind == ScriptKind::resample)
    {
        out.epochsBefore = (int) result.getProperty ("n_samples_before", -1);
        out.epochsAfter = (int) result.getProperty ("n_samples_after", -1);
    }
    if (kind == ScriptKind::dropChannels || kind == ScriptKind::manualInterpolation
        || kind == ScriptKind::basicStatsTtest)
    {
        out.epochsBefore = (int) result.getProperty ("n_channels_before", -1);
        out.epochsAfter = (int) result.getProperty ("n_channels_after", -1);
    }
    if (kind == ScriptKind::forwardModel)
    {
        out.epochsBefore = (int) result.getProperty ("n_channels_before", -1);
        out.epochsAfter = (int) result.getProperty ("n_sources", result.getProperty ("n_channels_after", -1));
    }
    if (out.epochsBefore < 0 && kind == ScriptKind::epoching)
        out.epochsAfter = (int) result.getProperty ("n_epochs", -1);
    return out;
}
} // namespace

juce::File resolveScript (ScriptKind kind)
{
    switch (kind)
    {
        case ScriptKind::epoching:     return resolveScriptInTree ("epoching_run.py");
        case ScriptKind::autoReject:   return resolveScriptInTree ("autoreject_run.py");
        case ScriptKind::mneThreshold: return resolveScriptInTree ("mne_threshold_reject_run.py");
        case ScriptKind::averaging:    return resolveScriptInTree ("averaging_run.py");
        case ScriptKind::channelMath:  return resolveScriptInTree ("channel_math_run.py");
        case ScriptKind::psdWelch:     return resolveScriptInTree ("psd_welch_run.py");
        case ScriptKind::morletTfr:   return resolveScriptInTree ("morlet_tfr_run.py");
        case ScriptKind::resample:      return resolveScriptInTree ("resample_run.py");
        case ScriptKind::dropChannels:      return resolveScriptInTree ("drop_channels_run.py");
        case ScriptKind::baselineCorrection: return resolveScriptInTree ("baseline_correction_run.py");
        case ScriptKind::concatenateEpochs: return resolveScriptInTree ("concatenate_epochs_run.py");
        case ScriptKind::datasetPoolEpochs: return resolveScriptInTree ("dataset_pool_epochs_run.py");
        case ScriptKind::forwardModel:         return resolveScriptInTree ("forward_model_run.py");
        case ScriptKind::sourceEstimateLoreta: return resolveScriptInTree ("source_estimate_loreta_run.py");
        case ScriptKind::clusterPermutation: return resolveScriptInTree ("cluster_permutation_run.py");
        case ScriptKind::exportData:         return resolveScriptInTree ("export_data_run.py");
        case ScriptKind::manualInterpolation: return resolveScriptInTree ("manual_interpolation_run.py");
        case ScriptKind::basicStatsTtest:     return resolveScriptInTree ("basic_stats_ttest_run.py");
        case ScriptKind::functionalConnectivity:
            return resolveScriptInTree ("functional_connectivity_run.py");
        default:                             return {};
    }
}

juce::File resolveScriptPath (const juce::String& fileName)
{
    return resolveScriptInTree (fileName.toRawUTF8());
}

juce::String scriptKindFileName (const ScriptKind kind)
{
    const juce::File script = resolveScript (kind);
    if (script.getFileName().isNotEmpty())
        return script.getFileName();

    switch (kind)
    {
        case ScriptKind::epoching:              return "epoching_run.py";
        case ScriptKind::autoReject:            return "autoreject_run.py";
        case ScriptKind::mneThreshold:          return "mne_threshold_reject_run.py";
        case ScriptKind::averaging:             return "averaging_run.py";
        case ScriptKind::channelMath:           return "channel_math_run.py";
        case ScriptKind::psdWelch:              return "psd_welch_run.py";
        case ScriptKind::morletTfr:             return "morlet_tfr_run.py";
        case ScriptKind::resample:              return "resample_run.py";
        case ScriptKind::dropChannels:          return "drop_channels_run.py";
        case ScriptKind::baselineCorrection:    return "baseline_correction_run.py";
        case ScriptKind::concatenateEpochs:     return "concatenate_epochs_run.py";
        case ScriptKind::datasetPoolEpochs:     return "dataset_pool_epochs_run.py";
        case ScriptKind::forwardModel:          return "forward_model_run.py";
        case ScriptKind::sourceEstimateLoreta:  return "source_estimate_loreta_run.py";
        case ScriptKind::clusterPermutation:    return "cluster_permutation_run.py";
        case ScriptKind::exportData:            return "export_data_run.py";
        case ScriptKind::manualInterpolation:   return "manual_interpolation_run.py";
        case ScriptKind::basicStatsTtest:       return "basic_stats_ttest_run.py";
        case ScriptKind::functionalConnectivity: return "functional_connectivity_run.py";
    }
    return {};
}

juce::File pipelineWorkDirRoot()
{
    return juce::File::getSpecialLocation (juce::File::tempDirectory)
               .getChildFile ("SignalStudio")
               .getChildFile ("builder_reject");
}

juce::File recordingWorkDir (const int recordingIndex)
{
    const auto root = pipelineWorkDirRoot().getChildFile ("rec_" + juce::String (recordingIndex));
    root.createDirectory();
    return root;
}

bool isPooledDatasetWorkDir (const juce::File& dir)
{
    return dir.getFileName().startsWith ("dataset_pool_");
}

namespace
{
std::atomic<int> g_activePooledDatasetNodeId { -1 };

juce::File pooledDatasetWorkDir (const int datasetNodeId)
{
    return pipelineWorkDirRoot().getChildFile ("dataset_pool_" + juce::String (datasetNodeId));
}
} // namespace

juce::File createPooledDatasetWorkDir (const int datasetNodeId)
{
    const auto root = pooledDatasetWorkDir (datasetNodeId);
    root.createDirectory();
    return root;
}

juce::File pooledDatasetWorkDirPath (const int datasetNodeId)
{
    return pooledDatasetWorkDir (datasetNodeId);
}

void setActivePooledDatasetNode (const int datasetNodeId)
{
    g_activePooledDatasetNodeId.store (datasetNodeId);
}

void clearActivePooledDatasetNode()
{
    g_activePooledDatasetNodeId.store (-1);
}

juce::File createPipelineWorkDir (const int recordingIndex)
{
    const int poolId = g_activePooledDatasetNodeId.load();
    if (poolId >= 0)
        return createPooledDatasetWorkDir (poolId);

    return recordingWorkDir (recordingIndex);
}

void resetPipelineWorkDir (const int recordingIndex)
{
    pipelineWorkDirRoot().getChildFile ("rec_" + juce::String (recordingIndex)).deleteRecursively();
}

bool writeWorkDirFromChannels (const juce::File& workDir,
                               const std::vector<Recording::Channel>& channels,
                               const double sampleRate,
                               const std::vector<Recording::Marker>& markers)
{
    if (channels.empty() || sampleRate <= 0.0)
        return false;

    int nSamples = std::numeric_limits<int>::max();
    for (const auto& ch : channels)
        if (! ch.samples.empty())
            nSamples = juce::jmin (nSamples, (int) ch.samples.size());
    if (nSamples == std::numeric_limits<int>::max() || nSamples < 8)
        return false;

    juce::Array<juce::var> names;
    for (const auto& ch : channels)
        names.add (ch.name);

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("n_channels", (int) channels.size());
    meta->setProperty ("n_samples", nSamples);
    meta->setProperty ("sfreq", sampleRate);
    meta->setProperty ("channel_names", names);

    const auto metaFile = workDir.getChildFile ("meta.json");
    metaFile.replaceWithText (juce::JSON::toString (juce::var (meta.get()), true));

    juce::FileOutputStream eeg (workDir.getChildFile ("eeg.f32"));
    if (! eeg.openedOk())
        return false;
    for (const auto& ch : channels)
    {
        const int n = juce::jmin (nSamples, (int) ch.samples.size());
        for (int i = 0; i < n; ++i)
        {
            const float v = ch.samples[(size_t) i];
            eeg.writeFloat (v);
        }
        for (int i = n; i < nSamples; ++i)
            eeg.writeFloat (0.0f);
    }

    juce::Array<juce::var> markerArr;
    for (const auto& m : markers)
    {
        juce::DynamicObject::Ptr o (new juce::DynamicObject());
        o->setProperty ("timeSec", m.time);
        o->setProperty ("id", m.text);
        o->setProperty ("label", m.text);
        markerArr.add (juce::var (o.get()));
    }
    juce::DynamicObject::Ptr root (new juce::DynamicObject());
    root->setProperty ("markers", markerArr);
    workDir.getChildFile ("markers.json").replaceWithText (juce::JSON::toString (juce::var (root.get()), true));

    return true;
}

bool readChannelsFromWorkDir (const juce::File& workDir, std::vector<Recording::Channel>& channels, const double sampleRate)
{
    const auto metaFile = workDir.getChildFile ("meta.json");
    if (! metaFile.existsAsFile())
        return false;

    const auto meta = juce::JSON::parse (metaFile.loadFileAsString());
    const int nCh = (int) meta.getProperty ("n_channels", 0);
    const int nSamp = (int) meta.getProperty ("n_samples", 0);
    const double sf = (double) meta.getProperty ("sfreq", sampleRate);
    if (nCh < 1 || nSamp < 8)
        return false;

    const auto eegFile = workDir.getChildFile ("eeg.f32");
    if (! eegFile.existsAsFile())
        return false;

    juce::MemoryBlock block;
    if (! eegFile.loadFileAsData (block))
        return false;

    const size_t expected = (size_t) nCh * (size_t) nSamp;
    const size_t floats = block.getSize() / sizeof (float);
    if (floats < expected)
        return false;

    const float* data = static_cast<const float*> (block.getData());
    juce::StringArray names;
    if (auto* arr = meta.getProperty ("channel_names", {}).getArray())
        for (const auto& v : *arr)
            names.add (v.toString());

    channels.resize ((size_t) nCh);
    for (int c = 0; c < nCh; ++c)
    {
        auto& ch = channels[(size_t) c];
        if (c < names.size())
            ch.name = names[c];
        else
            ch.name = "EEG" + juce::String (c + 1);
        ch.excluded = false;
        ch.samples.resize ((size_t) nSamp);
        for (int i = 0; i < nSamp; ++i)
            ch.samples[(size_t) i] = data[(size_t) c * (size_t) nSamp + (size_t) i];
    }

    juce::ignoreUnused (sf);
    return true;
}

bool readWorkDirSampleRate (const juce::File& workDir, double& outSampleRate)
{
    const auto metaFile = workDir.getChildFile ("meta.json");
    if (! metaFile.existsAsFile())
        return false;

    const auto meta = juce::JSON::parse (metaFile.loadFileAsString());
    const double sf = (double) meta.getProperty ("sfreq", 0.0);
    if (sf <= 0.0)
        return false;

    outSampleRate = sf;
    return true;
}

bool hasEpochsBundle (const juce::File& workDir)
{
    if (workDir.getChildFile ("epochs.fif").existsAsFile())
        return true;
    return workDir.getChildFile ("pool_storage.json").existsAsFile();
}

bool rejectPythonReady (juce::String& missingModule)
{
    missingModule.clear();
    const juce::File py = SignalStudioPython::resolveInterpreter();
    if (! py.existsAsFile())
    {
        missingModule = "python";
        return false;
    }

    juce::StringArray args;
    args.add (py.getFullPathName());
    args.add ("-u");
    args.add ("-c");
    args.add ("import mne, autoreject");

    juce::ChildProcess proc;
    if (! proc.start (args))
    {
        missingModule = "python";
        return false;
    }

    const juce::String out = proc.readAllProcessOutput();
    if (! proc.waitForProcessToFinish (60000))
    {
        missingModule = "python (timeout)";
        return false;
    }

    if (proc.getExitCode() != 0)
    {
        if (out.containsIgnoreCase ("autoreject"))
            missingModule = "autoreject";
        else if (out.containsIgnoreCase ("mne"))
            missingModule = "mne";
        else
            missingModule = out.trim().isEmpty() ? "reject-deps" : out.trim();
        return false;
    }

    return true;
}

juce::String missingEpochsUpstreamError()
{
    return "Missing Epoching upstream. Run Epoching before this card (epochs.fif required).";
}

bool scriptKindRequiresEpochsBundle (const ScriptKind kind, const juce::var& paramsJson)
{
    switch (kind)
    {
        case ScriptKind::epoching:
        case ScriptKind::resample:
        case ScriptKind::dropChannels:
        case ScriptKind::forwardModel:
        case ScriptKind::exportData:
        case ScriptKind::manualInterpolation:
        case ScriptKind::sourceEstimateLoreta:
            return false;
        case ScriptKind::mneThreshold:
            return ! paramsJson.getProperty ("target", "epochs")
                        .toString()
                        .equalsIgnoreCase ("raw");
        case ScriptKind::autoReject:
        case ScriptKind::averaging:
        case ScriptKind::channelMath:
        case ScriptKind::psdWelch:
        case ScriptKind::morletTfr:
        case ScriptKind::baselineCorrection:
        case ScriptKind::functionalConnectivity:
        case ScriptKind::concatenateEpochs:
        case ScriptKind::clusterPermutation:
        case ScriptKind::basicStatsTtest:
            return true;
    }
    return false;
}

RunResult runScript (const juce::File& workDir, const ScriptKind kind, const juce::var& paramsJson)
{
    RunResult out;
    const juce::File py = SignalStudioPython::resolveInterpreter();
    const juce::File script = resolveScript (kind);

    if (! py.existsAsFile())
    {
        out.error = SignalStudioPython::missingInterpreterHelpText();
        return out;
    }

    if (kind == ScriptKind::autoReject)
    {
        juce::String missingMod;
        if (! rejectPythonReady (missingMod))
        {
            if (missingMod == "autoreject")
                out.error = "autoreject is not installed. Run: bash scripts/install_signalstudio_python.sh then rebuild the app.";
            else
                out.error = "Python reject deps missing (" + missingMod + "). Run: bash scripts/install_signalstudio_python.sh";
            return out;
        }
    }
    if (! script.existsAsFile())
    {
        out.error = "Script not found: " + scriptKindFileName (kind)
                    + " (expected in app Resources/scripts/ or ./scripts/)";
        return out;
    }

    juce::var paramsToWrite = paramsJson;
    if (kind == ScriptKind::autoReject)
        paramsToWrite = ensureAutoRejectParamsShape (paramsToWrite);

    const juce::String legacyScript = scriptKindFileName (kind);
    CardRunner::writeCardIoForLegacyReject (workDir,
                                            "legacy.reject." + legacyScript.upToLastOccurrenceOf (".", false, false),
                                            paramsToWrite,
                                            legacyScript);
    CardRunner::writeDeprecatedParamsShim (workDir, paramsToWrite);

    SignalStudioPython::ensureDeterministicPythonHashSeed();

    juce::StringArray args;
    args.add (py.getFullPathName());
    args.add ("-u");
    args.add (script.getFullPathName());
    args.add (workDir.getFullPathName());

    juce::ChildProcess proc;
    if (! proc.start (args))
    {
        out.error = "Failed to start Python: " + script.getFileNameWithoutExtension();
        return out;
    }

    const juce::String pyLog = proc.readAllProcessOutput();
    const int timeoutMs = (kind == ScriptKind::autoReject || kind == ScriptKind::forwardModel
                           || kind == ScriptKind::sourceEstimateLoreta
                           || kind == ScriptKind::clusterPermutation)
                              ? 900000
                              : 300000;
    if (! proc.waitForProcessToFinish (timeoutMs))
    {
        out.error = "Python timeout (" + script.getFileNameWithoutExtension() + ")";
        return out;
    }

    juce::String parseErr;
    const auto result = parseResultJson (workDir.getChildFile ("result.json"), parseErr);
    return fillRejectRunResult (workDir, kind, result, pyLog, parseErr);
}

RunResult runRejectNode (const BuilderGraph& graph,
                         const BuilderGraph::Node& node,
                         const juce::File& workDir,
                         const ScriptKind kind,
                         const juce::var& paramsJson)
{
    juce::var paramsToWrite = paramsJson;
    if (kind == ScriptKind::autoReject)
        paramsToWrite = ensureAutoRejectParamsShape (paramsToWrite);

    auto& reg = CardRegistry::instance();
    if (! reg.isLoaded())
        reg.reload();
    if (const CardManifest* manifest = reg.resolveForNode (node))
    {
        if (manifest->isValid() && manifest->isPython() && manifest->runPhase == "reject_chain")
        {
            if (kind == ScriptKind::autoReject)
            {
                juce::String missingMod;
                RunResult prep;
                if (! rejectPythonReady (missingMod))
                {
                    if (missingMod == "autoreject")
                        prep.error = "autoreject is not installed. Run: bash scripts/install_signalstudio_python.sh then rebuild the app.";
                    else
                        prep.error = "Python reject deps missing (" + missingMod + "). Run: bash scripts/install_signalstudio_python.sh";
                    return prep;
                }
            }

            const auto cr = CardRunner::runRejectNode (graph, node, workDir, paramsToWrite);
            RunResult out;
            if (! cr.ok)
            {
                out.error = cr.error;
                return out;
            }
            juce::String parseErr;
            const auto result = parseResultJson (workDir.getChildFile ("result.json"), parseErr);
            return fillRejectRunResult (workDir, kind, result, cr.processLog, parseErr);
        }
    }

    return runScript (workDir, kind, paramsToWrite);
}

juce::File rejectLogCacheDirectory()
{
    const auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                         .getChildFile ("Signal Studio")
                         .getChildFile ("reject_logs");
    dir.createDirectory();
    return dir;
}

juce::File persistRejectLog (const juce::File& workDir, const int recordingIndex, const int nodeId)
{
    const auto src = workDir.getChildFile ("reject_log.json");
    if (! src.existsAsFile())
        return {};

    const auto dst = rejectLogCacheDirectory().getChildFile (
        "rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".json");
    src.copyFileTo (dst);
    return dst;
}

BuilderRejectLogData BuilderRejectRunner::loadRejectLog (const juce::File& path)
{
    return BuilderRejectLogData::fromJsonFile (path);
}

juce::File persistThresholdMonitor (const juce::File& workDir, const int recordingIndex, const int nodeId)
{
    const auto src = workDir.getChildFile ("threshold_monitor.json");
    if (! src.existsAsFile())
        return {};

    const auto dst = rejectLogCacheDirectory().getChildFile (
        "threshold_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".json");
    src.copyFileTo (dst);
    return dst;
}

BuilderThresholdMonitorData BuilderRejectRunner::loadThresholdMonitor (const juce::File& path)
{
    return BuilderThresholdMonitorData::fromJsonFile (path);
}

juce::File persistAveragingMonitor (const juce::File& workDir, const int recordingIndex, const int nodeId)
{
    const auto jsonSrc = workDir.getChildFile ("averaging_monitor.json");
    if (! jsonSrc.existsAsFile())
        return {};

    const auto dst = rejectLogCacheDirectory().getChildFile (
        "averaging_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".json");
    jsonSrc.copyFileTo (dst);

    const auto pngSrc = workDir.getChildFile ("averaging_joint.png");
    if (pngSrc.existsAsFile())
    {
        const auto pngDst = rejectLogCacheDirectory().getChildFile (
            "averaging_joint_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".png");
        pngSrc.copyFileTo (pngDst);
    }

    return dst;
}

BuilderAveragingMonitorData BuilderRejectRunner::loadAveragingMonitor (const juce::File& path)
{
    return BuilderAveragingMonitorData::fromJsonFile (path);
}

juce::File averagingJointPngInCache (const int recordingIndex, const int nodeId)
{
    return rejectLogCacheDirectory().getChildFile (
        "averaging_joint_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".png");
}

juce::File persistChannelMathMonitor (const juce::File& workDir, const int recordingIndex, const int nodeId)
{
    const auto jsonSrc = workDir.getChildFile ("channel_math_monitor.json");
    if (! jsonSrc.existsAsFile())
        return {};

    const auto dst = rejectLogCacheDirectory().getChildFile (
        "channel_math_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".json");
    jsonSrc.copyFileTo (dst);

    const auto pngSrc = workDir.getChildFile ("channel_math_joint.png");
    if (pngSrc.existsAsFile())
    {
        const auto pngDst = rejectLogCacheDirectory().getChildFile (
            "channel_math_joint_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".png");
        pngSrc.copyFileTo (pngDst);
    }

    return dst;
}

BuilderAveragingMonitorData loadChannelMathMonitor (const juce::File& path)
{
    return BuilderAveragingMonitorData::fromJsonFile (path);
}

juce::File channelMathJointPngInCache (const int recordingIndex, const int nodeId)
{
    return rejectLogCacheDirectory().getChildFile (
        "channel_math_joint_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".png");
}

juce::File persistPsdWelchMonitor (const juce::File& workDir, const int recordingIndex, const int nodeId)
{
    const auto jsonSrc = workDir.getChildFile ("psd_welch_monitor.json");
    if (! jsonSrc.existsAsFile())
        return {};

    const auto dst = rejectLogCacheDirectory().getChildFile (
        "psd_welch_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".json");
    jsonSrc.copyFileTo (dst);

    const auto pngSrc = workDir.getChildFile ("psd_welch_plot.png");
    if (pngSrc.existsAsFile())
    {
        const auto pngDst = rejectLogCacheDirectory().getChildFile (
            "psd_welch_plot_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".png");
        pngSrc.copyFileTo (pngDst);
    }

    return dst;
}

BuilderPsdWelchMonitorData loadPsdWelchMonitor (const juce::File& path)
{
    return BuilderPsdWelchMonitorData::fromJsonFile (path);
}

juce::File psdWelchPlotPngInCache (const int recordingIndex, const int nodeId)
{
    return rejectLogCacheDirectory().getChildFile (
        "psd_welch_plot_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".png");
}

juce::File persistMorletTfrMonitor (const juce::File& workDir, const int recordingIndex, const int nodeId)
{
    const auto jsonSrc = workDir.getChildFile ("morlet_tfr_monitor.json");
    if (! jsonSrc.existsAsFile())
        return {};

    const auto dst = rejectLogCacheDirectory().getChildFile (
        "morlet_tfr_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".json");
    jsonSrc.copyFileTo (dst);

    const auto pngSrc = workDir.getChildFile ("morlet_tfr_heatmap.png");
    if (pngSrc.existsAsFile())
    {
        const auto pngDst = rejectLogCacheDirectory().getChildFile (
            "morlet_tfr_heatmap_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".png");
        pngSrc.copyFileTo (pngDst);
    }

    return dst;
}

BuilderMorletTfrMonitorData loadMorletTfrMonitor (const juce::File& path)
{
    return BuilderMorletTfrMonitorData::fromJsonFile (path);
}

juce::File morletTfrHeatmapPngInCache (const int recordingIndex, const int nodeId)
{
    return rejectLogCacheDirectory().getChildFile (
        "morlet_tfr_heatmap_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".png");
}

juce::File persistResampleMonitor (const juce::File& workDir, const int recordingIndex, const int nodeId)
{
    const auto jsonSrc = workDir.getChildFile ("resample_monitor.json");
    if (! jsonSrc.existsAsFile())
        return {};

    const auto dst = rejectLogCacheDirectory().getChildFile (
        "resample_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".json");
    jsonSrc.copyFileTo (dst);

    const auto pngSrc = workDir.getChildFile ("resample_summary.png");
    if (pngSrc.existsAsFile())
    {
        const auto pngDst = rejectLogCacheDirectory().getChildFile (
            "resample_summary_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".png");
        pngSrc.copyFileTo (pngDst);
    }

    return dst;
}

BuilderResampleMonitorData loadResampleMonitor (const juce::File& path)
{
    return BuilderResampleMonitorData::fromJsonFile (path);
}

juce::File resampleSummaryPngInCache (const int recordingIndex, const int nodeId)
{
    return rejectLogCacheDirectory().getChildFile (
        "resample_summary_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".png");
}

juce::File persistDropChannelsMonitor (const juce::File& workDir, const int recordingIndex, const int nodeId)
{
    const auto jsonSrc = workDir.getChildFile ("drop_channels_monitor.json");
    if (! jsonSrc.existsAsFile())
        return {};

    const auto dst = rejectLogCacheDirectory().getChildFile (
        "drop_channels_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".json");
    jsonSrc.copyFileTo (dst);

    const auto pngSrc = workDir.getChildFile ("drop_channels_summary.png");
    if (pngSrc.existsAsFile())
    {
        const auto pngDst = rejectLogCacheDirectory().getChildFile (
            "drop_channels_summary_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".png");
        pngSrc.copyFileTo (pngDst);
    }

    return dst;
}

BuilderDropChannelsMonitorData loadDropChannelsMonitor (const juce::File& path)
{
    return BuilderDropChannelsMonitorData::fromJsonFile (path);
}

juce::File dropChannelsSummaryPngInCache (const int recordingIndex, const int nodeId)
{
    return rejectLogCacheDirectory().getChildFile (
        "drop_channels_summary_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".png");
}

juce::File persistBaselineCorrectionMonitor (const juce::File& workDir, const int recordingIndex, const int nodeId)
{
    const auto jsonSrc = workDir.getChildFile ("baseline_correction_monitor.json");
    if (! jsonSrc.existsAsFile())
        return {};

    const auto dst = rejectLogCacheDirectory().getChildFile (
        "baseline_correction_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".json");
    jsonSrc.copyFileTo (dst);

    const auto pngSrc = workDir.getChildFile ("baseline_correction_summary.png");
    if (pngSrc.existsAsFile())
    {
        const auto pngDst = rejectLogCacheDirectory().getChildFile (
            "baseline_correction_summary_rec_" + juce::String (recordingIndex) + "_node_"
            + juce::String (nodeId) + ".png");
        pngSrc.copyFileTo (pngDst);
    }

    return dst;
}

BuilderBaselineMonitorData loadBaselineCorrectionMonitor (const juce::File& path)
{
    return BuilderBaselineMonitorData::fromJsonFile (path);
}

juce::File baselineCorrectionSummaryPngInCache (const int recordingIndex, const int nodeId)
{
    return rejectLogCacheDirectory().getChildFile (
        "baseline_correction_summary_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".png");
}

juce::File persistEpochsSnapshot (const juce::File& workDir, const int recordingIndex, const int nodeId)
{
    const auto src = workDir.getChildFile ("epochs.fif");
    if (! src.existsAsFile())
        return {};

    const auto dst = rejectLogCacheDirectory().getChildFile (
        "epochs_snap_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".fif");
    src.copyFileTo (dst);
    const auto metaSrc = workDir.getChildFile ("epochs_meta.json");
    if (metaSrc.existsAsFile())
    {
        const auto metaDst = rejectLogCacheDirectory().getChildFile (
            "epochs_snap_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + "_meta.json");
        metaSrc.copyFileTo (metaDst);
    }
    return dst;
}

juce::File epochsSnapshotInCache (const int recordingIndex, const int nodeId)
{
    return rejectLogCacheDirectory().getChildFile (
        "epochs_snap_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".fif");
}

bool prepareConcatenateEpochInputs (const juce::File& workDir,
                                    const juce::File& primaryEpochsFif,
                                    const juce::File& sideEpochsFif,
                                    juce::String& error)
{
    if (! primaryEpochsFif.existsAsFile())
    {
        error = "IN A: no epochs.fif (Epoching required upstream)";
        return false;
    }
    if (! sideEpochsFif.existsAsFile())
    {
        error = "IN B: no epochs snapshot (Run Epoching on IN B branch first)";
        return false;
    }

    const auto inputsDir = workDir.getChildFile ("epochs_inputs");
    inputsDir.createDirectory();
    const auto dst0 = inputsDir.getChildFile ("epochs_input_0_epo.fif");
    const auto dst1 = inputsDir.getChildFile ("epochs_input_1_epo.fif");
    if (! primaryEpochsFif.copyFileTo (dst0))
    {
        error = "Failed to copy IN A epochs";
        return false;
    }
    if (! sideEpochsFif.copyFileTo (dst1))
    {
        error = "Failed to copy IN B epochs";
        return false;
    }
    return true;
}

bool mergeDatasetEpochsForPooledRun (const int datasetNodeId,
                                     const std::vector<int>& recordingIndices,
                                     const juce::StringArray& fileLabels,
                                     juce::String& errorOut,
                                     juce::String* partialWarningOut)
{
    errorOut.clear();
    if (partialWarningOut != nullptr)
        partialWarningOut->clear();
    if (datasetNodeId < 0)
    {
        errorOut = "Invalid dataset node.";
        return false;
    }
    if (recordingIndices.empty())
    {
        errorOut = "Dataset has no EEG files.";
        return false;
    }

    const auto poolDir = createPooledDatasetWorkDir (datasetNodeId);
    poolDir.deleteRecursively();
    poolDir.createDirectory();

    juce::Array<juce::var> stagedRecIndices;
    juce::Array<juce::var> stagedLabels;
    const auto inputsDir = poolDir.getChildFile ("epochs_inputs");
    inputsDir.createDirectory();

    int expected = 0;
    for (const int recIdx : recordingIndices)
        if (recIdx >= 0)
            ++expected;

    int staged = 0;
    juce::StringArray missingLabels;
    for (size_t i = 0; i < recordingIndices.size(); ++i)
    {
        const int recIdx = recordingIndices[i];
        if (recIdx < 0)
            continue;

        juce::String label = (i < (size_t) fileLabels.size() && fileLabels[(int) i].isNotEmpty())
                                 ? fileLabels[(int) i]
                                 : ("rec_" + juce::String (recIdx));

        const auto recDir = recordingWorkDir (recIdx);
        if (! hasEpochsBundle (recDir))
        {
            missingLabels.add (label);
            continue;
        }

        const auto fif = recDir.getChildFile ("epochs.fif");
        if (! fif.existsAsFile() && ! recDir.getChildFile ("pool_storage.json").existsAsFile())
        {
            missingLabels.add (label);
            continue;
        }

        if (! fif.existsAsFile())
        {
            missingLabels.add (label);
            continue;
        }

        const auto dst = inputsDir.getChildFile ("epochs_input_" + juce::String (staged) + "_epo.fif");
        if (! fif.copyFileTo (dst))
        {
            errorOut = "Failed to stage epochs from recording " + juce::String (recIdx + 1);
            return false;
        }

        const auto metaSrc = recDir.getChildFile ("epochs_meta.json");
        if (metaSrc.existsAsFile())
        {
            const auto metaDst = inputsDir.getChildFile ("epochs_meta_input_" + juce::String (staged) + ".json");
            metaSrc.copyFileTo (metaDst);
        }

        stagedRecIndices.add (recIdx);
        stagedLabels.add (label);
        ++staged;
    }

    if (staged <= 0)
    {
        errorOut = "No epochs bundles in dataset files — connect Epoching in the signal chain and Run.";
        if (missingLabels.size() > 0)
            errorOut += " Missing: " + missingLabels.joinIntoString (", ");
        return false;
    }

    if (staged < expected && partialWarningOut != nullptr)
    {
        *partialWarningOut = "Pooled merge: only " + juce::String (staged) + " of " + juce::String (expected)
                             + " files had epochs.";
        if (missingLabels.size() > 0)
            *partialWarningOut += " Skipped: " + missingLabels.joinIntoString (", ");
        *partialWarningOut += "\n";
    }

    juce::DynamicObject::Ptr params (new juce::DynamicObject());
    params->setProperty ("recording_indices", juce::var (stagedRecIndices));
    params->setProperty ("file_labels", juce::var (stagedLabels));
    params->setProperty ("copyAnnotations", "copy");
    params->setProperty ("channelMode", "intersection");
    params->setProperty ("sfreqMode", "resample_to_lowest");
    params->setProperty ("mergeStrategy", "auto");
    params->setProperty ("maxPooledRamMb", 4096);

    const auto result = runScript (poolDir, ScriptKind::datasetPoolEpochs, juce::var (params.get()));
    if (! result.ok)
    {
        errorOut = result.error.isNotEmpty() ? result.error : "Pooled epoch merge failed.";
        return false;
    }

    const bool hasFif = poolDir.getChildFile ("epochs.fif").existsAsFile();
    const bool hasMemmap = poolDir.getChildFile ("pool_storage.json").existsAsFile();
    if (! hasFif && ! hasMemmap)
    {
        errorOut = "Pooled merge did not produce epochs.fif or pool_storage.json.";
        return false;
    }

    if (! poolDir.getChildFile ("dataset_pool_manifest.json").existsAsFile())
    {
        errorOut = "Pooled merge missing subject metadata (dataset_pool_manifest.json).";
        return false;
    }

    return true;
}

juce::String formatPooledMergeSummary (const juce::File& poolDir)
{
    juce::String summary;
    const auto resultPath = poolDir.getChildFile ("result.json");
    if (resultPath.existsAsFile())
    {
        const auto parsed = juce::JSON::parse (resultPath.loadFileAsString());
        if (parsed.isObject())
        {
            const juce::String msg = parsed.getProperty ("message", {}).toString();
            if (msg.isNotEmpty())
                summary << msg << "\n";
        }
    }

    const auto manifestPath = poolDir.getChildFile ("dataset_pool_manifest.json");
    if (manifestPath.existsAsFile())
    {
        const auto parsed = juce::JSON::parse (manifestPath.loadFileAsString());
        if (auto* sources = parsed.getProperty ("pooled_sources", juce::var()).getArray())
        {
            for (const auto& srcVar : *sources)
            {
                if (! srcVar.isObject())
                    continue;
                const juce::String label = srcVar.getProperty ("file_label", "file").toString();
                const int nEp = (int) srcVar.getProperty ("n_epochs", 0);
                const int subjectId = (int) srcVar.getProperty ("subject_id", -1);
                summary << "    " << label << ": " << juce::String (nEp) << " epochs (subject_id "
                        << juce::String (subjectId) << ")\n";
            }
        }
    }

    return summary.trimEnd();
}

juce::File persistConcatenateMonitor (const juce::File& workDir, const int recordingIndex, const int nodeId)
{
    const auto jsonSrc = workDir.getChildFile ("concatenate_epochs_monitor.json");
    if (! jsonSrc.existsAsFile())
        return {};

    const auto dst = rejectLogCacheDirectory().getChildFile (
        "concatenate_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".json");
    jsonSrc.copyFileTo (dst);

    const auto pngSrc = workDir.getChildFile ("concatenate_epochs_summary.png");
    if (pngSrc.existsAsFile())
    {
        const auto pngDst = rejectLogCacheDirectory().getChildFile (
            "concatenate_summary_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".png");
        pngSrc.copyFileTo (pngDst);
    }

    return dst;
}

BuilderConcatenateMonitorData loadConcatenateMonitor (const juce::File& path)
{
    return BuilderConcatenateMonitorData::fromJsonFile (path);
}

juce::File concatenateSummaryPngInCache (const int recordingIndex, const int nodeId)
{
    return rejectLogCacheDirectory().getChildFile (
        "concatenate_summary_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".png");
}

juce::File persistForwardModelMonitor (const juce::File& workDir, const int recordingIndex, const int nodeId)
{
    const auto jsonSrc = workDir.getChildFile ("forward_model_monitor.json");
    if (! jsonSrc.existsAsFile())
        return {};

    const auto dst = rejectLogCacheDirectory().getChildFile (
        "forward_model_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".json");
    jsonSrc.copyFileTo (dst);

    const auto pngSrc = workDir.getChildFile ("forward_model_summary.png");
    if (pngSrc.existsAsFile())
    {
        const auto pngDst = rejectLogCacheDirectory().getChildFile (
            "forward_model_summary_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".png");
        pngSrc.copyFileTo (pngDst);
    }

    const auto fwdSrc = workDir.getChildFile ("forward.fif");
    if (fwdSrc.existsAsFile())
    {
        const auto fwdDst = rejectLogCacheDirectory().getChildFile (
            "forward_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".fif");
        fwdSrc.copyFileTo (fwdDst);
        const auto metaSrc = workDir.getChildFile ("forward_meta.json");
        if (metaSrc.existsAsFile())
        {
            const auto metaDst = rejectLogCacheDirectory().getChildFile (
                "forward_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + "_meta.json");
            metaSrc.copyFileTo (metaDst);
        }
    }

    return dst;
}

BuilderForwardModelMonitorData loadForwardModelMonitor (const juce::File& path)
{
    return BuilderForwardModelMonitorData::fromJsonFile (path);
}

juce::File forwardModelSummaryPngInCache (const int recordingIndex, const int nodeId)
{
    return rejectLogCacheDirectory().getChildFile (
        "forward_model_summary_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".png");
}

juce::File forwardSolutionInCache (const int recordingIndex, const int nodeId)
{
    return rejectLogCacheDirectory().getChildFile (
        "forward_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".fif");
}

juce::File persistEvokedSnapshot (const juce::File& workDir, const int recordingIndex, const int nodeId)
{
    juce::File src;
    for (const auto& name : { "evoked-ave.fif", "evoked-diff.fif", "evoked.fif" })
    {
        const auto p = workDir.getChildFile (name);
        if (p.existsAsFile())
        {
            src = p;
            break;
        }
    }
    if (! src.existsAsFile())
        return {};

    const auto dst = rejectLogCacheDirectory().getChildFile (
        "evoked_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".fif");
    src.copyFileTo (dst);
    return dst;
}

juce::File evokedSnapshotInCache (const int recordingIndex, const int nodeId)
{
    return rejectLogCacheDirectory().getChildFile (
        "evoked_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".fif");
}

bool prepareSourceEstimateInputs (const juce::File& workDir,
                                    const juce::File& evokedFif,
                                    const juce::File& forwardFif,
                                    juce::String& error)
{
    if (! evokedFif.existsAsFile())
    {
        error = "IN A: no evoked FIF (Run Averaging or Channel Math on IN A branch first).";
        return false;
    }
    if (! forwardFif.existsAsFile())
    {
        error = "IN B: no forward.fif (Run Forward Model on IN B branch first).";
        return false;
    }

    const auto evDst = workDir.getChildFile ("evoked.fif");
    const auto fwdDst = workDir.getChildFile ("forward.fif");
    if (! evokedFif.copyFileTo (evDst))
    {
        error = "Failed to copy IN A evoked";
        return false;
    }
    if (! forwardFif.copyFileTo (fwdDst))
    {
        error = "Failed to copy IN B forward solution";
        return false;
    }
    return true;
}

juce::File persistSourceEstimateMonitor (const juce::File& workDir, const int recordingIndex, const int nodeId)
{
    const auto jsonSrc = workDir.getChildFile ("source_estimate_monitor.json");
    if (! jsonSrc.existsAsFile())
        return {};

    const auto dst = rejectLogCacheDirectory().getChildFile (
        "source_estimate_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".json");
    jsonSrc.copyFileTo (dst);

    const auto pngSrc = workDir.getChildFile ("source_estimate_brain.png");
    if (pngSrc.existsAsFile())
    {
        const auto pngDst = rejectLogCacheDirectory().getChildFile (
            "source_estimate_brain_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".png");
        pngSrc.copyFileTo (pngDst);
    }

    const auto stcLh = workDir.getChildFile ("stc-lh.stc");
    if (stcLh.existsAsFile())
    {
        const auto stcDst = rejectLogCacheDirectory().getChildFile (
            "stc_lh_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".stc");
        stcLh.copyFileTo (stcDst);
        const auto stcRh = workDir.getChildFile ("stc-rh.stc");
        if (stcRh.existsAsFile())
        {
            const auto stcRhDst = rejectLogCacheDirectory().getChildFile (
                "stc_rh_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".stc");
            stcRh.copyFileTo (stcRhDst);
        }
    }

    return dst;
}

BuilderSourceEstimateMonitorData loadSourceEstimateMonitor (const juce::File& path)
{
    return BuilderSourceEstimateMonitorData::fromJsonFile (path);
}

juce::File sourceEstimateBrainPngInCache (const int recordingIndex, const int nodeId)
{
    return rejectLogCacheDirectory().getChildFile (
        "source_estimate_brain_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".png");
}

juce::File sourceEstimateStcLhInCache (const int recordingIndex, const int nodeId)
{
    return rejectLogCacheDirectory().getChildFile (
        "stc_lh_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".stc");
}

juce::File persistClusterPermutationMonitor (const juce::File& workDir, const int recordingIndex, const int nodeId)
{
    const auto jsonSrc = workDir.getChildFile ("cluster_permutation_monitor.json");
    if (! jsonSrc.existsAsFile())
        return {};

    const auto dst = rejectLogCacheDirectory().getChildFile (
        "cluster_perm_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".json");
    jsonSrc.copyFileTo (dst);

    const auto maskSrc = workDir.getChildFile ("cluster_permutation_mask.json");
    if (maskSrc.existsAsFile())
    {
        const auto maskDst = rejectLogCacheDirectory().getChildFile (
            "cluster_perm_mask_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".json");
        maskSrc.copyFileTo (maskDst);
    }

    return dst;
}

BuilderClusterPermutationMonitorData loadClusterPermutationMonitor (const juce::File& path)
{
    return BuilderClusterPermutationMonitorData::fromJsonFile (path);
}

juce::File clusterPermutationMonitorInCache (const int recordingIndex, const int nodeId)
{
    return rejectLogCacheDirectory().getChildFile (
        "cluster_perm_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".json");
}

juce::File persistExportDataMonitor (const juce::File& workDir, const int recordingIndex, const int nodeId)
{
    const auto jsonSrc = workDir.getChildFile ("export_data_monitor.json");
    if (! jsonSrc.existsAsFile())
        return {};

    const auto dst = rejectLogCacheDirectory().getChildFile (
        "export_data_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".json");
    jsonSrc.copyFileTo (dst);
    return dst;
}

BuilderExportMonitorData loadExportDataMonitor (const juce::File& path)
{
    return BuilderExportMonitorData::fromJsonFile (path);
}

juce::File persistManualInterpolationMonitor (const juce::File& workDir, const int recordingIndex, const int nodeId)
{
    const auto jsonSrc = workDir.getChildFile ("manual_interpolation_monitor.json");
    if (! jsonSrc.existsAsFile())
        return {};

    const auto dst = rejectLogCacheDirectory().getChildFile (
        "manual_interp_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".json");
    jsonSrc.copyFileTo (dst);

    const auto pngSrc = workDir.getChildFile ("manual_interpolation_topoplot.png");
    if (pngSrc.existsAsFile())
    {
        const auto pngDst = rejectLogCacheDirectory().getChildFile (
            "manual_interp_topo_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".png");
        pngSrc.copyFileTo (pngDst);
    }

    return dst;
}

BuilderManualInterpolationMonitorData loadManualInterpolationMonitor (const juce::File& path)
{
    return BuilderManualInterpolationMonitorData::fromJsonFile (path);
}

juce::File manualInterpolationTopoPngInCache (const int recordingIndex, const int nodeId)
{
    return rejectLogCacheDirectory().getChildFile (
        "manual_interp_topo_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".png");
}

juce::File persistBasicStatsMonitor (const juce::File& workDir, const int recordingIndex, const int nodeId)
{
    const auto jsonSrc = workDir.getChildFile ("basic_stats_monitor.json");
    if (! jsonSrc.existsAsFile())
        return {};

    const auto dst = rejectLogCacheDirectory().getChildFile (
        "basic_stats_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".json");
    jsonSrc.copyFileTo (dst);
    return dst;
}

BuilderBasicStatsMonitorData loadBasicStatsMonitor (const juce::File& path)
{
    return BuilderBasicStatsMonitorData::fromJsonFile (path);
}

juce::File persistFunctionalConnectivityMonitor (const juce::File& workDir, const int recordingIndex, const int nodeId)
{
    const auto jsonSrc = workDir.getChildFile ("functional_connectivity_monitor.json");
    if (! jsonSrc.existsAsFile())
        return {};

    const auto dst = rejectLogCacheDirectory().getChildFile (
        "fc_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".json");
    jsonSrc.copyFileTo (dst);

    const auto heatSrc = workDir.getChildFile ("functional_connectivity_heatmap.png");
    if (heatSrc.existsAsFile())
    {
        const auto heatDst = rejectLogCacheDirectory().getChildFile (
            "fc_heatmap_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".png");
        heatSrc.copyFileTo (heatDst);
    }

    const auto chordSrc = workDir.getChildFile ("functional_connectivity_chord.png");
    if (chordSrc.existsAsFile())
    {
        const auto chordDst = rejectLogCacheDirectory().getChildFile (
            "fc_chord_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".png");
        chordSrc.copyFileTo (chordDst);
    }

    return dst;
}

BuilderFunctionalConnectivityMonitorData loadFunctionalConnectivityMonitor (const juce::File& path)
{
    return BuilderFunctionalConnectivityMonitorData::fromJsonFile (path);
}

juce::File functionalConnectivityHeatmapPngInCache (const int recordingIndex, const int nodeId)
{
    return rejectLogCacheDirectory().getChildFile (
        "fc_heatmap_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".png");
}

juce::File functionalConnectivityChordPngInCache (const int recordingIndex, const int nodeId)
{
    return rejectLogCacheDirectory().getChildFile (
        "fc_chord_rec_" + juce::String (recordingIndex) + "_node_" + juce::String (nodeId) + ".png");
}
} // namespace BuilderRejectRunner
