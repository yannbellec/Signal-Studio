#include "BuilderRocAucRunner.h"
#include "BuilderGraphRocAucMonitor.h"
#include "BuilderGraphDl.h"
#include "BuilderDlRunner.h"
#include "BuilderMlRunner.h"
#include "SignalStudioPython.h"

namespace
{
bool runPython (const juce::File& workDir, juce::String& err)
{
    const auto script = BuilderRocAucRunner::resolveRocScript();
    if (! script.existsAsFile())
    {
        err = "ml_roc_auc.py not found.";
        return false;
    }
    const auto python = SignalStudioPython::resolveInterpreter();
    if (! python.existsAsFile())
    {
        err = "Python interpreter not found.";
        return false;
    }
    juce::StringArray args;
    args.add (python.getFullPathName());
    args.add (script.getFullPathName());
    args.add (workDir.getFullPathName());
    juce::ChildProcess proc;
    if (! proc.start (args))
    {
        err = "Failed to start ml_roc_auc.py.";
        return false;
    }
    if (! proc.waitForProcessToFinish (120000))
    {
        proc.kill();
        err = "ml_roc_auc.py timed out.";
        return false;
    }
    if (proc.getExitCode() != 0)
    {
        err = "ml_roc_auc.py exit " + juce::String (proc.getExitCode());
        const auto out = proc.readAllProcessOutput().trim();
        if (out.isNotEmpty())
            err += ": " + out;
        return false;
    }
    return true;
}

juce::File manifestForNode (const BuilderGraph& graph, const int nodeId)
{
    if (const auto* n = graph.findNode (nodeId))
    {
        if (BuilderGraphDl::cardKind (*n) == BuilderGraphDl::CardKind::neuralNetPredict)
            return BuilderDlRunner::manifestForNode (graph, nodeId);
        if (n->mlArtifactPath.isNotEmpty())
            return juce::File (n->mlArtifactPath);
    }
    return BuilderMlRunner::manifestForNode (graph, nodeId);
}
} // namespace

namespace BuilderRocAucRunner
{
juce::File resolveRocScript()
{
    const juce::File fromProject = juce::File::getCurrentWorkingDirectory()
                                       .getChildFile ("scripts/ml_roc_auc.py");
    if (fromProject.existsAsFile())
        return fromProject;
    auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
#if JUCE_MAC || JUCE_IOS
    const juce::File bundled = exe.getParentDirectory().getParentDirectory()
                                   .getChildFile ("Resources/scripts/ml_roc_auc.py");
    if (bundled.existsAsFile())
        return bundled;
#endif
    return {};
}

juce::File workDirForMonitor (const juce::File& pipelineWorkDir, const int nodeId)
{
    auto d = pipelineWorkDir.getChildFile ("roc_auc_" + juce::String (nodeId));
    d.createDirectory();
    return d;
}

RunResult ensureRocAucJson (const BuilderGraph& graph, BuilderGraph::Node& node,
                            const juce::File& pipelineWorkDir)
{
    RunResult r;
    if (! BuilderGraphRocAucMonitor::isRocAucMonitorToolNode (node))
    {
        r.error = "Not an ROC & AUC Monitor.";
        return r;
    }

    if (node.mlPredInputFromNodeId < 0 || node.mlTargetInputFromNodeId < 0)
    {
        r.error = "Connect PRED and TRUTH inputs.";
        return r;
    }

    const auto predMan = manifestForNode (graph, node.mlPredInputFromNodeId);
    const auto truthMan = manifestForNode (graph, node.mlTargetInputFromNodeId);
    if (! predMan.existsAsFile())
    {
        r.error = "PRED upstream not executed (Run Model Predict).";
        return r;
    }
    if (! truthMan.existsAsFile())
    {
        r.error = "TRUTH upstream not executed (Run Train/Test Split).";
        return r;
    }

    const auto workDir = workDirForMonitor (pipelineWorkDir, node.id);
    workDir.createDirectory();

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("pred_manifest", predMan.getFullPathName());
    meta->setProperty ("truth_manifest", truthMan.getFullPathName());
    meta->setProperty ("curve_kind", node.dlRocCurveKind != 0 ? "pr" : "roc");
    meta->setProperty ("confidence_band", node.dlRocConfidenceBand);
    const juce::String metaText = juce::JSON::toString (juce::var (meta.get()), true);
    const auto metaPath = workDir.getChildFile ("meta.json");
    const auto jsonOut = workDir.getChildFile ("roc_auc_monitor.json");

    if (jsonOut.existsAsFile() && metaPath.existsAsFile() && metaPath.loadFileAsString() == metaText)
    {
        node.rocAucMonitorJsonPath = jsonOut.getFullPathName();
        r.jsonPath = jsonOut;
        r.ok = true;
        return r;
    }

    metaPath.replaceWithText (metaText);

    juce::String pyErr;
    if (! runPython (workDir, pyErr))
    {
        r.error = pyErr;
        return r;
    }

    const auto resultFile = workDir.getChildFile ("result.json");
    const auto parsed = juce::JSON::parse (resultFile);
    if (! parsed.isObject() || ! (bool) parsed.getProperty ("ok", false))
    {
        r.error = parsed.getProperty ("error", "ROC & AUC failed.").toString();
        return r;
    }

    if (! jsonOut.existsAsFile())
    {
        r.error = "Missing roc_auc_monitor.json.";
        return r;
    }

    node.rocAucMonitorJsonPath = jsonOut.getFullPathName();
    r.jsonPath = jsonOut;
    r.ok = true;
    return r;
}
} // namespace BuilderRocAucRunner
