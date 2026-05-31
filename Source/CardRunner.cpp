#include "CardRunner.h"
#include "CardRegistry.h"
#include "CardParamStore.h"
#include "CardUpstreamValidator.h"
#include "LicenseValidator.h"
#include "NativeHandlerRegistry.h"
#include "BuilderGraphMl.h"
#include "BuilderGraphDl.h"
#include "BuilderGraphLeakageAuditor.h"
#include "BuilderGraphGnn.h"
#include "BuilderGraphSvm.h"
#include "BuilderGraphRiemann.h"
#include "BuilderGraphFbcspClassifier.h"
#include "BuilderGraphXdawnClassifier.h"
#include "BuilderGraphXdawnSpatialFilter.h"
#include "BuilderGraphDomainSplitter.h"
#include "BuilderGraphSyntheticInjector.h"
#include "BuilderMlRunner.h"
#include "BuilderRejectRunner.h"
#include "SignalStudioPython.h"

namespace
{
juce::File manifestPathFromNode (const BuilderGraph::Node& node)
{
    if (node.mlArtifactPath.isNotEmpty())
        return juce::File (node.mlArtifactPath);
    return {};
}

juce::File manifestForNode (const BuilderGraph& graph, const int nodeId)
{
    if (const auto* n = graph.findNode (nodeId))
        return manifestPathFromNode (*n);
    return {};
}

juce::File dataUpstreamManifest (const BuilderGraph& graph, const int nodeId, const int port)
{
    if (const auto* n = graph.findNode (nodeId))
    {
        if (BuilderGraphDomainSplitter::isDomainSplitterToolNode (*n))
        {
            if (port == 0 && n->daSourceManifestPath.isNotEmpty())
                return juce::File (n->daSourceManifestPath);
            if (port == 1 && n->daTargetManifestPath.isNotEmpty())
                return juce::File (n->daTargetManifestPath);
        }
        if (BuilderGraphSyntheticInjector::isSyntheticInjectorToolNode (*n))
        {
            if (port == 0 && n->genAugmentedManifestPath.isNotEmpty())
                return juce::File (n->genAugmentedManifestPath);
            if (port == 1 && n->genSyntheticManifestPath.isNotEmpty())
                return juce::File (n->genSyntheticManifestPath);
        }
    }
    return manifestForNode (graph, nodeId);
}

juce::File resolveModelUpstreamManifest (const BuilderGraph& graph,
                                         const int modelInputFromNodeId,
                                         const juce::File& workDir)
{
    juce::File m = manifestForNode (graph, modelInputFromNodeId);
    if (m.existsAsFile())
        return m;

    if (const auto* src = graph.findNode (modelInputFromNodeId))
    {
        if (BuilderGraphSvm::isSvmToolNode (*src) && src->svmModelSpecJsonPath.isNotEmpty())
        {
            juce::DynamicObject::Ptr man (new juce::DynamicObject());
            man->setProperty ("kind", "model");
            man->setProperty ("trained", false);
            man->setProperty ("model_spec", src->svmModelSpecJsonPath);
            m = workDir.getChildFile ("svm_upstream_manifest.json");
            m.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
        }
        else if (BuilderGraphRiemann::isRiemannClassifierToolNode (*src)
                 && src->riemannModelSpecJsonPath.isNotEmpty())
        {
            juce::DynamicObject::Ptr man (new juce::DynamicObject());
            man->setProperty ("kind", "model");
            man->setProperty ("trained", false);
            man->setProperty ("model_spec", src->riemannModelSpecJsonPath);
            m = workDir.getChildFile ("riemann_upstream_manifest.json");
            m.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
        }
        else if (BuilderGraphFbcspClassifier::isFbcspClassifierToolNode (*src)
                 && src->fbcspModelSpecJsonPath.isNotEmpty())
        {
            juce::DynamicObject::Ptr man (new juce::DynamicObject());
            man->setProperty ("kind", "model");
            man->setProperty ("trained", false);
            man->setProperty ("model_spec", src->fbcspModelSpecJsonPath);
            m = workDir.getChildFile ("fbcsp_upstream_manifest.json");
            m.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
        }
        else if (BuilderGraphXdawnClassifier::isXdawnClassifierToolNode (*src)
                 && src->xdawnClassifierSpecJsonPath.isNotEmpty())
        {
            juce::DynamicObject::Ptr man (new juce::DynamicObject());
            man->setProperty ("kind", "model");
            man->setProperty ("trained", false);
            man->setProperty ("model_spec", src->xdawnClassifierSpecJsonPath);
            m = workDir.getChildFile ("xdawn_classifier_upstream_manifest.json");
            m.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
        }
        else if (BuilderGraphXdawnSpatialFilter::isXdawnSpatialFilterToolNode (*src)
                 && src->xdawnModelManifestPath.isNotEmpty())
        {
            m = juce::File (src->xdawnModelManifestPath);
        }
    }
    return m;
}

juce::String readProcessLog (const juce::File& workDir)
{
    const auto f = workDir.getChildFile ("process_output.txt");
    if (f.existsAsFile())
        return f.loadFileAsString();
    return {};
}

bool runPythonScript (const juce::File& script, const juce::File& workDir, const int timeoutMs, juce::String& err)
{
    const auto python = SignalStudioPython::resolveInterpreter();
    if (! python.existsAsFile())
    {
        err = "Python interpreter not found.";
        return false;
    }
    SignalStudioPython::ensureDeterministicPythonHashSeed();
    juce::StringArray args;
    args.add (python.getFullPathName());
    args.add ("-u");
    args.add (script.getFullPathName());
    args.add (workDir.getFullPathName());

    juce::ChildProcess proc;
    if (! proc.start (args))
    {
        err = "Failed to start " + script.getFileName();
        return false;
    }
    const int ms = timeoutMs > 0 ? timeoutMs : 600000;
    if (! proc.waitForProcessToFinish (ms))
    {
        proc.kill();
        err = script.getFileName() + " timed out.";
        return false;
    }
    const int code = proc.getExitCode();
    const juce::String out = proc.readAllProcessOutput();
    workDir.getChildFile ("process_output.txt").replaceWithText (out);
    if (code != 0)
    {
        const auto resultFile = workDir.getChildFile ("result.json");
        if (resultFile.existsAsFile())
        {
            const auto parsed = juce::JSON::parse (resultFile);
            if (parsed.isObject() && (bool) parsed.getProperty ("ok", false))
                return true;
        }
        err = out.trim().isNotEmpty() ? out.trim() : script.getFileName() + " failed (exit " + juce::String (code) + ")";
        return false;
    }
    return true;
}
} // namespace

namespace
{
juce::var mergeRunParamsObjects (const juce::var& baseParams, const juce::var& overrideParams)
{
    juce::DynamicObject::Ptr out (new juce::DynamicObject());
    if (baseParams.isObject())
        if (auto* baseObj = baseParams.getDynamicObject())
            for (const auto& prop : baseObj->getProperties())
                out->setProperty (prop.name, prop.value);
    if (overrideParams.isObject())
        if (auto* overrideObj = overrideParams.getDynamicObject())
            for (const auto& prop : overrideObj->getProperties())
                out->setProperty (prop.name, prop.value);
    return juce::var (out.get());
}

juce::var runtimeRunParamsForNode (const BuilderGraph& graph, const BuilderGraph::Node& node)
{
    if (BuilderGraphLeakageAuditor::isLeakageAuditorToolNode (node))
        return BuilderGraphLeakageAuditor::buildRunParamsJson (graph, node);
    if (BuilderGraphGnn::isGraphAdjacencyBuilderToolNode (node))
        return BuilderGraphGnn::buildGraphAdjacencyRunParams (graph, node);
    if (BuilderGraphDl::cardKind (node) != BuilderGraphDl::CardKind::none)
        return BuilderGraphDl::buildRunParamsJson (graph, node);
    return BuilderGraphMl::buildRunParamsJson (graph, node);
}
} // namespace

juce::var CardRunner::buildParamsForNode (const BuilderGraph& graph, const BuilderGraph::Node& node)
{
    auto& reg = CardRegistry::instance();
    if (! reg.isLoaded())
        reg.reload();

    const juce::var runtimeParams = runtimeRunParamsForNode (graph, node);

    if (const auto* manifest = reg.resolveForNode (node); manifest != nullptr && manifest->isValid())
        return mergeRunParamsObjects (CardParamStore::mergedParamsObject (node, *manifest), runtimeParams);

    if (node.paramsJson.isNotEmpty() && node.paramsJson != "{}")
    {
        const auto parsed = juce::JSON::parse (node.paramsJson);
        if (parsed.isObject())
            return mergeRunParamsObjects (parsed, runtimeParams);
    }

    return runtimeParams;
}

void CardRunner::writeCardIoJson (const BuilderGraph& graph,
                                  const BuilderGraph::Node& node,
                                  const juce::File& workDir,
                                  const juce::File& pipelineWorkDir,
                                  const CardManifest& manifest,
                                  const juce::var& params)
{
    juce::DynamicObject::Ptr io (new juce::DynamicObject());
    io->setProperty ("contract_version", 1);
    io->setProperty ("card_id", manifest.id);
    io->setProperty ("node_id", node.id);
    io->setProperty ("params", params);

    juce::DynamicObject::Ptr rec (new juce::DynamicObject());
    const int recIdx = graph.recordingIndexUpstreamOfTool (node.id);
    rec->setProperty ("index", recIdx);
    rec->setProperty ("pooled", graph.batchRunPooledDatasetNodeId() >= 0);
    rec->setProperty ("pool_node_id", graph.batchRunPooledDatasetNodeId());
    io->setProperty ("recording", juce::var (rec.get()));

    juce::DynamicObject::Ptr paths (new juce::DynamicObject());
    paths->setProperty ("pipeline_dir", pipelineWorkDir.getFullPathName());
    paths->setProperty ("work_dir", workDir.getFullPathName());
    const auto epochsDir = BuilderGraphMl::resolveEpochsDirForNode (graph, node.id, pipelineWorkDir);
    if (epochsDir.isDirectory())
        paths->setProperty ("epochs_dir", epochsDir.getFullPathName());
    io->setProperty ("paths", juce::var (paths.get()));

    auto upstreamPort = [] (const juce::File& m, const int port) -> juce::var
    {
        juce::DynamicObject::Ptr o (new juce::DynamicObject());
        o->setProperty ("manifest", m.existsAsFile() ? juce::var (m.getFullPathName()) : juce::var());
        o->setProperty ("port", port);
        return juce::var (o.get());
    };

    juce::DynamicObject::Ptr up (new juce::DynamicObject());
    if (node.mlDataInputFromNodeId >= 0)
        up->setProperty ("data", upstreamPort (dataUpstreamManifest (graph, node.mlDataInputFromNodeId,
                                                                     node.mlDataInputSourceOutPort),
                                                node.mlDataInputSourceOutPort));
    if (node.mlTestDataInputFromNodeId >= 0)
        up->setProperty ("test_data", upstreamPort (dataUpstreamManifest (graph, node.mlTestDataInputFromNodeId,
                                                                           node.mlTestDataInputSourceOutPort),
                                                     node.mlTestDataInputSourceOutPort));
    if (node.mlTargetInputFromNodeId >= 0)
        up->setProperty ("target", upstreamPort (manifestForNode (graph, node.mlTargetInputFromNodeId),
                                                 node.mlTargetInputSourceOutPort));
    if (node.modelInputFromNodeId >= 0)
        up->setProperty ("model", upstreamPort (resolveModelUpstreamManifest (graph, node.modelInputFromNodeId, workDir),
                                                node.modelInputSourceOutPort));
    if (node.mlSpikesInputFromNodeId >= 0)
        up->setProperty ("spikes", upstreamPort (manifestForNode (graph, node.mlSpikesInputFromNodeId),
                                                 node.mlSpikesInputSourceOutPort));
    if (node.mlGraphInputFromNodeId >= 0)
        up->setProperty ("graph", upstreamPort (manifestForNode (graph, node.mlGraphInputFromNodeId),
                                                node.mlGraphInputSourceOutPort));
    if (node.mlDomainTargetDataInputFromNodeId >= 0)
        up->setProperty ("domain_target",
                         upstreamPort (dataUpstreamManifest (graph,
                                                             node.mlDomainTargetDataInputFromNodeId,
                                                             node.mlDomainTargetDataInputSourceOutPort),
                                       node.mlDomainTargetDataInputSourceOutPort));
    if (node.mlHistoryInputFromNodeId >= 0)
        up->setProperty ("hist", upstreamPort (manifestForNode (graph, node.mlHistoryInputFromNodeId),
                                               node.mlHistoryInputSourceOutPort));
    io->setProperty ("upstream", juce::var (up.get()));

    juce::DynamicObject::Ptr legacy (new juce::DynamicObject());
    juce::String step = manifest.legacyStep;
    if (step.isEmpty())
        step = BuilderGraphDl::pythonStepName (node);
    if (step.isEmpty())
        step = BuilderGraphMl::pythonStepName (node);
    if (BuilderGraphLeakageAuditor::isLeakageAuditorToolNode (node))
        step = BuilderGraphLeakageAuditor::pythonStepName();
    if (BuilderGraphGnn::isGraphAdjacencyBuilderToolNode (node))
        step = BuilderGraphGnn::pythonStepGraphAdjacency();
    if (step.isNotEmpty())
        legacy->setProperty ("step", step);
    if (manifest.legacyScript.isNotEmpty())
        legacy->setProperty ("script", manifest.legacyScript);
    io->setProperty ("legacy", juce::var (legacy.get()));

    workDir.getChildFile ("card_io.json").replaceWithText (juce::JSON::toString (juce::var (io.get()), true));
}

void CardRunner::writeDeprecatedParamsShim (const juce::File& workDir, const juce::var& params)
{
    if (params.isObject())
        workDir.getChildFile ("params.json").replaceWithText (juce::JSON::toString (params, true));
}

void CardRunner::writeCardIoForLegacyReject (const juce::File& workDir,
                                             const juce::String& cardId,
                                             const juce::var& params,
                                             const juce::String& legacyScript,
                                             const int nodeId)
{
    juce::DynamicObject::Ptr io (new juce::DynamicObject());
    io->setProperty ("contract_version", 1);
    io->setProperty ("card_id", cardId);
    io->setProperty ("node_id", nodeId);
    io->setProperty ("params", params);

    juce::DynamicObject::Ptr paths (new juce::DynamicObject());
    paths->setProperty ("pipeline_dir", workDir.getFullPathName());
    paths->setProperty ("work_dir", workDir.getFullPathName());
    io->setProperty ("paths", juce::var (paths.get()));

    juce::DynamicObject::Ptr legacy (new juce::DynamicObject());
    if (legacyScript.isNotEmpty())
        legacy->setProperty ("script", legacyScript);
    io->setProperty ("legacy", juce::var (legacy.get()));

    workDir.getChildFile ("card_io.json").replaceWithText (juce::JSON::toString (juce::var (io.get()), true));
}

CardRunResult CardRunner::runRejectNode (const BuilderGraph& graph,
                                         const BuilderGraph::Node& node,
                                         const juce::File& pipelineWorkDir,
                                         const juce::var& paramsJson)
{
    CardRunResult r;
    auto& reg = CardRegistry::instance();
    if (! reg.isLoaded())
        reg.reload();

    const CardManifest* manifest = reg.resolveForNode (node);
    if (manifest == nullptr || ! manifest->isValid() || ! manifest->isPython())
    {
        r.error = "Unknown reject card or missing manifest.";
        return r;
    }

    if (! LicenseValidator::isAllowed (manifest->id))
    {
        r.error = "License required.";
        return r;
    }

    juce::var params = paramsJson.isObject() ? paramsJson : buildParamsForNode (graph, node);
    writeCardIoJson (graph, node, pipelineWorkDir, pipelineWorkDir, *manifest, params);
    writeDeprecatedParamsShim (pipelineWorkDir, params);

    juce::File script = manifest->packageDir.getChildFile (manifest->executionEntry);
    if (! script.existsAsFile() && manifest->legacyScript.isNotEmpty())
        script = BuilderRejectRunner::resolveScriptPath (manifest->legacyScript);

    if (! script.existsAsFile())
    {
        r.error = "No executable entry for card " + manifest->id;
        return r;
    }

    juce::String pyErr;
    if (! runPythonScript (script, pipelineWorkDir, manifest->timeoutSec * 1000, pyErr))
    {
        r.error = pyErr;
        r.processLog = readProcessLog (pipelineWorkDir);
        return r;
    }

    const auto resultFile = pipelineWorkDir.getChildFile ("result.json");
    const auto parsed = juce::JSON::parse (resultFile);
    if (! parsed.isObject())
    {
        r.error = "Invalid result.json from reject card.";
        return r;
    }
    if (! (bool) parsed.getProperty ("ok", false))
    {
        r.error = parsed.getProperty ("error", "Reject step failed").toString();
        return r;
    }

    r.ok = true;
    r.summary = parsed.getProperty ("summary", parsed.getProperty ("message", "")).toString();
    r.processLog = readProcessLog (pipelineWorkDir);
    return r;
}

CardRunResult CardRunner::runNode (const BuilderGraph& graph,
                                   const BuilderGraph::Node& node,
                                   const juce::File& pipelineWorkDir,
                                   const juce::String& workSubdirPrefix)
{
    CardRunResult r;
    auto& reg = CardRegistry::instance();
    if (! reg.isLoaded())
        reg.reload();

    const CardManifest* manifest = reg.resolveForNode (node);
    const auto workDir = pipelineWorkDir.getChildFile (workSubdirPrefix + juce::String (node.id));
    workDir.deleteRecursively();
    workDir.createDirectory();

    const juce::var params = buildParamsForNode (graph, node);

    if (manifest != nullptr && manifest->isValid())
    {
        if (! LicenseValidator::isAllowed (manifest->id))
        {
            r.error = "License required.";
            return r;
        }

        if (const auto valErr = CardUpstreamValidator::validateBeforeRun (graph, node, *manifest, workDir, params);
            valErr.isNotEmpty())
        {
            r.error = valErr;
            return r;
        }

        writeCardIoJson (graph, node, workDir, pipelineWorkDir, *manifest, params);
        writeDeprecatedParamsShim (workDir, params);

        if (manifest->isNative())
        {
            const auto nr = NativeHandlerRegistry::run (graph, node, *manifest, pipelineWorkDir);
            if (! nr.ok)
            {
                r.error = nr.error;
                return r;
            }
            r.ok = true;
            r.summary = "Native card OK";
            return r;
        }

        juce::File script;
        if (manifest->isMonitor() && manifest->legacyScript.isNotEmpty())
            script = BuilderRejectRunner::resolveScriptPath (manifest->legacyScript);
        else if (manifest->isPython() || manifest->isMonitor())
        {
            script = manifest->packageDir.getChildFile (manifest->executionEntry);
            if (! script.existsAsFile())
            {
                if (manifest->legacyScript.isNotEmpty())
                {
                    const juce::File bundled = BuilderRejectRunner::resolveScriptPath (manifest->legacyScript);
                    script = bundled;
                }
            }
        }

        if (script.existsAsFile())
        {
            juce::String pyErr;
            if (! runPythonScript (script, workDir, manifest->timeoutSec * 1000, pyErr))
            {
                r.error = pyErr;
                r.processLog = readProcessLog (workDir);
                return r;
            }
        }
        else if (manifest->legacyStep.isNotEmpty() || BuilderGraphMl::isMlPipelineNode (node))
        {
            const auto mlScript = BuilderMlRunner::resolveMlScript();
            juce::String pyErr;
            if (! runPythonScript (mlScript, workDir, manifest->timeoutSec * 1000, pyErr))
            {
                r.error = pyErr;
                r.processLog = readProcessLog (workDir);
                return r;
            }
        }
        else
        {
            r.error = "No executable entry for card " + manifest->id;
            return r;
        }
    }
    else
    {
        return r;
    }

    const auto resultFile = workDir.getChildFile ("result.json");
    const auto parsed = juce::JSON::parse (resultFile);
    if (! parsed.isObject())
    {
        r.error = "Invalid result.json from card script.";
        return r;
    }
    if (! (bool) parsed.getProperty ("ok", false))
    {
        r.error = parsed.getProperty ("error", "Card step failed").toString();
        return r;
    }

    r.ok = true;
    r.summary = parsed.getProperty ("summary", "").toString();
    r.processLog = readProcessLog (workDir);
    const juce::String manName = parsed.getProperty ("manifest", "artifact_manifest.json").toString();
    r.manifestPath = workDir.getChildFile (manName);
    return r;
}
