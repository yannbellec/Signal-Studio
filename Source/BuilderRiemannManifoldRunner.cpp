#include "BuilderRiemannManifoldRunner.h"
#include "BuilderGraphRiemannManifold.h"
#include "BuilderGraphRiemann.h"
#include "BuilderGraphMl.h"
#include "BuilderMlRunner.h"
#include "BuilderRejectRunner.h"
#include "SignalStudioPython.h"

namespace
{
juce::File resolveTargetFromDataUpstream (const BuilderGraph& graph, const juce::File& dataManifest)
{
    const auto parsed = juce::JSON::parse (dataManifest);
    if (! parsed.isObject())
        return {};
    const auto kind = parsed.getProperty ("kind", juce::var()).toString();
    if (kind != "split" && kind != "scaled_split")
        return {};

    for (const auto& n : graph.getNodes())
    {
        if (BuilderGraphMl::cardKind (n) != BuilderGraphMl::CardKind::trainTestSplit)
            continue;
        const auto m = BuilderMlRunner::manifestForNode (graph, n.id);
        if (m == dataManifest)
            return BuilderMlRunner::manifestForNode (graph, n.mlTargetInputFromNodeId);
    }
    return {};
}

bool runPython (const juce::File& script, const juce::File& workDir, juce::String& errorOut)
{
    const auto python = SignalStudioPython::resolveInterpreter();
    if (! script.existsAsFile() || ! python.existsAsFile())
    {
        errorOut = "riemann_manifold_monitor_run.py or Python missing.";
        return false;
    }
    juce::StringArray args;
    args.add (python.getFullPathName());
    args.add (script.getFullPathName());
    args.add (workDir.getFullPathName());
    juce::ChildProcess proc;
    if (! proc.start (args))
    {
        errorOut = "Failed to start manifold monitor script.";
        return false;
    }
    if (! proc.waitForProcessToFinish (180000))
    {
        proc.kill();
        errorOut = "Manifold monitor script timed out.";
        return false;
    }
    const auto resultFile = workDir.getChildFile ("result.json");
    if (resultFile.existsAsFile())
    {
        const auto parsed = juce::JSON::parse (resultFile);
        if (parsed.isObject() && ! (bool) parsed.getProperty ("ok", false))
        {
            errorOut = parsed.getProperty ("error", "Manifold monitor failed").toString();
            return false;
        }
    }
    return proc.getExitCode() == 0;
}
} // namespace

juce::File BuilderRiemannManifoldRunner::resolveScript()
{
    const juce::File fromProject =
        juce::File::getCurrentWorkingDirectory().getChildFile ("scripts/riemann_manifold_monitor_run.py");
    if (fromProject.existsAsFile())
        return fromProject;
    auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
#if JUCE_MAC || JUCE_IOS
    const juce::File bundled = exe.getParentDirectory().getParentDirectory()
                                   .getChildFile ("Resources/scripts/riemann_manifold_monitor_run.py");
    if (bundled.existsAsFile())
        return bundled;
#endif
    return {};
}

bool BuilderRiemannManifoldRunner::runMonitor (const BuilderGraph& graph,
                                               BuilderGraph::Node& node,
                                               const int recordingIndex,
                                               juce::String& errorOut)
{
    errorOut.clear();
    if (! BuilderGraphRiemannManifold::isRiemannManifoldMonitorToolNode (node))
    {
        errorOut = "Not a Riemannian Manifold Viewer.";
        return false;
    }
    if (node.mlDataInputFromNodeId < 0)
    {
        errorOut = "Connect DATA IN (covariance stack from Split train port).";
        return false;
    }

    const auto dataMan = BuilderMlRunner::manifestForNode (graph, node.mlDataInputFromNodeId);
    if (! dataMan.existsAsFile())
    {
        errorOut = "DATA upstream not executed yet.";
        return false;
    }

    const auto pipelineDir = BuilderRejectRunner::createPipelineWorkDir (juce::jmax (0, recordingIndex));
    const auto workDir = pipelineDir.getChildFile ("riemann_manifold_node_" + juce::String (node.id));
    workDir.createDirectory();

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("data_manifest", dataMan.getFullPathName());

    juce::File targetMan = resolveTargetFromDataUpstream (graph, dataMan);
    if (targetMan.existsAsFile())
        meta->setProperty ("target_manifest", targetMan.getFullPathName());

    if (node.modelInputFromNodeId >= 0)
    {
        juce::File modelMan = BuilderMlRunner::manifestForNode (graph, node.modelInputFromNodeId);
        if (! modelMan.existsAsFile())
        {
            if (const auto* src = graph.findNode (node.modelInputFromNodeId))
            {
                if (BuilderGraphRiemann::isRiemannClassifierToolNode (*src)
                    && src->riemannModelSpecJsonPath.isNotEmpty())
                {
                    juce::DynamicObject::Ptr man (new juce::DynamicObject());
                    man->setProperty ("kind", "model");
                    man->setProperty ("trained", false);
                    man->setProperty ("model_spec", src->riemannModelSpecJsonPath);
                    modelMan = workDir.getChildFile ("riemann_model_upstream.json");
                    modelMan.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
                }
            }
        }
        if (modelMan.existsAsFile())
            meta->setProperty ("model_manifest", modelMan.getFullPathName());
    }

    juce::DynamicObject::Ptr params (new juce::DynamicObject());
    params->setProperty ("view_mode", node.riemannManifoldViewMode);
    params->setProperty ("show_means", node.riemannManifoldShowMeans);
    if (const auto* riemannSrc = graph.findNode (node.modelInputFromNodeId))
    {
        if (BuilderGraphRiemann::isRiemannClassifierToolNode (*riemannSrc))
        {
            static const char* metrics[] = { "riemann", "logeuclid", "kullback" };
            const int mi = juce::jlimit (0, 2, riemannSrc->riemannMetric);
            params->setProperty ("metric", metrics[(size_t) mi]);
        }
    }
    meta->setProperty ("params", juce::var (params.get()));
    workDir.getChildFile ("meta.json").replaceWithText (juce::JSON::toString (juce::var (meta.get()), true));

    const auto script = resolveScript();
    if (! runPython (script, workDir, errorOut))
        return false;

    const auto jsonOut = workDir.getChildFile ("riemann_manifold_monitor.json");
    if (! jsonOut.existsAsFile())
    {
        errorOut = "riemann_manifold_monitor.json missing.";
        return false;
    }
    node.viewerInspectJsonPath = jsonOut.getFullPathName();
    node.viewerInspectLastError.clear();
    return true;
}
