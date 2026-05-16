#include "FastIca.h"
#include "../Utf8Literal.h"
#include "EegIcaChannelFilter.h"
#include "DebugLog.h"
#include "SignalStudioPython.h"
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>

namespace
{
    constexpr int kMaxTimeSamplesEmbeddedFastIca = 100000;

    juce::File resolveComputeIcaScript()
    {
        if (const char* env = std::getenv ("SIGNALSTUDIO_COMPUTE_ICA_SCRIPT"))
        {
            const juce::File f (juce::String::fromUTF8 (env));
            if (f.existsAsFile()) return f;
        }

        // Dev-first: prefer workspace script so Python fixes apply without rebundling the app.
        juce::File pythonScript = juce::File::getSpecialLocation (juce::File::currentApplicationFile)
                                      .getParentDirectory()
                                      .getParentDirectory()
                                      .getParentDirectory()
                                      .getParentDirectory()
                                      .getChildFile ("scripts")
                                      .getChildFile ("compute_ica.py");
        if (pythonScript.existsAsFile()) return pythonScript;

        const juce::File cwdScript = juce::File::getCurrentWorkingDirectory().getChildFile ("scripts/compute_ica.py");
        if (cwdScript.existsAsFile()) return cwdScript;

#if JUCE_MAC || JUCE_IOS
        auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
        const juce::File bundled = exe.getParentDirectory().getParentDirectory()
            .getChildFile ("Resources/scripts/compute_ica.py");
        if (bundled.existsAsFile()) return bundled;
#endif

        return {};
    }

    bool readAllBytes (const juce::File& f, std::vector<char>& out, juce::String& err)
    {
        juce::FileInputStream s (f);
        if (! s.openedOk()) { err = "cannot open " + f.getFullPathName(); return false; }
        const auto n = (size_t) juce::jmax ((juce::int64) 0, f.getSize());
        out.resize (n);
        if (n > 0 && (size_t) s.read (out.data(), (int) n) != n) { err = "short read " + f.getFullPathName(); return false; }
        err = {};
        return true;
    }

    template <typename T>
    bool readVector (const juce::File& f, size_t count, std::vector<T>& out, juce::String& err)
    {
        std::vector<char> raw;
        if (! readAllBytes (f, raw, err)) return false;
        if (raw.size() != count * sizeof (T)) { err = "wrong size " + f.getFileName(); return false; }
        out.resize (count);
        std::memcpy (out.data(), raw.data(), count * sizeof (T));
        err = {};
        return true;
    }
} // namespace

void FastIca::clearIcaInRecording (Recording& rec)
{
    rec.icaDecompositionValid = false;
    rec.icaFittedTimeSamples = 0;
    rec.icaTimeCourses.clear();
    rec.icaTopography.clear();
    rec.icaWOnWhitened.clear();
    rec.icaPcaV.clear();
    rec.icaPcaEigenvalues.clear();
    rec.icaChannelMean.clear();
    rec.icaClassifierLabels.clear();
    rec.icaUnmixingMode = "legacy";
}

bool FastIca::runOnRecording (Recording& rec,
                              juce::String& errorMessage,
                              juce::String* optionalWarning,
                              const juce::String& algorithmKey,
                              bool fasticaDeflation,
                              bool fasticaExtendedSubgaussian,
                              const juce::String& icaContrastFun,
                              const juce::String& icaNonlinearity,
                              double icaLogcoshBeta,
                              bool icaAnnealEnabled,
                              const juce::String& icaAnnealSchedule,
                              const juce::String& icaBatchMode,
                              int icaBatchSize,
                              int icaNWorkers,
                              const juce::String& icaOptimizer,
                              double icaLearningRate,
                              bool icaAdaptiveLr,
                              const juce::String& icaLrSchedule,
                              double icaMomentum,
                              double icaAdamEpsilon,
                              double icaWeightDecay,
                              bool icaGradientClipping,
                              double icaGradientClipValue,
                              int icaMaxIterations,
                              double icaTolerance,
                              int icaPatience,
                              bool icaNesterovMomentum,
                              const juce::String& icaInitialization,
                              bool icaRandomSeedAuto,
                              int icaRandomSeed,
                              bool icaNRestartsAuto,
                              int icaNRestarts,
                              bool icaInitAmplitudeScaleAuto,
                              double icaInitAmplitudeScale,
                              bool icaStabilityPrecisionFloat32,
                              const juce::String& icaStabilityDevice,
                              const juce::String& icaStabilityWReg,
                              bool icaStabilityCondMonitor,
                              double icaStabilityCondThreshold,
                              const juce::String& icaStabilityOrthogonalization,
                              bool icaStabilitySymmetricDecorrelation,
                              const juce::String& icaStabilitySignFlip,
                              const juce::String& icaStabilitySort,
                              int icaRejectionStrategyIndex,
                              bool icaRejectionComponentsAuto,
                              juce::String icaRejectionManualIndices,
                              double icaRejectionSoftAlpha,
                              double icaRejectionBandFmin,
                              double icaRejectionBandFmax,
                              int icaRejectionRerefIndex,
                              int icaRejectionInterpIndex,
                              bool icaRejectionWaveletOn,
                              int icaRejectionWaveletLevel,
                              bool icaRejectionBaselineOn,
                              double icaRejectionPostHighpassHz)
{
    if (optionalWarning != nullptr)
        optionalWarning->clear();

    clearIcaInRecording (rec);
    const int C = (int) rec.channels.size();
    if (C < 2)
    {
        errorMessage = "At least 2 channels required for ICA";
        return false;
    }

    std::vector<int> icaSensorIdx;
    EegIcaChannelFilter::collectIcaIclabelSensorIndices (rec, icaSensorIdx);
    const int Cica = (int) icaSensorIdx.size();
    if (Cica < 2)
    {
        errorMessage = SignalStudioUtf8::str(
            u8"Pas assez de canaux EEG pour l\u2019ICA apr\u00e8s exclusion des canaux Annotation / Status / Trigger.");
        return false;
    }

    int T_common = (int) rec.channels[(size_t) icaSensorIdx[0]].samples.size();
    int T_max = T_common;
    for (int ii = 0; ii < Cica; ++ii)
    {
        const int ch = icaSensorIdx[(size_t) ii];
        const int n = (int) rec.channels[(size_t) ch].samples.size();
        if (n == 0) { errorMessage = "A channel is empty"; return false; }
        T_common = juce::jmin (T_common, n);
        T_max = juce::jmax (T_max, n);
    }
    if (T_common < 16) { errorMessage = "Time series is too short"; return false; }

    if (T_max != T_common)
    {
        juce::String longList;
        for (int ii = 0; ii < Cica; ++ii)
        {
            const int ci = icaSensorIdx[(size_t) ii];
            const int n = (int) rec.channels[(size_t) ci].samples.size();
            if (n != T_common)
            {
                if (longList.isNotEmpty())
                    longList << ", ";
                longList << rec.channels[(size_t) ci].name << " (" << n << ")";
            }
        }
        const juce::String logLine = "[FastICA/Python] Channel lengths differ among EEG sensors (min=" + juce::String (T_common)
                                     + " max=" + juce::String (T_max) + "). Using first " + juce::String (T_common)
                                     + " samples on every ICA channel.";
        juce::Logger::writeToLog (logLine);
        DBG_TO_FILE (logLine);

        if (optionalWarning != nullptr)
        {
            *optionalWarning
                = SignalStudioUtf8::str(
                      u8"NEURICA a d\u00e9tect\u00e9 des canaux de longueurs diff\u00e9rentes (asynchronisme possible, perte de paquets "
                      u8"ou erreur de fichier).\n\n"
                      u8"L\u2019ICA suppose un m\u00e9lange lin\u00e9aire instantan\u00e9 : chaque instant doit \u00eatre align\u00e9 entre tous les "
                      u8"capteurs. La troncature \u00e0 la longueur minimale (")
                  + juce::String (T_common)
                  + SignalStudioUtf8::str(u8" \u00e9chantillons, max observ\u00e9 ") + juce::String (T_max)
                  + SignalStudioUtf8::str(
                        u8") peut masquer un d\u00e9calage temporel et invalider l\u2019analyse.\n\n"
                        u8"Canaux dont la longueur diff\u00e8re de cette r\u00e9f\u00e9rence : ")
                  + (longList.isNotEmpty() ? longList : SignalStudioUtf8::str(u8"(d\u00e9tail indisponible)"))
                  + SignalStudioUtf8::str(
                        u8".\n\n"
                        u8"V\u00e9rifiez la cha\u00eene d\u2019acquisition et le fichier source avant d\u2019interpr\u00e9ter les composantes.");
        }
    }

    const int T_full = T_common;

    std::vector<std::vector<float>> eegAtFit ((size_t) Cica);
    for (int ii = 0; ii < Cica; ++ii)
    {
        const int ch = icaSensorIdx[(size_t) ii];
        const auto& src = rec.channels[(size_t) ch].samples;
        eegAtFit[(size_t) ii].assign (src.begin(), src.begin() + (size_t) T_full);
    }

    const juce::File script = resolveComputeIcaScript();
    if (! script.existsAsFile())
    {
        errorMessage = SignalStudioUtf8::str(
            u8"compute_ica.py introuvable. D\u00e9finissez SIGNALSTUDIO_COMPUTE_ICA_SCRIPT ou placez scripts/compute_ica.py \u00e0 la racine du projet.");
        DBG_TO_FILE ("[FastICA/Python] script missing: " << script.getFullPathName());
        return false;
    }

    const juce::File pyExe = SignalStudioPython::resolveInterpreter();
    if (! pyExe.existsAsFile())
    {
        errorMessage = SignalStudioUtf8::str(
            u8"Interpr\u00e9teur Python introuvable pour l\u2019ICA (d\u00e9finissez SIGNALSTUDIO_ICA_PYTHON ou installez Python 3).");
        return false;
    }

    juce::File workDir = juce::File::getSpecialLocation (juce::File::tempDirectory)
        .getChildFile ("signalstudio_ica_" + juce::String::toHexString (juce::Random::getSystemRandom().nextInt64()));
    if (! workDir.createDirectory())
    {
        errorMessage = SignalStudioUtf8::str(u8"Impossible de cr\u00e9er un dossier temporaire pour l\u2019ICA.");
        return false;
    }

    struct WorkDirCleanup
    {
        juce::File d;
        explicit WorkDirCleanup (juce::File x) : d (std::move (x)) {}
        ~WorkDirCleanup() { if (d.isDirectory()) d.deleteRecursively(); }
    } cleanup { workDir };

    {
        auto* root = new juce::DynamicObject();
        root->setProperty ("version", 1);
        root->setProperty ("n_channels", Cica);
        root->setProperty ("n_samples", T_full);
        root->setProperty ("sfreq", rec.sampleRate);
        root->setProperty ("ica_algorithm", algorithmKey.trim().toLowerCase().isNotEmpty()
                                               ? algorithmKey.trim().toLowerCase()
                                               : juce::String ("fastica"));
        root->setProperty ("ica_fastica_deflation", fasticaDeflation);
        root->setProperty ("ica_fastica_extended_subgaussian", fasticaExtendedSubgaussian);
        {
            juce::String cf = icaContrastFun.trim().toLowerCase();
            if (cf.isEmpty())
                cf = "logcosh";
            root->setProperty ("ica_contrast_fun", cf);
        }
        {
            juce::String nl = icaNonlinearity.trim().toLowerCase();
            if (nl.isEmpty())
                nl = "tanh";
            root->setProperty ("ica_nonlinearity", nl);
        }
        root->setProperty ("ica_logcosh_beta", icaLogcoshBeta);
        root->setProperty ("ica_anneal_enabled", icaAnnealEnabled);
        {
            juce::String sch = icaAnnealSchedule.trim().toLowerCase();
            if (sch != "linear" && sch != "cosine" && sch != "exponential")
                sch = "cosine";
            root->setProperty ("ica_anneal_schedule", sch);
        }
        {
            juce::String bm = icaBatchMode.trim().toLowerCase();
            if (bm != "full" && bm != "mini" && bm != "stochastic")
                bm = "full";
            root->setProperty ("ica_batch_mode", bm);
        }
        root->setProperty ("ica_batch_size", juce::jlimit (1, 65536, icaBatchSize));
        root->setProperty ("ica_n_workers", juce::jlimit (1, 64, icaNWorkers));
        {
            juce::String opt = icaOptimizer.trim().toLowerCase();
            if (opt.isEmpty())
                opt = "adam";
            root->setProperty ("ica_optimizer", opt);
        }
        root->setProperty ("ica_learning_rate", juce::jlimit (1.0e-6, 1.0, icaLearningRate));
        root->setProperty ("ica_adaptive_lr", icaAdaptiveLr);
        {
            juce::String sch = icaLrSchedule.trim().toLowerCase().replace("-", "_");
            if (sch != "constant" && sch != "step_decay" && sch != "cosine" && sch != "warm_restart")
                sch = "constant";
            root->setProperty ("ica_lr_schedule", sch);
        }
        root->setProperty ("ica_momentum", juce::jlimit (0.0, 0.999, icaMomentum));
        root->setProperty ("ica_adam_epsilon", juce::jlimit (1.0e-12, 1.0e-3, icaAdamEpsilon));
        root->setProperty ("ica_weight_decay", juce::jlimit (0.0, 1.0, icaWeightDecay));
        root->setProperty ("ica_gradient_clipping", icaGradientClipping);
        root->setProperty ("ica_gradient_clip_value", juce::jlimit (1.0e-3, 1000.0, icaGradientClipValue));
        root->setProperty ("ica_max_iterations", juce::jlimit (1, 10000, icaMaxIterations));
        root->setProperty ("ica_tolerance", juce::jlimit (1.0e-12, 1.0, icaTolerance));
        root->setProperty ("ica_patience", juce::jlimit (1, 1000, icaPatience));
        root->setProperty ("ica_nesterov_momentum", icaNesterovMomentum);
        {
            juce::String ini = icaInitialization.trim().toLowerCase();
            if (ini.isEmpty())
                ini = "default";
            root->setProperty ("ica_initialization", ini);
        }
        root->setProperty ("ica_random_seed_auto", icaRandomSeedAuto);
        root->setProperty ("ica_random_seed", juce::jlimit (0, 2147483647, icaRandomSeed));
        root->setProperty ("ica_n_restarts_auto", icaNRestartsAuto);
        root->setProperty ("ica_n_restarts", juce::jlimit (1, 64, icaNRestarts));
        root->setProperty ("ica_init_amplitude_scale_auto", icaInitAmplitudeScaleAuto);
        root->setProperty ("ica_init_amplitude_scale", juce::jlimit (1.0e-12, 1.0e12, icaInitAmplitudeScale));
        root->setProperty ("ica_stability_precision", icaStabilityPrecisionFloat32 ? juce::String ("float32") : juce::String ("float64"));
        {
            juce::String dev = icaStabilityDevice.trim().toLowerCase();
            if (dev != "cuda" && dev != "mps" && dev != "cpu")
                dev = "cpu";
            root->setProperty ("ica_stability_device", dev);
        }
        {
            juce::String wr = icaStabilityWReg.trim().toLowerCase();
            if (wr != "tikhonov" && wr != "none")
                wr = "none";
            root->setProperty ("ica_stability_w_reg", wr);
        }
        root->setProperty ("ica_stability_cond_monitor", icaStabilityCondMonitor);
        root->setProperty ("ica_stability_cond_threshold", juce::jlimit (1.0, 1.0e18, icaStabilityCondThreshold));
        {
            juce::String ortho = icaStabilityOrthogonalization.trim().toLowerCase();
            if (ortho != "gram-schmidt" && ortho != "symmetric" && ortho != "qr" && ortho != "none")
                ortho = "none";
            root->setProperty ("ica_stability_orthogonalization", ortho);
        }
        root->setProperty ("ica_stability_symmetric_decorrelation", icaStabilitySymmetricDecorrelation);
        {
            juce::String sf = icaStabilitySignFlip.trim().toLowerCase();
            if (sf != "none" && sf != "max_abs" && sf != "pos_kurtosis")
                sf = "none";
            root->setProperty ("ica_stability_sign_flip", sf);
        }
        {
            juce::String st = icaStabilitySort.trim().toLowerCase();
            if (st != "kurtosis" && st != "variance" && st != "neg_entropy" && st != "dom_frequency" && st != "user")
                st = "user";
            root->setProperty ("ica_stability_sort", st);
        }
        {
            static const char* rejStrat[] = {
                "subtract_wx", "zero_activation", "soft_threshold", "wavelet_shrink",
                "selective_frequency", "robust_subtract"
            };
            const int rsi = juce::jlimit (0, 5, icaRejectionStrategyIndex);
            root->setProperty ("ica_rejection_strategy", juce::String (rejStrat[(size_t) rsi]));
        }
        root->setProperty ("ica_rejection_components_auto", icaRejectionComponentsAuto);
        root->setProperty ("ica_rejection_manual_indices", icaRejectionManualIndices);
        root->setProperty ("ica_rejection_soft_alpha", juce::jlimit (0.0, 1.0, icaRejectionSoftAlpha));
        root->setProperty ("ica_rejection_band_fmin", juce::jlimit (0.01, 1.0e6, icaRejectionBandFmin));
        root->setProperty ("ica_rejection_band_fmax", juce::jlimit (0.01, 1.0e6, icaRejectionBandFmax));
        {
            const int rr = juce::jlimit (0, 2, icaRejectionRerefIndex);
            const char* keys[] = { "none", "average", "rest" };
            root->setProperty ("ica_rejection_rereference", juce::String (keys[(size_t) rr]));
        }
        {
            const int ii = juce::jlimit (0, 2, icaRejectionInterpIndex);
            const char* keys[] = { "spherical_spline", "laplacian", "nearest" };
            root->setProperty ("ica_rejection_interpolation", juce::String (keys[(size_t) ii]));
        }
        root->setProperty ("ica_rejection_wavelet_on", icaRejectionWaveletOn);
        root->setProperty ("ica_rejection_wavelet_level", juce::jlimit (1, 16, icaRejectionWaveletLevel));
        root->setProperty ("ica_rejection_baseline_on", icaRejectionBaselineOn);
        root->setProperty ("ica_rejection_post_highpass_hz", juce::jlimit (0.0, 1.0e6, icaRejectionPostHighpassHz));
        juce::Array<juce::var> chNames;
        for (int ii = 0; ii < Cica; ++ii)
            chNames.add (rec.channels[(size_t) icaSensorIdx[(size_t) ii]].name);
        root->setProperty ("channel_names", juce::var (chNames));
        const juce::File metaPath = workDir.getChildFile ("meta.json");
        if (! metaPath.replaceWithText (juce::JSON::toString (juce::var (root), true)))
        {
            errorMessage = SignalStudioUtf8::str(u8"\u00c9criture meta.json impossible.");
            return false;
        }
    }

    {
        juce::FileOutputStream fos (workDir.getChildFile ("eeg.f32"));
        if (! fos.openedOk())
        {
            errorMessage = SignalStudioUtf8::str(u8"\u00c9criture eeg.f32 impossible.");
            return false;
        }
        for (int ii = 0; ii < Cica; ++ii)
        {
            const auto& samples = eegAtFit[(size_t) ii];
            for (int t = 0; t < T_full; ++t)
            {
                float v = samples[(size_t) t];
                fos.write (&v, sizeof (float));
            }
        }
    }

    juce::StringArray pyArgs;
    pyArgs.add (pyExe.getFullPathName());
    pyArgs.add ("-u");
    pyArgs.add (script.getFullPathName());
    pyArgs.add (workDir.getFullPathName());

    DBG_TO_FILE ("[FastICA/Python] " << pyArgs.joinIntoString (" "));

    juce::ChildProcess proc;
    if (! proc.start (pyArgs))
    {
        errorMessage = SignalStudioUtf8::str(u8"Impossible de lancer compute_ica.py.");
        return false;
    }

    /** readAllProcessOutput bloque jusqu’à la fin du processus (comme pour xdf_loader). */
    juce::String pyLog = proc.readAllProcessOutput();
    const int exitCode = proc.getExitCode();

    const juce::File resultFile = workDir.getChildFile ("result.json");
    if (! resultFile.existsAsFile())
    {
        errorMessage = SignalStudioUtf8::str(u8"compute_ica.py a \u00e9chou\u00e9 (code ") + juce::String (exitCode)
                       + SignalStudioUtf8::str(u8").");
        if (pyLog.isNotEmpty()) errorMessage += "\n" + pyLog;
        return false;
    }

    const juce::var parsed = juce::JSON::parse (resultFile.loadFileAsString());
    if (! parsed.isObject())
    {
        errorMessage = SignalStudioUtf8::str(u8"R\u00e9sultat ICA JSON illisible.");
        if (pyLog.isNotEmpty()) errorMessage += "\n" + pyLog;
        return false;
    }

    const bool ok = (bool) parsed.getProperty ("ok", false);
    if (! ok)
    {
        errorMessage = parsed.getProperty ("error", juce::var()).toString();
        if (errorMessage.isEmpty())
            errorMessage = SignalStudioUtf8::str(u8"ICA Python a retourn\u00e9 ok=false.");
        if (pyLog.isNotEmpty()) errorMessage += "\n" + pyLog;
        return false;
    }
    if (exitCode != 0)
    {
        errorMessage = SignalStudioUtf8::str(u8"compute_ica.py a \u00e9chou\u00e9 (code ") + juce::String (exitCode)
                       + SignalStudioUtf8::str(u8") malgr\u00e9 ok=true.");
        if (pyLog.isNotEmpty()) errorMessage += "\n" + pyLog;
        return false;
    }

    const int Tfit = (int) parsed.getProperty ("n_samples_fit", 0);
    if (Tfit <= 0 || Tfit > T_full)
    {
        errorMessage = SignalStudioUtf8::str(u8"R\u00e9sultat ICA : n_samples_fit invalide.");
        return false;
    }

    const int K = (int) parsed.getProperty ("n_ica_components", juce::var (Cica));
    const int P = (int) parsed.getProperty ("n_pca_components", juce::var (Cica));
    if (K < 2 || K > Cica)
    {
        errorMessage = SignalStudioUtf8::str(u8"R\u00e9sultat ICA : n_ica_components invalide.");
        return false;
    }
    if (P < 1)
    {
        errorMessage = SignalStudioUtf8::str(u8"R\u00e9sultat ICA : n_pca_components invalide.");
        return false;
    }

    {
        juce::String mode = parsed.getProperty ("ica_unmixing_mode", juce::var ("legacy")).toString().toLowerCase();
        if (mode == "direct")
            rec.icaUnmixingMode = "direct";
        else
            rec.icaUnmixingMode = "legacy";
    }

    juce::String ioErr;
    std::vector<double> mean64, pcaV64, pcaEig64, wWhite64, topo64;
    std::vector<float> sources32;

    if (! readVector (workDir.getChildFile ("ica_mean.f64"), (size_t) Cica, mean64, ioErr)) { errorMessage = ioErr; return false; }
    if (! readVector (workDir.getChildFile ("pca_v.f64"), (size_t) (P * Cica), pcaV64, ioErr)) { errorMessage = ioErr; return false; }
    if (! readVector (workDir.getChildFile ("pca_eigenvalues.f64"), (size_t) P, pcaEig64, ioErr)) { errorMessage = ioErr; return false; }
    if (! readVector (workDir.getChildFile ("w_whitened.f64"), (size_t) (K * Cica), wWhite64, ioErr)) { errorMessage = ioErr; return false; }
    if (! readVector (workDir.getChildFile ("ica_topo.f64"), (size_t) (K * Cica), topo64, ioErr)) { errorMessage = ioErr; return false; }
    if (! readVector (workDir.getChildFile ("ica_sources.f32"), (size_t) ((size_t) K * (size_t) Tfit), sources32, ioErr)) { errorMessage = ioErr; return false; }

    std::vector<char> isIcaSensor ((size_t) C, 0);
    for (int idx : icaSensorIdx)
        isIcaSensor[(size_t) idx] = 1;

    std::vector<double> meanFull ((size_t) C);
    for (int ii = 0; ii < Cica; ++ii)
        meanFull[(size_t) icaSensorIdx[(size_t) ii]] = mean64[(size_t) ii];
    for (int ch = 0; ch < C; ++ch)
    {
        if (isIcaSensor[(size_t) ch] != 0)
            continue;
        const auto& s = rec.channels[(size_t) ch].samples;
        const int nt = juce::jmin (T_full, (int) s.size());
        double sum = 0.0;
        for (int t = 0; t < nt; ++t)
            sum += (double) s[(size_t) t];
        meanFull[(size_t) ch] = nt > 0 ? sum / (double) nt : 0.0;
    }

    std::vector<double> pcaVFull ((size_t) (P * C), 0.0);
    for (int row = 0; row < P; ++row)
        for (int ii = 0; ii < Cica; ++ii)
            pcaVFull[(size_t) (row * C + icaSensorIdx[(size_t) ii])] = pcaV64[(size_t) (row * Cica + ii)];

    std::vector<double> wFull ((size_t) (K * C), 0.0);
    for (int k = 0; k < K; ++k)
        for (int ii = 0; ii < Cica; ++ii)
            wFull[(size_t) (k * C + icaSensorIdx[(size_t) ii])] = wWhite64[(size_t) (k * Cica + ii)];

    std::vector<double> topoFull ((size_t) (K * C), 0.0);
    for (int k = 0; k < K; ++k)
        for (int ii = 0; ii < Cica; ++ii)
            topoFull[(size_t) (k * C + icaSensorIdx[(size_t) ii])] = topo64[(size_t) (k * Cica + ii)];

    rec.icaChannelMean = std::move (meanFull);
    rec.icaPcaV = std::move (pcaVFull);
    rec.icaPcaEigenvalues = std::move (pcaEig64);
    rec.icaWOnWhitened = std::move (wFull);
    rec.icaFittedTimeSamples = Tfit;

    rec.icaTopography.resize ((size_t) K);
    for (int ic = 0; ic < K; ++ic)
    {
        rec.icaTopography[(size_t) ic].resize ((size_t) C);
        for (int ch = 0; ch < C; ++ch)
            rec.icaTopography[(size_t) ic][(size_t) ch] = topoFull[(size_t) (ic * C + ch)];
    }

    rec.icaTimeCourses.resize ((size_t) K);
    for (int ic = 0; ic < K; ++ic)
    {
        rec.icaTimeCourses[(size_t) ic].resize ((size_t) Tfit);
        for (int t = 0; t < Tfit; ++t)
            rec.icaTimeCourses[(size_t) ic][(size_t) t] = sources32[(size_t) (ic * (size_t) Tfit + (size_t) t)];
    }

    rec.icaDecompositionValid = true;

    for (int ii = 0; ii < Cica; ++ii)
    {
        const int ch = icaSensorIdx[(size_t) ii];
        rec.channels[(size_t) ch].samples = std::move (eegAtFit[(size_t) ii]);
    }
    rec.totalSamples = T_full;
    if (rec.sampleRate > 1.0e-9)
        rec.totalDuration = (double) T_full / rec.sampleRate;

    if (rec.originalChannels.size() == (size_t) C)
    {
        for (int ii = 0; ii < Cica; ++ii)
        {
            const int c = icaSensorIdx[(size_t) ii];
            auto& os = rec.originalChannels[(size_t) c].samples;
            if ((int) os.size() > T_full)
                os.resize ((size_t) T_full);
            else if ((int) os.size() < T_full)
                os.resize ((size_t) T_full, 0.0f);
        }
    }

    errorMessage = {};
    DBG_TO_FILE ("[FastICA/Python] OK C=" << C << " Cica=" << Cica << " K=" << K << " P=" << P << " Tfit=" << Tfit << " Tfull=" << T_full);
    return true;
}
