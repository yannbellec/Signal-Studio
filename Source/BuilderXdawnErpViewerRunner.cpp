#include "BuilderXdawnErpViewerRunner.h"
#include "BuilderGraphXdawnErpViewer.h"
#include "BuilderGraphXdawnSpatialFilter.h"
#include "BuilderMlRunner.h"
#include "BuilderRejectRunner.h"
#include "SignalStudioPython.h"

namespace
{
bool runPython (const juce::File& script, const juce::File& workDir, juce::String& err)
{
    const auto python = SignalStudioPython::resolveInterpreter();
    if (! script.existsAsFile() || ! python.existsAsFile())
    {
        err = "xdawn_erp_viewer_run.py or Python missing.";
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
        err = "ERP viewer timed out.";
        return false;
    }
    const auto parsed = juce::JSON::parse (workDir.getChildFile ("result.json"));
    if (parsed.isObject() && ! (bool) parsed.getProperty ("ok", false))
    {
        err = parsed.getProperty ("error", "ERP viewer failed").toString();
        return false;
    }
    return proc.getExitCode() == 0;
}

juce::File resolveModelManifest (const BuilderGraph& graph, const BuilderGraph::Node& node)
{
    if (node.modelInputFromNodeId < 0)
        return {};
    if (const auto* src = graph.findNode (node.modelInputFromNodeId))
    {
        if (BuilderGraphXdawnSpatialFilter::isXdawnSpatialFilterToolNode (*src))
            return BuilderGraphXdawnSpatialFilter::modelManifestFile (*src);
    }
    return BuilderMlRunner::manifestForNode (graph, node.modelInputFromNodeId);
}
} // namespace

bool BuilderXdawnErpViewerRunner::runViewer (const BuilderGraph& graph,
                                             BuilderGraph::Node& node,
                                             const int recordingIndex,
                                             juce::String& errorOut)
{
    if (node.modelInputFromNodeId < 0 || node.mlDataInputFromNodeId < 0)
    {
        errorOut = "Connect MODEL IN (xDAWN filter) and DATA IN (enhanced epochs).";
        return false;
    }

    const auto modelMan = resolveModelManifest (graph, node);
    const auto dataMan = BuilderMlRunner::manifestForNode (graph, node.mlDataInputFromNodeId);
    if (! modelMan.existsAsFile())
    {
        errorOut = "MODEL upstream not ready — Run xDAWN Spatial Filter first.";
        return false;
    }
    if (! dataMan.existsAsFile())
    {
        errorOut = "DATA upstream not ready.";
        return false;
    }

    const auto workDir = BuilderRejectRunner::createPipelineWorkDir (juce::jmax (0, recordingIndex))
                             .getChildFile ("xdawn_erp_" + juce::String (node.id));
    workDir.createDirectory();

    static const char* kDisplay[] = { "raw_cz", "xdawn_filter_1", "xdawn_filter_2", "xdawn_filter_3" };
    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("model_manifest", modelMan.getFullPathName());
    meta->setProperty ("data_manifest", dataMan.getFullPathName());
    juce::DynamicObject::Ptr params (new juce::DynamicObject());
    params->setProperty ("display_channel", kDisplay[juce::jlimit (0, 3, node.xdawnErpDisplayMode)]);
    params->setProperty ("show_baseline", node.xdawnErpShowBaseline);
    params->setProperty ("raw_channel", 0);
    meta->setProperty ("params", juce::var (params.get()));
    workDir.getChildFile ("meta.json").replaceWithText (juce::JSON::toString (juce::var (meta.get()), true));

    juce::File script = juce::File::getCurrentWorkingDirectory().getChildFile (
        "scripts/xdawn_erp_viewer_run.py");
#if JUCE_MAC || JUCE_IOS
    if (! script.existsAsFile())
    {
        auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
        script = exe.getParentDirectory().getParentDirectory()
                     .getChildFile ("Resources/scripts/xdawn_erp_viewer_run.py");
    }
#endif
    if (! runPython (script, workDir, errorOut))
        return false;

    const auto jsonPath = workDir.getChildFile ("xdawn_erp.json");
    if (! jsonPath.existsAsFile())
    {
        errorOut = "xdawn_erp.json missing.";
        return false;
    }
    node.xdawnErpJsonPath = jsonPath.getFullPathName();
    node.viewerInspectLastError.clear();
    return true;
}
