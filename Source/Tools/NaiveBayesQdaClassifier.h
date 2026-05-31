#pragma once

#include "Recording.h"
#include <vector>

struct NbQdaGaussianClassStats
{
    int classId = 0;
    double mean = 0.0;
    double std = 0.0;
};

struct NbQdaGaussianFeatureViz
{
    juce::String name;
    std::vector<NbQdaGaussianClassStats> model;
    std::vector<NbQdaGaussianClassStats> empirical;
    /** Overlap coefficient (0–1) between first two model classes; from sklearn μ, σ. */
    double overlapPrimary = 0.0;
    double overlapMax = 0.0;
};

struct NbQdaScatterPoint
{
    double x = 0.0;
    double y = 0.0;
    int classId = 0;
    int predicted = 0;
};

struct NbQdaScatterPolyline
{
    std::vector<juce::Point<double>> pts;
};

struct NbQdaScatterClassViz
{
    int classId = 0;
    double meanX = 0.0;
    double meanY = 0.0;
    NbQdaScatterPolyline ellipse1Sigma;
    NbQdaScatterPolyline ellipse2Sigma;
};

struct NbQdaCovarianceScatterViz
{
    bool ok = false;
    juce::String error;
    juce::String modelKey;
    juce::String evaluationDescription;
    juce::String featureX;
    juce::String featureY;
    double xMin = 0.0, xMax = 1.0, yMin = 0.0, yMax = 1.0;
    std::vector<NbQdaScatterPoint> points;
    std::vector<NbQdaScatterClassViz> classes;
    std::vector<NbQdaScatterPolyline> gnbBoundaries;
    std::vector<NbQdaScatterPolyline> qdaBoundaries;
    juce::String gnbBoundaryLabel;
    juce::String qdaBoundaryLabel;
    juce::String qdaBoundaryError;
};

struct NbQdaConfusionClassMetrics
{
    int classId = 0;
    int tp = 0, fp = 0, fn = 0, tn = 0;
    int support = 0;
    double precision = 0.0;
    double recall = 0.0;
    double f1 = 0.0;
    double tpRate = 0.0;
    double fpRate = 0.0;
    double fnRate = 0.0;
};

struct NbQdaConfusionMatrixViz
{
    bool ok = false;
    juce::String error;
    juce::String modelKey;
    juce::String evaluation;
    juce::String evaluationDescription;
    int nEvalEpochs = 0;
    double accuracy = 0.0;
    double macroF1 = 0.0;
    std::vector<int> classLabels;
    std::vector<std::vector<int>> matrixCounts;
    std::vector<std::vector<double>> matrixRowNormalized;
    std::vector<NbQdaConfusionClassMetrics> perClass;
};

struct NbQdaRocCurveOvr
{
    int classId = 0;
    double auc = -1.0;
    bool hasAuc = false;
    juce::String aucNote;
    std::vector<juce::Point<double>> curve;
};

struct NbQdaRocCurveViz
{
    bool ok = false;
    juce::String error;
    juce::String modelKey;
    juce::String evaluation;
    juce::String evaluationDescription;
    int nEvalEpochs = 0;
    double macroAucOvr = -1.0;
    bool hasMacroAuc = false;
    double weightedAucOvr = -1.0;
    bool hasWeightedAuc = false;
    std::vector<int> classLabels;
    std::vector<NbQdaRocCurveOvr> curvesOvr;
};

struct NbQdaLogProbaTrial
{
    int trialIndex = 0;
    double timeSec = 0.0;
    int trueClassId = 0;
    int predictedClassId = 0;
    std::vector<double> logProba;
    double marginLog = 0.0;
    double maxLogProba = 0.0;
    bool misclassified = false;
    bool ambiguous = false;
    bool lowConfidence = false;
};

struct NbQdaLogProbaTrialsViz
{
    bool ok = false;
    juce::String error;
    juce::String modelKey;
    juce::String evaluationDescription;
    juce::String sklearnMethod;
    std::vector<int> classLabels;
    int nTrials = 0;
    double logProbaMin = 0.0;
    double logProbaMax = 0.0;
    double marginThresholdAmbiguous = 0.0;
    int nMisclassified = 0;
    int nAmbiguous = 0;
    int nLowConfidence = 0;
    double meanMarginLog = 0.0;
    std::vector<NbQdaLogProbaTrial> trials;
};

struct NbQdaFeatureImportanceRow
{
    int index = 0;
    int rank = 0;
    juce::String name;
    double varianceRatio = 0.0;
    double meanDiffSquared = 0.0;
    double meanVariance = 0.0;
    double fClassif = 0.0;
};

struct NbQdaFeatureImportanceViz
{
    bool ok = false;
    juce::String error;
    juce::String modelKey;
    juce::String evaluationDescription;
    juce::String formula;
    juce::String sklearnReference;
    double ratioMax = 0.0;
    std::vector<NbQdaFeatureImportanceRow> features;
};

struct NbQdaCalibrationBinPoint
{
    double meanPredicted = 0.0;
    double fractionPositive = 0.0;
};

struct NbQdaCalibrationClassCurve
{
    int classId = 0;
    int classIndex = 0;
    std::vector<NbQdaCalibrationBinPoint> uncalibratedPoints;
    std::vector<NbQdaCalibrationBinPoint> calibratedPoints;
    double brierUncalibrated = -1.0;
    double brierCalibrated = -1.0;
    double eceUncalibrated = -1.0;
    double eceCalibrated = -1.0;
    bool hasUncalibratedMetrics = false;
    bool hasCalibratedMetrics = false;
    bool hasCalibratedCurve = false;
};

struct NbQdaCalibrationViz
{
    bool ok = false;
    juce::String error;
    juce::String modelKey;
    juce::String evaluationDescription;
    int nBins = 10;
    int nEvalEpochs = 0;
    double meanEceUncalibrated = -1.0;
    double meanEceCalibrated = -1.0;
    double meanBrierUncalibrated = -1.0;
    double meanBrierCalibrated = -1.0;
    bool hasMeanEceUncalibrated = false;
    bool hasMeanEceCalibrated = false;
    bool hasMeanBrierUncalibrated = false;
    bool hasMeanBrierCalibrated = false;
    bool recommendCalibratedClassifierCv = false;
    juce::String note;
    juce::String calibratedError;
    std::vector<NbQdaCalibrationClassCurve> curvesOvr;
};

/** Résultat train / predict (Python sklearn via nbqda_run.py). */
struct NaiveBayesQdaResult
{
    bool ok = false;
    juce::String error;
    juce::String summary;
    juce::String modelPath;
    juce::String modelKey;
    float trainAccuracy = -1.0f;
    std::vector<double> epochTimesSec;
    std::vector<int> predictions;
    std::vector<std::vector<float>> probabilities;
    std::vector<NbQdaGaussianFeatureViz> gaussianFeatures;
    NbQdaCovarianceScatterViz scatterViz;
    NbQdaConfusionMatrixViz confusionViz;
    NbQdaRocCurveViz rocViz;
    NbQdaLogProbaTrialsViz logProbaViz;
    NbQdaFeatureImportanceViz featureImportanceViz;
    NbQdaCalibrationViz calibrationViz;
};

/**
 * Naive Bayes / QDA : export eeg.f32 + meta.json, sous-processus scripts/nbqda_run.py
 * (MNE RawArray + sklearn GaussianNB / QuadraticDiscriminantAnalysis).
 *
 * Python : SignalStudioPython::resolveInterpreter() + requirements.txt (mne, scikit-learn, joblib).
 * Variables : SIGNALSTUDIO_NB_QDA_SCRIPT, SIGNALSTUDIO_NB_QDA_PYTHON.
 */
class NaiveBayesQdaClassifier
{
public:
    struct Params
    {
        juce::String model;       // "gnb" | "qda"
        juce::String featureMode; // "band_power" | "channel_rms"
        juce::String labelMode;   // "time_segments" | "markers"
        int numClasses = 2;
        double epochLengthSec = 1.0;
    };

    static juce::File persistentModelPathForRecording (const Recording& rec);

    bool train (Recording& rec, const Params& params, NaiveBayesQdaResult& out, juce::String& errorMessage);
    bool predict (Recording& rec, const Params& params, NaiveBayesQdaResult& out, juce::String& errorMessage);
};
