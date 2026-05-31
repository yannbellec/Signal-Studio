#include "BuilderRiemannClassifier.h"
#include "SignalStudioPython.h"

namespace
{
juce::File resolveRiemannScript()
{
    if (const char* env = std::getenv ("SIGNALSTUDIO_RIEMANN_SCRIPT"))
    {
        const juce::File f (juce::String::fromUTF8 (env));
        if (f.existsAsFile())
            return f;
    }
    const juce::File fromProject =
        juce::File::getCurrentWorkingDirectory().getChildFile ("scripts/riemann_run.py");
    if (fromProject.existsAsFile())
        return fromProject;
    auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
#if JUCE_MAC || JUCE_IOS
    const juce::File bundled = exe.getParentDirectory().getParentDirectory()
                                   .getChildFile ("Resources/scripts/riemann_run.py");
    if (bundled.existsAsFile())
        return bundled;
#endif
    return {};
}

bool runPython (const juce::File& workDir, juce::String& err)
{
    const auto script = resolveRiemannScript();
    const auto python = SignalStudioPython::resolveInterpreter();
    if (! script.existsAsFile() || ! python.existsAsFile())
    {
        err = "riemann_run.py or Python not found.";
        return false;
    }
    juce::StringArray args;
    args.add (python.getFullPathName());
    args.add (script.getFullPathName());
    args.add (workDir.getFullPathName());
    juce::ChildProcess proc;
    if (! proc.start (args))
    {
        err = "Failed to start riemann_run.py.";
        return false;
    }
    if (! proc.waitForProcessToFinish (120000))
    {
        proc.kill();
        err = "riemann_run.py timed out.";
        return false;
    }
    const auto resultFile = workDir.getChildFile ("result.json");
    if (resultFile.existsAsFile())
    {
        const auto parsed = juce::JSON::parse (resultFile);
        if (parsed.isObject() && ! (bool) parsed.getProperty ("ok", false))
        {
            err = parsed.getProperty ("error", "riemann_run failed").toString();
            return false;
        }
    }
    return proc.getExitCode() == 0;
}
} // namespace

juce::File BuilderRiemannClassifier::resolveScript() { return resolveRiemannScript(); }

BuilderRiemannClassifier::RunResult BuilderRiemannClassifier::exportUntrainedSpec (
    const Params& params,
    const juce::File& outputDir,
    const int nodeId)
{
    RunResult r;
    outputDir.createDirectory();
    const auto workDir = outputDir.getChildFile ("riemann_spec_" + juce::String (nodeId));
    workDir.deleteRecursively();
    workDir.createDirectory();

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("action", "build_spec");
    juce::DynamicObject::Ptr p (new juce::DynamicObject());
    p->setProperty ("algorithm", params.algorithm);
    p->setProperty ("metric", params.metric);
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
    r.summary = "Riemannian classifier spec";
    return r;
}
