#include "BuilderSyntheticInspectorRunner.h"
#include "BuilderGraphSyntheticInspector.h"
#include "BuilderGraphSyntheticInjector.h"
#include "BuilderDlRunner.h"
#include "BuilderRejectRunner.h"
#include "SignalStudioPython.h"

namespace
{
juce::File manifestForSyntheticPort (const BuilderGraph& graph, const int nodeId, const int port)
{
    if (const auto* n = graph.findNode (nodeId))
    {
        if (BuilderGraphSyntheticInjector::isSyntheticInjectorToolNode (*n))
        {
            if (port == 0 && n->genAugmentedManifestPath.isNotEmpty())
                return juce::File (n->genAugmentedManifestPath);
            if (port == 1 && n->genSyntheticManifestPath.isNotEmpty())
                return juce::File (n->genSyntheticManifestPath);
        }
    }
    return BuilderDlRunner::manifestForDataPort (graph, nodeId, port);
}

bool runPython (const juce::File& script, const juce::File& workDir, juce::String& err)
{
    const auto python = SignalStudioPython::resolveInterpreter();
    if (! script.existsAsFile() || ! python.existsAsFile())
    {
        err = "synthetic_eeg_inspector_run.py or Python missing.";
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
        err = "Synthetic EEG Inspector timed out.";
        return false;
    }
    const auto parsed = juce::JSON::parse (workDir.getChildFile ("result.json"));
    if (parsed.isObject() && ! (bool) parsed.getProperty ("ok", false))
    {
        err = parsed.getProperty ("error", "Inspector failed").toString();
        return false;
    }
    return proc.getExitCode() == 0;
}
} // namespace

bool BuilderSyntheticInspectorRunner::runInspector (const BuilderGraph& graph,
                                                    BuilderGraph::Node& node,
                                                    const int recordingIndex,
                                                    juce::String& errorOut)
{
    if (node.mlDataInputFromNodeId < 0 || node.mlSyntheticDataInputFromNodeId < 0)
    {
        errorOut = "Connect REAL DATA and SYNTHETIC DATA.";
        return false;
    }

    const auto realMan = BuilderDlRunner::manifestForDataPort (
        graph, node.mlDataInputFromNodeId, node.mlDataInputSourceOutPort);
    const auto synthMan = manifestForSyntheticPort (
        graph, node.mlSyntheticDataInputFromNodeId, node.mlSyntheticDataInputSourceOutPort);
    if (! realMan.existsAsFile() || ! synthMan.existsAsFile())
    {
        errorOut = "Upstream manifests not ready — run Tensorizer and Synthetic Injector.";
        return false;
    }

    const auto workDir = BuilderRejectRunner::createPipelineWorkDir (juce::jmax (0, recordingIndex))
                             .getChildFile ("synth_inspect_" + juce::String (node.id));
    workDir.createDirectory();

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("real_manifest", realMan.getFullPathName());
    meta->setProperty ("synthetic_manifest", synthMan.getFullPathName());
    juce::DynamicObject::Ptr params (new juce::DynamicObject());
    params->setProperty ("view_mode", BuilderGraphSyntheticInspector::viewModeKey (node));
    params->setProperty ("compute_fid", node.genInspectorComputeFid);
    meta->setProperty ("params", juce::var (params.get()));
    workDir.getChildFile ("meta.json").replaceWithText (juce::JSON::toString (juce::var (meta.get()), true));

    juce::File script = juce::File::getCurrentWorkingDirectory().getChildFile (
        "scripts/synthetic_eeg_inspector_run.py");
#if JUCE_MAC || JUCE_IOS
    if (! script.existsAsFile())
    {
        auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
        script = exe.getParentDirectory().getParentDirectory()
                     .getChildFile ("Resources/scripts/synthetic_eeg_inspector_run.py");
    }
#endif
    if (! runPython (script, workDir, errorOut))
        return false;

    const auto jsonPath = workDir.getChildFile ("synthetic_inspector.json");
    if (! jsonPath.existsAsFile())
    {
        errorOut = "synthetic_inspector.json missing.";
        return false;
    }
    node.genInspectorJsonPath = jsonPath.getFullPathName();
    const auto parsed = juce::JSON::parse (jsonPath);
    if (parsed.isObject() && (bool) parsed.getProperty ("fid_computed", false))
        node.genInspectorFidScore = (float) (double) parsed.getProperty ("fid", -1.0);
    node.genInspectorComputeFid = false;
    node.viewerInspectLastError.clear();
    return true;
}
