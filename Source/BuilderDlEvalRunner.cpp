#include "BuilderDlEvalRunner.h"
#include "BuilderGraphDl.h"
#include "BuilderGraphMl.h"
#include "BuilderDlRunner.h"
#include "SignalStudioPython.h"

namespace
{
juce::File resolveEvalScript()
{
    const juce::File fromProject = juce::File::getCurrentWorkingDirectory().getChildFile ("scripts/dl_eval_monitor.py");
    if (fromProject.existsAsFile())
        return fromProject;
    auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
#if JUCE_MAC || JUCE_IOS
    const juce::File bundled = exe.getParentDirectory().getParentDirectory()
                                   .getChildFile ("Resources/scripts/dl_eval_monitor.py");
    if (bundled.existsAsFile())
        return bundled;
#endif
    return {};
}
} // namespace

namespace BuilderDlEvalRunner
{
bool ensureDlEvalJson (const BuilderGraph& graph, BuilderGraph::Node& node, const juce::File& pipelineWorkDir)
{
    if (! BuilderGraphDl::isDlEvalMonitorToolNode (node))
        return false;
    if (node.mlPredInputFromNodeId < 0 || node.mlTargetInputFromNodeId < 0)
        return false;

    const auto predMan = BuilderDlRunner::manifestForNode (graph, node.mlPredInputFromNodeId);
    const auto truthMan = BuilderDlRunner::manifestForNode (graph, node.mlTargetInputFromNodeId);
    if (! predMan.existsAsFile() || ! truthMan.existsAsFile())
        return false;

    const auto predParsed = juce::JSON::parse (predMan);
    const auto truthParsed = juce::JSON::parse (truthMan);
    if (! predParsed.isObject() || ! truthParsed.isObject())
        return false;

    const juce::File yPred (predParsed.getProperty ("y", "").toString());
    juce::String yTrueKey = "y_test";
    if (truthParsed.hasProperty ("y_test"))
        yTrueKey = "y_test";
    else if (truthParsed.hasProperty ("y"))
        yTrueKey = "y";
    const juce::File yTrue (truthParsed.getProperty (yTrueKey, "").toString());
    if (! yPred.existsAsFile() || ! yTrue.existsAsFile())
        return false;

    const auto workDir = pipelineWorkDir.getChildFile ("dl_eval_" + juce::String (node.id));
    workDir.createDirectory();

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("y_pred", yPred.getFullPathName());
    meta->setProperty ("y_true", yTrue.getFullPathName());
    meta->setProperty ("decision_threshold", (double) node.dlEvalDecisionThreshold);
    if (predParsed.hasProperty ("y_prob"))
        meta->setProperty ("y_prob", predParsed.getProperty ("y_prob", "").toString());
    workDir.getChildFile ("meta.json").replaceWithText (juce::JSON::toString (juce::var (meta.get()), true));

    const auto script = resolveEvalScript();
    const auto python = SignalStudioPython::resolveInterpreter();
    if (! script.existsAsFile() || ! python.existsAsFile())
        return false;

    juce::StringArray args;
    args.add (python.getFullPathName());
    args.add (script.getFullPathName());
    args.add (workDir.getFullPathName());
    juce::ChildProcess proc;
    if (! proc.start (args) || ! proc.waitForProcessToFinish (120000) || proc.getExitCode() != 0)
        return false;

    const auto jsonPath = workDir.getChildFile ("dl_eval_monitor.json");
    if (jsonPath.existsAsFile())
    {
        node.dlEvalMonitorJsonPath = jsonPath.getFullPathName();
        return true;
    }
    return false;
}
} // namespace BuilderDlEvalRunner
