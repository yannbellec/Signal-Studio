#include "ICLabelClassifier.h"
#include "../SignalStudioPython.h"
#include "../Utf8Literal.h"
#include "EegIcaChannelFilter.h"
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <vector>

#if SIGNALSTUDIO_WITH_ONNXRUNTIME
#include <onnxruntime_cxx_api.h>
#endif

namespace
{
    struct ScopedTempIclabelDir
    {
        juce::File dir;
        explicit ScopedTempIclabelDir (juce::File d) : dir (std::move (d)) {}
        ~ScopedTempIclabelDir()
        {
            if (dir.isDirectory())
                dir.deleteRecursively();
        }
        ScopedTempIclabelDir (const ScopedTempIclabelDir&) = delete;
        ScopedTempIclabelDir& operator= (const ScopedTempIclabelDir&) = delete;
    };

    static juce::File resolvePythonExecutableForIclabel()
    {
        if (const char* env = std::getenv ("SIGNALSTUDIO_ICLABEL_PYTHON"))
        {
            const juce::File f (juce::String::fromUTF8 (env));
            if (f.existsAsFile())
                return f;
        }
        return SignalStudioPython::resolveInterpreter();
    }

    static bool interpreterHasModule (const juce::File& pyExe, const juce::String& moduleName)
    {
        if (! pyExe.existsAsFile() || moduleName.isEmpty())
            return false;

        juce::ChildProcess proc;
        juce::StringArray args;
        args.add (pyExe.getFullPathName());
        args.add ("-c");
        args.add ("import " + moduleName);
        if (! proc.start (args))
            return false;
        if (! proc.waitForProcessToFinish (120000))
            return false;
        return proc.getExitCode() == 0;
    }

    static juce::File resolveIclabelRunScript()
    {
        if (const char* env = std::getenv ("SIGNALSTUDIO_ICLABEL_SCRIPT"))
        {
            const juce::File f (juce::String::fromUTF8 (env));
            if (f.existsAsFile()) return f;
        }

        // Dev-first: même logique que FastIca (compute_ica.py) — les correctifs Python
        // s’appliquent sans rebundler l’app.
        juce::File pythonScript = juce::File::getSpecialLocation (juce::File::currentApplicationFile)
                                      .getParentDirectory()
                                      .getParentDirectory()
                                      .getParentDirectory()
                                      .getParentDirectory()
                                      .getChildFile ("scripts")
                                      .getChildFile ("iclabel_run.py");
        if (pythonScript.existsAsFile()) return pythonScript;

        const juce::File cwdScript = juce::File::getCurrentWorkingDirectory()
            .getChildFile ("scripts/iclabel_run.py");
        if (cwdScript.existsAsFile()) return cwdScript;

        auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
#if JUCE_MAC || JUCE_IOS
        const juce::File bundled = exe.getParentDirectory().getParentDirectory()
            .getChildFile ("Resources/scripts/iclabel_run.py");
        if (bundled.existsAsFile()) return bundled;
#elif JUCE_WINDOWS
        const juce::File bundledWin = exe.getParentDirectory().getChildFile ("Resources/scripts/iclabel_run.py");
        if (bundledWin.existsAsFile()) return bundledWin;
        const juce::File bundledWinAlt = exe.getParentDirectory().getParentDirectory()
            .getChildFile ("Resources/scripts/iclabel_run.py");
        if (bundledWinAlt.existsAsFile()) return bundledWinAlt;
#endif

#if JUCE_MAC || JUCE_IOS
        const juce::File appSupport = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
            .getChildFile ("Application Support")
            .getChildFile ("Signal Studio")
            .getChildFile ("scripts/iclabel_run.py");
#else
        const juce::File appSupport = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
            .getChildFile ("Signal Studio")
            .getChildFile ("scripts/iclabel_run.py");
#endif
        if (appSupport.existsAsFile()) return appSupport;

        return {};
    }

    /** Dossier pip --target legacy (`mne_icalabel`) ; préféré : venv unifié (install_signalstudio_python.sh). */
    static juce::File resolveIclabelPyDepsDirectory()
    {
        if (const char* env = std::getenv ("SIGNALSTUDIO_ICLABEL_PYDEPS"))
        {
            const juce::File f (juce::String::fromUTF8 (env));
            if (f.getChildFile ("mne_icalabel").isDirectory())
                return f;
        }

        auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
#if JUCE_MAC || JUCE_IOS
        const juce::File fromBundle = exe.getParentDirectory().getParentDirectory()
            .getChildFile ("Resources/iclabel_pydeps");
        if (fromBundle.getChildFile ("mne_icalabel").isDirectory())
            return fromBundle;
#elif JUCE_WINDOWS
        const juce::File fromBundleWin = exe.getParentDirectory().getParentDirectory()
            .getChildFile ("Resources/iclabel_pydeps");
        if (fromBundleWin.getChildFile ("mne_icalabel").isDirectory())
            return fromBundleWin;
#endif

#if JUCE_MAC || JUCE_IOS
        const juce::File appSupport = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
            .getChildFile ("Application Support")
            .getChildFile ("Signal Studio")
            .getChildFile ("iclabel_pydeps");
#else
        const juce::File appSupport = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
            .getChildFile ("Signal Studio")
            .getChildFile ("iclabel_pydeps");
#endif
        if (appSupport.getChildFile ("mne_icalabel").isDirectory())
            return appSupport;

        const juce::File cwdDeps = juce::File::getCurrentWorkingDirectory()
            .getChildFile ("third_party/iclabel_pydeps");
        if (cwdDeps.getChildFile ("mne_icalabel").isDirectory())
            return cwdDeps;

        return {};
    }

    static bool installIclabelPackagesIntoInterpreter (const juce::File& pyExe, juce::String& err)
    {
        if (! pyExe.existsAsFile())
        {
            err = SignalStudioPython::missingInterpreterHelpText();
            return false;
        }

        juce::ChildProcess pip;
        juce::StringArray args;
        args.add (pyExe.getFullPathName());
        args.add ("-m");
        args.add ("pip");
        args.add ("install");
        args.add ("--upgrade");
        args.add ("mne-icalabel>=0.7");
        args.add ("onnxruntime>=1.16");

        if (! pip.start (args))
        {
            err = SignalStudioUtf8::str(u8"ICLabel : impossible de d\u00e9marrer pip pour installer mne-icalabel.");
            return false;
        }

        if (! pip.waitForProcessToFinish (600000))
        {
            err = SignalStudioUtf8::str(u8"ICLabel : installation pip interrompue (timeout 10 min).");
            return false;
        }

        const juce::String out = pip.readAllProcessOutput();
        if (! interpreterHasModule (pyExe, "mne_icalabel"))
        {
            err = SignalStudioUtf8::str(u8"ICLabel : mne_icalabel toujours absent apr\u00e8s pip install.")
                  + (out.isNotEmpty() ? juce::String ("\n---\n") + out : juce::String())
                  + SignalStudioUtf8::str(
                        u8"\n\nEx\u00e9cutez : bash scripts/install_signalstudio_python.sh");
            return false;
        }

        return true;
    }

    /** Ancien layout pip --target (legacy) ; ignoré si le venv unifié fournit mne_icalabel. */
    static bool installIclabelPyDepsWithPip (const juce::File& pyExe, const juce::File& targetDir, juce::String& err)
    {
        if (! pyExe.existsAsFile())
        {
            err = SignalStudioPython::missingInterpreterHelpText();
            return false;
        }
        if (! targetDir.isDirectory() && ! targetDir.createDirectory())
        {
            err = SignalStudioUtf8::str(u8"ICLabel : impossible de cr\u00e9er le dossier de d\u00e9pendances Python: ")
                  + targetDir.getFullPathName();
            return false;
        }

        juce::ChildProcess pip;
        juce::StringArray args;
        args.add (pyExe.getFullPathName());
        args.add ("-m");
        args.add ("pip");
        args.add ("install");
        args.add ("--upgrade");
        args.add ("--target");
        args.add (targetDir.getFullPathName());
        args.add ("mne-icalabel>=0.7");
        args.add ("onnxruntime>=1.16");

        if (! pip.start (args))
        {
            err = SignalStudioUtf8::str(u8"ICLabel : impossible de d\u00e9marrer pip pour installer mne-icalabel.");
            return false;
        }

        if (! pip.waitForProcessToFinish (600000))
        {
            err = SignalStudioUtf8::str(u8"ICLabel : installation pip interrompue (timeout 10 min).");
            return false;
        }

        const juce::String out = pip.readAllProcessOutput();
        if (! targetDir.getChildFile ("mne_icalabel").isDirectory())
        {
            err = SignalStudioUtf8::str(
                      u8"ICLabel : installation pip incompl\u00e8te, paquet mne_icalabel absent dans:\n")
                  + targetDir.getFullPathName()
                  + (out.isNotEmpty() ? juce::String ("\n---\n") + out : juce::String());
            return false;
        }

        return true;
    }

    static juce::File preferredAutoInstallIclabelPyDepsDirectory()
    {
#if JUCE_MAC || JUCE_IOS
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
            .getChildFile ("Application Support")
            .getChildFile ("Signal Studio")
            .getChildFile ("iclabel_pydeps");
#else
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
            .getChildFile ("Signal Studio")
            .getChildFile ("iclabel_pydeps");
#endif
    }

    /** Lance Python avec PYTHONPATH vers les deps embarquées (macOS / Linux : /usr/bin/env). */
    static bool startIclabelPythonProcess (juce::ChildProcess& proc,
                                           const juce::File& pyExe,
                                           const juce::File& script,
                                           const juce::File& workDir,
                                           const juce::File& depsDir)
    {
#if JUCE_WINDOWS
        juce::String cmdline;
        if (depsDir.isDirectory())
        {
            /** PowerShell : pas de ambiguïtés sur les guillemets comme avec cmd.exe. */
            auto esc = [] (const juce::String& s) -> juce::String {
                return s.replace ("'", "''");
            };
            cmdline << "powershell.exe -NoProfile -ExecutionPolicy Bypass -Command \""
                    << "$env:PYTHONPATH='" << esc (depsDir.getFullPathName()) << "'; "
                    << "& '" << esc (pyExe.getFullPathName()) << "' -u "
                    << "'" << esc (script.getFullPathName()) << "' "
                    << "'" << esc (workDir.getFullPathName()) << "'\"";
            return proc.start (cmdline);
        }
        cmdline << "\"" << pyExe.getFullPathName() << "\" \"" << script.getFullPathName() << "\" \"" << workDir.getFullPathName() << "\"";
        return proc.start (cmdline);
#else
        juce::StringArray args;
        if (depsDir.isDirectory())
        {
            juce::String pp = depsDir.getFullPathName();
            if (const char* existing = std::getenv ("PYTHONPATH"))
                if (std::strlen (existing) > 0)
                    pp << ":" << juce::String (existing);
            args.add ("/usr/bin/env");
            args.add ("PYTHONPATH=" + pp);
        }
        args.add (pyExe.getFullPathName());
        args.add (script.getFullPathName());
        args.add (workDir.getFullPathName());
        return proc.start (args);
#endif
    }

    static bool writeDoubleVectorFile (const juce::File& path, const std::vector<double>& data, juce::String& err)
    {
        juce::FileOutputStream fos (path);
        if (! fos.openedOk())
        {
            err = SignalStudioUtf8::str(u8"\u00e9criture ") + path.getFullPathName();
            return false;
        }
        for (double v : data)
            fos.write (&v, sizeof (double));
        return true;
    }

    static bool writeIclabelPayload (const juce::File& workDir, Recording& rec, juce::String& err)
    {
        const int K = (int) rec.icaTimeCourses.size();
        const int P = (int) rec.icaPcaEigenvalues.size();
        if (K < 2 || P < 1)
        {
            err = SignalStudioUtf8::str(
                u8"Matrices ICA incompl\u00e8tes \u2014 relancez NEURICA (RUN).");
            return false;
        }

        std::vector<int> useCh;
        EegIcaChannelFilter::collectIcaIclabelSensorIndices (rec, useCh);
        const int Cuse = (int) useCh.size();
        if (Cuse < 2)
        {
            err = SignalStudioUtf8::str(
                u8"moins de 2 canaux EEG apr\u00e8s exclusion Annotation / Status / Trigger.");
            return false;
        }

        const int T = (int) rec.channels[(size_t) useCh[0]].samples.size();
        for (int u : useCh)
        {
            const int n = (int) rec.channels[(size_t) u].samples.size();
            if (n < 8)
            {
                err = SignalStudioUtf8::str(u8"Signal capteur trop court pour ICLabel.");
                return false;
            }
            if (n != T)
            {
                err = SignalStudioUtf8::str(u8"Longueurs de canaux EEG incoh\u00e9rentes pour ICLabel.");
                return false;
            }
        }

        auto* root = new juce::DynamicObject();
        root->setProperty ("version", 2);
        root->setProperty ("n_channels", Cuse);
        root->setProperty ("n_ica_components", K);
        root->setProperty ("n_pca_components", P);
        root->setProperty ("n_samples", T);
        root->setProperty ("sfreq", rec.sampleRate);
        root->setProperty ("ica_unmixing_mode", rec.icaUnmixingMode);

        juce::Array<juce::var> chArr;
        for (int i = 0; i < Cuse; ++i)
        {
            const int c = useCh[(size_t) i];
            auto* chObj = new juce::DynamicObject();
            const auto& ch = rec.channels[(size_t) c];
            chObj->setProperty ("name", ch.name);
            if (ch.hasPosition3d
                && (! std::isnan ((double) ch.position3dX))
                && (! std::isnan ((double) ch.position3dY))
                && (! std::isnan ((double) ch.position3dZ)))
            {
                chObj->setProperty ("has3d", true);
                chObj->setProperty ("x3", (double) ch.position3dX);
                chObj->setProperty ("y3", (double) ch.position3dY);
                chObj->setProperty ("z3", (double) ch.position3dZ);
            }
            else if (ch.hasPosition && (! std::isnan ((double) ch.positionX)) && (! std::isnan ((double) ch.positionY)))
            {
                chObj->setProperty ("has2d", true);
                chObj->setProperty ("x2", (double) ch.positionX);
                chObj->setProperty ("y2", (double) ch.positionY);
            }
            else
            {
                chObj->setProperty ("has3d", false);
                chObj->setProperty ("has2d", false);
            }
            chArr.add (juce::var (chObj));
        }
        root->setProperty ("channels", juce::var (chArr));

        const juce::File metaPath = workDir.getChildFile ("meta.json");
        if (! metaPath.replaceWithText (juce::JSON::toString (juce::var (root), true)))
        {
            err = SignalStudioUtf8::str(u8"\u00e9criture meta.json");
            return false;
        }

        {
            juce::FileOutputStream fos (workDir.getChildFile ("eeg.f32"));
            if (! fos.openedOk())
            {
                err = SignalStudioUtf8::str(u8"\u00e9criture eeg.f32");
                return false;
            }
            for (int i = 0; i < Cuse; ++i)
            {
                const int c = useCh[(size_t) i];
                const auto& samples = rec.channels[(size_t) c].samples;
                for (int t = 0; t < T; ++t)
                {
                    float v = samples[(size_t) t];
                    fos.write (&v, sizeof (float));
                }
            }
        }

        const int Cfull = (int) rec.channels.size();
        if ((int) rec.icaChannelMean.size() != Cfull || (int) rec.icaPcaV.size() != P * Cfull
            || (int) rec.icaWOnWhitened.size() != K * Cfull)
        {
            err = SignalStudioUtf8::str(
                u8"Matrices ICA incompl\u00e8tes \u2014 relancez NEURICA (RUN).");
            return false;
        }

        std::vector<double> meanSel ((size_t) Cuse);
        for (int i = 0; i < Cuse; ++i)
            meanSel[(size_t) i] = rec.icaChannelMean[(size_t) useCh[(size_t) i]];

        std::vector<double> pcaVsel ((size_t) (P * Cuse));
        for (int row = 0; row < P; ++row)
            for (int i = 0; i < Cuse; ++i)
                pcaVsel[(size_t) (row * Cuse + i)]
                    = rec.icaPcaV[(size_t) (row * Cfull + useCh[(size_t) i])];

        std::vector<double> wSel ((size_t) (K * Cuse));
        for (int k = 0; k < K; ++k)
            for (int i = 0; i < Cuse; ++i)
                wSel[(size_t) (k * Cuse + i)] = rec.icaWOnWhitened[(size_t) (k * Cfull + useCh[(size_t) i])];

        if (! writeDoubleVectorFile (workDir.getChildFile ("ica_mean.f64"), meanSel, err)) return false;
        if (! writeDoubleVectorFile (workDir.getChildFile ("pca_v.f64"), pcaVsel, err)) return false;
        if (! writeDoubleVectorFile (workDir.getChildFile ("pca_eigenvalues.f64"), rec.icaPcaEigenvalues, err)) return false;
        if (! writeDoubleVectorFile (workDir.getChildFile ("w_whitened.f64"), wSel, err)) return false;

        err = {};
        return true;
    }
}

struct ICLabelClassifier::Pimpl
{
#if SIGNALSTUDIO_WITH_ONNXRUNTIME
    std::unique_ptr<Ort::Env> env;
    std::unique_ptr<Ort::Session> session;
    std::vector<std::string> inputNames;
    std::vector<std::string> outputNames;
    std::vector<const char*> inputNamePtrs;
    std::vector<const char*> outputNamePtrs;
    Ort::MemoryInfo memory = Ort::MemoryInfo::CreateCpu (OrtArenaAllocator, OrtMemTypeDefault);
#endif
    juce::File currentModel;
};

ICLabelClassifier::ICLabelClassifier() : pimpl (std::make_unique<Pimpl>()) {}
ICLabelClassifier::~ICLabelClassifier() = default;
ICLabelClassifier::ICLabelClassifier (ICLabelClassifier&&) noexcept = default;
ICLabelClassifier& ICLabelClassifier::operator= (ICLabelClassifier&&) noexcept = default;

juce::File ICLabelClassifier::defaultModelFile()
{
#if JUCE_MAC || JUCE_IOS
    /** Sur macOS/iOS, JUCE mappe userApplicationDataDirectory vers ~/Library seulement (pas Application Support). */
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Application Support")
        .getChildFile ("Signal Studio")
        .getChildFile ("models")
        .getChildFile ("iclabel_dnn.onnx");
#else
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Signal Studio")
        .getChildFile ("models")
        .getChildFile ("iclabel_dnn.onnx");
#endif
}

bool ICLabelClassifier::isModelLoaded() const
{
#if SIGNALSTUDIO_WITH_ONNXRUNTIME
    return pimpl != nullptr && pimpl->session != nullptr;
#else
    return false;
#endif
}

bool ICLabelClassifier::loadModel (const juce::File& onnxFile, juce::String& errorMessage)
{
#if SIGNALSTUDIO_WITH_ONNXRUNTIME
    pimpl->currentModel = juce::File();
    if (! onnxFile.existsAsFile())
    {
        errorMessage = "ONNX not found: " + onnxFile.getFullPathName();
        pimpl->session.reset();
        return false;
    }

    try
    {
        if (! pimpl->env) pimpl->env = std::make_unique<Ort::Env> (ORT_LOGGING_LEVEL_WARNING, "SignalStudio");

        Ort::SessionOptions opts;
        opts.SetIntraOpNumThreads (1);
        opts.SetInterOpNumThreads (1);
        opts.SetGraphOptimizationLevel (ORT_ENABLE_EXTENDED);

        const std::string path = onnxFile.getFullPathName().toStdString();
        pimpl->session = std::make_unique<Ort::Session> (*pimpl->env, path.c_str(), opts);

        Ort::AllocatorWithDefaultOptions alloc;
        pimpl->inputNames.clear();
        pimpl->outputNames.clear();
        pimpl->inputNamePtrs.clear();
        pimpl->outputNamePtrs.clear();
        for (size_t i = 0; i < pimpl->session->GetInputCount(); ++i)
        {
            auto name = pimpl->session->GetInputNameAllocated (i, alloc);
            pimpl->inputNames.push_back (name.get());
        }
        for (size_t i = 0; i < pimpl->session->GetOutputCount(); ++i)
        {
            auto name = pimpl->session->GetOutputNameAllocated (i, alloc);
            pimpl->outputNames.push_back (name.get());
        }
        for (const auto& s : pimpl->inputNames) pimpl->inputNamePtrs.push_back (s.c_str());
        for (const auto& s : pimpl->outputNames) pimpl->outputNamePtrs.push_back (s.c_str());
        pimpl->currentModel = onnxFile;
        errorMessage = {};
        return true;
    }
    catch (const Ort::Exception& e)
    {
        pimpl->session.reset();
        errorMessage = e.what();
        return false;
    }
    catch (const std::exception& e)
    {
        pimpl->session.reset();
        errorMessage = e.what();
        return false;
    }
#else
    juce::ignoreUnused (onnxFile);
    errorMessage = "ONNX Runtime not linked (SIGNALSTUDIO_WITH_ONNXRUNTIME=0).";
    return false;
#endif
}

bool ICLabelClassifier::classify (Recording& rec, juce::String& errorMessage)
{
    if (! rec.icaDecompositionValid || rec.icaTimeCourses.size() < 2)
    {
        errorMessage = SignalStudioUtf8::str(
            u8"Aucune d\u00e9composition ICA valide. Lancez d\u2019abord NEURICA (RUN).");
        return false;
    }

    const int K = (int) rec.icaTimeCourses.size();
    std::vector<int> iclabSensorCh;
    EegIcaChannelFilter::collectIcaIclabelSensorIndices (rec, iclabSensorCh);
    const int Cuse = (int) iclabSensorCh.size();
    if (Cuse < 2 || K < 2)
    {
        errorMessage = SignalStudioUtf8::str(
            u8"Nombre de canaux EEG ou de composantes ICA incoh\u00e9rent (apr\u00e8s exclusion Annotation / Status / Trigger).");
        return false;
    }

    rec.icaClassifierLabels.clear();
    rec.icaClassifierLabels.resize ((size_t) K, juce::String());

    const juce::File pyExe = resolvePythonExecutableForIclabel();
    const juce::File script = resolveIclabelRunScript();
    if (! pyExe.existsAsFile())
    {
        for (int i = 0; i < K; ++i) rec.icaClassifierLabels[(size_t) i] = "?";
        errorMessage = SignalStudioPython::missingInterpreterHelpText();
        return false;
    }
    if (! script.existsAsFile())
    {
        for (int i = 0; i < K; ++i) rec.icaClassifierLabels[(size_t) i] = "?";
        errorMessage = SignalStudioUtf8::str(
            u8"ICLabel : script iclabel_run.py introuvable.\n\n"
            u8"Attendu : Contents/Resources/scripts/iclabel_run.py dans l\u2019app, ou scripts/iclabel_run.py "
            u8"\u00e0 la racine du projet, ou SIGNALSTUDIO_ICLABEL_SCRIPT.\n\n"
            u8"D\u00e9pendances Python : bash scripts/install_signalstudio_python.sh puis recompiler.");
        return false;
    }

    juce::File workDir = juce::File::getSpecialLocation (juce::File::tempDirectory)
        .getChildFile ("signalstudio_iclabel_" + juce::String::toHexString (juce::Random::getSystemRandom().nextInt64()));
    if (! workDir.createDirectory())
    {
        for (int i = 0; i < K; ++i) rec.icaClassifierLabels[(size_t) i] = "?";
        errorMessage = SignalStudioUtf8::str(u8"ICLabel : impossible de cr\u00e9er un dossier temporaire.");
        return false;
    }

    ScopedTempIclabelDir cleanup { workDir };

    juce::String payloadErr;
    if (! writeIclabelPayload (workDir, rec, payloadErr))
    {
        for (int i = 0; i < K; ++i) rec.icaClassifierLabels[(size_t) i] = "?";
        errorMessage = "ICLabel : " + payloadErr;
        return false;
    }

    juce::File depsDir;
    const juce::File legacyDeps = resolveIclabelPyDepsDirectory();
    if (legacyDeps.getChildFile ("mne_icalabel").isDirectory())
    {
        depsDir = legacyDeps;
    }
    else if (interpreterHasModule (pyExe, "mne_icalabel"))
    {
        depsDir = juce::File();
    }
    else
    {
        juce::Logger::writeToLog ("[ICLabel] mne_icalabel absent — installation dans le venv unifié…");
        juce::String installErr;
        if (! installIclabelPackagesIntoInterpreter (pyExe, installErr))
        {
            const juce::File installTarget = preferredAutoInstallIclabelPyDepsDirectory();
            if (! installIclabelPyDepsWithPip (pyExe, installTarget, installErr))
            {
                for (int i = 0; i < K; ++i) rec.icaClassifierLabels[(size_t) i] = "?";
                errorMessage = installErr;
                return false;
            }
            depsDir = installTarget;
        }
    }

    juce::ChildProcess proc;
    if (! startIclabelPythonProcess (proc, pyExe, script, workDir, depsDir))
    {
        for (int i = 0; i < K; ++i) rec.icaClassifierLabels[(size_t) i] = "?";
        errorMessage = SignalStudioUtf8::str(u8"ICLabel : impossible de lancer le processus Python.");
        return false;
    }

    /** Inférence + features : plusieurs secondes à minutes selon la durée d’enregistrement. */
    if (! proc.waitForProcessToFinish (600000))
    {
        for (int i = 0; i < K; ++i) rec.icaClassifierLabels[(size_t) i] = "?";
        errorMessage = SignalStudioUtf8::str(u8"ICLabel : d\u00e9passement du d\u00e9lai (10 min).");
        return false;
    }

    const juce::String pyLog = proc.readAllProcessOutput();

    const juce::File resultFile = workDir.getChildFile ("result.json");
    if (! resultFile.existsAsFile())
    {
        for (int i = 0; i < K; ++i) rec.icaClassifierLabels[(size_t) i] = "?";
        errorMessage = SignalStudioUtf8::str(u8"ICLabel : pas de result.json apr\u00e8s Python.")
                       + (pyLog.isNotEmpty() ? juce::String ("\n") + pyLog : juce::String());
        return false;
    }

    const juce::var parsed = juce::JSON::parse (resultFile.loadFileAsString());
    if (parsed.isVoid() || parsed.isUndefined())
    {
        for (int i = 0; i < K; ++i) rec.icaClassifierLabels[(size_t) i] = "?";
        errorMessage = SignalStudioUtf8::str(u8"ICLabel : r\u00e9sultat JSON illisible.")
                       + (pyLog.isNotEmpty() ? juce::String ("\n") + pyLog : juce::String());
        return false;
    }

    const bool ok = (bool) parsed.getProperty ("ok", false);
    if (! ok)
    {
        errorMessage = parsed.getProperty ("error", juce::var()).toString();
        if (errorMessage.isEmpty())
            errorMessage = SignalStudioUtf8::str(u8"ICLabel : \u00e9chec Python.");
        const auto diagVar = parsed.getProperty ("diagnostics", juce::var());
        if (diagVar.isObject())
            errorMessage += "\nDiagnostics: " + juce::JSON::toString (diagVar, false);
        if (pyLog.isNotEmpty())
            errorMessage += juce::String ("\n---\n") + pyLog;
        if (errorMessage.contains ("No module named")
            || errorMessage.contains ("mne_icalabel")
            || errorMessage.contains ("ModuleNotFoundError"))
        {
            errorMessage += SignalStudioUtf8::str(
                u8"\n\n"
                u8"Paquets Python manquants : ex\u00e9cutez \u00e0 la racine du d\u00e9p\u00f4t :\n"
                u8"  bash scripts/install_signalstudio_python.sh\n"
                u8"puis recompilez l\u2019app (copie du venv dans le bundle).");
        }
        for (int i = 0; i < K; ++i) rec.icaClassifierLabels[(size_t) i] = "?";
        return false;
    }

    const auto labelsVar = parsed.getProperty ("labels", juce::var());
    const auto* arr = labelsVar.getArray();
    if (arr == nullptr || arr->size() != K)
    {
        for (int i = 0; i < K; ++i) rec.icaClassifierLabels[(size_t) i] = "?";
        errorMessage = SignalStudioUtf8::str(u8"ICLabel : liste de labels incorrecte.");
        return false;
    }

    for (int i = 0; i < K; ++i)
        rec.icaClassifierLabels[(size_t) i] = arr->getReference (i).toString();

    const auto reliability = parsed.getProperty ("reliability", juce::var()).toString();
    if (reliability.isNotEmpty())
        juce::Logger::writeToLog ("[ICLabel] reliability=" + reliability);
    const auto diagVar = parsed.getProperty ("diagnostics", juce::var());
    if (diagVar.isObject())
        juce::Logger::writeToLog ("[ICLabel] diagnostics: " + juce::JSON::toString (diagVar, false));

    errorMessage = {};
    return true;
}
