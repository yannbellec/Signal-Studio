#include "BuilderXdawnSpatialFilterRunner.h"
#include "BuilderGraphXdawnSpatialFilter.h"
#include "BuilderGraphMl.h"
#include "BuilderMlRunner.h"
#include "BuilderRejectRunner.h"
#include "SignalStudioPython.h"

namespace
{
bool runPython (const juce::File& workDir, juce::String& err)
{
    const auto script = BuilderMlRunner::resolveMlScript();
    const auto python = SignalStudioPython::resolveInterpreter();
    if (! script.existsAsFile() || ! python.existsAsFile())
    {
        err = "ml_pipeline_run.py or Python missing.";
        return false;
    }
    juce::StringArray args;
    args.add (python.getFullPathName());
    args.add (script.getFullPathName());
    args.add (workDir.getFullPathName());
    juce::ChildProcess proc;
    if (! proc.start (args) || ! proc.waitForProcessToFinish (300000))
    {
        proc.kill();
        err = "xDAWN Spatial Filter timed out.";
        return false;
    }
    const auto parsed = juce::JSON::parse (workDir.getChildFile ("result.json"));
    if (parsed.isObject() && ! (bool) parsed.getProperty ("ok", false))
    {
        err = parsed.getProperty ("error", "xDAWN failed").toString();
        return false;
    }
    return proc.getExitCode() == 0;
}
} // namespace

bool BuilderXdawnSpatialFilterRunner::runSpatialFilter (const BuilderGraph& graph,
                                                          BuilderGraph::Node& node,
                                                          const int recordingIndex,
                                                          juce::String& errorOut)
{
    if (node.mlTargetInputFromNodeId < 0)
    {
        errorOut = "Connect TARGET IN from Label Extractor (target vs non-target).";
        return false;
    }

    const auto pipelineDir = BuilderRejectRunner::createPipelineWorkDir (juce::jmax (0, recordingIndex));
    const auto workDir = pipelineDir.getChildFile ("xdawn_" + juce::String (node.id));
    workDir.deleteRecursively();
    workDir.createDirectory();

    static const char* kEst[] = { "averaging", "lmmse" };
    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("step", "xdawn_spatial_filter");
    juce::DynamicObject::Ptr p (new juce::DynamicObject());
    p->setProperty ("n_filters", node.xdawnNFilters);
    p->setProperty ("signal_estimator", kEst[juce::jlimit (0, 1, node.xdawnSignalEstimator)]);
    meta->setProperty ("params", juce::var (p.get()));

    const auto epochsDir = BuilderGraphMl::resolveEpochsDirForNode (graph, node.id, pipelineDir);
    if (epochsDir.isDirectory() && BuilderRejectRunner::hasEpochsBundle (epochsDir))
        meta->setProperty ("epochs_dir", epochsDir.getFullPathName());

    const auto targetMan = BuilderMlRunner::manifestForNode (graph, node.mlTargetInputFromNodeId);
    if (targetMan.existsAsFile())
        meta->setProperty ("upstream_target_manifest", targetMan.getFullPathName());

    if (! meta->hasProperty ("epochs_dir"))
    {
        errorOut = "Connect Epoching upstream and Run to create epochs.fif.";
        return false;
    }
    if (! meta->hasProperty ("upstream_target_manifest"))
    {
        errorOut = "Label Extractor TARGET upstream not ready.";
        return false;
    }

    workDir.getChildFile ("meta.json").replaceWithText (juce::JSON::toString (juce::var (meta.get()), true));

    if (! runPython (workDir, errorOut))
        return false;

    const auto parsed = juce::JSON::parse (workDir.getChildFile ("result.json"));
    node.mlArtifactPath = workDir.getChildFile ("artifact_manifest.json").getFullPathName();
    const auto modelPath = parsed.getProperty ("model_manifest_path", "").toString();
    if (modelPath.isNotEmpty())
        BuilderGraphXdawnSpatialFilter::setModelManifestPath (node, juce::File (modelPath));
    else
        BuilderGraphXdawnSpatialFilter::setModelManifestPath (node, workDir.getChildFile ("xdawn_model_manifest.json"));
    return true;
}
