#pragma once
#include <JuceHeader.h>
#include "Recording.h"
#include <vector>
#include <complex>

/**
    Classe utilitaire pour le traitement du signal (filtrage, etc.)
*/
class SignalProcessor
{
public:
    SignalProcessor() = default;
    ~SignalProcessor() = default;

    /**
        Applique les filtres définis dans l'enregistrement à un échantillon spécifique d'un canal.
        Note: Pour un traitement efficace, il vaut mieux utiliser processChannel.
    */
    static float processSample(float sample, double sampleRate, const std::vector<Recording::ToolInstance>& tools, std::vector<juce::IIRFilter>& filters);

    /**
        Prépare les filtres pour un canal donné en fonction des outils appliqués.
    */
    static void prepareFilters(double sampleRate, const std::vector<Recording::ToolInstance>& tools, std::vector<juce::IIRFilter>& filters);

    /**
        Traite un canal entier.
    */
    static std::vector<float> processChannel(const std::vector<float>& inputSamples, double sampleRate, const std::vector<Recording::ToolInstance>& tools);

    /**
        Traite un ensemble de canaux (multi‑channel).
        Supporte les tools "globaux" comme RE-REF (re-referencing), en plus des filtres par canal.
    */
    struct MultichannelContext
    {
        const std::vector<Recording::Marker>* markers = nullptr;
        double totalDurationSec = 0.0;
    };

    static void processChannelsInPlace(std::vector<Recording::Channel>& channels,
                                       double sampleRate,
                                       const std::vector<Recording::ToolInstance>& tools,
                                       const MultichannelContext* context = nullptr);

    /**
        Calcule le spectre FFT d'un signal.
        Retourne un vecteur de magnitudes en dB.
    */
    static std::vector<float> calculateFFT(const std::vector<float>& samples, double sampleRate, int fftSize = 1024);

    /**
        Calcule la FFT complexe (demi‑spectre 0..Nyquist) d'un signal.
        Utile pour les overlays de phase / réponse fréquentielle.
    */
    static std::vector< std::complex<float> > calculateFFTComplex(const std::vector<float>& samples, int fftSize = 1024);

private:
    static void applyToolInPlace(std::vector<float>& samples,
                                 double sampleRate,
                                 const Recording::ToolInstance& tool,
                                 bool hasB1Solo,
                                 bool hasB2Solo);

    static void applyCommonAverageReferenceInPlace (std::vector<Recording::Channel>& channels,
                                                    bool includeExcludedChannelsInMean,
                                                    int minChannelsForMean);
    static void applyReRefInPlace(std::vector<Recording::Channel>& channels, int refChannelIndex);
    static void applyReRefLinkedMastoidsInPlace(std::vector<Recording::Channel>& channels, int ref1Index, int ref2Index);
    static void applyReRefRESTInPlace(std::vector<Recording::Channel>& channels);
    static void applyLaplacianInPlace(std::vector<Recording::Channel>& channels);
    /** Perrin spherical spline surface Laplacian / CSD (lambda, spline order m, head radius cm). */
    static void applySphericalSplineCsdInPlace (std::vector<Recording::Channel>& channels,
                                                float regularizationLambda,
                                                int splineOrderM,
                                                float headRadiusCm,
                                                int legendreTermsOverride = 0);
    static void applyCspInPlace (std::vector<Recording::Channel>& channels,
                                 double sampleRate,
                                 const Recording::ToolInstance& tool,
                                 const MultichannelContext* context);
    static void applyIcaInPlace (std::vector<Recording::Channel>& channels,
                                 double sampleRate,
                                 const Recording::ToolInstance& tool);

    static void performFFT(std::vector<std::complex<float>>& data);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SignalProcessor)
};
