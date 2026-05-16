#pragma once
#include "Recording.h"

/**
 * ICA pour NEURICA : calcul délégué à `scripts/compute_ica.py` (MNE FastICA/Infomax/Picard),
 * rang / échelle / PCA gérés côté MNE). `ica_unmixing_mode` dans `result.json` :
 * « direct » → ICLabel utilise B = reshape(w_whitened) en K×C ; « legacy » → B = W @ D⁻¹ @ Vᵀ (ancien carré C×C).
 *
 * — Les sources vont dans `Recording::icaTimeCourses`, topographies dans `icaTopography`,
 *   etc. L’EEG en `channels` est restauré tel qu’au moment du RUN (pour ICLabel / RECON).
 * — Enregistrements longs : réduction temporelle via resample MNE (anti-repliement), pas de décimation naïve.
 * — Canaux dont le nom contient « annotation », « status » ou « trigger » (insensible à la casse) exclus de l’ICA
 *   et alignés côté matrices sur zéro ; le payload ICLabel n’embarque que les capteurs EEG restants.
 * — Python : `SIGNALSTUDIO_COMPUTE_ICA_SCRIPT`, `SIGNALSTUDIO_ICA_PYTHON` (optionnel).
 */
struct FastIca
{
    /** Réinitialise uniquement les champs ICA du `Recording`. */
    static void clearIcaInRecording (Recording& rec);

    /** Calcule l’ICA à partir de `rec.channels`, restaure les mêmes traces, remplit `ica*`.
     *  Si les longueurs de canaux diffèrent, troncature à la longueur minimale ; dans ce cas
     *  `optionalWarning` (si non nul) reçoit un texte à afficher à l’utilisateur (asynchronisme / perte).
     */
    static bool runOnRecording (Recording& rec, juce::String& errorMessage,
                                juce::String* optionalWarning = nullptr,
                                const juce::String& algorithmKey = "fastica",
                                bool fasticaDeflation = false,
                                bool fasticaExtendedSubgaussian = false,
                                const juce::String& icaContrastFun = "logcosh",
                                const juce::String& icaNonlinearity = "tanh",
                                double icaLogcoshBeta = 1.0,
                                bool icaAnnealEnabled = false,
                                const juce::String& icaAnnealSchedule = "cosine",
                                const juce::String& icaBatchMode = "full",
                                int icaBatchSize = 64,
                                int icaNWorkers = 1,
                                const juce::String& icaOptimizer = "adam",
                                double icaLearningRate = 1.0e-3,
                                bool icaAdaptiveLr = false,
                                const juce::String& icaLrSchedule = "constant",
                                double icaMomentum = 0.9,
                                double icaAdamEpsilon = 1.0e-8,
                                double icaWeightDecay = 0.0,
                                bool icaGradientClipping = false,
                                double icaGradientClipValue = 1.0,
                                int icaMaxIterations = 100,
                                double icaTolerance = 1.0e-6,
                                int icaPatience = 12,
                                bool icaNesterovMomentum = true,
                                const juce::String& icaInitialization = "default",
                                bool icaRandomSeedAuto = true,
                                int icaRandomSeed = 97,
                                bool icaNRestartsAuto = true,
                                int icaNRestarts = 5,
                                bool icaInitAmplitudeScaleAuto = true,
                                double icaInitAmplitudeScale = 1.0,
                                bool icaStabilityPrecisionFloat32 = true,
                                const juce::String& icaStabilityDevice = "cpu",
                                const juce::String& icaStabilityWReg = "none",
                                bool icaStabilityCondMonitor = false,
                                double icaStabilityCondThreshold = 1.0e12,
                                const juce::String& icaStabilityOrthogonalization = "none",
                                bool icaStabilitySymmetricDecorrelation = false,
                                const juce::String& icaStabilitySignFlip = "none",
                                const juce::String& icaStabilitySort = "user",
                                int icaRejectionStrategyIndex = 0,
                                bool icaRejectionComponentsAuto = true,
                                juce::String icaRejectionManualIndices = {},
                                double icaRejectionSoftAlpha = 0.25,
                                double icaRejectionBandFmin = 48.0,
                                double icaRejectionBandFmax = 52.0,
                                int icaRejectionRerefIndex = 0,
                                int icaRejectionInterpIndex = 0,
                                bool icaRejectionWaveletOn = false,
                                int icaRejectionWaveletLevel = 3,
                                bool icaRejectionBaselineOn = false,
                                double icaRejectionPostHighpassHz = 0.5);
};
