#include "BuilderSvmClassifier.h"
#include "SignalStudioPython.h"
#include "Tools/EegIcaChannelFilter.h"
#include <algorithm>
#include <cstdlib>

namespace
{
struct ScopedTempDir
{
    juce::File dir;
    explicit ScopedTempDir (juce::File d) : dir (std::move (d)) {}
    ~ScopedTempDir()
    {
        if (dir.isDirectory())
            dir.deleteRecursively();
    }
    ScopedTempDir (const ScopedTempDir&) = delete;
    ScopedTempDir& operator= (const ScopedTempDir&) = delete;
};

juce::File resolveSvmScript()
{
    if (const char* env = std::getenv ("SIGNALSTUDIO_SVM_SCRIPT"))
    {
        const juce::File f (juce::String::fromUTF8 (env));
        if (f.existsAsFile())
            return f;
    }

    const juce::File fromProject = juce::File::getCurrentWorkingDirectory().getChildFile ("scripts/svm_run.py");
    if (fromProject.existsAsFile())
        return fromProject;

    auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
#if JUCE_MAC || JUCE_IOS
    const juce::File bundled = exe.getParentDirectory().getParentDirectory()
                                   .getChildFile ("Resources/scripts/svm_run.py");
    if (bundled.existsAsFile())
        return bundled;
#endif
    return {};
}

bool runPython (const juce::File& workDir, juce::String& err)
{
    const auto script = resolveSvmScript();
    if (! script.existsAsFile())
    {
        err = "svm_run.py not found (set SIGNALSTUDIO_SVM_SCRIPT or bundle Resources/scripts).";
        return false;
    }

    const auto python = SignalStudioPython::resolveInterpreter();
    if (! python.existsAsFile())
    {
        err = "Python interpreter not found for Signal Studio.";
        return false;
    }

    juce::StringArray args;
    args.add (python.getFullPathName());
    args.add (script.getFullPathName());
    args.add (workDir.getFullPathName());

    juce::ChildProcess proc;
    if (! proc.start (args))
    {
        err = "Failed to start svm_run.py.";
        return false;
    }

    if (! proc.waitForProcessToFinish (600000))
    {
        proc.kill();
        err = "svm_run.py timed out.";
        return false;
    }

    const int code = proc.getExitCode();
    const auto out = proc.readAllProcessOutput();
    if (code != 0)
    {
        err = "svm_run.py exit " + juce::String (code);
        if (out.isNotEmpty())
            err += ": " + out.trim();
        return false;
    }
    juce::ignoreUnused (out);
    return true;
}
} // namespace

juce::File BuilderSvmClassifier::resolveScript()
{
    return resolveSvmScript();
}

juce::File BuilderSvmClassifier::defaultModelDirectory()
{
#if JUCE_MAC || JUCE_IOS
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Application Support")
        .getChildFile ("Signal Studio")
        .getChildFile ("svm_models");
#else
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Signal Studio")
        .getChildFile ("svm_models");
#endif
}

BuilderSvmClassifier::RunResult BuilderSvmClassifier::exportUntrainedSpec (const Params& params,
                                                                         const juce::File& outputDir,
                                                                         const int nodeId)
{
    RunResult r;
    outputDir.createDirectory();
    const auto workDir = outputDir.getChildFile ("svm_spec_" + juce::String (nodeId));
    workDir.deleteRecursively();
    workDir.createDirectory();

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("action", "build_spec");
    meta->setProperty ("kernel", params.kernel.toLowerCase());
    meta->setProperty ("C", params.C);
    meta->setProperty ("sklearn", "sklearn.svm.SVC");

    const auto metaFile = workDir.getChildFile ("meta.json");
    metaFile.replaceWithText (juce::JSON::toString (juce::var (meta.get()), true));

    juce::String err;
    if (! runPython (workDir, err))
    {
        r.error = err;
        return r;
    }

    const auto resultFile = workDir.getChildFile ("result.json");
    if (! resultFile.existsAsFile())
    {
        r.error = "Missing result.json from svm_run.py";
        return r;
    }

    const auto parsed = juce::JSON::parse (resultFile);
    r.ok = (bool) parsed.getProperty ("ok", false);
    r.error = parsed.getProperty ("error", juce::var()).toString();
    r.summary = parsed.getProperty ("summary", juce::var()).toString();
    if (! r.ok)
        return r;

    const auto specName = parsed.getProperty ("model_spec_file", "svm_model_spec.json").toString();
    r.modelSpecPath = workDir.getChildFile (specName);
    return r;
}

BuilderSvmClassifier::RunResult BuilderSvmClassifier::train (Recording& rec,
                                                             const Params& params,
                                                             const juce::File& specPath,
                                                             const juce::File& outputModelPath)
{
    RunResult r;
    const auto workDir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                            .getChildFile ("signalstudio_svm_" + juce::Uuid().toString());
    ScopedTempDir guard (workDir);

    std::vector<int> useCh;
    EegIcaChannelFilter::collectIcaIclabelSensorIndices (rec, useCh);
    useCh.erase (std::remove_if (useCh.begin(), useCh.end(),
                                 [&rec] (int u) { return rec.channels[(size_t) u].excluded; }),
                 useCh.end());
    const int Cuse = (int) useCh.size();
    if (Cuse < 1)
    {
        r.error = "No active EEG channels for SVM training.";
        return r;
    }

    const int T = EegIcaChannelFilter::firstIcaSensorNumSamples (rec);
    if (T < 32)
    {
        r.error = "EEG too short for SVM epoch features.";
        return r;
    }

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("action", "fit");
    meta->setProperty ("kernel", params.kernel.toLowerCase());
    meta->setProperty ("C", params.C);
    meta->setProperty ("feature_mode", params.featureMode);
    meta->setProperty ("label_mode", params.labelMode);
    meta->setProperty ("n_classes", params.nClasses);
    meta->setProperty ("epoch_length_sec", params.epochLengthSec);
    meta->setProperty ("model_spec_path", specPath.getFullPathName());
    meta->setProperty ("output_model_path", outputModelPath.getFullPathName());
    meta->setProperty ("n_channels", Cuse);
    meta->setProperty ("n_samples", T);
    meta->setProperty ("sfreq", rec.sampleRate);

    juce::Array<juce::var> chNames;
    for (int i = 0; i < Cuse; ++i)
        chNames.add (rec.channels[(size_t) useCh[(size_t) i]].name);
    meta->setProperty ("channel_names", juce::var (chNames));

    juce::Array<juce::var> markers;
    for (const auto& m : rec.markers)
    {
        auto* mo = new juce::DynamicObject();
        mo->setProperty ("time", m.time);
        mo->setProperty ("text", m.text);
        markers.add (juce::var (mo));
    }
    meta->setProperty ("markers", juce::var (markers));

    workDir.getChildFile ("meta.json").replaceWithText (juce::JSON::toString (juce::var (meta.get()), true));

    juce::FileOutputStream fos (workDir.getChildFile ("eeg.f32"));
    if (! fos.openedOk())
    {
        r.error = "Cannot write eeg.f32 for SVM training.";
        return r;
    }
    for (int i = 0; i < Cuse; ++i)
    {
        const auto& ch = rec.channels[(size_t) useCh[(size_t) i]];
        for (int t = 0; t < T; ++t)
        {
            const float v = ch.samples[(size_t) t];
            fos.write (&v, sizeof (float));
        }
    }

    juce::String err;
    if (! runPython (workDir, err))
    {
        r.error = err;
        return r;
    }

    const auto resultFile = workDir.getChildFile ("result.json");
    const auto parsed = juce::JSON::parse (resultFile);
    r.ok = (bool) parsed.getProperty ("ok", false);
    r.error = parsed.getProperty ("error", juce::var()).toString();
    r.summary = parsed.getProperty ("summary", juce::var()).toString();
    r.trainAccuracy = (double) parsed.getProperty ("train_accuracy", -1.0);
    if (r.ok)
        r.trainedModelPath = outputModelPath;
    return r;
}

BuilderSvmClassifier::RunResult BuilderSvmClassifier::predict (Recording& rec,
                                                                 const Params& params,
                                                                 const juce::File& modelPath)
{
    RunResult r;
    const auto workDir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                            .getChildFile ("signalstudio_svm_" + juce::Uuid().toString());
    ScopedTempDir guard (workDir);

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("action", "predict");
    meta->setProperty ("model_path", modelPath.getFullPathName());
    meta->setProperty ("feature_mode", params.featureMode);
    meta->setProperty ("label_mode", params.labelMode);
    meta->setProperty ("n_classes", params.nClasses);
    meta->setProperty ("epoch_length_sec", params.epochLengthSec);
    meta->setProperty ("n_channels", (int) rec.channels.size());
    meta->setProperty ("n_samples", rec.totalSamples);
    meta->setProperty ("sfreq", rec.sampleRate);

    workDir.getChildFile ("meta.json").replaceWithText (juce::JSON::toString (juce::var (meta.get()), true));

    juce::String err;
    if (! runPython (workDir, err))
    {
        r.error = err;
        return r;
    }

    const auto parsed = juce::JSON::parse (workDir.getChildFile ("result.json"));
    r.ok = (bool) parsed.getProperty ("ok", false);
    r.error = parsed.getProperty ("error", juce::var()).toString();
    r.summary = parsed.getProperty ("summary", juce::var()).toString();
    return r;
}
