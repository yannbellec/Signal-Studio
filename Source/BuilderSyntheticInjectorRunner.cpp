#include "BuilderSyntheticInjectorRunner.h"
#include "BuilderGraphSyntheticInjector.h"
#include "BuilderDlRunner.h"
#include "BuilderMlRunner.h"
#include "BuilderRejectRunner.h"
#include "SignalStudioPython.h"

namespace
{
bool runPython (const juce::File& workDir, juce::String& err)
{
    juce::File script = juce::File::getCurrentWorkingDirectory().getChildFile ("scripts/dl_pipeline_run.py");
#if JUCE_MAC || JUCE_IOS
    if (! script.existsAsFile())
    {
        auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
        script = exe.getParentDirectory().getParentDirectory().getChildFile ("Resources/scripts/dl_pipeline_run.py");
    }
#endif
    const auto python = SignalStudioPython::resolveInterpreter();
    if (! script.existsAsFile() || ! python.existsAsFile())
    {
        err = "dl_pipeline_run.py or Python missing.";
        return false;
    }
    juce::StringArray args;
    args.add (python.getFullPathName());
    args.add (script.getFullPathName());
    args.add (workDir.getFullPathName());
    juce::ChildProcess proc;
    if (! proc.start (args) || ! proc.waitForProcessToFinish (600000))
    {
        proc.kill();
        err = "Synthetic inject timed out.";
        return false;
    }
    const auto parsed = juce::JSON::parse (workDir.getChildFile ("result.json"));
    if (parsed.isObject() && ! (bool) parsed.getProperty ("ok", false))
    {
        err = parsed.getProperty ("error", "Synthetic inject failed").toString();
        return false;
    }
    return proc.getExitCode() == 0;
}
} // namespace

bool BuilderSyntheticInjectorRunner::runInjector (const BuilderGraph& graph,
                                                  BuilderGraph::Node& node,
                                                  const int recordingIndex,
                                                  juce::String& errorOut)
{
    if (node.modelInputFromNodeId < 0)
    {
        errorOut = "Connect GENERATOR MODEL IN (Adversarial Fit).";
        return false;
    }

    const auto workDir = BuilderRejectRunner::createPipelineWorkDir (juce::jmax (0, recordingIndex))
                             .getChildFile ("synth_inject_" + juce::String (node.id));
    workDir.deleteRecursively();
    workDir.createDirectory();

    const auto modelMan = BuilderDlRunner::resolveModelManifestForUpstream (
        graph, node.modelInputFromNodeId, workDir);
    if (! modelMan.existsAsFile())
    {
        errorOut = "GENERATOR MODEL upstream not ready — run Adversarial Fit first.";
        return false;
    }

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("step", "synthetic_inject");
    meta->setProperty ("upstream_model_manifest", modelMan.getFullPathName());
    if (node.mlDataInputFromNodeId >= 0)
    {
        const auto dataMan = BuilderDlRunner::manifestForDataPort (
            graph, node.mlDataInputFromNodeId, node.mlDataInputSourceOutPort);
        if (dataMan.existsAsFile())
            meta->setProperty ("upstream_manifest", dataMan.getFullPathName());
    }
    juce::DynamicObject::Ptr p (new juce::DynamicObject());
    p->setProperty ("target_trial_count", node.genTargetTrialCount);
    p->setProperty ("synthetic_to_real_ratio", (double) node.genSyntheticRealRatio);
    p->setProperty ("class_balancing", node.genClassBalancing);
    meta->setProperty ("params", juce::var (p.get()));
    workDir.getChildFile ("meta.json").replaceWithText (juce::JSON::toString (juce::var (meta.get()), true));

    if (! runPython (workDir, errorOut))
        return false;

    const auto parsed = juce::JSON::parse (workDir.getChildFile ("artifact_manifest.json"));
    if (parsed.isObject())
    {
        node.genSyntheticManifestPath = parsed.getProperty ("synthetic_manifest", "").toString();
        node.genAugmentedManifestPath = parsed.getProperty ("augmented_manifest", "").toString();
    }
    node.mlArtifactPath = workDir.getChildFile ("artifact_manifest.json").getFullPathName();
    return true;
}
