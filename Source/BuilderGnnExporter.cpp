#include "BuilderGnnExporter.h"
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
    if (! proc.waitForProcessToFinish (60000))
    {
        proc.kill();
        err = "GNN spec build timed out (torch_geometric may be missing or broken). pip install torch_geometric";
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

const char* kLayerKeys[] = { "gcn", "gat", "chebconv" };
} // namespace

juce::File BuilderGnnExporter::resolveScript()
{
    return resolveDlScript();
}

BuilderGnnExporter::RunResult BuilderGnnExporter::exportUntrainedSpec (const Params& params,
                                                                        const juce::File& outputDir,
                                                                        const int nodeId)
{
    RunResult r;
    outputDir.createDirectory();
    const auto workDir = outputDir.getChildFile ("gnn_spec_" + juce::String (nodeId));
    workDir.deleteRecursively();
    workDir.createDirectory();

    const int li = juce::jlimit (0, 2, params.layerType);
    const char* poolKeys[] = { "mean", "add", "max" };

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("step", "gnn_build_spec");
    juce::DynamicObject::Ptr p (new juce::DynamicObject());
    p->setProperty ("layer_type", kLayerKeys[(size_t) li]);
    p->setProperty ("hidden_layers", params.hiddenLayers);
    p->setProperty ("global_pool", poolKeys[juce::jlimit (0, 2, params.globalPool)]);
    p->setProperty ("n_channels", params.nChannels);
    p->setProperty ("n_features", params.nFeatures);
    p->setProperty ("n_classes", params.nClasses);
    p->setProperty ("learnable_adjacency", params.learnableAdjacency);
    p->setProperty ("hidden_channels", 32);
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
        r.error = parsed.getProperty ("error", "gnn_build_spec failed").toString();
        return r;
    }

    r.ok = true;
    r.summary = parsed.getProperty ("summary", "GNN spec").toString();
    r.modelSpecPath = juce::File (parsed.getProperty ("model_spec_path", "").toString());
    if (! r.modelSpecPath.existsAsFile())
        r.modelSpecPath = workDir.getChildFile ("model_spec.json");
    const auto manifestStr = parsed.getProperty ("manifest", "").toString();
    r.manifestPath = manifestStr.isNotEmpty() ? juce::File (manifestStr) : workDir.getChildFile ("artifact_manifest.json");
    return r;
}
