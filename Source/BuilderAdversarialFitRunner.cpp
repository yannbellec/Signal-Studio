#include "BuilderAdversarialFitRunner.h"
#include "BuilderGraphAdversarialFit.h"
#include "BuilderGraphGenerativeArchitecture.h"
#include "BuilderMlRunner.h"
#include "BuilderRejectRunner.h"
#include "SignalStudioPython.h"

namespace
{
bool runPython (const juce::File& workDir, juce::String& err, int timeoutMs = 3600000)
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
    if (! proc.start (args) || ! proc.waitForProcessToFinish (timeoutMs))
    {
        proc.kill();
        err = "Adversarial Fit timed out.";
        return false;
    }
    const auto parsed = juce::JSON::parse (workDir.getChildFile ("result.json"));
    if (parsed.isObject() && ! (bool) parsed.getProperty ("ok", false))
    {
        err = parsed.getProperty ("error", "Adversarial Fit failed").toString();
        return false;
    }
    return proc.getExitCode() == 0;
}
} // namespace

bool BuilderAdversarialFitRunner::runFit (const BuilderGraph& graph,
                                           BuilderGraph::Node& node,
                                           const int recordingIndex,
                                           juce::String& errorOut)
{
    if (node.mlDataInputFromNodeId < 0)
    {
        errorOut = "Connect DATA IN (real EEG trials).";
        return false;
    }
    if (node.modelInputFromNodeId < 0)
    {
        errorOut = "Connect GENERATOR MODEL IN (Generative Architecture).";
        return false;
    }
    const auto dataMan = BuilderMlRunner::manifestForNode (graph, node.mlDataInputFromNodeId);
    if (! dataMan.existsAsFile())
    {
        errorOut = "DATA upstream not ready.";
        return false;
    }

    juce::File modelMan;
    if (const auto* src = graph.findNode (node.modelInputFromNodeId))
    {
        if (src->genModelSpecJsonPath.isNotEmpty())
        {
            juce::DynamicObject::Ptr man (new juce::DynamicObject());
            man->setProperty ("kind", "model");
            man->setProperty ("generative", true);
            man->setProperty ("model_spec", src->genModelSpecJsonPath);
            if (src->mlArtifactPath.isNotEmpty())
                man->setProperty ("model", src->mlArtifactPath);
            const auto tmp = BuilderRejectRunner::createPipelineWorkDir (juce::jmax (0, recordingIndex))
                                 .getChildFile ("gen_upstream_" + juce::String (node.id));
            tmp.createDirectory();
            modelMan = tmp.getChildFile ("upstream.json");
            modelMan.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
        }
    }
    if (! modelMan.existsAsFile())
        modelMan = BuilderMlRunner::manifestForNode (graph, node.modelInputFromNodeId);
    if (! modelMan.existsAsFile())
    {
        errorOut = "GENERATOR MODEL upstream not ready — run Generative Architecture first.";
        return false;
    }

    const auto workDir = BuilderRejectRunner::createPipelineWorkDir (juce::jmax (0, recordingIndex))
                             .getChildFile ("adv_fit_" + juce::String (node.id));
    workDir.deleteRecursively();
    workDir.createDirectory();

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("step", "adversarial_fit");
    meta->setProperty ("upstream_manifest", dataMan.getFullPathName());
    meta->setProperty ("upstream_model_manifest", modelMan.getFullPathName());
    juce::DynamicObject::Ptr p (new juce::DynamicObject());
    p->setProperty ("batch_size", node.dlBatchSize);
    p->setProperty ("max_epochs", node.dlMaxEpochs);
    p->setProperty ("learning_rate", (double) node.dlLearningRate);
    p->setProperty ("discriminator_steps", node.genAdvDiscriminatorSteps);
    p->setProperty ("gradient_penalty_weight", (double) node.genAdvGradientPenalty);
    meta->setProperty ("params", juce::var (p.get()));
    workDir.getChildFile ("meta.json").replaceWithText (juce::JSON::toString (juce::var (meta.get()), true));

    if (! runPython (workDir, errorOut))
        return false;

    node.mlArtifactPath = workDir.getChildFile ("artifact_manifest.json").getFullPathName();
    node.genModelTrained = true;
    const auto hist = workDir.getChildFile ("history.json");
    if (hist.existsAsFile())
        node.dlHistoryJsonPath = hist.getFullPathName();
    return true;
}
