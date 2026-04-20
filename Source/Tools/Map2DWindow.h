#pragma once

#include <JuceHeader.h>
#include <functional>
#include <array>
#include <memory>
#include <map>
#include <vector>
#include "../ElectrodeRegistry.h"
#include "ModernLookAndFeel.h"

struct Recording;

//==============================================================================
// Tool "2D MAP" : topographie 2D + barre titre / menu.
//
// API publique (le reste de l'état temporel et l'enregistrement sont privés) :
//  - setRecording : attache l'enregistrement courant (non possédé).
//  - goToFrame    : position temporelle f * pas ; pour chaque canal, puissance dB dans la **bande EEG** réglable
//                   (presets δ/θ/α/β/γ comme Band B2, défaut α 8–13 Hz)
//                   en dB sur [f*step, f*step + window) (tronqué en fin d'enregistrement).
//                   Défaut : fenêtre ~1 s (FFT) et pas ~100 ms (fenêtres glissantes chevauchantes).
//  - setWindowAndStep : largeur de fenêtre et pas d'avancement en échantillons.
//  - getTotalFrameCount : floor(durée_totale / pas_temps) avec pas_temps = stepSamples / sampleRate.
//  - setRecording : recalcule les défauts, nombre de frames, et affiche la frame 0.
//  Les isovaleurs suivent le min/max **local** de la grille interpolée par frame (spread minimale en dB
//  dans rebuildContours), pas un scan global.
//==============================================================================
class Map2DWindow : public juce::DocumentWindow,
                     private juce::Timer
{
public:
    /** Si drawHeadSilhouette est false, pas de cercle/nez/oreilles ni graduations θ/φ. */
    explicit Map2DWindow(const juce::String& name, Recording* recording = nullptr, bool drawHeadSilhouette = true);
    ~Map2DWindow() override;

    void setRecording(Recording* recording);
    void goToFrame(int frameIndex);
    void setWindowAndStep(int windowSamples, int stepSamples);
    int getTotalFrameCount() const;

    int getCurrentFrameIndex() const { return currentFrameIndex_; }
    int getWindowSamples() const { return windowSamples_; }
    int getStepSamples() const { return stepSamples_; }
    Recording* getRecording() const { return recording_; }

    /** View → Smoothing : analyse au pas temporel, affichage interpolé ~60 Hz pendant la lecture. */
    void setViewSmoothingEnabled(bool enabled);
    /** View > Render Motor > FPS: topo refresh rate (smoothing + knob pointers). */
    void applyDisplayRefreshHz(int hz);
    int getDisplayRefreshHz() const noexcept { return displayRefreshHz_; }

    /** View > Render Motor > Lerp: per-frame factor at 60 Hz reference (scaled by FPS in topo smoothing). */
    void setVisualLerpFactor(float k);
    float getVisualLerpFactor() const noexcept { return visualLerpFactor_; }
    bool isViewSmoothingEnabled() const { return viewSmoothingEnabled_; }

    /** When true, topo uses raw band power (dB); when false, subtract per-channel recording mean when available. */
    void setTopoAbsoluteScale(bool absolute);
    bool isTopoAbsoluteScale() const noexcept { return topoAbsoluteScale_; }

    /** Crant d'analyse 0..7 → 0,5 s … 4,0 s (knob Window). */
    int getAnalysisWindowStepIndex() const { return analysisWindowStepIndex_; }
    /** Crant de pas 0..9 → 50 … 500 ms (knob Step). */
    int getAnalysisStepStepIndex() const { return analysisStepStepIndex_; }
    /** Angles des pointeurs (rad), animés — rendu uniquement. */
    float getAnalysisKnobPointerVisualAngleRad() const { return analysisKnobPointerVisualRad_; }
    float getAnalysisStepKnobPointerVisualAngleRad() const { return analysisStepPointerVisualRad_; }
    float getDiffusionKnobPointerVisualAngleRad() const { return diffusionPointerVisualRad_; }
    float getIdwPowerKnobPointerVisualAngleRad() const { return idwPowerPointerVisualRad_; }

    /** Preset 0..4 = δ, θ, α, β, γ (mêmes plages Hz que Band B2). Met à jour FFT, percentiles, baseline, topo. */
    void applyMapEegBandPreset(int presetIndex);
    int getMapEegBandPresetIndex() const { return mapEegBandPresetIndex_; }

    /** Exporte la visualisation topo courante (zone carte seule) en PNG ou SVG à la résolution demandée. */
    void exportTopoPng(int dpi);
    void exportTopoSvg(int dpi);

    void closeButtonPressed() override;
    void minimiseButtonPressed() override;

    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

    std::function<void()> onClose;

    class ContentComponent : public juce::Component,
                             public juce::MenuBarModel
    {
        friend class Map2DWindow;

    public:
        explicit ContentComponent(const juce::String& name, bool drawHeadSilhouette = true);
        ~ContentComponent() override;

        void paint(juce::Graphics& g) override;
        void resized() override;
        void mouseDown(const juce::MouseEvent& e) override;
        void mouseDrag(const juce::MouseEvent& e) override;
        void mouseUp(const juce::MouseEvent& e) override;

        static constexpr int customTitleBarHeight = 36;
        static constexpr int menuBarHeight = 22;
        /** Bande haute : transport + barre progression (inchangée visuellement). */
        static constexpr int transportNavBandHeight = 72;
        /** Bottom row: Step, Window; small Diffusion (ε) and Decay (IDW p) knobs after presets. */
        static constexpr int transportKnobRowHeight = 76;
        static constexpr int transportBarHeight = transportNavBandHeight + transportKnobRowHeight;

        /** Layout aligned with resized(): presets, then Diffusion, then Decay (IDW p). */
        static juce::Point<int> diffusionKnobCenterTransport(int stripX, int knobRowY, int knobRowH);
        static juce::Rectangle<int> diffusionKnobHitRectTransport(int stripX, int knobRowY, int knobRowH);
        static juce::Point<int> idwPowerKnobCenterTransport(int stripX, int knobRowY, int knobRowH);
        static juce::Rectangle<int> idwPowerKnobHitRectTransport(int stripX, int knobRowY, int knobRowH);

        /** View → Research mode → Grid : forme du cadre gradué (Edit → Research) ; la topo reste circulaire. */
        enum class ResearchGridLayoutMode
        {
            Centered,
            Layout
        };

    private:
        /** Presets δ θ α β γ (même look que Band B2) — pilotent la bande d’analyse via Map2DWindow::applyMapEegBandPreset. */
        class EegBandPresetButton;
        std::array<std::unique_ptr<EegBandPresetButton>, 5> eegBandPresetButtons_{};

        /** Si recordingTopo* sont fournis et alignés sur names : XY issus du Recording (ex. BIDS *_electrodes.tsv) priment sur ElectrodeRegistry. */
        void syncElectrodesFromAlpha(const std::vector<juce::String>& names,
                                     const std::vector<float>& alphaDbValues,
                                     const std::vector<char>* recordingTopoFlag = nullptr,
                                     const std::vector<float>* recordingTopo2dX = nullptr,
                                     const std::vector<float>* recordingTopo2dY = nullptr);

        void clearVisualSmoothingState();
        /** Enregistre les cibles dB (FFT) et réinitialise les courants si snap ; reconstruit la géométrie. */
        void syncElectrodesSmoothingFull(const std::vector<juce::String>& names,
                                         const std::vector<float>& alphaDbValues,
                                         bool snapCurrentToTarget,
                                         const std::vector<char>* recordingTopoFlag = nullptr,
                                         const std::vector<float>* recordingTopo2dX = nullptr,
                                         const std::vector<float>* recordingTopo2dY = nullptr);
        /** Met à jour uniquement les cibles (pas de FFT supplémentaire côté appelant — pas de rebuild ici). */
        void updateVisualTargetsOnly(const std::vector<juce::String>& names,
                                     const std::vector<float>& alphaDbValues,
                                     const std::vector<char>* recordingTopoFlag = nullptr,
                                     const std::vector<float>* recordingTopo2dX = nullptr,
                                     const std::vector<float>* recordingTopo2dY = nullptr);
        /** Avance les valeurs affichées vers les cibles (lerp) puis rebuildContours + repaint. */
        void stepVisualSmoothingAnimation();

        // Readouts du faux "transport bar" : mis à jour par Map2DWindow (externe),
        // et seulement affichés (paint) ensuite.
        void setTransportReadouts(double timeSeconds, int frameIndex, int totalFrames);

        enum class VisualPreset
        {
            Dark,
            Cream,
            White
        };

        VisualPreset getVisualPreset() const noexcept { return preset_; }

        void applyPreset(VisualPreset p);

        // juce::MenuBarModel
        juce::StringArray getMenuBarNames() override;
        juce::PopupMenu getMenuForIndex(int menuIndex, const juce::String& menuName) override;
        void menuItemSelected(int menuItemID, int topLevelMenuIndex) override;

        juce::MenuBarComponent menuBar_{ this };

        struct Segment { juce::Point<float> a, b; };

        void rebuildContours(bool verboseLog = true);
        /** Marching squares sur grid_ courant (pas de recalcul IDW). */
        void marchingSquaresContours(float isoMinLocal, float isoMaxLocal,
                                   std::vector<std::vector<std::vector<juce::Point<float>>>>& outContours);
        /** Bornes d’isoniveaux depuis gridSortedForClipCache_ et clipPercentileLow_/High_. */
        bool computeIsoBoundsFromPercentiles(float& isoMinLocal, float& isoMaxLocal) const;
        /** Recalcule uniquement les contours après changement des percentiles (rapide). */
        void refreshContourClipFromPercentiles();
        void handleClipPercentileSliderChanged();

        static std::vector<std::vector<juce::Point<float>>> chainSegments(
            const std::vector<Segment>& segments, float snap);

        /** Scale registry 2D coords so every electrode lies inside |r| <= headDiskInset (< unit circle). */
        void normalizeElectrodePositionsToHeadDisk();

        /** Remplit d² + validité des cellules ; puis poids via rebuildIdwWeightsFromEpsilon. */
        void rebuildIdwWeightMatrix();
        /** Recalcule idwPrecomputedWeights_ depuis d², idwEpsilon_, idwPower_ (pas de géométrie, pas de std::pow). */
        void rebuildIdwWeightsFromEpsilon();

        /** 64 / 128 / 256 uniquement : redimensionne la grille, recalcule les poids IDW, rebuildContours. */
        void applyContourGridResolution(int gridExtent);
        /** Iso-level count (View → Lines, 5–75); visual only. */
        void applyContourLineDensity(int nLevels);

        juce::Point<float> gridToPixels(float gx, float gy) const;

        struct Electrode2D
        {
            juce::String name;
            float x = 0.0f; // projected (registry coords_2d_projected)
            float y = 0.0f;
            float alphaDb = 0.0f; // band power (dB): mean-centred or raw if Absolute is on
        };

        juce::String toolName_;
        /** Silhouette scalp (cercle, nez, oreilles) + graduations sphériques si drawHeadSilhouette_. */
        bool drawHeadSilhouette_ = true;
        std::vector<Electrode2D> electrodes_;

        VisualPreset preset_ = VisualPreset::Dark;
        /** Edit → Research mode (item à cocher) : cadre gradué topo, etc. Désactivé par défaut. */
        bool researchMode_ = false;
        /** View → Research mode → Grid (cadre gradué uniquement). */
        ResearchGridLayoutMode researchGridLayout_ = ResearchGridLayoutMode::Centered;

        /** Taille de la grille de contours / IDW (puissance de 2 : 64, 128 ou 256). */
        int gridSize_ = 128;
        /** Contour levels (marching squares); View → Lines, choices 5–75. */
        int contourNLevels_ = 20;
        static constexpr float gridMin_ = -1.1f;
        static constexpr float gridMax_ = 1.1f;
        /** After normalization, max sqrt(x^2+y^2) <= headDiskInset (matches drawn head circle r=1). */
        static constexpr float headDiskInset = 0.94f;
        /** Contour topo: local IDW on gridSize² (not TopoEngine — used elsewhere for raster topos).
         *  Row-major (gy*W+gx)*nEl+ei = d² cell→electrode; rebuilt with geometry. */
        std::vector<float> idwDistanceSquared_;
        /** Taille W*H : 1 = dans le disque unité (grille topo). */
        std::vector<uint8_t> idwCellValid_;
        /** ε dans 1/(d^p+ε) ; petit knob Diffusion. */
        float idwEpsilon_ = 0.05f;
        /** Integer power p ∈ {1,2,3,4} for IDW W=1/(d^p+ε); small Decay knob. */
        int idwPower_ = 2;
        /** Row-major: poids bruts 1/(d^p+ε), d = distance euclidienne (d² stocké). */
        std::vector<float> idwPrecomputedWeights_;
        /** Valeurs interpolées par cellule (même ordre que la grille IDW). */
        std::vector<float> grid_{};
        float gridVMin_ = 0.0f, gridVMax_ = 0.0f;

        std::vector<std::vector<std::vector<juce::Point<float>>>> contoursByLevel_;

        /** Valeurs grille finies triées ; sert aux percentiles sans retrier à chaque drag. */
        std::vector<float> gridSortedForClipCache_;
        /** Fractions 0–1 : bas ∈ [0,0.10], haut ∈ [0.90,1]. */
        float clipPercentileLow_ = 0.02f;
        float clipPercentileHigh_ = 0.98f;
        /** Percentile slider bounds (right-flush with transport strip); empty when hidden. */
        juce::Rectangle<int> clipPercentileSliderBounds_;
        std::unique_ptr<juce::Slider> clipPercentileRangeSlider_;
        class TopoAbsoluteScaleControl;
        std::unique_ptr<TopoAbsoluteScaleControl> topoAbsoluteScaleToggle_;

        double ledTimeSec_ = 0.0;
        int ledFrameIndex_ = 0;
        int ledTotalFrames_ = 0;
        bool playbackActive_ = false; // rendu visuel uniquement (pour l'instant)

        int paintLogCountdown_ = 5; // log first N paints only

        std::map<juce::String, float> visualTargetAlphaDb_;
        std::map<juce::String, float> visualCurrentAlphaDb_;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ContentComponent)
    };

private:
    struct KnobPointerAnimator : juce::Timer
    {
        Map2DWindow& owner;
        explicit KnobPointerAnimator(Map2DWindow& w) : owner(w) {}
        void timerCallback() override;
    };

    enum class TopoRefreshMode
    {
        FullSnap,
        AnalysisTargetsOnly,
        VisualInterpolate
    };

    void refreshTopoFromRecording(TopoRefreshMode mode = TopoRefreshMode::FullSnap);
    /** Recalcule quels canaux entrent dans la topo 2D (excl. « morts » vs médiane de variance). */
    void rebuildChannelTopoInclusion();
    /** Moyenne dB alpha par indice de canal sur l'enregistrement (sondage frames) ; NaN si pas de données. */
    void recomputeChannelAlphaMeans();
    void timerCallback() override;
    void setPlaybackActive(bool active);
    int computePlaybackIntervalMs() const;
    void applyAnalysisWindowStepIndex(int idx);
    void applyAnalysisStepStepIndex(int idx);
    void applyDiffusionEpsilon(float eps);
    /** Crant 0..3 → p IDW 1..4. */
    void applyIdwPowerStepIndex(int idx);
    void syncAnalysisWindowStepIndexFromCurrentWindow();
    void syncAnalysisStepStepIndexFromCurrentStep();
    void tickTransportKnobPointerAnimations();
    void kickTransportKnobPointerAnimation();
    void snapTransportKnobPointersVisualToTarget();

    Recording* recording_ = nullptr;
    /** Par indice de recording_->channels : 1 = utilisé pour MAP 2D, 0 = exclu (variance aberrante). */
    std::vector<char> channelTopoIncluded_;
    /** Moyenne alpha (dB) par indice de canal sur l'enregistrement (sondage frames) ; NaN si pas de données. */
    std::vector<float> channelAlphaMeanDb_;
    bool channelAlphaMeanValid_ = false;
    /** EMA des dB par canal (smoothing vue désactivé uniquement) ; NaN = pas d’état. */
    std::vector<float> channelAlphaDisplaySmoothed_;
    /** Dernière frame traitée pour l’EMA (saut / scrub) ; -1 après bascule smoothing. */
    int lastSmoothedFrameIndex_ = -1;
    int currentFrameIndex_ = 0;
    int windowSamples_ = 512;
    int stepSamples_ = 128;
    float playbackSpeedMultiplier_ = 1.0f;
    bool playbackActive_ = false;
    bool viewSmoothingEnabled_ = true;
    /** Accumulateur ms : découple l'avance « analyse » du timer d'affichage rapide. */
    int analysisAccumMs_ = 0;
    /** Hz pour le timer quand le lissage vue est actif (sinon computePlaybackIntervalMs). */
    int displayRefreshHz_ = 60;
    /** Electrode lerp (60 Hz baseline; stepVisualSmoothingAnimation uses × 60/hz). */
    float visualLerpFactor_ = 0.15f;

    ModernLookAndFeel modernLookAndFeel;
    ContentComponent content_;
    KnobPointerAnimator knobPointerAnimator_;

    /** Garde le FileChooser vivant pendant launchAsync (export PNG/SVG). */
    std::unique_ptr<juce::FileChooser> exportFileChooser_;

    juce::ComponentDragger windowDragger_;
    bool dragStarted_ = false;
    bool transportProgressDragActive_ = false;
    bool analysisKnobDragActive_ = false;
    bool analysisStepKnobDragActive_ = false;
    bool diffusionKnobDragActive_ = false;
    bool idwPowerKnobDragActive_ = false;
    /** Glisser vertical : dernière Y composant pour delta (JUCE sans getDistanceFromLastEvent). */
    float transportKnobDragLastScreenY_ = 0.0f;
    /** Crans Step/Window : cumul des deltas verticaux. */
    float transportKnobDragAccumY_ = 0.0f;
    /** 0..7 → durée 0,5 + i×0,5 s (fenêtre FFT / windowSamples). */
    int analysisWindowStepIndex_ = 1;
    /** 0..9 → pas 50 + i×50 ms (stepSamples, ≤ fenêtre). */
    int analysisStepStepIndex_ = 1;
    /** Bande fréquentielle pour FFT / topo (presets EEG). */
    float mapBandLowHz_ = 8.0f;
    float mapBandHighHz_ = 13.0f;
    /** 0..4 = δ θ α β γ — aligné sur les boutons presets. */
    int mapEegBandPresetIndex_ = 2;
    /** Pointeurs : angles affichés (ressort amorti). */
    float analysisKnobPointerVisualRad_ = 0.0f;
    float analysisKnobPointerVelRad_ = 0.0f;
    float analysisStepPointerVisualRad_ = 0.0f;
    float analysisStepPointerVelRad_ = 0.0f;
    float diffusionPointerVisualRad_ = 0.0f;
    float diffusionPointerVelRad_ = 0.0f;
    float idwPowerPointerVisualRad_ = 0.0f;
    float idwPowerPointerVelRad_ = 0.0f;

    /** Raw dB vs mean-centred dB for interpolated map (checkbox in content). */
    bool topoAbsoluteScale_ = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Map2DWindow)
};
