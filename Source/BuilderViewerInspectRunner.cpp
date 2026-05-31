#include "BuilderViewerInspectRunner.h"
#include "BuilderGraphViewerInspect.h"
#include "BuilderGraphViewerInspectMonitor.h"
#include "BuilderGraphPsd.h"
#include "BuilderGraphDl.h"
#include "BuilderGraphEegNet.h"
#include "BuilderGraphDeepConvNet.h"
#include "BuilderGraphShallowConvNet.h"
#include "BuilderGraphEegTcNet.h"
#include "BuilderGraphEegConformer.h"
#include "BuilderGraphTSCeption.h"
#include "BuilderGraphEegTransformer.h"
#include "BuilderMlRunner.h"
#include "BuilderRejectRunner.h"
#include "SignalStudioPython.h"

namespace BuilderViewerInspectRunner
{
namespace
{
juce::File scriptFromEnv (const char* envKey, const char* bundledName)
{
    if (const char* env = std::getenv (envKey))
    {
        const juce::File f (juce::String::fromUTF8 (env));
        if (f.existsAsFile())
            return f;
    }
    const juce::File fromProject = juce::File::getCurrentWorkingDirectory().getChildFile ("scripts").getChildFile (bundledName);
    if (fromProject.existsAsFile())
        return fromProject;
    auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
#if JUCE_MAC || JUCE_IOS
    const juce::File bundled = exe.getParentDirectory().getParentDirectory()
                                   .getChildFile ("Resources/scripts").getChildFile (bundledName);
    if (bundled.existsAsFile())
        return bundled;
#endif
    return {};
}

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

    if (BuilderGraphEegNet::isEegNetToolNode (*src) && src->eegNetModelSpecJsonPath.isNotEmpty())
    {
        const auto specFile = juce::File (src->eegNetModelSpecJsonPath);
        if (! specFile.existsAsFile())
            return {};
        juce::DynamicObject::Ptr man (new juce::DynamicObject());
        man->setProperty ("kind", "eegnet_spec");
        man->setProperty ("model_spec", specFile.getFullPathName());
        if (src->mlArtifactPath.isNotEmpty())
            man->setProperty ("manifest", src->mlArtifactPath);
        const auto out = workDir.getChildFile ("eegnet_upstream_manifest.json");
        out.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
        return out;
    }

    if (BuilderGraphDeepConvNet::isDeepConvNetToolNode (*src) && src->deepConvNetModelSpecJsonPath.isNotEmpty())
    {
        const auto specFile = juce::File (src->deepConvNetModelSpecJsonPath);
        if (! specFile.existsAsFile())
            return {};
        juce::DynamicObject::Ptr man (new juce::DynamicObject());
        man->setProperty ("kind", "deepconvnet_spec");
        man->setProperty ("model_spec", specFile.getFullPathName());
        if (src->mlArtifactPath.isNotEmpty())
            man->setProperty ("manifest", src->mlArtifactPath);
        const auto out = workDir.getChildFile ("deepconvnet_upstream_manifest.json");
        out.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
        return out;
    }

    if (BuilderGraphShallowConvNet::isShallowConvNetToolNode (*src) && src->shallowConvNetModelSpecJsonPath.isNotEmpty())
    {
        const auto specFile = juce::File (src->shallowConvNetModelSpecJsonPath);
        if (! specFile.existsAsFile())
            return {};
        juce::DynamicObject::Ptr man (new juce::DynamicObject());
        man->setProperty ("kind", "shallowconvnet_spec");
        man->setProperty ("model_spec", specFile.getFullPathName());
        if (src->mlArtifactPath.isNotEmpty())
            man->setProperty ("manifest", src->mlArtifactPath);
        const auto out = workDir.getChildFile ("shallowconvnet_upstream_manifest.json");
        out.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
        return out;
    }

    if (BuilderGraphEegTcNet::isEegTcNetToolNode (*src) && src->eegTcNetModelSpecJsonPath.isNotEmpty())
    {
        const auto specFile = juce::File (src->eegTcNetModelSpecJsonPath);
        if (! specFile.existsAsFile())
            return {};
        juce::DynamicObject::Ptr man (new juce::DynamicObject());
        man->setProperty ("kind", "eeg_tcnet_spec");
        man->setProperty ("model_spec", specFile.getFullPathName());
        if (src->mlArtifactPath.isNotEmpty())
            man->setProperty ("manifest", src->mlArtifactPath);
        const auto out = workDir.getChildFile ("eeg_tcnet_upstream_manifest.json");
        out.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
        return out;
    }

    if (BuilderGraphEegConformer::isEegConformerToolNode (*src) && src->eegConformerModelSpecJsonPath.isNotEmpty())
    {
        const auto specFile = juce::File (src->eegConformerModelSpecJsonPath);
        if (! specFile.existsAsFile())
            return {};
        juce::DynamicObject::Ptr man (new juce::DynamicObject());
        man->setProperty ("kind", "eeg_conformer_spec");
        man->setProperty ("model_spec", specFile.getFullPathName());
        if (src->mlArtifactPath.isNotEmpty())
            man->setProperty ("manifest", src->mlArtifactPath);
        const auto out = workDir.getChildFile ("eeg_conformer_upstream_manifest.json");
        out.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
        return out;
    }

    if (BuilderGraphTSCeption::isTSCeptionToolNode (*src) && src->tscModelSpecJsonPath.isNotEmpty())
    {
        const auto specFile = juce::File (src->tscModelSpecJsonPath);
        if (! specFile.existsAsFile())
            return {};
        juce::DynamicObject::Ptr man (new juce::DynamicObject());
        man->setProperty ("kind", "tsception_spec");
        man->setProperty ("model_spec", specFile.getFullPathName());
        if (src->mlArtifactPath.isNotEmpty())
            man->setProperty ("manifest", src->mlArtifactPath);
        const auto out = workDir.getChildFile ("tsception_upstream_manifest.json");
        out.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
        return out;
    }

    if (BuilderGraphEegTransformer::isEegTransformerToolNode (*src) && src->eegTransformerModelSpecJsonPath.isNotEmpty())
    {
        const auto specFile = juce::File (src->eegTransformerModelSpecJsonPath);
        if (! specFile.existsAsFile())
            return {};
        juce::DynamicObject::Ptr man (new juce::DynamicObject());
        man->setProperty ("kind", "eeg_transformer_spec");
        man->setProperty ("model_spec", specFile.getFullPathName());
        if (src->mlArtifactPath.isNotEmpty())
            man->setProperty ("manifest", src->mlArtifactPath);
        const auto out = workDir.getChildFile ("eeg_transformer_upstream_manifest.json");
        out.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
        return out;
    }

    return {};
}

juce::File resolveDataManifest (const BuilderGraph& graph, const BuilderGraph::Node& node)
{
    if (node.mlDataInputFromNodeId < 0)
        return {};
    return BuilderMlRunner::manifestForNode (graph, node.mlDataInputFromNodeId);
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
    if (! proc.waitForProcessToFinish (120000))
    {
        proc.kill();
        errorOut = script.getFileName() + " timed out.";
        return false;
    }

    const int code = proc.getExitCode();
    const auto resultFile = workDir.getChildFile ("result.json");
    if (resultFile.existsAsFile())
    {
        const auto parsed = juce::JSON::parse (resultFile);
        if (parsed.isObject() && ! (bool) parsed.getProperty ("ok", false))
        {
            errorOut = parsed.getProperty ("error", "Monitor script failed").toString();
            return false;
        }
    }
    if (code != 0)
    {
        if (errorOut.isEmpty())
            errorOut = script.getFileName() + " failed (exit " + juce::String (code) + ").";
        return false;
    }
    return true;
}

bool applyResultToNode (BuilderGraph::Node& node, const juce::File& workDir, juce::String& errorOut)
{
    const auto resultFile = workDir.getChildFile ("result.json");
    const auto parsed = juce::JSON::parse (resultFile);
    if (! parsed.isObject() || ! (bool) parsed.getProperty ("ok", false))
    {
        errorOut = parsed.getProperty ("error", "Invalid monitor result").toString();
        return false;
    }

    const auto plotPath = parsed.getProperty ("plot_png", "").toString();
    if (plotPath.isEmpty() || ! juce::File (plotPath).existsAsFile())
    {
        errorOut = "Monitor script did not write plot_png.";
        return false;
    }

    node.viewerInspectPlotPath = plotPath;
    node.viewerInspectJsonPath = resultFile.getFullPathName();
    node.viewerInspectLastError.clear();
    return true;
}
} // namespace

juce::File resolveTopoScript()
{
    return scriptFromEnv ("SIGNALSTUDIO_TOPO_MONITOR_SCRIPT", "topo_monitor_run.py");
}

juce::File resolvePsdScript()
{
    return scriptFromEnv ("SIGNALSTUDIO_PSD_MONITOR_SCRIPT", "psd_monitor_run.py");
}

juce::File workDirForMonitor (const juce::File& pipelineWorkDir, const int nodeId)
{
    auto d = pipelineWorkDir.getChildFile ("viewer_inspect_node_" + juce::String (nodeId));
    d.createDirectory();
    return d;
}

juce::String buildMetaJson (const BuilderGraph& graph,
                            const BuilderGraph::Node& node,
                            const juce::File& workDir,
                            juce::String& errorOut)
{
    errorOut.clear();
    const auto mode = BuilderGraphViewerInspect::activeInputMode (node);
    if (mode != "model" && mode != "data")
    {
        errorOut = "No MODEL or DATA input.";
        return {};
    }

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("source", mode);
    meta->setProperty ("node_id", node.id);
    meta->setProperty ("plot_layout_version", 4);
    if (BuilderGraphViewerInspect::isTopoInspectMonitor (node))
    {
        meta->setProperty ("colormap", BuilderGraphViewerInspectMonitor::colormapName (node));
        meta->setProperty ("contours", BuilderGraphViewerInspectMonitor::contourCount (node));
    }
    if (BuilderGraphViewerInspect::isTopoInspectMonitor (node))
        meta->setProperty ("monitor", "topo");
    else
        meta->setProperty ("monitor", "psd");

    if (mode == "model")
    {
        const auto m = resolveModelManifest (graph, node, workDir);
        if (! m.existsAsFile())
        {
            errorOut = "MODEL upstream has no trained model manifest yet — Run Fit or EEGNet first.";
            return {};
        }
        meta->setProperty ("upstream_model_manifest", m.getFullPathName());
        meta->setProperty ("upstream_model_manifest_mtime", (double) fileStampMs (m));
        if (node.modelInputFromNodeId >= 0)
            meta->setProperty ("model_input_node_id", node.modelInputFromNodeId);
    }
    else
    {
        const auto m = resolveDataManifest (graph, node);
        if (! m.existsAsFile())
        {
            errorOut = "DATA upstream not executed yet — Run ML pipeline first.";
            return {};
        }
        meta->setProperty ("upstream_manifest", m.getFullPathName());
        meta->setProperty ("upstream_manifest_mtime", (double) fileStampMs (m));
        meta->setProperty ("data_port", node.mlDataInputSourceOutPort);
        if (node.mlDataInputFromNodeId >= 0)
            meta->setProperty ("data_input_node_id", node.mlDataInputFromNodeId);
    }

    if (BuilderGraphViewerInspect::isPsdInspectMonitor (node))
    {
        const auto opts = BuilderGraphPsd::renderOptionsForNode (node);
        meta->setProperty ("fft_size", opts.fftSize);
        meta->setProperty ("overlap_percent", opts.overlapPercent);
        meta->setProperty ("fmax", (double) opts.fMaxHz);
        meta->setProperty ("window_type", opts.windowType);
    }

    return juce::JSON::toString (juce::var (meta.get()), true);
}

bool cachedPlotIsCurrent (const BuilderGraph::Node& node,
                          const juce::File& workDir,
                          const juce::String& metaText)
{
    if (metaText.isEmpty())
        return false;

    const auto metaPath = workDir.getChildFile ("meta.json");
    const auto plotPath = workDir.getChildFile ("plot.png");

    if (! metaPath.existsAsFile() || metaPath.loadFileAsString() != metaText)
        return false;
    if (! plotPath.existsAsFile())
        return false;

    if (node.viewerInspectPlotPath.isNotEmpty())
    {
        const juce::File cached (node.viewerInspectPlotPath);
        if (cached == plotPath || cached.existsAsFile())
            return true;
    }

    return true;
}

bool runMonitor (const BuilderGraph& graph,
                 BuilderGraph::Node& node,
                 const int recordingIndex,
                 juce::String& errorOut)
{
    errorOut.clear();
    const auto pipelineDir = BuilderRejectRunner::createPipelineWorkDir (juce::jmax (0, recordingIndex));
    const auto workDir = workDirForMonitor (pipelineDir, node.id);

    juce::String metaErr;
    const auto metaText = buildMetaJson (graph, node, workDir, metaErr);
    if (metaText.isEmpty())
    {
        errorOut = metaErr;
        return false;
    }

    const auto metaPath = workDir.getChildFile ("meta.json");
    const auto plotPath = workDir.getChildFile ("plot.png");

    if (cachedPlotIsCurrent (node, workDir, metaText))
    {
        node.viewerInspectPlotPath = plotPath.getFullPathName();
        if (const auto resultFile = workDir.getChildFile ("result.json"); resultFile.existsAsFile())
            node.viewerInspectJsonPath = resultFile.getFullPathName();
        node.viewerInspectLastError.clear();
        return true;
    }

    metaPath.replaceWithText (metaText);

    const auto script = BuilderGraphViewerInspect::isTopoInspectMonitor (node) ? resolveTopoScript()
                                                                                : resolvePsdScript();
    if (! runPython (script, workDir, errorOut))
        return false;

    return applyResultToNode (node, workDir, errorOut);
}
} // namespace BuilderViewerInspectRunner
