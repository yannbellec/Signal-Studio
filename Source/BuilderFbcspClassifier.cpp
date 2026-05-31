#include "BuilderFbcspClassifier.h"
#include "SignalStudioPython.h"

namespace
{
juce::File resolveScript()
{
    const juce::File fromProject =
        juce::File::getCurrentWorkingDirectory().getChildFile ("scripts/fbcsp_run.py");
    if (fromProject.existsAsFile())
        return fromProject;
    auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
#if JUCE_MAC || JUCE_IOS
    return exe.getParentDirectory().getParentDirectory().getChildFile ("Resources/scripts/fbcsp_run.py");
#endif
    return {};
}

bool runPython (const juce::File& workDir, juce::String& err)
{
    const auto script = resolveScript();
    const auto python = SignalStudioPython::resolveInterpreter();
    if (! script.existsAsFile() || ! python.existsAsFile())
    {
        err = "fbcsp_run.py or Python missing.";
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
        err = "fbcsp_run.py timed out.";
        return false;
    }
    const auto parsed = juce::JSON::parse (workDir.getChildFile ("result.json"));
    if (parsed.isObject() && ! (bool) parsed.getProperty ("ok", false))
    {
        err = parsed.getProperty ("error", "fbcsp_run failed").toString();
        return false;
    }
    return proc.getExitCode() == 0;
}
} // namespace

BuilderFbcspClassifier::RunResult BuilderFbcspClassifier::exportUntrainedSpec (
    const Params& params, const juce::File& outputDir, const int nodeId)
{
    RunResult r;
    outputDir.createDirectory();
    const auto workDir = outputDir.getChildFile ("fbcsp_spec_" + juce::String (nodeId));
    workDir.deleteRecursively();
    workDir.createDirectory();

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    juce::DynamicObject::Ptr p (new juce::DynamicObject());
    p->setProperty ("m_components", params.mComponents);
    p->setProperty ("selection_method", params.selectionMethod);
    p->setProperty ("k_features", params.kFeatures);
    p->setProperty ("final_classifier", params.finalClassifier);
    meta->setProperty ("params", juce::var (p.get()));
    workDir.getChildFile ("meta.json").replaceWithText (juce::JSON::toString (juce::var (meta.get()), true));

    juce::String err;
    if (! runPython (workDir, err))
    {
        r.error = err;
        return r;
    }
    const auto spec = workDir.getChildFile ("model_spec.json");
    if (! spec.existsAsFile())
    {
        r.error = "model_spec.json missing.";
        return r;
    }
    r.ok = true;
    r.modelSpecPath = spec;
    r.summary = "FBCSP classifier spec";
    return r;
}
