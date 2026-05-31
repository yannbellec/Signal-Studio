#include "BuilderSnnExporter.h"
#include "SignalStudioPython.h"

namespace
{
juce::File resolveDlScript()
{
    const juce::File fromProject =
        juce::File::getCurrentWorkingDirectory().getChildFile ("scripts/dl_pipeline_run.py");
    if (fromProject.existsAsFile())
        return fromProject;
    auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
#if JUCE_MAC || JUCE_IOS
    const juce::File bundled = exe.getParentDirectory().getParentDirectory()
                                   .getChildFile ("Resources/scripts/dl_pipeline_run.py");
    if (bundled.existsAsFile())
        return bundled;
#endif
    return {};
}

bool runPython (const juce::File& workDir, juce::String& err)
{
    const auto script = resolveDlScript();
    const auto python = SignalStudioPython::resolveInterpreter();
    if (! script.existsAsFile() || ! python.existsAsFile())
    {
        err = "dl_pipeline_run.py or Python missing.";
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
        err = "snn_build_spec timed out.";
        return false;
    }
    const auto parsed = juce::JSON::parse (workDir.getChildFile ("result.json"));
    if (parsed.isObject() && ! (bool) parsed.getProperty ("ok", false))
    {
        err = parsed.getProperty ("error", "Build spec failed").toString();
        return false;
    }
    return proc.getExitCode() == 0;
}
} // namespace

juce::File BuilderSnnExporter::resolveScript() { return resolveDlScript(); }

BuilderSnnExporter::RunResult BuilderSnnExporter::exportUntrainedSpec (
    const Params& params,
    const juce::File& outputDir,
    const int nodeId)
{
    RunResult r;
    outputDir.createDirectory();
    const auto workDir = outputDir.getChildFile ("snn_spec_" + juce::String (nodeId));
    workDir.deleteRecursively();
    workDir.createDirectory();

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("step", "snn_build_spec");
    juce::DynamicObject::Ptr p (new juce::DynamicObject());
    p->setProperty ("n_channels", params.nChannels);
    p->setProperty ("n_time_steps", params.nTimeSteps);
    p->setProperty ("n_classes", params.nClasses);
    p->setProperty ("dynamics", params.dynamics);
    p->setProperty ("tau_ms", (double) params.tauMs);
    p->setProperty ("time_step_ms", (double) params.timeStepMs);
    p->setProperty ("soft_reset", params.softReset);
    p->setProperty ("threshold", (double) params.threshold);
    meta->setProperty ("params", juce::var (p.get()));
    workDir.getChildFile ("meta.json").replaceWithText (juce::JSON::toString (juce::var (meta.get()), true));

    juce::String err;
    if (! runPython (workDir, err))
    {
        r.error = err;
        return r;
    }

    const auto parsed = juce::JSON::parse (workDir.getChildFile ("result.json"));
    r.ok = true;
    r.summary = parsed.getProperty ("summary", "SNN spec").toString();
    r.modelSpecPath = juce::File (parsed.getProperty ("model_spec_path", "").toString());
    if (! r.modelSpecPath.existsAsFile())
        r.modelSpecPath = workDir.getChildFile ("model_spec.json");
    r.manifestPath = workDir.getChildFile ("artifact_manifest.json");
    return r;
}
