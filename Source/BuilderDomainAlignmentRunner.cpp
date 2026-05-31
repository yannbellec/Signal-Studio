#include "BuilderDomainAlignmentRunner.h"
#include "BuilderGraphDomainAlignmentMonitor.h"
#include "BuilderGraphDomainSplitter.h"
#include "BuilderMlRunner.h"
#include "BuilderRejectRunner.h"
#include "SignalStudioPython.h"

namespace
{
juce::File manifestForDomainPort (const BuilderGraph& graph, const int nodeId, const int port)
{
    if (const auto* n = graph.findNode (nodeId))
    {
        if (BuilderGraphDomainSplitter::isDomainSplitterToolNode (*n))
        {
            if (port == 0 && n->daSourceManifestPath.isNotEmpty())
                return juce::File (n->daSourceManifestPath);
            if (port == 1 && n->daTargetManifestPath.isNotEmpty())
                return juce::File (n->daTargetManifestPath);
        }
    }
    return BuilderMlRunner::manifestForNode (graph, nodeId);
}

bool runPython (const juce::File& script, const juce::File& workDir, juce::String& err)
{
    const auto python = SignalStudioPython::resolveInterpreter();
    if (! script.existsAsFile() || ! python.existsAsFile())
    {
        err = "domain_alignment_monitor_run.py or Python missing.";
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
        err = "Domain alignment monitor timed out.";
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

bool BuilderDomainAlignmentRunner::runMonitor (const BuilderGraph& graph,
                                              BuilderGraph::Node& node,
                                              const int recordingIndex,
                                              juce::String& errorOut)
{
    if (node.modelInputFromNodeId < 0)
    {
        errorOut = "Connect MODEL IN (trained Transfer Learning after Fit).";
        return false;
    }
    if (node.mlDataInputFromNodeId < 0 || node.mlDomainTargetDataInputFromNodeId < 0)
    {
        errorOut = "Connect SOURCE DATA and TARGET DATA from Domain Splitter.";
        return false;
    }

    const auto modelMan = BuilderMlRunner::manifestForNode (graph, node.modelInputFromNodeId);
    const auto srcMan = manifestForDomainPort (
        graph, node.mlDataInputFromNodeId, node.mlDataInputSourceOutPort);
    const auto tgtMan = manifestForDomainPort (
        graph, node.mlDomainTargetDataInputFromNodeId, node.mlDomainTargetDataInputSourceOutPort);
    if (! modelMan.existsAsFile() || ! srcMan.existsAsFile() || ! tgtMan.existsAsFile())
    {
        errorOut = "Upstream manifests not ready — run pipeline first.";
        return false;
    }

    const auto pipelineDir = BuilderRejectRunner::createPipelineWorkDir (juce::jmax (0, recordingIndex));
    const auto workDir = pipelineDir.getChildFile ("domain_align_" + juce::String (node.id));
    workDir.createDirectory();

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("model_manifest", modelMan.getFullPathName());
    meta->setProperty ("source_manifest", srcMan.getFullPathName());
    meta->setProperty ("target_manifest", tgtMan.getFullPathName());
    juce::DynamicObject::Ptr params (new juce::DynamicObject());
    const char* kProj[] = { "pca", "umap", "tsne" };
    params->setProperty ("projection", kProj[juce::jlimit (0, 2, node.daProjectionMethod)]);
    params->setProperty ("colorize_by_domain", node.daColorizeByDomain);
    meta->setProperty ("params", juce::var (params.get()));
    workDir.getChildFile ("meta.json").replaceWithText (juce::JSON::toString (juce::var (meta.get()), true));

    juce::File script = juce::File::getCurrentWorkingDirectory().getChildFile (
        "scripts/domain_alignment_monitor_run.py");
#if JUCE_MAC || JUCE_IOS
    if (! script.existsAsFile())
    {
        auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
        script = exe.getParentDirectory().getParentDirectory()
                     .getChildFile ("Resources/scripts/domain_alignment_monitor_run.py");
    }
#endif
    if (! runPython (script, workDir, errorOut))
        return false;

    const auto jsonPath = workDir.getChildFile ("domain_alignment.json");
    if (! jsonPath.existsAsFile())
    {
        errorOut = "domain_alignment.json missing.";
        return false;
    }
    node.daAlignmentMonitorJsonPath = jsonPath.getFullPathName();
    node.viewerInspectLastError.clear();
    return true;
}
