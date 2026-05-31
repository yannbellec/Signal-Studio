#include "BuilderFbcspSelectionRunner.h"
#include "BuilderGraphFbcspSelectionViewer.h"
#include "BuilderGraphFbcspClassifier.h"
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
        err = "fbcsp_selection_monitor_run.py or Python missing.";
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
        err = "FBCSP Selection Viewer timed out.";
        return false;
    }
    const auto parsed = juce::JSON::parse (workDir.getChildFile ("result.json"));
    if (parsed.isObject() && ! (bool) parsed.getProperty ("ok", false))
    {
        err = parsed.getProperty ("error", "Viewer failed").toString();
        return false;
    }
    return proc.getExitCode() == 0;
}
} // namespace

bool BuilderFbcspSelectionRunner::runViewer (const BuilderGraph& graph,
                                             BuilderGraph::Node& node,
                                             const int recordingIndex,
                                             juce::String& errorOut)
{
    if (node.modelInputFromNodeId < 0)
    {
        errorOut = "Connect MODEL IN (trained Model Fit after FBCSP pipeline).";
        return false;
    }

    juce::File modelMan = BuilderMlRunner::manifestForNode (graph, node.modelInputFromNodeId);
    if (! modelMan.existsAsFile())
    {
        if (const auto* src = graph.findNode (node.modelInputFromNodeId))
        {
            if (BuilderGraphFbcspClassifier::isFbcspClassifierToolNode (*src)
                && src->fbcspModelSpecJsonPath.isNotEmpty())
            {
                errorOut = "Run Model Fit first to train FBCSP.";
                return false;
            }
        }
        errorOut = "MODEL upstream manifest not ready.";
        return false;
    }

    const auto workDir = BuilderRejectRunner::createPipelineWorkDir (juce::jmax (0, recordingIndex))
                             .getChildFile ("fbcsp_view_" + juce::String (node.id));
    workDir.createDirectory();

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("model_manifest", modelMan.getFullPathName());
    static const char* kSort[] = { "band_order", "importance" };
    juce::DynamicObject::Ptr params (new juce::DynamicObject());
    params->setProperty ("sort_by", kSort[juce::jlimit (0, 1, node.fbcspViewerSortMode)]);
    meta->setProperty ("params", juce::var (params.get()));
    workDir.getChildFile ("meta.json").replaceWithText (juce::JSON::toString (juce::var (meta.get()), true));

    juce::File script = juce::File::getCurrentWorkingDirectory().getChildFile (
        "scripts/fbcsp_selection_monitor_run.py");
#if JUCE_MAC || JUCE_IOS
    if (! script.existsAsFile())
    {
        auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
        script = exe.getParentDirectory().getParentDirectory()
                     .getChildFile ("Resources/scripts/fbcsp_selection_monitor_run.py");
    }
#endif
    if (! runPython (script, workDir, errorOut))
        return false;

    const auto jsonPath = workDir.getChildFile ("fbcsp_selection.json");
    if (! jsonPath.existsAsFile())
    {
        errorOut = "fbcsp_selection.json missing.";
        return false;
    }
    node.fbcspSelectionJsonPath = jsonPath.getFullPathName();
    node.viewerInspectLastError.clear();
    return true;
}
