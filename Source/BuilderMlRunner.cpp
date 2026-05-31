#include "BuilderMlRunner.h"
#include "BuilderGraphMl.h"
#include "BuilderGraphLeakageAuditor.h"
#include "BuilderGraphGnn.h"
#include "BuilderGraphSvm.h"
#include "BuilderGraphRiemann.h"
#include "BuilderGraphFbcspClassifier.h"
#include "BuilderGraphXdawnClassifier.h"
#include "BuilderGraphXdawnSpatialFilter.h"
#include "BuilderGraphReject.h"
#include "BuilderGraphDl.h"
#include "BuilderRejectRunner.h"
#include "CardRegistry.h"
#include "CardRegistry.h"
#include "CardRunner.h"
#include "SignalStudioPython.h"
#include <set>

namespace
{
juce::String formatMlPythonFailure (const juce::File& workDir, const int exitCode, const juce::String& processOut)
{
    juce::String pyError;
    juce::String trace;
    const auto resultFile = workDir.getChildFile ("result.json");
    if (resultFile.existsAsFile())
    {
        const auto parsed = juce::JSON::parse (resultFile);
        if (parsed.isObject())
        {
            pyError = parsed.getProperty ("error", "").toString().trim();
            trace = parsed.getProperty ("trace", "").toString().trim();
        }
    }

    juce::String logText = "exit_code: " + juce::String (exitCode) + "\n";
    if (pyError.isNotEmpty())
        logText << "error: " << pyError << "\n";
    if (processOut.trim().isNotEmpty())
        logText << "process_output:\n" << processOut.trim() << "\n";
    if (trace.isNotEmpty())
        logText << "\n" << trace;
    const auto metaFile = workDir.getChildFile ("meta.json");
    if (metaFile.existsAsFile())
        logText << "\n--- meta.json ---\n" << metaFile.loadFileAsString();

    const auto logFile = workDir.getChildFile ("ml_run.log");
    logFile.replaceWithText (logText);

    if (pyError.isNotEmpty())
        return pyError + " (log: " + logFile.getFullPathName() + ")";

    if (processOut.trim().isNotEmpty())
        return processOut.trim() + " (log: " + logFile.getFullPathName() + ")";

    return "ml_pipeline_run.py failed (exit " + juce::String (exitCode)
           + "). Log: " + logFile.getFullPathName();
}

bool runPython (const juce::File& workDir, juce::String& err)
{
    const auto script = BuilderMlRunner::resolveMlScript();
    if (! script.existsAsFile())
    {
        err = "ml_pipeline_run.py not found (bundle Resources/scripts).";
        return false;
    }
    const auto python = SignalStudioPython::resolveInterpreter();
    if (! python.existsAsFile())
    {
        err = "Python interpreter not found.";
        return false;
    }
    SignalStudioPython::ensureDeterministicPythonHashSeed();
    juce::StringArray args;
    args.add (python.getFullPathName());
    args.add (script.getFullPathName());
    args.add (workDir.getFullPathName());
    juce::ChildProcess proc;
    if (! proc.start (args))
    {
        err = "Failed to start ml_pipeline_run.py.";
        return false;
    }
    if (! proc.waitForProcessToFinish (600000))
    {
        proc.kill();
        err = "ml_pipeline_run.py timed out.";
        return false;
    }
    const int code = proc.getExitCode();
    const auto out = proc.readAllProcessOutput();
    if (out.trim().isNotEmpty())
        workDir.getChildFile ("process_output.txt").replaceWithText (out);
    if (code != 0)
    {
        err = formatMlPythonFailure (workDir, code, out);
        return false;
    }
    return true;
}

juce::String readProcessLogFile (const juce::File& workDir)
{
    const auto outFile = workDir.getChildFile ("process_output.txt");
    if (outFile.existsAsFile())
        return outFile.loadFileAsString();
    return {};
}

juce::File manifestPathFromNode (const BuilderGraph::Node& node)
{
    if (node.mlArtifactPath.isNotEmpty())
        return juce::File (node.mlArtifactPath);
    return {};
}
} // namespace

namespace BuilderMlRunner
{
juce::File resolveMlScript()
{
    if (const char* env = std::getenv ("SIGNALSTUDIO_ML_SCRIPT"))
    {
        const juce::File f (juce::String::fromUTF8 (env));
        if (f.existsAsFile())
            return f;
    }
    const juce::File fromProject = juce::File::getCurrentWorkingDirectory().getChildFile ("scripts/ml_pipeline_run.py");
    if (fromProject.existsAsFile())
        return fromProject;
    auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
#if JUCE_MAC || JUCE_IOS
    const juce::File bundled = exe.getParentDirectory().getParentDirectory()
                                   .getChildFile ("Resources/scripts/ml_pipeline_run.py");
    if (bundled.existsAsFile())
        return bundled;
#endif
    return {};
}

juce::File workDirForMlNode (const juce::File& pipelineWorkDir, const int nodeId)
{
    auto d = pipelineWorkDir.getChildFile ("ml_node_" + juce::String (nodeId));
    d.createDirectory();
    return d;
}

juce::File manifestForNode (const BuilderGraph& graph, const int nodeId)
{
    if (const auto* n = graph.findNode (nodeId))
        return manifestPathFromNode (*n);
    return {};
}

std::vector<int> orderedMlNodeIds (const BuilderGraph& graph)
{
    std::vector<int> ids;
    for (const auto& n : graph.getNodes())
        if (BuilderGraphMl::isMlPipelineNode (n) && ! n.bypassed)
            ids.push_back (n.id);

    std::vector<int> order;
    std::vector<int> state (ids.size(), 0);
    auto idxOf = [&] (const int id) -> int
    {
        for (size_t i = 0; i < ids.size(); ++i)
            if (ids[(size_t) i] == id)
                return (int) i;
        return -1;
    };

    auto deps = [&] (const BuilderGraph::Node& n) -> std::vector<int>
    {
        std::vector<int> d;
        if (n.inputFromNodeId >= 0)
            if (const auto* inSrc = graph.findNode (n.inputFromNodeId))
                if (BuilderGraphMl::isMlPipelineNode (*inSrc))
                    d.push_back (n.inputFromNodeId);
        if (n.mlDataInputFromNodeId >= 0)
            d.push_back (n.mlDataInputFromNodeId);
        if (n.mlTestDataInputFromNodeId >= 0)
            d.push_back (n.mlTestDataInputFromNodeId);
        if (n.mlTargetInputFromNodeId >= 0)
            d.push_back (n.mlTargetInputFromNodeId);
        if (n.modelInputFromNodeId >= 0)
        {
            if (const auto* modelSrc = graph.findNode (n.modelInputFromNodeId))
                if (BuilderGraphMl::isMlPipelineNode (*modelSrc) || BuilderGraphSvm::isSvmToolNode (*modelSrc)
                    || BuilderGraphRiemann::isRiemannClassifierToolNode (*modelSrc)
                    || BuilderGraphFbcspClassifier::isFbcspClassifierToolNode (*modelSrc)
                    || BuilderGraphXdawnClassifier::isXdawnClassifierToolNode (*modelSrc))
                    d.push_back (n.modelInputFromNodeId);
        }
        if (BuilderGraphMl::emitsDataMatrixFeatures (n))
        {
            for (const auto& other : graph.getNodes())
            {
                if (BuilderGraphMl::cardKind (other) != BuilderGraphMl::CardKind::trainTestSplit)
                    continue;
                if (other.mlDataInputFromNodeId != n.id)
                    continue;
                if (other.mlTargetInputFromNodeId >= 0)
                    d.push_back (other.mlTargetInputFromNodeId);
            }
        }
        return d;
    };

    for (;;)
    {
        bool progressed = false;
        for (size_t i = 0; i < ids.size(); ++i)
        {
            if (state[i] == 2)
                continue;
            const auto* n = graph.findNode (ids[i]);
            if (n == nullptr)
            {
                state[i] = 2;
                continue;
            }
            bool ready = true;
            for (const int dep : deps (*n))
            {
                const int di = idxOf (dep);
                if (di >= 0 && state[(size_t) di] != 2)
                {
                    ready = false;
                    break;
                }
            }
            if (! ready)
                continue;
            if (state[i] == 0)
            {
                state[i] = 1;
                order.push_back (ids[i]);
                state[i] = 2;
                progressed = true;
            }
        }
        if (! progressed)
            break;
    }
    for (size_t i = 0; i < ids.size(); ++i)
        if (state[i] != 2)
            order.push_back (ids[i]);
    return order;
}

std::vector<int> orderedMlNodeIdsForRunPhase (const BuilderGraph& graph, const juce::String& runPhase)
{
    const auto order = orderedMlNodeIds (graph);
    if (runPhase.isEmpty())
        return order;

    auto& reg = CardRegistry::instance();
    if (! reg.isLoaded())
        reg.reload();

    std::vector<int> filtered;
    filtered.reserve (order.size());
    for (const int id : order)
    {
        const auto* node = graph.findNode (id);
        if (node == nullptr)
            continue;
        if (const CardManifest* manifest = reg.resolveForNode (*node))
        {
            if (manifest->runPhase == runPhase)
                filtered.push_back (id);
        }
        else if (runPhase == "ml_pipeline")
        {
            filtered.push_back (id);
        }
    }
    return filtered;
}

RunResult runMlNode (const BuilderGraph& graph, const BuilderGraph::Node& node, const juce::File& pipelineWorkDir)
{
    RunResult r;
    if (BuilderGraphMl::cardKind (node) == BuilderGraphMl::CardKind::modelFit
        && BuilderGraphLeakageAuditor::upstreamLeakageBlocksModelFit (graph, node.id))
    {
        r.error = "Leakage Auditor blocked Model Fit (red alert). Fix split/scaling or disable Block Model Fit.";
        return r;
    }

    auto& cardReg = CardRegistry::instance();
    if (! cardReg.isLoaded())
        cardReg.reload();
    const CardManifest* cardMan = cardReg.resolveForNode (node);

    juce::String step = BuilderGraphMl::pythonStepName (node);
    if (BuilderGraphLeakageAuditor::isLeakageAuditorToolNode (node))
        step = BuilderGraphLeakageAuditor::pythonStepName();
    if (BuilderGraphGnn::isGraphAdjacencyBuilderToolNode (node))
        step = BuilderGraphGnn::pythonStepGraphAdjacency();
    if (step.isEmpty()
        && (cardMan == nullptr || ! cardMan->isValid() || (! cardMan->isPython() && ! cardMan->isMonitor())))
    {
        r.error = "Unknown ML card.";
        return r;
    }

    if (cardMan == nullptr || ! cardMan->isValid() || (! cardMan->isPython() && ! cardMan->isMonitor()))
    {
        r.error = "Unknown ML card or missing manifest.";
        return r;
    }

    const auto epochsDir = BuilderGraphMl::resolveEpochsDirForNode (graph, node.id, pipelineWorkDir);
    if (BuilderGraphMl::acceptsEpochsInput (node))
    {
        if (! BuilderRejectRunner::hasEpochsBundle (epochsDir))
        {
            r.error = "Connect Epoching upstream and Run pipeline to create an epochs bundle.";
            return r;
        }
    }

    if (node.mlDataInputFromNodeId >= 0)
    {
        const auto m = manifestForNode (graph, node.mlDataInputFromNodeId);
        if (! m.existsAsFile())
        {
            r.error = "TRAIN DATA upstream not executed yet.";
            return r;
        }
    }

    if (node.mlTestDataInputFromNodeId >= 0)
    {
        const auto m = manifestForNode (graph, node.mlTestDataInputFromNodeId);
        if (! m.existsAsFile())
        {
            r.error = "TEST DATA upstream not executed yet.";
            return r;
        }
    }

    if (node.mlTargetInputFromNodeId >= 0)
    {
        const auto m = manifestForNode (graph, node.mlTargetInputFromNodeId);
        if (! m.existsAsFile())
        {
            r.error = "TARGET upstream not executed yet.";
            return r;
        }
    }

    if (node.modelInputFromNodeId >= 0)
    {
        const auto m = manifestForNode (graph, node.modelInputFromNodeId);
        if (! m.existsAsFile())
        {
            if (const auto* src = graph.findNode (node.modelInputFromNodeId))
            {
                const bool hasSpec = (BuilderGraphSvm::isSvmToolNode (*src) && src->svmModelSpecJsonPath.isNotEmpty())
                                     || (BuilderGraphRiemann::isRiemannClassifierToolNode (*src)
                                         && src->riemannModelSpecJsonPath.isNotEmpty())
                                     || (BuilderGraphFbcspClassifier::isFbcspClassifierToolNode (*src)
                                         && src->fbcspModelSpecJsonPath.isNotEmpty())
                                     || (BuilderGraphXdawnClassifier::isXdawnClassifierToolNode (*src)
                                         && src->xdawnClassifierSpecJsonPath.isNotEmpty())
                                     || (BuilderGraphXdawnSpatialFilter::isXdawnSpatialFilterToolNode (*src)
                                         && src->xdawnModelManifestPath.isNotEmpty());
                if (! hasSpec)
                {
                    r.error = "MODEL upstream not ready (Run classifier spec or Model Fit first).";
                    return r;
                }
            }
            else
            {
                r.error = "MODEL upstream not ready (Run classifier spec or Model Fit first).";
                return r;
            }
        }
    }

    const auto cr = CardRunner::runNode (graph, node, pipelineWorkDir);
    if (! cr.ok)
    {
        r.error = cr.error;
        r.processLog = cr.processLog;
        return r;
    }
    r.processLog = cr.processLog;
    const auto resultFile = pipelineWorkDir.getChildFile ("ml_node_" + juce::String (node.id)).getChildFile ("result.json");
    const auto parsed = juce::JSON::parse (resultFile);
    if (parsed.isObject())
    {
        r.ok = true;
        r.summary = parsed.getProperty ("summary", cr.summary).toString();
        r.warning = parsed.getProperty ("warning", "").toString();
        r.resolvedClass0 = parsed.getProperty ("class0", "").toString();
        r.resolvedClass1 = parsed.getProperty ("class1", "").toString();
        r.nSamples = (int) parsed.getProperty ("n_samples", -1);
        r.nFeatures = (int) parsed.getProperty ("n_features", -1);
        r.manifestPath = cr.manifestPath;
        if (parsed.hasProperty ("event_labels"))
        {
            const auto labels = parsed.getProperty ("event_labels", juce::var());
            if (labels.isArray())
                for (int i = 0; i < labels.size(); ++i)
                    r.eventLabels.add (labels[i].toString());
        }
    }
    else
    {
        r.ok = true;
        r.summary = cr.summary;
        r.manifestPath = cr.manifestPath;
    }
    return r;
}

namespace
{
bool runEpochingForRecording (BuilderGraph& graph,
                              const int recIdx,
                              const int epochingId,
                              const Recording* rec,
                              juce::String& errorOut)
{
    if (epochingId < 0)
    {
        errorOut = "No Epoching node found for this recording — add Epoching to the Dataset chain "
                    "(Dataset → READ EVENTS → Epoching) or bind ML/DL cards to Epoching.";
        return false;
    }

    const auto* epochingNode = graph.findNode (epochingId);
    if (epochingNode == nullptr)
    {
        errorOut = "Epoching node not found.";
        return false;
    }

    if (rec == nullptr || rec->originalChannels.empty())
    {
        errorOut = "No EEG recording for Epoching (place an EEG or Dataset card on the canvas).";
        return false;
    }

    const auto workDir = BuilderRejectRunner::recordingWorkDir (recIdx);
    workDir.deleteRecursively();
    workDir.createDirectory();

    const auto& chSrc = rec->originalChannels.empty() ? rec->channels : rec->originalChannels;
    if (! BuilderRejectRunner::writeWorkDirFromChannels (workDir, chSrc, rec->sampleRate, rec->markers))
    {
        errorOut = "Failed to write EEG workdir for Epoching.";
        return false;
    }

    const auto epResult = BuilderRejectRunner::runScript (
        workDir,
        BuilderRejectRunner::ScriptKind::epoching,
        BuilderGraphReject::buildParamsJson (*epochingNode));

    if (! epResult.ok)
    {
        errorOut = epResult.error.isNotEmpty() ? epResult.error : epResult.message;
        if (errorOut.isEmpty())
            errorOut = "Epoching script failed.";
        return false;
    }

    BuilderGraphMl::syncMlNodesFromEpochsBundle (graph, recIdx, workDir);
    return true;
}
} // namespace

bool ensureRecordingEpochsForIndices (BuilderGraph& graph,
                                      const std::vector<int>& recordingIndices,
                                      const std::function<const Recording* (int recordingIndex)>& recordingAt,
                                      juce::String& errorOut)
{
    errorOut.clear();
    if (! recordingAt)
    {
        errorOut = "Internal error: no recording resolver.";
        return false;
    }

    std::set<int> missing;
    for (const int recIdx : recordingIndices)
    {
        if (recIdx < 0)
            continue;
        if (! BuilderRejectRunner::hasEpochsBundle (BuilderRejectRunner::recordingWorkDir (recIdx)))
            missing.insert (recIdx);
    }

    if (missing.empty())
        return true;

    juce::String missingMod;
    if (! BuilderRejectRunner::rejectPythonReady (missingMod))
    {
        errorOut = "Python deps missing for Epoching (" + missingMod + ").";
        return false;
    }

    for (const int recIdx : missing)
    {
        const int epochingId = graph.findEpochingNodeIdForRecording (recIdx);
        const Recording* rec = recordingAt (recIdx);
        if (! runEpochingForRecording (graph, recIdx, epochingId, rec, errorOut))
            return false;
    }

    return true;
}

bool ensureEpochsBundlesForGraph (BuilderGraph& graph,
                                  const std::function<const Recording* (int recordingIndex)>& recordingAt,
                                  juce::String& errorOut)
{
    errorOut.clear();
    if (! recordingAt)
    {
        errorOut = "Internal error: no recording resolver.";
        return false;
    }

    std::set<int> recIndices;
    for (const auto& n : graph.getNodes())
    {
        if (n.bypassed)
            continue;
        if (! BuilderGraphMl::acceptsEpochsInput (n) && ! BuilderGraphDl::acceptsEpochsInput (n))
            continue;

        const int recIdx = BuilderGraphMl::resolveRecordingForEpochsNode (graph, n.id);
        if (recIdx < 0)
            continue;

        if (! BuilderRejectRunner::hasEpochsBundle (BuilderRejectRunner::recordingWorkDir (recIdx)))
            recIndices.insert (recIdx);
    }

    if (recIndices.empty())
        return true;

    const std::vector<int> ordered (recIndices.begin(), recIndices.end());
    return ensureRecordingEpochsForIndices (graph, ordered, recordingAt, errorOut);
}

bool ensureEpochsBundlesForMlGraph (BuilderGraph& graph,
                                    const std::function<const Recording* (int recordingIndex)>& recordingAt,
                                    juce::String& errorOut)
{
    return ensureEpochsBundlesForGraph (graph, recordingAt, errorOut);
}
} // namespace BuilderMlRunner
