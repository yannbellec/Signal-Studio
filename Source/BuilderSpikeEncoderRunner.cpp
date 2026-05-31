#include "BuilderSpikeEncoderRunner.h"
#include "BuilderGraphSpikeEncoder.h"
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
        script = exe.getParentDirectory().getParentDirectory()
                     .getChildFile ("Resources/scripts/dl_pipeline_run.py");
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
    if (! proc.start (args) || ! proc.waitForProcessToFinish (180000))
    {
        proc.kill();
        err = "Spike encode timed out.";
        return false;
    }
    const auto parsed = juce::JSON::parse (workDir.getChildFile ("result.json"));
    if (parsed.isObject() && ! (bool) parsed.getProperty ("ok", false))
    {
        err = parsed.getProperty ("error", "Spike encode failed").toString();
        return false;
    }
    return proc.getExitCode() == 0;
}
} // namespace

bool BuilderSpikeEncoderRunner::runEncoder (const BuilderGraph& graph,
                                             BuilderGraph::Node& node,
                                             const int recordingIndex,
                                             juce::String& errorOut)
{
    if (node.mlDataInputFromNodeId < 0)
    {
        errorOut = "Connect DATA IN (Epochs Tensorizer).";
        return false;
    }
    const auto dataMan = BuilderMlRunner::manifestForNode (graph, node.mlDataInputFromNodeId);
    if (! dataMan.existsAsFile())
    {
        errorOut = "DATA upstream not ready — run Tensorizer first.";
        return false;
    }

    const auto pipelineDir = BuilderRejectRunner::createPipelineWorkDir (juce::jmax (0, recordingIndex));
    const auto workDir = pipelineDir.getChildFile ("spike_enc_" + juce::String (node.id));
    workDir.deleteRecursively();
    workDir.createDirectory();

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("step", "spike_encode");
    meta->setProperty ("upstream_manifest", dataMan.getFullPathName());
    juce::DynamicObject::Ptr params (new juce::DynamicObject());
    params->setProperty ("encoding", BuilderGraphSpikeEncoder::encodingKeyForNode (node));
    params->setProperty ("time_step_ms", (double) BuilderGraphSpikeEncoder::timeStepMsFromIndex (node.snnTimeStepIndex));
    params->setProperty ("firing_threshold", (double) node.snnFiringThreshold);
    meta->setProperty ("params", juce::var (params.get()));
    workDir.getChildFile ("meta.json").replaceWithText (juce::JSON::toString (juce::var (meta.get()), true));

    if (! runPython (workDir, errorOut))
        return false;

    const auto manFile = workDir.getChildFile ("artifact_manifest.json");
    if (! manFile.existsAsFile())
    {
        errorOut = "Spike encoder manifest missing.";
        return false;
    }
    node.snnSpikesManifestPath = manFile.getFullPathName();
    node.mlArtifactPath = manFile.getFullPathName();
    return true;
}
