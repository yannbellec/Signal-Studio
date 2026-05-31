#include "BuilderReconMonitorRunner.h"
#include "BuilderGraphReconMonitor.h"
#include "BuilderMlRunner.h"
#include "BuilderRejectRunner.h"
#include "SignalStudioPython.h"

namespace
{
const char* kOverlayKeys[] = { "superposed", "side_by_side", "residual" };

bool runPython (const juce::File& script, const juce::File& workDir, juce::String& err)
{
    const auto python = SignalStudioPython::resolveInterpreter();
    if (! script.existsAsFile() || ! python.existsAsFile())
    {
        err = "signal_reconstruction_monitor_run.py or Python missing.";
        return false;
    }
    juce::StringArray args;
    args.add (python.getFullPathName());
    args.add (script.getFullPathName());
    args.add (workDir.getFullPathName());
    juce::ChildProcess proc;
    if (! proc.start (args) || ! proc.waitForProcessToFinish (120000))
    {
        proc.kill();
        err = "Reconstruction monitor timed out.";
        return false;
    }
    const auto parsed = juce::JSON::parse (workDir.getChildFile ("result.json"));
    if (parsed.isObject() && ! (bool) parsed.getProperty ("ok", false))
    {
        err = parsed.getProperty ("error", "Monitor failed").toString();
        return false;
    }
    return proc.getExitCode() == 0;
}
} // namespace

bool BuilderReconMonitorRunner::runMonitor (const BuilderGraph& graph,
                                             BuilderGraph::Node& node,
                                             const int recordingIndex,
                                             juce::String& errorOut)
{
    if (node.mlPredInputFromNodeId < 0 || node.mlTargetInputFromNodeId < 0)
    {
        errorOut = "Connect PRED (reconstruction) and TARGET (original signal).";
        return false;
    }

    const auto predMan = BuilderMlRunner::manifestForNode (graph, node.mlPredInputFromNodeId);
    const auto tgtMan = BuilderMlRunner::manifestForNode (graph, node.mlTargetInputFromNodeId);
    if (! predMan.existsAsFile() || ! tgtMan.existsAsFile())
    {
        errorOut = "Upstream manifests not ready — run Predict on test data.";
        return false;
    }

    const auto pipelineDir = BuilderRejectRunner::createPipelineWorkDir (juce::jmax (0, recordingIndex));
    const auto workDir = pipelineDir.getChildFile ("recon_mon_" + juce::String (node.id));
    workDir.createDirectory();

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("pred_manifest", predMan.getFullPathName());
    meta->setProperty ("target_manifest", tgtMan.getFullPathName());
    juce::DynamicObject::Ptr params (new juce::DynamicObject());
    params->setProperty ("channel_index", node.aeReconChannelIndex);
    params->setProperty ("overlay_mode", kOverlayKeys[juce::jlimit (0, 2, node.aeReconOverlayMode)]);
    params->setProperty ("trial_index", node.aeReconTrialIndex);
    meta->setProperty ("params", juce::var (params.get()));
    workDir.getChildFile ("meta.json").replaceWithText (juce::JSON::toString (juce::var (meta.get()), true));

    juce::File script = juce::File::getCurrentWorkingDirectory().getChildFile (
        "scripts/signal_reconstruction_monitor_run.py");
#if JUCE_MAC || JUCE_IOS
    if (! script.existsAsFile())
    {
        auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
        script = exe.getParentDirectory().getParentDirectory()
                     .getChildFile ("Resources/scripts/signal_reconstruction_monitor_run.py");
    }
#endif
    if (! runPython (script, workDir, errorOut))
        return false;

    const auto jsonPath = workDir.getChildFile ("signal_reconstruction.json");
    if (! jsonPath.existsAsFile())
    {
        errorOut = "signal_reconstruction.json missing.";
        return false;
    }
    node.aeReconMonitorJsonPath = jsonPath.getFullPathName();
    node.viewerInspectLastError.clear();
    return true;
}
