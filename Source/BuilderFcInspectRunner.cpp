#include "BuilderFcInspectRunner.h"
#include "BuilderGraphFcInspect.h"
#include "BuilderGraphFunctionalConnectivity.h"
#include "BuilderGraphEegNet.h"
#include "BuilderGraphDeepConvNet.h"
#include "BuilderGraphShallowConvNet.h"
#include "BuilderGraphEegTcNet.h"
#include "BuilderGraphEegConformer.h"
#include "BuilderGraphTSCeption.h"
#include "BuilderGraphEegTransformer.h"
#include "BuilderGraphDl.h"
#include "BuilderMlRunner.h"
#include "BuilderGraphMl.h"
#include "BuilderRejectRunner.h"
#include "SignalStudioPython.h"

namespace BuilderFcInspectRunner
{
namespace
{
juce::int64 fileStampMs (const juce::File& f)
{
    return f.existsAsFile() ? f.getLastModificationTime().toMilliseconds() : 0;
}

juce::File resolveModelManifest (const BuilderGraph& graph, const BuilderGraph::Node& node, const juce::File& workDir)
{
    if (node.modelInputFromNodeId < 0)
        return {};
    juce::File m = BuilderMlRunner::manifestForNode (graph, node.modelInputFromNodeId);
    if (m.existsAsFile())
        return m;

    const auto* src = graph.findNode (node.modelInputFromNodeId);
    if (src == nullptr)
        return {};

    auto wrapSpec = [&] (const juce::String& kind, const juce::String& specPath) -> juce::File
    {
        const auto specFile = juce::File (specPath);
        if (! specFile.existsAsFile())
            return {};
        juce::DynamicObject::Ptr man (new juce::DynamicObject());
        man->setProperty ("kind", kind);
        man->setProperty ("model_spec", specFile.getFullPathName());
        if (src->mlArtifactPath.isNotEmpty())
            man->setProperty ("manifest", src->mlArtifactPath);
        const auto out = workDir.getChildFile ("fc_model_upstream_manifest.json");
        out.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
        return out;
    };

    if (BuilderGraphEegTransformer::isEegTransformerToolNode (*src))
        return wrapSpec ("eeg_transformer_spec", src->eegTransformerModelSpecJsonPath);
    if (BuilderGraphDeepConvNet::isDeepConvNetToolNode (*src))
        return wrapSpec ("deepconvnet_spec", src->deepConvNetModelSpecJsonPath);
    if (BuilderGraphShallowConvNet::isShallowConvNetToolNode (*src))
        return wrapSpec ("shallowconvnet_spec", src->shallowConvNetModelSpecJsonPath);
    if (BuilderGraphEegTcNet::isEegTcNetToolNode (*src))
        return wrapSpec ("eeg_tcnet_spec", src->eegTcNetModelSpecJsonPath);
    if (BuilderGraphEegConformer::isEegConformerToolNode (*src))
        return wrapSpec ("eeg_conformer_spec", src->eegConformerModelSpecJsonPath);
    if (BuilderGraphTSCeption::isTSCeptionToolNode (*src))
        return wrapSpec ("tsception_spec", src->tscModelSpecJsonPath);
    if (BuilderGraphEegNet::isEegNetToolNode (*src))
        return wrapSpec ("eegnet_spec", src->eegNetModelSpecJsonPath);

    return {};
}

bool runPython (const juce::File& script, const juce::File& workDir, juce::String& errorOut)
{
    const auto python = SignalStudioPython::resolveInterpreter();
    if (! script.existsAsFile() || ! python.existsAsFile())
    {
        errorOut = "Python script or interpreter missing.";
        return false;
    }
    juce::StringArray args;
    args.add (python.getFullPathName());
    args.add (script.getFullPathName());
    args.add (workDir.getFullPathName());
    juce::ChildProcess proc;
    if (! proc.start (args))
    {
        errorOut = "Failed to start " + script.getFileName() + ".";
        return false;
    }
    if (! proc.waitForProcessToFinish (180000))
    {
        proc.kill();
        errorOut = script.getFileName() + " timed out.";
        return false;
    }
    const auto resultFile = workDir.getChildFile ("result.json");
    if (resultFile.existsAsFile())
    {
        const auto parsed = juce::JSON::parse (resultFile);
        if (parsed.isObject() && ! (bool) parsed.getProperty ("ok", false))
        {
            errorOut = parsed.getProperty ("error", "FC monitor script failed").toString();
            return false;
        }
    }
    if (proc.getExitCode() != 0)
    {
        errorOut = script.getFileName() + " failed (exit " + juce::String (proc.getExitCode()) + ").";
        return false;
    }
    return true;
}
} // namespace

juce::File resolveScript()
{
    if (const char* env = std::getenv ("SIGNALSTUDIO_FC_MATRIX_MONITOR_SCRIPT"))
    {
        const juce::File f (juce::String::fromUTF8 (env));
        if (f.existsAsFile())
            return f;
    }
    if (const char* scriptsDir = std::getenv ("SIGNALSTUDIO_SCRIPTS_DIR"))
    {
        const juce::File f = juce::File (juce::String::fromUTF8 (scriptsDir))
                                .getChildFile ("fc_matrix_monitor_run.py");
        if (f.existsAsFile())
            return f;
    }
    const juce::File fromProject =
        juce::File::getCurrentWorkingDirectory().getChildFile ("scripts/fc_matrix_monitor_run.py");
    if (fromProject.existsAsFile())
        return fromProject;
    auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
#if JUCE_MAC || JUCE_IOS
    const juce::File bundled = exe.getParentDirectory().getParentDirectory()
                                   .getChildFile ("Resources/scripts/fc_matrix_monitor_run.py");
    if (bundled.existsAsFile())
        return bundled;
    const juce::File devTree = exe.getParentDirectory().getParentDirectory()
                                   .getParentDirectory()
                                   .getParentDirectory()
                                   .getParentDirectory()
                                   .getChildFile ("scripts/fc_matrix_monitor_run.py");
    if (devTree.existsAsFile())
        return devTree;
#endif
    return {};
}

juce::File workDirForMonitor (const juce::File& pipelineWorkDir, const int nodeId)
{
    auto d = pipelineWorkDir.getChildFile ("fc_matrix_inspect_node_" + juce::String (nodeId));
    d.createDirectory();
    return d;
}

bool runMonitor (const BuilderGraph& graph,
                 BuilderGraph::Node& node,
                 const int recordingIndex,
                 juce::String& errorOut)
{
    errorOut.clear();
    const auto mode = BuilderGraphFcInspect::activeInputMode (node);
    if (mode != "model" && mode != "data")
    {
        errorOut = "No MODEL or DATA input.";
        return false;
    }

    const auto pipelineDir = BuilderRejectRunner::createPipelineWorkDir (juce::jmax (0, recordingIndex));
    const auto workDir = workDirForMonitor (pipelineDir, node.id);
    workDir.createDirectory();

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("input_mode", mode);
    meta->setProperty ("node_id", node.id);
    meta->setProperty ("plot_layout_version", 1);

    juce::DynamicObject::Ptr params (new juce::DynamicObject());
    params->setProperty ("view_mode", node.toolInstance.order);
    params->setProperty ("colormap", node.toolInstance.zeroPhase ? "viridis" : "jet");
    params->setProperty ("zoom_pct", juce::jmax (80, (int) std::lround (node.toolInstance.gain)));
    params->setProperty ("plot_width_px", 720);
    params->setProperty ("plot_height_px", 560);
    params->setProperty ("band", "alpha");
    params->setProperty ("fmin", 8.0);
    params->setProperty ("fmax", 13.0);
    meta->setProperty ("params", juce::var (params.get()));

    if (mode == "model")
    {
        const int attnLayer = node.dlFcAttnLayer < 0 ? node.dlNumLayers - 1 : node.dlFcAttnLayer;
        params->setProperty ("attn_layer", attnLayer);
        params->setProperty ("attn_head", node.dlFcAttnHead);
        params->setProperty ("attn_threshold_pct", (double) node.dlFcAttnThresholdPct);

        const auto m = resolveModelManifest (graph, node, workDir);
        if (! m.existsAsFile())
        {
            errorOut = "MODEL upstream has no trained model — Run Fit first.";
            return false;
        }
        meta->setProperty ("model_manifest", m.getFullPathName());
        meta->setProperty ("model_manifest_mtime", (double) fileStampMs (m));

        if (node.mlDataInputFromNodeId >= 0)
        {
            const auto dataMan = BuilderMlRunner::manifestForNode (graph, node.mlDataInputFromNodeId);
            if (dataMan.existsAsFile())
                meta->setProperty ("data_manifest", dataMan.getFullPathName());
        }
        else if (const auto* modelSrc = graph.findNode (node.modelInputFromNodeId))
        {
            if (modelSrc->mlDataInputFromNodeId >= 0)
            {
                const auto dataMan = BuilderMlRunner::manifestForNode (graph, modelSrc->mlDataInputFromNodeId);
                if (dataMan.existsAsFile())
                    meta->setProperty ("data_manifest", dataMan.getFullPathName());
            }
        }
    }
    else
    {
        const auto epochsDir = BuilderGraphMl::resolveEpochsDirForNode (graph, node.id, pipelineDir);
        if (! epochsDir.isDirectory())
        {
            errorOut = "Connect epoching upstream and Run to create epochs.fif.";
            return false;
        }
        meta->setProperty ("epochs_dir", epochsDir.getFullPathName());
        meta->setProperty ("epochs_dir_mtime", (double) fileStampMs (epochsDir.getChildFile ("epochs.fif")));
    }

    const auto metaText = juce::JSON::toString (juce::var (meta.get()), true);
    workDir.getChildFile ("meta.json").replaceWithText (metaText);

    const auto script = resolveScript();
    if (! runPython (script, workDir, errorOut))
        return false;

    const auto parsed = juce::JSON::parse (workDir.getChildFile ("result.json"));
    if (! parsed.isObject() || ! (bool) parsed.getProperty ("ok", false))
    {
        errorOut = parsed.getProperty ("error", "FC matrix monitor failed").toString();
        return false;
    }

    const auto plotPath = parsed.getProperty ("plot_png", "").toString();
    if (plotPath.isEmpty() || ! juce::File (plotPath).existsAsFile())
    {
        errorOut = "FC monitor did not write plot_png.";
        return false;
    }

    node.viewerInspectPlotPath = plotPath;
    const auto fcJson = workDir.getChildFile ("functional_connectivity_monitor.json");
    if (fcJson.existsAsFile())
        node.viewerInspectJsonPath = fcJson.getFullPathName();
    else
        node.viewerInspectJsonPath = workDir.getChildFile ("result.json").getFullPathName();
    node.viewerInspectLastError.clear();
    return true;
}
} // namespace BuilderFcInspectRunner
