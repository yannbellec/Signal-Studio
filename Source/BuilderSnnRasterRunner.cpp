#include "BuilderSnnRasterRunner.h"
#include "BuilderGraphSnnRasterMonitor.h"
#include "BuilderMlRunner.h"
#include "BuilderRejectRunner.h"
#include "SignalStudioPython.h"

namespace
{
const char* kLayerKeys[] = { "input", "hidden", "output" };

bool runPython (const juce::File& script, const juce::File& workDir, juce::String& err)
{
    const auto python = SignalStudioPython::resolveInterpreter();
    if (! script.existsAsFile() || ! python.existsAsFile())
    {
        err = "snn_raster_monitor_run.py or Python missing.";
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
        err = "SNN raster monitor timed out.";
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

bool BuilderSnnRasterRunner::runMonitor (const BuilderGraph& graph,
                                          BuilderGraph::Node& node,
                                          const int recordingIndex,
                                          juce::String& errorOut)
{
    if (node.modelInputFromNodeId < 0)
    {
        errorOut = "Connect MODEL IN (trained SNN or Predict).";
        return false;
    }
    if (node.mlSpikesInputFromNodeId < 0)
    {
        errorOut = "Connect SPIKES IN (Spike Encoder or Predict trace).";
        return false;
    }

    const auto modelMan = BuilderMlRunner::manifestForNode (graph, node.modelInputFromNodeId);
    const auto spikesMan = BuilderMlRunner::manifestForNode (graph, node.mlSpikesInputFromNodeId);
    if (! spikesMan.existsAsFile())
    {
        errorOut = "SPIKES manifest not ready.";
        return false;
    }

    juce::File traceMan;
    if (modelMan.existsAsFile())
        traceMan = modelMan;

    const auto pipelineDir = BuilderRejectRunner::createPipelineWorkDir (juce::jmax (0, recordingIndex));
    const auto workDir = pipelineDir.getChildFile ("snn_raster_" + juce::String (node.id));
    workDir.createDirectory();

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("model_manifest", modelMan.existsAsFile() ? modelMan.getFullPathName() : juce::String());
    meta->setProperty ("spikes_manifest", spikesMan.getFullPathName());
    if (traceMan.existsAsFile())
        meta->setProperty ("trace_manifest", traceMan.getFullPathName());
    juce::DynamicObject::Ptr params (new juce::DynamicObject());
    params->setProperty ("layer", kLayerKeys[juce::jlimit (0, 2, node.snnRasterLayerIndex)]);
    params->setProperty ("view_mode", node.snnRasterMembraneMode ? "membrane" : "raster");
    params->setProperty ("trial_index", node.snnRasterTrialIndex);
    meta->setProperty ("params", juce::var (params.get()));
    workDir.getChildFile ("meta.json").replaceWithText (juce::JSON::toString (juce::var (meta.get()), true));

    juce::File script = juce::File::getCurrentWorkingDirectory().getChildFile ("scripts/snn_raster_monitor_run.py");
#if JUCE_MAC || JUCE_IOS
    if (! script.existsAsFile())
    {
        auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
        script = exe.getParentDirectory().getParentDirectory()
                     .getChildFile ("Resources/scripts/snn_raster_monitor_run.py");
    }
#endif
    if (! runPython (script, workDir, errorOut))
        return false;

    const auto jsonPath = workDir.getChildFile ("snn_raster.json");
    if (! jsonPath.existsAsFile())
    {
        errorOut = "snn_raster.json missing.";
        return false;
    }
    node.snnRasterMonitorJsonPath = jsonPath.getFullPathName();
    return true;
}
