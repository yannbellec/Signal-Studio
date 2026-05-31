#include "BuilderGraphStructureViewerRunner.h"
#include "BuilderGraphGraphStructureViewer.h"
#include "BuilderGraphGnn.h"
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
        err = "graph_structure_viewer_run.py or Python missing.";
        return false;
    }
    juce::StringArray args;
    args.add (python.getFullPathName());
    args.add (script.getFullPathName());
    args.add (workDir.getFullPathName());
    juce::ChildProcess proc;
    if (! proc.start (args))
    {
        err = "Failed to start graph structure viewer.";
        return false;
    }
    if (! proc.waitForProcessToFinish (120000))
    {
        proc.kill();
        err = "Graph structure viewer timed out.";
        return false;
    }
    const auto parsed = juce::JSON::parse (workDir.getChildFile ("result.json"));
    if (parsed.isObject() && ! (bool) parsed.getProperty ("ok", false))
    {
        err = parsed.getProperty ("error", "Graph viewer failed").toString();
        return false;
    }
    return proc.getExitCode() == 0;
}
} // namespace

juce::File BuilderGraphStructureViewerRunner::resolveScript()
{
    const juce::File fromProject =
        juce::File::getCurrentWorkingDirectory().getChildFile ("scripts/graph_structure_viewer_run.py");
    if (fromProject.existsAsFile())
        return fromProject;
    auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
#if JUCE_MAC || JUCE_IOS
    const juce::File bundled = exe.getParentDirectory().getParentDirectory()
                                   .getChildFile ("Resources/scripts/graph_structure_viewer_run.py");
    if (bundled.existsAsFile())
        return bundled;
#endif
    return {};
}

bool BuilderGraphStructureViewerRunner::runMonitor (const BuilderGraph& graph,
                                                     BuilderGraph::Node& node,
                                                     const int recordingIndex,
                                                     juce::String& errorOut)
{
    if (node.mlGraphInputFromNodeId < 0)
    {
        errorOut = "Connect GRAPH IN (Graph Adjacency Builder).";
        return false;
    }

    const auto graphMan = BuilderMlRunner::manifestForNode (graph, node.mlGraphInputFromNodeId);
    if (! graphMan.existsAsFile())
    {
        errorOut = "GRAPH upstream not ready — run Graph Adjacency Builder.";
        return false;
    }

    const auto pipelineDir = BuilderRejectRunner::createPipelineWorkDir (juce::jmax (0, recordingIndex));
    const auto workDir = pipelineDir.getChildFile ("graph_structure_" + juce::String (node.id));
    workDir.createDirectory();

    static const char* kLayoutKeys[] = { "3d_cap", "2d_topo", "force_directed" };

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("graph_manifest", graphMan.getFullPathName());
    juce::DynamicObject::Ptr params (new juce::DynamicObject());
    params->setProperty ("layout", kLayoutKeys[juce::jlimit (0, 2, node.gnnGraphLayoutMode)]);
    params->setProperty ("edge_threshold", (double) node.gnnGraphEdgeThreshold);
    params->setProperty ("show_labels", node.gnnGraphShowLabels);
    meta->setProperty ("params", juce::var (params.get()));
    workDir.getChildFile ("meta.json").replaceWithText (juce::JSON::toString (juce::var (meta.get()), true));

    if (! runPython (resolveScript(), workDir, errorOut))
        return false;

    const auto jsonPath = workDir.getChildFile ("graph_structure.json");
    if (! jsonPath.existsAsFile())
    {
        errorOut = "graph_structure.json missing.";
        return false;
    }
    node.gnnGraphStructureJsonPath = jsonPath.getFullPathName();
    node.viewerInspectLastError.clear();
    return true;
}
