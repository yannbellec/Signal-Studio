#include "BuilderEegConformerExporter.h"
#include "SignalStudioPython.h"

namespace
{
juce::File resolveDlScript()
{
    if (const char* env = std::getenv ("SIGNALSTUDIO_DL_SCRIPT"))
    {
        const juce::File f (juce::String::fromUTF8 (env));
        if (f.existsAsFile())
            return f;
    }
    const juce::File fromProject = juce::File::getCurrentWorkingDirectory().getChildFile ("scripts/dl_pipeline_run.py");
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
    if (! script.existsAsFile())
    {
        err = "dl_pipeline_run.py not found.";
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
        err = "Failed to start dl_pipeline_run.py.";
        return false;
    }
    if (! proc.waitForProcessToFinish (120000))
    {
        proc.kill();
        err = "dl_pipeline_run.py timed out.";
        return false;
    }
    const auto out = proc.readAllProcessOutput();
    if (out.trim().isNotEmpty())
        workDir.getChildFile ("process_output.txt").replaceWithText (out);
    if (proc.getExitCode() != 0)
    {
        err = "dl_pipeline_run.py exit " + juce::String (proc.getExitCode());
        if (out.isNotEmpty())
            err += ": " + out.trim();
        return false;
    }
    return true;
}
} // namespace

juce::File BuilderEegConformerExporter::resolveScript()
{
    return resolveDlScript();
}

BuilderEegConformerExporter::RunResult BuilderEegConformerExporter::exportUntrainedSpec (const Params& params,
                                                                                         const juce::File& outputDir,
                                                                                         const int nodeId)
{
    RunResult r;
    outputDir.createDirectory();
    const auto workDir = outputDir.getChildFile ("eeg_conformer_spec_" + juce::String (nodeId));
    workDir.deleteRecursively();
    workDir.createDirectory();

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("step", "eeg_conformer_build_spec");
    juce::DynamicObject::Ptr p (new juce::DynamicObject());
    p->setProperty ("temporal_kernel", params.temporalKernel);
    p->setProperty ("n_filters", params.nFilters);
    p->setProperty ("embed_dim", params.embedDim);
    p->setProperty ("n_heads", params.nHeads);
    p->setProperty ("n_layers", params.nLayers);
    p->setProperty ("pool_kernel", params.poolKernel);
    p->setProperty ("pool_stride", params.poolStride);
    p->setProperty ("dropout", (double) params.dropout);
    p->setProperty ("n_channels", params.nChannels);
    p->setProperty ("n_times", params.nTimes);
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
    if (! parsed.isObject() || ! (bool) parsed.getProperty ("ok", false))
    {
        r.error = parsed.getProperty ("error", "eeg_conformer_build_spec failed").toString();
        return r;
    }

    r.ok = true;
    r.summary = parsed.getProperty ("summary", "EEG-Conformer spec").toString();
    r.modelSpecPath = juce::File (parsed.getProperty ("model_spec_path", "").toString());
    if (! r.modelSpecPath.existsAsFile())
        r.modelSpecPath = workDir.getChildFile ("model_spec.json");
    const auto manifestStr = parsed.getProperty ("manifest", "").toString();
    r.manifestPath = manifestStr.isNotEmpty() ? juce::File (manifestStr) : workDir.getChildFile ("artifact_manifest.json");
    return r;
}
