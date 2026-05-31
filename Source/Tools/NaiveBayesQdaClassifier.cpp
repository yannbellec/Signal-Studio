#include "NaiveBayesQdaClassifier.h"
#include "../SignalStudioPython.h"
#include "../Utf8Literal.h"
#include "EegIcaChannelFilter.h"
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

    static void cacheNbQdaVizFromResult (const juce::File& workDir,
                                         const char* resultKey,
                                         juce::String& destField)
    {
        const juce::File resultFile = workDir.getChildFile ("result.json");
        if (! resultFile.existsAsFile())
            return;

        const juce::var resultJson = juce::JSON::parse (resultFile);
        const auto block = resultJson.getProperty (resultKey, juce::var());
        if (! block.isObject())
            return;

        const bool blockOk = (bool) block.getProperty ("ok", false);
        if (! blockOk && ! juce::String (resultKey).equalsIgnoreCase ("gaussian_viz"))
            return;

        if (blockOk || juce::String (resultKey).equalsIgnoreCase ("gaussian_viz"))
            destField = juce::JSON::toString (block);
    }

    static juce::File resolveNbQdaScript()
    {
        if (const char* env = std::getenv ("SIGNALSTUDIO_NB_QDA_SCRIPT"))
        {
            const juce::File f (juce::String::fromUTF8 (env));
            if (f.existsAsFile()) return f;
        }

        juce::File fromProject = juce::File::getSpecialLocation (juce::File::currentApplicationFile)
                                     .getParentDirectory()
                                     .getParentDirectory()
                                     .getParentDirectory()
                                     .getParentDirectory()
                                     .getChildFile ("scripts")
                                     .getChildFile ("nbqda_run.py");
        if (fromProject.existsAsFile()) return fromProject;

        const juce::File cwdScript = juce::File::getCurrentWorkingDirectory().getChildFile ("scripts/nbqda_run.py");
        if (cwdScript.existsAsFile()) return cwdScript;

        auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
#if JUCE_MAC || JUCE_IOS
        const juce::File bundled = exe.getParentDirectory().getParentDirectory()
            .getChildFile ("Resources/scripts/nbqda_run.py");
        if (bundled.existsAsFile()) return bundled;
#endif
        return {};
    }

    static juce::File appSupportNbQdaRoot()
    {
#if JUCE_MAC || JUCE_IOS
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
            .getChildFile ("Application Support")
            .getChildFile ("Signal Studio")
            .getChildFile ("nbqda_models");
#else
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
            .getChildFile ("Signal Studio")
            .getChildFile ("nbqda_models");
#endif
    }

    static bool writePayload (const juce::File& workDir,
                              Recording& rec,
                              const juce::String& action,
                              const NaiveBayesQdaClassifier::Params& params,
                              const juce::File& modelPathForPredict,
                              juce::String& err)
    {
        std::vector<int> useCh;
        EegIcaChannelFilter::collectIcaIclabelSensorIndices (rec, useCh);
        useCh.erase (std::remove_if (useCh.begin(), useCh.end(),
                                     [&rec] (int u) { return rec.channels[(size_t) u].excluded; }),
                       useCh.end());
        const int Cuse = (int) useCh.size();
        if (Cuse < 1)
        {
            err = SignalStudioUtf8::str(u8"Aucun canal EEG actif (hors Annotation / Status / Trigger).");
            return false;
        }

        int T = EegIcaChannelFilter::firstIcaSensorNumSamples (rec);
        if (T < 32)
        {
            err = SignalStudioUtf8::str(u8"Signal trop court pour l\u2019analyse par \u00e9poques.");
            return false;
        }

        for (int u : useCh)
        {
            const auto& ch = rec.channels[(size_t) u];
            if (ch.excluded)
                continue;
            if ((int) ch.samples.size() != T)
            {
                err = SignalStudioUtf8::str(u8"Longueurs de canaux incoh\u00e9rentes.");
                return false;
            }
        }

        auto* root = new juce::DynamicObject();
        root->setProperty ("version", 1);
        root->setProperty ("action", action);
        root->setProperty ("model", params.model);
        root->setProperty ("feature_mode", params.featureMode);
        root->setProperty ("label_mode", params.labelMode);
        root->setProperty ("n_classes", juce::jlimit (2, 8, params.numClasses));
        root->setProperty ("n_channels", Cuse);
        root->setProperty ("n_samples", T);
        root->setProperty ("sfreq", rec.sampleRate);
        root->setProperty ("epoch_length_sec", juce::jlimit (0.25, 10.0, params.epochLengthSec));

        if (modelPathForPredict.existsAsFile())
            root->setProperty ("model_path", modelPathForPredict.getFullPathName());

        juce::Array<juce::var> chNames;
        for (int i = 0; i < Cuse; ++i)
            chNames.add (rec.channels[(size_t) useCh[(size_t) i]].name);
        root->setProperty ("channel_names", juce::var (chNames));

        juce::Array<juce::var> markers;
        for (const auto& m : rec.markers)
        {
            auto* mo = new juce::DynamicObject();
            mo->setProperty ("time", m.time);
            mo->setProperty ("text", m.text);
            markers.add (juce::var (mo));
        }
        root->setProperty ("markers", juce::var (markers));

        if (! workDir.getChildFile ("meta.json").replaceWithText (juce::JSON::toString (juce::var (root), true)))
        {
            err = SignalStudioUtf8::str(u8"meta.json : \u00e9criture impossible.");
            return false;
        }

        juce::FileOutputStream fos (workDir.getChildFile ("eeg.f32"));
        if (! fos.openedOk())
        {
            err = SignalStudioUtf8::str(u8"eeg.f32 : \u00e9criture impossible.");
            return false;
        }
        for (int i = 0; i < Cuse; ++i)
        {
            const int c = useCh[(size_t) i];
            const auto& ch = rec.channels[(size_t) c];
            for (int t = 0; t < T; ++t)
            {
                const float v = ch.samples[(size_t) t];
                fos.write (&v, sizeof (float));
            }
        }
        return true;
    }

    static void parseGaussianClassArray (const juce::var& arrVar, std::vector<NbQdaGaussianClassStats>& out)
    {
        out.clear();
        const auto* arr = arrVar.getArray();
        if (arr == nullptr)
            return;
        for (const auto& cv : *arr)
        {
            NbQdaGaussianClassStats s;
            s.classId = (int) cv.getProperty ("class_id", 0);
            s.mean = (double) cv.getProperty ("mean", 0.0);
            s.std = (double) cv.getProperty ("std", 1e-6);
            out.push_back (s);
        }
    }

    static void parseXYPointArray (const juce::var& arrVar, NbQdaScatterPolyline& out)
    {
        out.pts.clear();
        const auto* arr = arrVar.getArray();
        if (arr == nullptr)
            return;
        for (const auto& pt : *arr)
        {
            if (const auto* xy = pt.getArray(); xy != nullptr && xy->size() >= 2)
                out.pts.emplace_back ((double) (*xy)[0], (double) (*xy)[1]);
        }
    }

    static void parsePolylineList (const juce::var& arrVar, std::vector<NbQdaScatterPolyline>& out)
    {
        out.clear();
        const auto* arr = arrVar.getArray();
        if (arr == nullptr)
            return;
        for (const auto& plVar : *arr)
        {
            NbQdaScatterPolyline pl;
            parseXYPointArray (plVar, pl);
            if (pl.pts.size() >= 2)
                out.push_back (std::move (pl));
        }
    }

    static void parseCalibrationPoints (const juce::var& block, std::vector<NbQdaCalibrationBinPoint>& pts,
                                        double& brier, double& ece, bool& hasMetrics)
    {
        pts.clear();
        brier = -1.0;
        ece = -1.0;
        hasMetrics = false;
        if (! block.isObject())
            return;
        if (const auto* arr = block.getProperty ("points", juce::var()).getArray())
            for (const auto& pv : *arr)
            {
                NbQdaCalibrationBinPoint p;
                p.meanPredicted = (double) pv.getProperty ("mean_predicted", 0.0);
                p.fractionPositive = (double) pv.getProperty ("fraction_positive", 0.0);
                pts.push_back (p);
            }
        const auto bVar = block.getProperty ("brier_score", juce::var());
        if (! bVar.isVoid() && ! bVar.isString())
        {
            brier = (double) bVar;
            hasMetrics = true;
        }
        const auto eVar = block.getProperty ("ece", juce::var());
        if (! eVar.isVoid() && ! eVar.isString())
        {
            ece = (double) eVar;
            hasMetrics = true;
        }
    }

    static void parseCalibrationViz (const juce::var& cv, NbQdaCalibrationViz& out)
    {
        out = {};
        if (! cv.isObject())
            return;
        out.ok = (bool) cv.getProperty ("ok", false);
        out.error = cv.getProperty ("error", juce::var()).toString();
        out.modelKey = cv.getProperty ("model_key", juce::var()).toString();
        out.evaluationDescription = cv.getProperty ("evaluation_description", juce::var()).toString();
        out.nBins = (int) cv.getProperty ("n_bins", 10);
        out.nEvalEpochs = (int) cv.getProperty ("n_eval_epochs", 0);
        out.note = cv.getProperty ("note", juce::var()).toString();
        out.calibratedError = cv.getProperty ("calibrated_error", juce::var()).toString();
        out.recommendCalibratedClassifierCv =
            (bool) cv.getProperty ("recommend_calibrated_classifier_cv", false);

        auto setOptional = [] (const juce::var& v, double& dst, bool& has) {
            if (! v.isVoid() && ! v.isString())
            {
                dst = (double) v;
                has = true;
            }
        };
        setOptional (cv.getProperty ("mean_ece_uncalibrated", juce::var()), out.meanEceUncalibrated,
                     out.hasMeanEceUncalibrated);
        setOptional (cv.getProperty ("mean_ece_calibrated", juce::var()), out.meanEceCalibrated,
                     out.hasMeanEceCalibrated);
        setOptional (cv.getProperty ("mean_brier_uncalibrated", juce::var()), out.meanBrierUncalibrated,
                     out.hasMeanBrierUncalibrated);
        setOptional (cv.getProperty ("mean_brier_calibrated", juce::var()), out.meanBrierCalibrated,
                     out.hasMeanBrierCalibrated);

        if (const auto* curves = cv.getProperty ("curves_ovr", juce::var()).getArray())
        {
            for (const auto& row : *curves)
            {
                NbQdaCalibrationClassCurve c;
                c.classId = (int) row.getProperty ("class_id", 0);
                c.classIndex = (int) row.getProperty ("class_index", c.classId);
                parseCalibrationPoints (row.getProperty ("uncalibrated", juce::var()),
                                        c.uncalibratedPoints, c.brierUncalibrated, c.eceUncalibrated,
                                        c.hasUncalibratedMetrics);
                if (row.getProperty ("calibrated", juce::var()).isObject())
                {
                    parseCalibrationPoints (row.getProperty ("calibrated", juce::var()),
                                            c.calibratedPoints, c.brierCalibrated, c.eceCalibrated,
                                            c.hasCalibratedMetrics);
                    c.hasCalibratedCurve = ! c.calibratedPoints.empty();
                }
                out.curvesOvr.push_back (std::move (c));
            }
        }
    }

    static void parseFeatureImportanceViz (const juce::var& fv, NbQdaFeatureImportanceViz& out)
    {
        out = {};
        if (! fv.isObject())
            return;
        out.ok = (bool) fv.getProperty ("ok", false);
        out.error = fv.getProperty ("error", juce::var()).toString();
        out.modelKey = fv.getProperty ("model_key", juce::var()).toString();
        out.evaluationDescription = fv.getProperty ("evaluation_description", juce::var()).toString();
        out.formula = fv.getProperty ("formula", juce::var()).toString();
        out.sklearnReference = fv.getProperty ("sklearn_reference", juce::var()).toString();
        out.ratioMax = (double) fv.getProperty ("ratio_max", 0.0);

        if (const auto* featArr = fv.getProperty ("features", juce::var()).getArray())
        {
            for (const auto& row : *featArr)
            {
                NbQdaFeatureImportanceRow r;
                r.index = (int) row.getProperty ("index", 0);
                r.rank = (int) row.getProperty ("rank", 0);
                r.name = row.getProperty ("name", juce::var()).toString();
                r.varianceRatio = (double) row.getProperty ("variance_ratio", 0.0);
                r.meanDiffSquared = (double) row.getProperty ("mean_diff_squared", 0.0);
                r.meanVariance = (double) row.getProperty ("mean_variance", 0.0);
                r.fClassif = (double) row.getProperty ("f_classif", 0.0);
                out.features.push_back (std::move (r));
            }
        }
    }

    static void parseLogProbaTrialsViz (const juce::var& lv, NbQdaLogProbaTrialsViz& out)
    {
        out = {};
        if (! lv.isObject())
            return;
        out.ok = (bool) lv.getProperty ("ok", false);
        out.error = lv.getProperty ("error", juce::var()).toString();
        out.modelKey = lv.getProperty ("model_key", juce::var()).toString();
        out.evaluationDescription = lv.getProperty ("evaluation_description", juce::var()).toString();
        out.sklearnMethod = lv.getProperty ("sklearn", juce::var()).toString();
        out.nTrials = (int) lv.getProperty ("n_trials", 0);
        out.logProbaMin = (double) lv.getProperty ("log_proba_min", 0.0);
        out.logProbaMax = (double) lv.getProperty ("log_proba_max", 0.0);
        out.marginThresholdAmbiguous = (double) lv.getProperty ("margin_threshold_ambiguous", 0.0);

        const auto summary = lv.getProperty ("summary", juce::var());
        if (summary.isObject())
        {
            out.nMisclassified = (int) summary.getProperty ("n_misclassified", 0);
            out.nAmbiguous = (int) summary.getProperty ("n_ambiguous", 0);
            out.nLowConfidence = (int) summary.getProperty ("n_low_confidence", 0);
            out.meanMarginLog = (double) summary.getProperty ("mean_margin_log", 0.0);
        }

        if (const auto* labels = lv.getProperty ("class_labels", juce::var()).getArray())
            for (const auto& v : *labels)
                out.classLabels.push_back ((int) v);

        if (const auto* trials = lv.getProperty ("trials", juce::var()).getArray())
        {
            for (const auto& tv : *trials)
            {
                NbQdaLogProbaTrial t;
                t.trialIndex = (int) tv.getProperty ("trial_index", 0);
                t.timeSec = (double) tv.getProperty ("time_sec", 0.0);
                t.trueClassId = (int) tv.getProperty ("true_class_id", 0);
                t.predictedClassId = (int) tv.getProperty ("predicted_class_id", 0);
                t.marginLog = (double) tv.getProperty ("margin_log", 0.0);
                t.maxLogProba = (double) tv.getProperty ("max_log_proba", 0.0);
                t.misclassified = (bool) tv.getProperty ("is_misclassified", false);
                t.ambiguous = (bool) tv.getProperty ("is_ambiguous", false);
                t.lowConfidence = (bool) tv.getProperty ("is_low_confidence", false);
                if (const auto* lp = tv.getProperty ("log_proba", juce::var()).getArray())
                    for (const auto& p : *lp)
                        t.logProba.push_back ((double) p);
                out.trials.push_back (std::move (t));
            }
        }
    }

    static void parseRocCurveViz (const juce::var& rv, NbQdaRocCurveViz& out)
    {
        out = {};
        if (! rv.isObject())
            return;
        out.ok = (bool) rv.getProperty ("ok", false);
        out.error = rv.getProperty ("error", juce::var()).toString();
        out.modelKey = rv.getProperty ("model_key", juce::var()).toString();
        out.evaluation = rv.getProperty ("evaluation", juce::var()).toString();
        out.evaluationDescription = rv.getProperty ("evaluation_description", juce::var()).toString();
        out.nEvalEpochs = (int) rv.getProperty ("n_eval_epochs", 0);

        const auto macroVar = rv.getProperty ("macro_auc_ovr", juce::var());
        if (! macroVar.isVoid() && ! macroVar.isString())
        {
            out.macroAucOvr = (double) macroVar;
            out.hasMacroAuc = std::isfinite (out.macroAucOvr);
        }
        const auto wVar = rv.getProperty ("weighted_auc_ovr", juce::var());
        if (! wVar.isVoid() && ! wVar.isString())
        {
            out.weightedAucOvr = (double) wVar;
            out.hasWeightedAuc = std::isfinite (out.weightedAucOvr);
        }

        if (const auto* labels = rv.getProperty ("class_labels", juce::var()).getArray())
            for (const auto& v : *labels)
                out.classLabels.push_back ((int) v);

        if (const auto* curves = rv.getProperty ("curves_ovr", juce::var()).getArray())
        {
            for (const auto& cv : *curves)
            {
                NbQdaRocCurveOvr curve;
                curve.classId = (int) cv.getProperty ("class_id", 0);
                const auto aucVar = cv.getProperty ("auc", juce::var());
                if (! aucVar.isVoid() && ! aucVar.isString())
                {
                    curve.auc = (double) aucVar;
                    curve.hasAuc = std::isfinite (curve.auc);
                }
                curve.aucNote = cv.getProperty ("auc_note", juce::var()).toString();
                if (const auto* pts = cv.getProperty ("curve", juce::var()).getArray())
                    for (const auto& pt : *pts)
                    {
                        if (pt.isObject())
                            curve.curve.emplace_back ((double) pt.getProperty ("fpr", 0.0),
                                                      (double) pt.getProperty ("tpr", 0.0));
                    }
                out.curvesOvr.push_back (std::move (curve));
            }
        }
    }

    static void parseConfusionMatrixViz (const juce::var& cv, NbQdaConfusionMatrixViz& out)
    {
        out = {};
        if (! cv.isObject())
            return;
        out.ok = (bool) cv.getProperty ("ok", false);
        out.error = cv.getProperty ("error", juce::var()).toString();
        out.modelKey = cv.getProperty ("model_key", juce::var()).toString();
        out.evaluation = cv.getProperty ("evaluation", juce::var()).toString();
        out.evaluationDescription = cv.getProperty ("evaluation_description", juce::var()).toString();
        out.nEvalEpochs = (int) cv.getProperty ("n_eval_epochs", 0);
        out.accuracy = (double) cv.getProperty ("accuracy", 0.0);
        out.macroF1 = (double) cv.getProperty ("macro_f1", 0.0);

        if (const auto* labels = cv.getProperty ("class_labels", juce::var()).getArray())
            for (const auto& v : *labels)
                out.classLabels.push_back ((int) v);

        if (const auto* mat = cv.getProperty ("matrix_counts", juce::var()).getArray())
        {
            for (const auto& rowVar : *mat)
            {
                std::vector<int> row;
                if (const auto* rowArr = rowVar.getArray())
                    for (const auto& cell : *rowArr)
                        row.push_back ((int) cell);
                if (! row.empty())
                    out.matrixCounts.push_back (std::move (row));
            }
        }

        if (const auto* matN = cv.getProperty ("matrix_row_normalized", juce::var()).getArray())
        {
            for (const auto& rowVar : *matN)
            {
                std::vector<double> row;
                if (const auto* rowArr = rowVar.getArray())
                    for (const auto& cell : *rowArr)
                        row.push_back ((double) cell);
                if (! row.empty())
                    out.matrixRowNormalized.push_back (std::move (row));
            }
        }

        if (const auto* pcArr = cv.getProperty ("per_class", juce::var()).getArray())
        {
            for (const auto& pv : *pcArr)
            {
                NbQdaConfusionClassMetrics m;
                m.classId = (int) pv.getProperty ("class_id", 0);
                m.tp = (int) pv.getProperty ("tp", 0);
                m.fp = (int) pv.getProperty ("fp", 0);
                m.fn = (int) pv.getProperty ("fn", 0);
                m.tn = (int) pv.getProperty ("tn", 0);
                m.support = (int) pv.getProperty ("support", 0);
                m.precision = (double) pv.getProperty ("precision", 0.0);
                m.recall = (double) pv.getProperty ("recall", 0.0);
                m.f1 = (double) pv.getProperty ("f1", 0.0);
                m.tpRate = (double) pv.getProperty ("tp_rate", m.recall);
                m.fpRate = (double) pv.getProperty ("fp_rate", 0.0);
                m.fnRate = (double) pv.getProperty ("fn_rate", 0.0);
                out.perClass.push_back (m);
            }
        }
    }

    static void parseCovarianceScatterViz (const juce::var& sv, NbQdaCovarianceScatterViz& out)
    {
        out = {};
        if (! sv.isObject())
            return;
        out.ok = (bool) sv.getProperty ("ok", false);
        out.error = sv.getProperty ("error", juce::var()).toString();
        out.modelKey = sv.getProperty ("model_key", juce::var()).toString();
        out.evaluationDescription = sv.getProperty ("evaluation_description", juce::var()).toString();
        out.featureX = sv.getProperty ("feature_x", juce::var()).toString();
        out.featureY = sv.getProperty ("feature_y", juce::var()).toString();

        const auto limits = sv.getProperty ("plot_limits", juce::var());
        if (limits.isObject())
        {
            out.xMin = (double) limits.getProperty ("x_min", 0.0);
            out.xMax = (double) limits.getProperty ("x_max", 1.0);
            out.yMin = (double) limits.getProperty ("y_min", 0.0);
            out.yMax = (double) limits.getProperty ("y_max", 1.0);
        }

        if (const auto* ptArr = sv.getProperty ("points", juce::var()).getArray())
        {
            for (const auto& pv : *ptArr)
            {
                NbQdaScatterPoint p;
                p.x = (double) pv.getProperty ("x", 0.0);
                p.y = (double) pv.getProperty ("y", 0.0);
                p.classId = (int) pv.getProperty ("class_id", 0);
                p.predicted = (int) pv.getProperty ("predicted", p.classId);
                out.points.push_back (p);
            }
        }

        if (const auto* clsArr = sv.getProperty ("classes", juce::var()).getArray())
        {
            for (const auto& cv : *clsArr)
            {
                NbQdaScatterClassViz c;
                c.classId = (int) cv.getProperty ("class_id", 0);
                if (const auto* meanArr = cv.getProperty ("mean", juce::var()).getArray();
                    meanArr != nullptr && meanArr->size() >= 2)
                {
                    c.meanX = (double) (*meanArr)[0];
                    c.meanY = (double) (*meanArr)[1];
                }
                parseXYPointArray (cv.getProperty ("ellipse_1sigma", juce::var()), c.ellipse1Sigma);
                parseXYPointArray (cv.getProperty ("ellipse_2sigma", juce::var()), c.ellipse2Sigma);
                out.classes.push_back (std::move (c));
            }
        }

        const auto boundaries = sv.getProperty ("boundaries", juce::var());
        if (boundaries.isObject())
        {
            const auto gnb = boundaries.getProperty ("gnb", juce::var());
            if (gnb.isObject())
            {
                out.gnbBoundaryLabel = gnb.getProperty ("label", juce::var()).toString();
                parsePolylineList (gnb.getProperty ("polylines", juce::var()), out.gnbBoundaries);
            }
            const auto qda = boundaries.getProperty ("qda", juce::var());
            if (qda.isObject())
            {
                out.qdaBoundaryLabel = qda.getProperty ("label", juce::var()).toString();
                out.qdaBoundaryError = qda.getProperty ("error", juce::var()).toString();
                parsePolylineList (qda.getProperty ("polylines", juce::var()), out.qdaBoundaries);
            }
        }
    }

    static bool parseResult (const juce::var& parsed, NaiveBayesQdaResult& out, juce::String& err)
    {
        out = {};
        if (! parsed.isObject())
        {
            err = SignalStudioUtf8::str(u8"result.json illisible.");
            return false;
        }
        out.ok = (bool) parsed.getProperty ("ok", false);
        out.error = parsed.getProperty ("error", juce::var()).toString();
        out.summary = parsed.getProperty ("summary", juce::var()).toString();
        out.modelPath = parsed.getProperty ("model_path", juce::var()).toString();
        out.modelKey = parsed.getProperty ("model", juce::var()).toString();
        out.trainAccuracy = (float) (double) parsed.getProperty ("train_accuracy", juce::var (-1.0));

        const auto gv = parsed.getProperty ("gaussian_viz", juce::var());
        if (gv.isObject())
        {
            if (out.modelKey.isEmpty())
                out.modelKey = gv.getProperty ("model_key", juce::var()).toString();
            if (const auto* featArr = gv.getProperty ("features", juce::var()).getArray())
            {
                for (const auto& fv : *featArr)
                {
                    NbQdaGaussianFeatureViz feat;
                    feat.name = fv.getProperty ("name", juce::var()).toString();
                    parseGaussianClassArray (fv.getProperty ("model", juce::var()), feat.model);
                    parseGaussianClassArray (fv.getProperty ("empirical", juce::var()), feat.empirical);
                    feat.overlapPrimary = (double) fv.getProperty ("overlap", juce::var (0.0));
                    if (feat.overlapPrimary <= 0.0)
                        feat.overlapPrimary = (double) fv.getProperty ("overlap_pct", juce::var (0.0)) / 100.0;
                    feat.overlapMax = (double) fv.getProperty ("overlap_max", juce::var (feat.overlapPrimary));
                    if (feat.overlapMax < feat.overlapPrimary)
                        feat.overlapMax = feat.overlapPrimary;
                    out.gaussianFeatures.push_back (std::move (feat));
                }
            }
        }

        parseCovarianceScatterViz (parsed.getProperty ("covariance_scatter_viz", juce::var()), out.scatterViz);
        if (out.scatterViz.ok && out.modelKey.isEmpty())
            out.modelKey = out.scatterViz.modelKey;

        parseConfusionMatrixViz (parsed.getProperty ("confusion_matrix_viz", juce::var()), out.confusionViz);
        if (out.confusionViz.ok && out.modelKey.isEmpty())
            out.modelKey = out.confusionViz.modelKey;

        parseRocCurveViz (parsed.getProperty ("roc_curve_viz", juce::var()), out.rocViz);
        if (out.rocViz.ok && out.modelKey.isEmpty())
            out.modelKey = out.rocViz.modelKey;

        parseLogProbaTrialsViz (parsed.getProperty ("log_proba_trials_viz", juce::var()), out.logProbaViz);
        if (out.logProbaViz.ok && out.modelKey.isEmpty())
            out.modelKey = out.logProbaViz.modelKey;

        parseFeatureImportanceViz (parsed.getProperty ("feature_importance_viz", juce::var()),
                                   out.featureImportanceViz);
        if (out.featureImportanceViz.ok && out.modelKey.isEmpty())
            out.modelKey = out.featureImportanceViz.modelKey;

        parseCalibrationViz (parsed.getProperty ("calibration_viz", juce::var()), out.calibrationViz);
        if (out.calibrationViz.ok && out.modelKey.isEmpty())
            out.modelKey = out.calibrationViz.modelKey;

        if (const auto* times = parsed.getProperty ("epoch_times_sec", juce::var()).getArray())
        {
            out.epochTimesSec.reserve (times->size());
            for (const auto& v : *times)
                out.epochTimesSec.push_back ((double) v);
        }
        if (const auto* preds = parsed.getProperty ("predictions", juce::var()).getArray())
        {
            out.predictions.reserve (preds->size());
            for (const auto& v : *preds)
                out.predictions.push_back ((int) v);
        }
        if (const auto* probOuter = parsed.getProperty ("probabilities", juce::var()).getArray())
        {
            out.probabilities.reserve (probOuter->size());
            for (const auto& rowVar : *probOuter)
            {
                std::vector<float> row;
                if (const auto* rowArr = rowVar.getArray())
                    for (const auto& p : *rowArr)
                        row.push_back ((float) (double) p);
                out.probabilities.push_back (std::move (row));
            }
        }

        if (! out.ok)
        {
            err = out.error.isNotEmpty() ? out.error
                                         : SignalStudioUtf8::str(u8"nbqda_run.py a \u00e9chou\u00e9.");
            return false;
        }
        err = {};
        return true;
    }

    static bool runPython (const juce::File& workDir, juce::String& err, NaiveBayesQdaResult& out)
    {
        const juce::File pyExe = SignalStudioPython::resolveInterpreter();
        const juce::File script = resolveNbQdaScript();
        if (! pyExe.existsAsFile())
        {
            err = SignalStudioPython::missingInterpreterHelpText();
            return false;
        }
        if (! script.existsAsFile())
        {
            err = SignalStudioUtf8::str(
                u8"Script nbqda_run.py introuvable (scripts/ ou Resources/scripts/).\n"
                u8"Variable : SIGNALSTUDIO_NB_QDA_SCRIPT.");
            return false;
        }

        juce::StringArray args;
        args.add (pyExe.getFullPathName());
        args.add ("-u");
        args.add (script.getFullPathName());
        args.add (workDir.getFullPathName());

        juce::ChildProcess proc;
        if (! proc.start (args))
        {
            err = SignalStudioUtf8::str(u8"Impossible de lancer nbqda_run.py.");
            return false;
        }

        const juce::String pyLog = proc.readAllProcessOutput();
        if (! proc.waitForProcessToFinish (600000))
        {
            err = SignalStudioUtf8::str(u8"D\u00e9lai d\u00e9pass\u00e9 (10 min).");
            return false;
        }

        const juce::File resultFile = workDir.getChildFile ("result.json");
        if (! resultFile.existsAsFile())
        {
            err = SignalStudioUtf8::str(u8"Pas de result.json.")
                  + (pyLog.isNotEmpty() ? juce::String ("\n") + pyLog : juce::String());
            return false;
        }

        const juce::var parsed = juce::JSON::parse (resultFile.loadFileAsString());
        if (! parseResult (parsed, out, err))
        {
            if (pyLog.isNotEmpty())
                err += juce::String ("\n---\n") + pyLog;
            if (err.contains ("No module named") || err.contains ("ModuleNotFoundError"))
                err += SignalStudioUtf8::str(
                    u8"\n\nInstallez les d\u00e9pendances :\n"
                    u8"  bash scripts/install_signalstudio_python.sh");
            return false;
        }
        if (proc.getExitCode() != 0 && pyLog.isNotEmpty())
            juce::Logger::writeToLog ("[NB/QDA] exit " + juce::String (proc.getExitCode()) + " log:\n" + pyLog);
        return true;
    }

    static bool copyTrainedModelToPersistent (const juce::File& tempModel, const juce::File& destJoblib, juce::String& err)
    {
        const juce::File tempMeta = tempModel.getParentDirectory().getChildFile ("model_meta.json");
        destJoblib.getParentDirectory().createDirectory();
        if (destJoblib.existsAsFile())
            destJoblib.deleteFile();
        if (! tempModel.copyFileTo (destJoblib))
        {
            err = SignalStudioUtf8::str(u8"Copie du mod\u00e8le vers le cache impossible.");
            return false;
        }
        const juce::File destMeta = destJoblib.getParentDirectory().getChildFile (destJoblib.getFileNameWithoutExtension() + "_meta.json");
        if (tempMeta.existsAsFile())
        {
            if (destMeta.existsAsFile())
                destMeta.deleteFile();
            tempMeta.copyFileTo (destMeta);
        }
        return true;
    }
} // namespace

juce::File NaiveBayesQdaClassifier::persistentModelPathForRecording (const Recording& rec)
{
    juce::String key = rec.fileName.isEmpty() ? "recording" : rec.fileName;
    key << "_ch" << rec.channels.size() << "_sr" << (int) rec.sampleRate << "_n" << rec.totalSamples;
    key = key.replaceCharacters ("/\\:?*", "_____");
    return appSupportNbQdaRoot().getChildFile (key + "_nbqda.joblib");
}

bool NaiveBayesQdaClassifier::train (Recording& rec,
                                     const Params& params,
                                     NaiveBayesQdaResult& out,
                                     juce::String& errorMessage)
{
    errorMessage = {};
    out = {};

    juce::File workDir = juce::File::getSpecialLocation (juce::File::tempDirectory)
        .getChildFile ("signalstudio_nbqda_" + juce::String::toHexString (juce::Random::getSystemRandom().nextInt64()));
    if (! workDir.createDirectory())
    {
        errorMessage = SignalStudioUtf8::str(u8"Dossier temporaire impossible.");
        return false;
    }
    ScopedTempDir cleanup { workDir };

    juce::String payloadErr;
    if (! writePayload (workDir, rec, "train", params, {}, payloadErr))
    {
        errorMessage = payloadErr;
        return false;
    }

    if (! runPython (workDir, errorMessage, out))
        return false;

    const juce::File tempModel = workDir.getChildFile ("model.joblib");
    if (! tempModel.existsAsFile())
    {
        errorMessage = SignalStudioUtf8::str(u8"model.joblib absent apr\u00e8s entra\u00eenement.");
        return false;
    }

    const juce::File persistent = persistentModelPathForRecording (rec);
    if (! copyTrainedModelToPersistent (tempModel, persistent, errorMessage))
        return false;

    rec.nbQdaModelPath = persistent.getFullPathName();
    out.modelPath = rec.nbQdaModelPath;

    cacheNbQdaVizFromResult (workDir, "gaussian_viz", rec.nbQdaGaussianVizJson);
    cacheNbQdaVizFromResult (workDir, "covariance_scatter_viz", rec.nbQdaScatterVizJson);
    cacheNbQdaVizFromResult (workDir, "confusion_matrix_viz", rec.nbQdaConfusionVizJson);
    cacheNbQdaVizFromResult (workDir, "roc_curve_viz", rec.nbQdaRocVizJson);
    cacheNbQdaVizFromResult (workDir, "log_proba_trials_viz", rec.nbQdaLogProbaVizJson);
    cacheNbQdaVizFromResult (workDir, "feature_importance_viz", rec.nbQdaFeatureImportanceVizJson);
    cacheNbQdaVizFromResult (workDir, "calibration_viz", rec.nbQdaCalibrationVizJson);

    return true;
}

bool NaiveBayesQdaClassifier::predict (Recording& rec,
                                       const Params& params,
                                       NaiveBayesQdaResult& out,
                                       juce::String& errorMessage)
{
    errorMessage = {};
    out = {};

    juce::File modelPath = rec.nbQdaModelPath.isNotEmpty() ? juce::File (rec.nbQdaModelPath)
                                                           : persistentModelPathForRecording (rec);
    if (! modelPath.existsAsFile())
    {
        errorMessage = SignalStudioUtf8::str(u8"Aucun mod\u00e8le entra\u00een\u00e9. Lancez Train d\u2019abord.");
        return false;
    }

    juce::File workDir = juce::File::getSpecialLocation (juce::File::tempDirectory)
        .getChildFile ("signalstudio_nbqda_" + juce::String::toHexString (juce::Random::getSystemRandom().nextInt64()));
    if (! workDir.createDirectory())
    {
        errorMessage = SignalStudioUtf8::str(u8"Dossier temporaire impossible.");
        return false;
    }
    ScopedTempDir cleanup { workDir };

    juce::String payloadErr;
    if (! writePayload (workDir, rec, "predict", params, modelPath, payloadErr))
    {
        errorMessage = payloadErr;
        return false;
    }

    if (! runPython (workDir, errorMessage, out))
        return false;

    out.modelPath = modelPath.getFullPathName();

    cacheNbQdaVizFromResult (workDir, "gaussian_viz", rec.nbQdaGaussianVizJson);
    cacheNbQdaVizFromResult (workDir, "covariance_scatter_viz", rec.nbQdaScatterVizJson);
    cacheNbQdaVizFromResult (workDir, "confusion_matrix_viz", rec.nbQdaConfusionVizJson);
    cacheNbQdaVizFromResult (workDir, "roc_curve_viz", rec.nbQdaRocVizJson);
    cacheNbQdaVizFromResult (workDir, "log_proba_trials_viz", rec.nbQdaLogProbaVizJson);
    cacheNbQdaVizFromResult (workDir, "feature_importance_viz", rec.nbQdaFeatureImportanceVizJson);
    cacheNbQdaVizFromResult (workDir, "calibration_viz", rec.nbQdaCalibrationVizJson);

    return true;
}
