#pragma once

#include <JuceHeader.h>
#include "ModernLookAndFeel.h"
#include "Recording.h"
#include <vector>

//==============================================================================
// Fenêtre Band B1 : même "tour de fenêtre" que Notch N1 (barre du hat + 3 boutons uniquement).
//==============================================================================
class BandB1Window : public juce::DocumentWindow
{
public:
    BandB1Window(const juce::String& name, Recording* initialRecording);
    ~BandB1Window() override;

    void closeButtonPressed() override;
    void minimiseButtonPressed() override;

    class OrderLKnob;
    class OrderHKnob;
    class IafButton;
    class IafToBandButton;
    class ContentComponent : public juce::Component,
                             public juce::Timer,
                             public juce::SettableTooltipClient,
                             public juce::TextEditor::Listener
    {
    public:
        ContentComponent(const juce::String& name, Recording* initialRecording);
        ~ContentComponent() override;

        void paint(juce::Graphics&) override;
        void resized() override;
        void mouseMove(const juce::MouseEvent&) override;
        void mouseDown(const juce::MouseEvent&) override;
        void mouseDrag(const juce::MouseEvent&) override;
        void mouseUp(const juce::MouseEvent&) override;
        void mouseExit(const juce::MouseEvent&) override;
        void timerCallback() override;
        void mouseDoubleClick(const juce::MouseEvent&) override;

        // TextEditor::Listener
        void textEditorReturnKeyPressed(juce::TextEditor& editor) override;
        void textEditorEscapeKeyPressed(juce::TextEditor& editor) override;
        void textEditorFocusLost(juce::TextEditor& editor) override;

        /** Hauteur de la barre de titre (hat) = même que Notch N1. */
        static constexpr int customTitleBarHeight = 36;
        /** Hauteur de la bande des presets EEG (+15% par rapport à 1× title bar). */
        static constexpr int secondBandHeight = (customTitleBarHeight * 115) / 100;

        /** Zone 2 — Canvas principal : 720×390, pleine largeur, hauteur 390. */
        static constexpr int canvasMainHeight = 390;
        /** Marges internes du canvas (gauche 38, droite 12, haut 14, bas 26). Zone de tracé = 670×350. */
        static constexpr int canvasMarginLeft = 38, canvasMarginRight = 12, canvasMarginTop = 14, canvasMarginBottom = 26;

        /** Rectangle du canvas (fond #070707), pleine largeur du contenu. */
        juce::Rectangle<int> getCanvasBounds() const;
        /** Rectangle de la zone de tracé active (graphique) à l'intérieur du canvas. */
        juce::Rectangle<int> getCanvasPlotBounds() const;

        /** Fréquences low/high (Hz) de la bande active. Au clic preset : appliquées à la bande active, ou nouvelle bande créée si aucune n'existe. */
        float getBandFreqLow() const { return bandFreqLow_; }
        float getBandFreqHigh() const { return bandFreqHigh_; }

        void setBypass(bool bypass) { if (bypass_ != bypass) { bypass_ = bypass; applyBypassToRecording(); repaint(); } }
        bool isBypass() const { return bypass_; }
        void setRecording(Recording* rec);
        void setBandB1ToolIndex(int index) { bandB1ToolIndex_ = index; }
        /** Conversion fréquence→x pour l'axe log10 (mode courant). */
        float freqToX(float f) const;
        /** Conversion x→fréquence pour l'axe log10 (mode courant). */
        float xToFreq(float x) const;
        /** Conversion niveau dB→y pour l'axe linéaire (mode ABS). */
        float dbToY(float db) const;
        /** Conversion y→niveau dB pour l'axe linéaire (mode ABS). */
        float yToDb(float y) const;
        /** Conversion % (0–100) → y pour l'axe (mode REL). */
        float percentToY(float percent) const;
        /** Conversion y → % (0–100) pour l'axe (mode REL). */
        float yToPercent(float y) const;
        /** Conversion z-score → y pour l'axe (mode Z). */
        float zToY(float z) const;
        /** Conversion y → z-score pour l'axe (mode Z). */
        float yToZ(float y) const;
        /** Conversion dB → y avec plage dynamique (auto-scale mode ABS). */
        float dbToYWithRange(float db, float rangeMin, float rangeMax) const;
        /** Conversion % → y avec plage dynamique (auto-scale mode REL). */
        float percentToYWithRange(float percent, float rangeMin, float rangeMax) const;
        /** Conversion z → y avec plage dynamique (auto-scale mode Z). */
        float zToYWithRange(float z, float rangeMin, float rangeMax) const;

        // --- PSD data (fourier) ---
        enum class PsdViewMode { In, Out, InOut };
        /** ABS = dB bruts. REL = % puissance totale. Z = z-score vs baseline (indisponible si pas de baseline). */
        enum class PsdNormalizationMode { Absolute, Relative, ZScore };
        void setPsdViewMode(PsdViewMode m);
        void setPsdNormalizationMode(PsdNormalizationMode m);
        PsdNormalizationMode getPsdNormalizationMode() const { return psdNormalizationMode_; }
        void setPsdIn(const std::vector<float>& freqs, const std::vector<float>& db);
        void setPsdOut(const std::vector<float>& freqs, const std::vector<float>& db);
        /** PSD en z-score (backend fournit quand une baseline est définie). Vide = mode Z indisponible. */
        void setPsdInZ(const std::vector<float>& freqs, const std::vector<float>& zScore);
        void setPsdOutZ(const std::vector<float>& freqs, const std::vector<float>& zScore);
        /** True si des données z-score sont disponibles (baseline définie). */
        bool hasZScoreData() const { return !psdZIn_.empty() || !psdZOut_.empty(); }
        void setPsdPeakHoldEnabled(bool enabled);
        void resetPsdPeakHold();

    private:
        enum class FrequencyMode { Scalp, Research, iEEG };
        enum class ResponseOverlayMode { None, Phase, GroupDelay };

        juce::String toolName_; // "BAND B1" ou "BAND B2" (nom du tool géré par cette fenêtre)

        juce::ComponentDragger windowDragger;
        bool dragStarted = false;
        float bandFreqLow_ = 10.0f;
        float bandFreqHigh_ = 35.0f;
        int presetHoverIndex_ = -1;
        int typeFilterHoverIndex_ = -1;
        juce::int64 typeFilterHoverTransitionStart_ = 0;
        int bandPillHoverIndex_ = -1;
        juce::int64 bandPillHoverTransitionStart_ = 0;
        bool addBandButtonHover_ = false;
        juce::int64 addBandButtonHoverStart_ = 0;
        bool removeBandButtonHover_ = false;
        juce::int64 removeBandButtonHoverStart_ = 0;
        int normHoverIndex_ = -1;
        juce::int64 normHoverTransitionStart_ = 0;
        bool bypass_ = false;
        Recording* currentRecording_ = nullptr;
        int bandB1ToolIndex_ = -1;
        FrequencyMode freqMode_ = FrequencyMode::Scalp; // SCALP par défaut (MAX_F = 80 Hz)
        PsdViewMode psdViewMode_ = PsdViewMode::InOut;  // IN+OUT par défaut
        PsdNormalizationMode psdNormalizationMode_ = PsdNormalizationMode::Absolute;  // ABS par défaut (dB bruts)
        std::vector<float> psdFreqIn_, psdDbIn_;
        std::vector<float> psdFreqOut_, psdDbOut_;
        std::vector<float> psdPeakDb_; // peak hold sur la PSD OUT
        std::vector<float> psdFreqZIn_, psdZIn_;
        std::vector<float> psdFreqZOut_, psdZOut_;
        std::vector<float> psdPeakZ_;  // peak hold en z (sur OUT)
        bool peakHoldEnabled_ = false;
        int bandHoverToolIndex_ = -1; // toolIndex (appliedTools) survolé dans la zone de tracé
        ResponseOverlayMode responseOverlayMode_ = ResponseOverlayMode::None;

        // Drag des poignées de fréquence (BAND B2)
        bool isDraggingHandle_ = false;
        int draggingHandleToolIndex_ = -1;
        bool draggingHandleIsLeft_ = false;
        float draggingHandleStartX_ = 0.0f;
        float draggingHandleStartLow_ = 0.0f;
        float draggingHandleStartHigh_ = 0.0f;
        // Drag du corps de la bande (BAND B2)
        bool isDraggingBand_ = false;
        int draggingBandToolIndex_ = -1;
        int draggingBandStartX_ = 0;
        float draggingBandStartLow_ = 0.0f;
        float draggingBandBw_ = 0.0f;
        std::vector<int> draggingLinkedIndices_;
        std::vector<float> draggingLinkedStartLow_;
        std::vector<float> draggingLinkedBw_;
        // Drag de la ligne de threshold (BAND B2)
        bool isDraggingThreshold_ = false;
        int draggingThresholdToolIndex_ = -1;
        float draggingThresholdStartY_ = 0.0f;
        float draggingThresholdStartThreshold_ = -30.0f;
        // Création de bande (BAND B2) via mousedown "create"
        bool isCreatingBand_ = false;
        float creatingStartX_ = 0.0f;

        static constexpr float minFreqHz_ = 0.5f; // MIN_F commun à tous les modes
        static constexpr float dbMax_ = 36.0f;   // plafond par défaut (remplacé par auto-scale en ABS)
        static constexpr float dbMin_ = -70.0f;
        /** Plage dB / % / z utilisée pour l'affichage (auto-scale par mode). Mis à jour dans paint(). */
        float displayDbMin_ = -70.0f;
        float displayDbMax_ = 36.0f;
        float displayPercentMin_ = 0.0f;
        float displayPercentMax_ = 100.0f;
        float displayZMin_ = -3.0f;
        float displayZMax_ = 3.0f;
        static constexpr float zMax_ = 3.0f;
        static constexpr float zMin_ = -3.0f;
        float getMaxFreqHz() const;

        void applyBypassToRecording();
        /** Applique le preset à la bande active (freq + order≥2, conserve filterType) ou crée une nouvelle bande si aucune n'existe. */
        void applyPresetToBandOrCreate(int presetIndex);

        juce::Rectangle<int> getDraggableTitleBarBounds() const;
        int getTitleBarButtonIndexAt(int x, int y) const;
        bool hitTestLedArea(int x, int y) const;
        juce::Rectangle<int> getPresetButtonBounds(int index) const;
        int getPresetIndexAt(int x, int y) const;
        /** Boutons type global : index 0 = BUT (gauche), 1 = BES, 2 = CHE (droite). */
        juce::Rectangle<int> getTypeFilterButtonBounds(int index) const;
        int getTypeFilterIndexAt(int x, int y) const;
        /** Index 0=BUT, 1=BES, 2=CHE depuis le tool (filterDesign). */
        int getFilterDesignIndex() const;
        /** Couleur de la bande (preset dont la plage correspond le mieux aux freq actuelles, ou défaut). */
        juce::Colour getBandColour() const;
        /** Nombre de tools BAND B1 dans le recording (ordre de création). */
        int getBandCount() const;
        /** Index dans appliedTools du i-ème outil BAND B1 (i de 0 à getBandCount()-1). */
        int getBandToolIndexAt(int pillIndex) const;
        juce::Rectangle<int> getBandPillBounds(int pillIndex) const;
        int getBandPillIndexAt(int x, int y) const;
        juce::Colour getBandColourForToolIndex(int toolIndex) const;
        void syncStateFromCurrentBand();
        juce::Rectangle<int> getAddBandButtonBounds() const;
        bool hitTestAddBandButton(int x, int y) const;
        juce::Rectangle<int> getRemoveBandButtonBounds() const;
        bool hitTestRemoveBandButton(int x, int y) const;
        juce::Rectangle<int> getOnBypButtonBounds() const;
        bool hitTestOnBypButton(int x, int y) const;

        // PSD view mode overlay buttons (absolute-like positioning on canvas)
        juce::Rectangle<int> getPsdModeButtonBounds(int index) const;
        int getPsdModeButtonIndexAt(int x, int y) const;
        juce::Rectangle<int> getPsdNormalizationButtonBounds(int index) const;  // 0=ABS, 1=REL, 2=Z
        int getPsdNormalizationButtonIndexAt(int x, int y) const;
        juce::Rectangle<int> getPeakHoldButtonBounds() const;
        bool hitTestPeakHoldButton(int x, int y) const;
        /** Hit-test des poignées de bande (BAND B2) dans la zone de tracé. */
        bool hitTestBandHandle(int x, int y, int& toolIndexOut, bool& isLeftOut) const;
        /** Hit-test du corps de la bande (BAND B2) dans la zone de tracé. */
        bool hitTestBandBody(int x, int y, int& toolIndexOut) const;

        struct HitResult
        {
            enum class Type { None, Left, Right, Threshold, Move, Create } type = Type::None;
            int toolIndex = -1;
        };
        HitResult getHit(int mx, int my) const;

        /** Knob THR (BAND B2 uniquement) : plage −68…0 dB, sync bidirectionnelle avec la ligne de threshold. */
        std::unique_ptr<juce::Slider> thrSlider_;
        std::unique_ptr<juce::Label> thrLabel_;
        /** Affichage de la valeur THR en dB (ex. "-24 dB"). */
        std::unique_ptr<juce::Label> thrValueLabel_;
        /** Mode REL : indicateur "= X.X%" sous la valeur dB (6px Courier New #444444). */
        std::unique_ptr<juce::Label> thrPercentLabel_;
        /** Mode Z : rappel que le seuil reste en dB (ligne non dessinée sur le graphique). */
        std::unique_ptr<juce::Label> thrZModeHintLabel_;
        /** Sélecteur de mode threshold (BAND B2 uniquement) : Flag only / Reject / Interpolate. */
        std::unique_ptr<juce::ComboBox> thresholdModeCombo_;
        std::unique_ptr<juce::Label> thresholdModeLabel_;
        /** Rolloff asymétrique (BAND B2 uniquement) : knobs LOW SLOPE et HIGH SLOPE (coupure basse/haute 1–8). */
        std::unique_ptr<OrderLKnob> orderLowKnob_;
        std::unique_ptr<OrderHKnob> orderHighKnob_;
        /** BAND B2 : contrôle IAF (détection du pic alpha individuel) — bouton + valeur + bouton →BAND. */
        std::unique_ptr<IafButton> iafButton_;
        std::unique_ptr<juce::Label> iafValueLabel_;
        std::unique_ptr<juce::Label> iafValueSubLabel_;
        std::unique_ptr<IafToBandButton> iafToBandButton_;
        /** État courant de l'IAF détecté pour ce contenu (Hz / dB). */
        float iafHz_ = 0.0f;
        float iafPowerDb_ = 0.0f;
        bool iafDetected_ = false;
        bool iafDetectionFailed_ = false;
        /** Animation de repositionnement automatique de la bande autour de l'IAF (→BAND). */
        bool iafBandAnimActive_ = false;
        double iafBandAnimStartMs_ = 0.0;
        float iafBandAnimStartLowHz_ = 0.0f;
        float iafBandAnimStartHighHz_ = 0.0f;
        float iafBandAnimTargetLowHz_ = 0.0f;
        float iafBandAnimTargetHighHz_ = 0.0f;
        /** BAND B2 mode Z : champs pour définir la baseline PSD (début/fin en secondes). */
        std::unique_ptr<juce::Label> psdBaselineLabel_;
        std::unique_ptr<juce::TextEditor> psdBaselineStartEditor_;
        std::unique_ptr<juce::TextEditor> psdBaselineEndEditor_;
        void applyPsdBaselineFromEditors();
        static constexpr int thrBarHeight = 90;
        /** Hauteur de la barre d'époques au-dessus du threshold (BAND B2 uniquement). */
        static constexpr int epochBarHeight = 14;

        /** Met à jour thrValueLabel_ (dB) et thrPercentLabel_ (REL : "= X.X%"). */
        void updateThrLabelsFromValue(float thresholdDb);
        /** BAND B2 : adapte la plage et la valeur du knob THR au mode (ABS = plage dB visible, REL = plage % visible). */
        void updateThrSliderRangeAndValue();
        void drawPhaseResponseOverlay(juce::Graphics& g);
        void drawGroupDelayOverlay(juce::Graphics& g);
        void drawHandleTooltip(juce::Graphics& g);
        void drawBandMoveTooltip(juce::Graphics& g);
        void drawThresholdTooltip(juce::Graphics& g);
        void showBandRangeEditor(int toolIndex);
        void applyBandRangeEditor(bool applyChanges);
        void showBandContextMenu(int toolIndex, juce::Point<int> screenPos);
        void triggerIafDetection();
        bool computeIafFromCurrentPsd(float& iafHzOut, float& iafPowerDbOut) const;
        void startIafBandAnimation(float newLowHz, float newHighHz);

        std::unique_ptr<juce::TextEditor> bandRangeEditor_;
        int bandRangeEditorToolIndex_ = -1;
    };

    std::function<void()> onClose;
    std::function<void()> onParameterChanged;
    /** Appelé quand une nouvelle bande est créée depuis le clic preset (pour rafraîchir la strip). */
    std::function<void()> onBandListChanged;
    /** BAND B2 : retourne le mode threshold global (FlagOnly / Reject / Interpolate). */
    std::function<Recording::BandB2ThresholdMode()> getBandB2ThresholdMode;
    /** BAND B2 : appelé quand l'utilisateur change le mode threshold. */
    std::function<void(Recording::BandB2ThresholdMode)> onBandB2ThresholdModeChanged;
    /** BAND B2 mode REL : retourne le threshold en % (0–100) pour la bande toolIndex pour le fichier courant. */
    std::function<float(int toolIndex)> getBandB2ThresholdPercent;
    /** BAND B2 mode REL : appelé quand l'utilisateur déplace la ligne de threshold (nouvelle valeur en %). */
    std::function<void(int toolIndex, float percent)> onBandB2ThresholdPercentChanged;
    /** BAND B2 mode Z : appelé quand l'utilisateur définit la fenêtre de baseline PSD (début et fin en secondes). */
    std::function<void(double startSec, double endSec)> onPsdBaselineChanged;
    ContentComponent content;

private:
    juce::String toolName_;
    const juce::String& getToolName() const { return toolName_; }
    ModernLookAndFeel modernLookAndFeel;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BandB1Window)
};
