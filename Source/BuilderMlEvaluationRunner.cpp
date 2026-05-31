#include "BuilderMlEvaluationRunner.h"
#include "BuilderGraphConfusionMatrixMonitor.h"
#include "BuilderGraphDl.h"
#include "BuilderMlRunner.h"
#include "SignalStudioPython.h"

namespace
{
bool runPython (const juce::File& workDir, juce::String& err)
{
    const auto script = BuilderMlEvaluationRunner::resolveScript();
    const auto python = SignalStudioPython::resolveInterpreter();
    if (! script.existsAsFile() || ! python.existsAsFile())
    {
        err = "ml_evaluation_monitor.py or Python missing.";
        return false;
    }
    juce::StringArray args;
    args.add (python.getFullPathName());
    args.add (script.getFullPathName());
    args.add (workDir.getFullPathName());
    juce::ChildProcess proc;
    if (! proc.start (args))
    {
        err = "Failed to start ml_evaluation_monitor.py.";
        return false;
    }
    if (! proc.waitForProcessToFinish (120000))
    {
        proc.kill();
        err = "Evaluation monitor timed out.";
        return false;
    }
    const auto resultFile = workDir.getChildFile ("result.json");
    if (resultFile.existsAsFile())
    {
        const auto parsed = juce::JSON::parse (resultFile);
        if (parsed.isObject() && ! (bool) parsed.getProperty ("ok", false))
        {
            err = parsed.getProperty ("error", "Evaluation failed").toString();
            return false;
        }
    }
    return proc.getExitCode() == 0;
}
} // namespace

juce::File BuilderMlEvaluationRunner::resolveScript()
{
    const juce::File fromProject =
        juce::File::getCurrentWorkingDirectory().getChildFile ("scripts/ml_evaluation_monitor.py");
    if (fromProject.existsAsFile())
        return fromProject;
    auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
#if JUCE_MAC || JUCE_IOS
    const juce::File bundled = exe.getParentDirectory().getParentDirectory()
                                   .getChildFile ("Resources/scripts/ml_evaluation_monitor.py");
    if (bundled.existsAsFile())
        return bundled;
#endif
    return {};
}

bool BuilderMlEvaluationRunner::ensureEvaluationJson (const BuilderGraph& graph,
                                                      BuilderGraph::Node& node,
                                                      const juce::File& pipelineWorkDir)
{
    const bool isEval = BuilderGraphConfusionMatrixMonitor::isConfusionMatrixMonitorToolNode (node)
                        || BuilderGraphConfusionMatrixMonitor::isEvaluationMonitorToolNode (node)
                        || BuilderGraphDl::isDlEvalMonitorToolNode (node);
    if (! isEval)
        return false;
    if (node.mlPredInputFromNodeId < 0 || node.mlTargetInputFromNodeId < 0)
        return false;

    const auto predMan = BuilderMlRunner::manifestForNode (graph, node.mlPredInputFromNodeId);
    const auto truthMan = BuilderMlRunner::manifestForNode (graph, node.mlTargetInputFromNodeId);
    if (! predMan.existsAsFile() || ! truthMan.existsAsFile())
        return false;

    const auto workDir = pipelineWorkDir.getChildFile ("ml_eval_" + juce::String (node.id));
    workDir.createDirectory();

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("pred_manifest", predMan.getFullPathName());
    meta->setProperty ("truth_manifest", truthMan.getFullPathName());
    meta->setProperty ("decision_threshold", (double) node.dlEvalDecisionThreshold);
    meta->setProperty ("show_percent", node.dlEvalShowPercent);
    workDir.getChildFile ("meta.json").replaceWithText (juce::JSON::toString (juce::var (meta.get()), true));

    juce::String err;
    if (! runPython (workDir, err))
        return false;

    const auto jsonPath = workDir.getChildFile ("ml_evaluation_monitor.json");
    if (! jsonPath.existsAsFile())
        return false;

    node.dlEvalMonitorJsonPath = jsonPath.getFullPathName();
    node.confusionMatrixMonitorJsonPath = jsonPath.getFullPathName();
    return true;
}
