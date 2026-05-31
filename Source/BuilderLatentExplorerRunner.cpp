#include "BuilderLatentExplorerRunner.h"
#include "BuilderMlRunner.h"
#include "BuilderRejectRunner.h"
#include "SignalStudioPython.h"

namespace
{
const char* kProjKeys[] = { "pca", "umap", "tsne" };

bool runPython (const juce::File& script, const juce::File& workDir, juce::String& err)
{
    const auto python = SignalStudioPython::resolveInterpreter();
    if (! script.existsAsFile() || ! python.existsAsFile())
    {
        err = "latent_space_explorer_run.py or Python missing.";
        return false;
    }
    juce::StringArray args;
    args.add (python.getFullPathName());
    args.add (script.getFullPathName());
    args.add (workDir.getFullPathName());
    juce::ChildProcess proc;
    if (! proc.start (args) || ! proc.waitForProcessToFinish (180000))
    {
        proc.kill();
        err = "Latent explorer timed out.";
        return false;
    }
    const auto parsed = juce::JSON::parse (workDir.getChildFile ("result.json"));
    if (parsed.isObject() && ! (bool) parsed.getProperty ("ok", false))
    {
        err = parsed.getProperty ("error", "Latent explorer failed").toString();
        return false;
    }
    return proc.getExitCode() == 0;
}
} // namespace

bool BuilderLatentExplorerRunner::runMonitor (const BuilderGraph& graph,
                                              BuilderGraph::Node& node,
                                              const int recordingIndex,
                                              juce::String& errorOut)
{
    if (node.modelInputFromNodeId < 0)
    {
        errorOut = "Connect MODEL IN (trained autoencoder or Predict output).";
        return false;
    }

    const auto modelMan = BuilderMlRunner::manifestForNode (graph, node.modelInputFromNodeId);
    if (! modelMan.existsAsFile())
    {
        errorOut = "MODEL upstream not ready.";
        return false;
    }

    const auto pipelineDir = BuilderRejectRunner::createPipelineWorkDir (juce::jmax (0, recordingIndex));
    const auto workDir = pipelineDir.getChildFile ("latent_explorer_" + juce::String (node.id));
    workDir.createDirectory();

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("model_manifest", modelMan.getFullPathName());
    if (node.mlDataInputFromNodeId >= 0)
    {
        const auto dm = BuilderMlRunner::manifestForNode (graph, node.mlDataInputFromNodeId);
        if (dm.existsAsFile())
            meta->setProperty ("data_manifest", dm.getFullPathName());
    }
    if (node.mlTargetInputFromNodeId >= 0)
    {
        const auto lm = BuilderMlRunner::manifestForNode (graph, node.mlTargetInputFromNodeId);
        if (lm.existsAsFile())
            meta->setProperty ("labels_manifest", lm.getFullPathName());
    }
    juce::DynamicObject::Ptr params (new juce::DynamicObject());
    params->setProperty ("projection", kProjKeys[juce::jlimit (0, 2, node.aeLatentProjection)]);
    meta->setProperty ("params", juce::var (params.get()));
    workDir.getChildFile ("meta.json").replaceWithText (juce::JSON::toString (juce::var (meta.get()), true));

    juce::File script = juce::File::getCurrentWorkingDirectory().getChildFile (
        "scripts/latent_space_explorer_run.py");
#if JUCE_MAC || JUCE_IOS
    if (! script.existsAsFile())
    {
        auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
        script = exe.getParentDirectory().getParentDirectory()
                     .getChildFile ("Resources/scripts/latent_space_explorer_run.py");
    }
#endif
    if (! runPython (script, workDir, errorOut))
        return false;

    const auto jsonPath = workDir.getChildFile ("latent_space.json");
    if (! jsonPath.existsAsFile())
    {
        errorOut = "latent_space.json missing.";
        return false;
    }
    node.aeLatentExplorerJsonPath = jsonPath.getFullPathName();
    node.viewerInspectLastError.clear();
    return true;
}
