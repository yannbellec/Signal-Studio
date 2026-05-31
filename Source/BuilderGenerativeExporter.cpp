#include "BuilderGenerativeExporter.h"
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
    return exe.getParentDirectory().getParentDirectory().getChildFile ("Resources/scripts/dl_pipeline_run.py");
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
        err = "generative_build_spec timed out.";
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

BuilderGenerativeExporter::RunResult BuilderGenerativeExporter::exportUntrainedSpec (
    const Params& params, const juce::File& outputDir, const int nodeId)
{
    RunResult r;
    outputDir.createDirectory();
    const auto workDir = outputDir.getChildFile ("gen_spec_" + juce::String (nodeId));
    workDir.deleteRecursively();
    workDir.createDirectory();

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("step", "generative_build_spec");
    juce::DynamicObject::Ptr p (new juce::DynamicObject());
    p->setProperty ("n_channels", params.nChannels);
    p->setProperty ("n_times", params.nTimes);
    p->setProperty ("algorithm", params.algorithm);
    p->setProperty ("backbone", params.backbone);
    p->setProperty ("latent_dim", params.latentDim);
    p->setProperty ("conditioning", params.conditioning);
    p->setProperty ("n_classes", params.nClasses);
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
    r.summary = parsed.getProperty ("summary", "Generative spec").toString();
    r.modelSpecPath = juce::File (parsed.getProperty ("model_spec_path", "").toString());
    if (! r.modelSpecPath.existsAsFile())
        r.modelSpecPath = workDir.getChildFile ("model_spec.json");
    const auto manStr = parsed.getProperty ("manifest", "").toString();
    r.manifestPath = manStr.isNotEmpty() ? juce::File (manStr) : workDir.getChildFile ("artifact_manifest.json");
    return r;
}
