#pragma once
#include <JuceHeader.h>
#include <vector>
#include <functional>

/**
    Structure pour stocker un enregistrement EEG et ses métadonnées.
*/
struct Recording {
    juce::String fileName;
    /** Full path of the imported source file (for event re-import). */
    juce::String sourceFilePath;
    
    struct Channel {
        juce::String name;
        juce::String originalName;
        float positionX = std::numeric_limits<float>::quiet_NaN();
        float positionY = std::numeric_limits<float>::quiet_NaN();
        bool hasPosition = false;
        // Compat MainComponent: coordonnées 3D optionnelles.
        float position3dX = std::numeric_limits<float>::quiet_NaN();
        float position3dY = std::numeric_limits<float>::quiet_NaN();
        float position3dZ = std::numeric_limits<float>::quiet_NaN();
        bool hasPosition3d = false;
        /** Si true, le canal est exclu du calcul de la moyenne CAR, mais reçoit quand même la soustraction. */
        bool excluded = false;
        /** Signal courant (après outils) en µV. Longueur = totalSamples, index t en [0, totalSamples-1]. */
        std::vector<float> samples;
        /** Snapshot du signal au moment du premier re-référencement appliqué à ce canal (en µV, même longueur que samples). */
        std::vector<float> originalSamples;
    };
    
    struct Marker { 
        double time; 
        juce::String text; 
    };
    
    std::vector<Channel> channels;
    std::vector<Channel> originalChannels; // Copie du signal brut
    /**
     * Décomposition ICA (séparée des canaux capteur).
     * `channels` reste l’EEG en espace capteur ; les ICs sont ici.
     * `icaTopography[ic][c]` ≈ colonne de mélange (pattern spatial sur chaque capteur c) pour l’IC \a ic.
     */
    bool icaDecompositionValid = false;
    int icaFittedTimeSamples = 0;
    std::vector<std::vector<float>> icaTimeCourses;       // [ic][t] — time courses des composantes (K = size())
    std::vector<std::vector<double>> icaTopography;        // [ic][c] — topographie (L2 ≈ 1 par IC), K×C capteurs
    /** Mode « direct » : K×C aplati ligne par ligne (une ligne IC = mapping capteurs → cette IC). Legacy : ancienne forme C×C. */
    std::vector<double> icaWOnWhitened;
    /** Matrice PCA capteurs : P×C aplati (lignes = composantes PCA). */
    std::vector<double> icaPcaV;
    /** Variance PCA par dimension (longueur P). */
    std::vector<double> icaPcaEigenvalues;
    std::vector<double> icaChannelMean;                    // moyennes utilisées pour centrer avant ICA
    /** « legacy » : ICLabel reconstruit B = W @ diag(1/√λ) @ V.T ; « direct » : B est la matrice W complète (MNE). */
    juce::String icaUnmixingMode { "legacy" };
    /** Libellé ICLabel (DNN) par composante, aligné sur icaTimeCourses.size() */
    std::vector<juce::String> icaClassifierLabels;
    std::vector<Marker> markers;
    
    // Spectre FFT calculé
    std::vector<float> fftFreqs;
    std::vector<float> fftDataDb;
    std::vector<float> originalFftDataDb; // Nouveau : spectre avant filtrage current session

    /** Canal de référence pour la PSD (BAND B1/B2). -1 = moyenne sur tous les canaux EEG. */
    int psdReferenceChannelIndex = -1;

    /** Fenêtre de baseline pour le mode z-score PSD (secondes). Si end > start, une baseline est définie. */
    double psdBaselineStartSec = -1.0;
    double psdBaselineEndSec = -1.0;
    bool hasPsdBaseline() const { return psdBaselineEndSec > psdBaselineStartSec && psdBaselineStartSec >= 0.0; }
    
    double totalDuration = 0.0;
    double originalTotalDuration = 0.0; // New: stores total duration before decimation
    int totalSamples = 0;
    double sampleRate = 250.0;
    // Compat MainComponent/sidebar.
    int sidebarFolderIndex = -1;
    
    struct ToolInstance {
        juce::String name;
        double value = 0.0;
        
        // Paramètres avancés pour Filter Pro
        juce::String filterType = "Low-Pass";
        // order : conservé dans le modèle (la spec additive "remplace" le knob ORDER par orderLow/orderHigh pour BAND uniquement).
        // Ne pas supprimer : NOTCH-X1 et FILTER PRO utilisent order (bypass, cascade, etc.). BAND B1/B2 utilise order pour bypass (0 = désactivé) et orderLow/orderHigh pour le rolloff.
        int order = 2;
        // BAND B1/B2 : rolloff asymétrique (1–8). Coupure basse = orderLow, coupure haute = orderHigh.
        // Compatibilité descendante : à l'ouverture d'un fichier/preset n'ayant que "order", initialiser orderLow = orderHigh = order (voir HDF5Serializer, PresetManager).
        int orderLow = 2;
        int orderHigh = 2;
        float q = 0.707f;
        float gain = 0.0f;
        float slope = 12.0f;
        // NOTCH: nombre de notches en cascade 1–10 (1 = 50/60 Hz seul, 2 = + 100/120 Hz, 3 = + 150/180 Hz...)
        int harmonics = 1;
        // NOTCH: gain d'entrée (dB) avant le filtre — amplifie le signal faible pour limiter les erreurs de quantification.
        float inputGain = 0.0f;
        // NOTCH: gain de sortie (dB) après le filtre — compense l'atténuation du notch et normalise le niveau pour le module suivant.
        float outputGain = 0.0f;
        // BAND B1 (et bandes) : plage de fréquences (Hz)
        float freqLow = 0.0f;
        float freqHigh = 0.0f;
        /** POLY BAND PASS (BUILDER): ten floats "f0l,f0h,...,f4h" per EEG band. Empty = canonical defaults. */
        juce::String polyBandFreqCsv;
        // BAND B1 : type de filtre global — "BUT" (Butterworth), "BES" (Bessel), "CHE" (Chebyshev)
        juce::String filterDesign = "BUT";
        // BAND B1 : état "solo" (bande seule audible/visible)
        bool solo = false;
        // BAND B1 : état "linked" (liée à d'autres bandes)
        bool linked = false;
        // BAND B1 : zero-phase (0φ)
        bool zeroPhase = false;
        // BAND B1 : mix en % (0–100), 100 = fully wet
        float mix = 100.0f;
        // BAND B2 : seuil de puissance (dB) pour la ligne de threshold
        float thresholdDb = -30.0f;
    };
    
    std::vector<ToolInstance> appliedTools;
    // État UI persistant du tool Kestrel (JSON), stocké hors appliedTools
    // pour éviter les mutations structurelles concurrentes de la liste d'outils.
    juce::String kestrelUiStateJson;

    /** Modèle sklearn (joblib) entraîné par NAÏVE BAYES / QDA — chemin persistant sous Application Support. */
    juce::String nbQdaModelPath;
    /** Dernière visualisation gaussienne (JSON gaussian_viz) pour réaffichage à l’ouverture de la fenêtre. */
    juce::String nbQdaGaussianVizJson;
    /** Scatter 2D + ellipses de covariance (JSON covariance_scatter_viz). */
    juce::String nbQdaScatterVizJson;
    /** Matrice de confusion (JSON confusion_matrix_viz). */
    juce::String nbQdaConfusionVizJson;
    /** Courbes ROC + AUC OvR (JSON roc_curve_viz). */
    juce::String nbQdaRocVizJson;
    /** Log-probabilités par trial (JSON log_proba_trials_viz). */
    juce::String nbQdaLogProbaVizJson;
    /** Importance features / variance ratio (JSON feature_importance_viz). */
    juce::String nbQdaFeatureImportanceVizJson;
    /** Calibration / reliability diagram (JSON calibration_viz). */
    juce::String nbQdaCalibrationVizJson;

    /** Mode global de traitement quand la puissance d'une époque dépasse le threshold d'une bande B2. */
    enum class BandB2ThresholdMode { FlagOnly, Reject, Interpolate };

    /** Flags de dépassement de threshold par bande B2 et par époque. */
    struct BandB2EpochThresholdFlags
    {
        int toolIndex = -1;                 // index dans appliedTools pour cette bande B2
        float freqLow = 0.0f;
        float freqHigh = 0.0f;
        float thresholdDb = -30.0f;         // snapshot du threshold utilisé pour le calcul
        float epochDurationSeconds = 5.0f;  // durée des époques utilisées pour ce calcul
        std::vector<bool> epochsAboveThreshold;
    };
    std::vector<BandB2EpochThresholdFlags> bandB2EpochFlags;

    // EEG Health Metrics
    float globalHealthScore = 0.0f;
    std::vector<float> electrodeHealthScores;
    std::vector<float> electrodeNoiseScores;
    std::vector<int> electrodeDriftCounts;
    std::vector<int> totalWindowsPerElectrode; // Nouveau: Pour stocker le nombre total de fenêtres par électrode
    std::vector<float> electrodeDriftScores;
    std::vector<float> electrodeOutlierScores;

    std::vector<float> impedanceData; // Nouveau: données d'impédance brutes
    std::vector<float> electrodeImpedanceScores; // Nouveau: scores d'impédance

    float impedancePercentage = 0.0f; // Nouveau: pour la répartition
    float noisePercentage = 0.0f;     // Nouveau: pour la répartition
    float artifactsPercentage = 0.0f; // Nouveau: pour la répartition

    std::vector<float> electrodeFlatScores;    // Nouveau: scores de détection de flatline
    std::vector<float> electrodeClipScores;    // Nouveau: scores de détection de clipping
    std::vector<float> electrodeQualityScores; // Nouveau: score composite de qualité par électrode

    // Etat global RE-REF: true = BYPASS (visual), false = ON.
    bool reRefBypass = false;

    // FOOOF Signal Quality Analysis Results (from xdf_loader.py)
    struct FOOOFResults {
        std::vector<float> exponents;      // Aperiodic exponent for each channel
        std::vector<bool> qualityFlags;    // true = Good, false = Bad
        std::vector<float> rSquared;       // R² (goodness of fit) for each channel (optional)
        std::vector<float> fitErrors;      // Mean Absolute Error for each channel (optional)
        bool available = false;             // Whether FOOOF results are available
    };
    FOOOFResults fooofResults;

    /** Persistent UI / tool state for the R1 REJECT tool (kept in-memory for the session). */
    struct R1State
    {
        std::array<char, 6> detectorToggles{}; // 0/1 flags
        // Detector parameter thresholds
        double varianceSus = 5.5;
        double varianceRej = 6.5;
        double flatSus = 3.0;
        double flatRej = 5.0;
        double corrSus = 0.55;
        double corrRej = 0.40;
        double lineSus = 6.0;
        double lineRej = 10.0;
        double kurtSus = 3.0;
        double kurtRej = 5.0;
        double ransacFrac = 0.25;
        double ransacCorrSus = 0.82;
        double ransacCorrRej = 0.75;
        double lineFreq = 0.0;   // 0 = 50Hz, 1 = 60Hz

        // Suspect policy (0..2) matching R1SuspectPolicy
        int suspectPolicy = 0;

        // Optional: detector knob values (13 slots), stored as doubles
        std::array<double, 13> detectorKnobValues{};
    } r1State;

private:
    void calculateMeanPerElectrode();
    void calculateNoiseLevel();
    void calculateBaselineDrift();
    void calculateImpedanceScores(); // Nouveau: calcul des scores d'impédance
    void calculateFlatlineScores();    // Nouveau: calcul des scores de flatline
    void calculateClippingScores();    // Nouveau: calcul des scores de clipping

public:
    void calculateHealthScores();
    
    /** Electrode quality change callback. Called with (channelIndex, qualityState) where qualityState: 0=Good,1=Suspect,2=Bad,3=Forced,4=Corrupted. */
    std::function<void(int,int)> onElectrodeQualityChanged;

    /** Helpers to set/get electrode quality. Setting quality==2 will mark channel as excluded (bad). */
    void setElectrodeQualityState(int channelIndex, int qualityState)
    {
        if (channelIndex < 0 || channelIndex >= (int)channels.size())
            return;
        channels[(size_t)channelIndex].excluded = (qualityState == 2);
        // Mirror exclusion into originalChannels if present to keep processing pipelines consistent.
        if (channelIndex < (int)originalChannels.size())
            originalChannels[(size_t)channelIndex].excluded = (qualityState == 2);
        if (onElectrodeQualityChanged)
            onElectrodeQualityChanged(channelIndex, qualityState);
        for (auto &cb : qualityListeners_)
        {
            if (cb) cb(channelIndex, qualityState);
        }
    }

    int getElectrodeQualityState(int channelIndex) const
    {
        if (channelIndex < 0 || channelIndex >= (int)channels.size())
            return 0;
        return channels[(size_t)channelIndex].excluded ? 2 : 0;
    }

    bool isElectrodeExcluded(int channelIndex) const
    {
        if (channelIndex < 0 || channelIndex >= (int)channels.size())
            return false;
        return channels[(size_t)channelIndex].excluded;
    }

    /** Listener management for electrode quality changes (returns listener id). */
    int addElectrodeQualityListener(std::function<void(int,int)> cb)
    {
        qualityListeners_.push_back(std::move(cb));
        return (int)qualityListeners_.size() - 1;
    }

    void removeElectrodeQualityListener(int id)
    {
        if (id < 0 || id >= (int)qualityListeners_.size())
            return;
        qualityListeners_[(size_t)id] = nullptr;
    }
    
private:
    std::vector<std::function<void(int,int)>> qualityListeners_;
};


