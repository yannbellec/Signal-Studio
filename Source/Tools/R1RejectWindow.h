#pragma once

#include <JuceHeader.h>
#include <memory>
#include <array>
#include <limits>
#include <memory>
#include <vector>
#include "ModernLookAndFeel.h"

struct Recording;

/** Boutons rotatifs colonne R1 : puits circulaire, anneau gris fin, base noire mate ; l’étiquette reste sous le composant Slider. */
class R1DetectorKnobLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override;
};

/** Colonne centrale R1 : défilement molette avec inertie. */
class R1InertialListViewport : public juce::Viewport, private juce::Timer
{
public:
    R1InertialListViewport();
    ~R1InertialListViewport() override;

    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    void timerCallback() override;

    float scrollY_ = 0.f;
    float velY_ = 0.f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(R1InertialListViewport)
};

/** État qualité canal (pastilles topo / liste / colonne droite). */
enum class R1ElectrodeQualityState : uint8_t
{
    Good = 0,
    Suspect,
    Bad,
    Forced,
    Corrupted
};

/** Stratégie pour les canaux classés Suspect après détection (double seuil). */
enum class R1SuspectPolicy : uint8_t
{
    KeepSuspects = 0,
    InterpolateSuspects,
    VisualInspection
};

/** Fenêtre outil « R1 REJECT » : barre titre / menu, corps en 3 colonnes 30 % | 40 % | 30 % ; topo (tête + électrodes) dans la colonne gauche, zone supérieure. */
class R1RejectWindow : public juce::DocumentWindow
{
public:
    explicit R1RejectWindow(const juce::String& name, Recording* recording = nullptr, bool drawHeadSilhouette = true);
    ~R1RejectWindow() override;

    void setRecording(Recording* recording);
    Recording* getRecording() const { return recording_; }

    void closeButtonPressed() override;
    void minimiseButtonPressed() override;

    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

    std::function<void()> onClose;

    class ContentComponent : public juce::Component, public juce::MenuBarModel
    {
        friend class R1RejectWindow;

    public:
        explicit ContentComponent(bool drawHeadSilhouette = true);
        ~ContentComponent() override;

        void paint(juce::Graphics& g) override;
        void resized() override;
        void mouseDown(const juce::MouseEvent& e) override;
        void mouseDrag(const juce::MouseEvent& e) override;
        void mouseUp(const juce::MouseEvent& e) override;

        static constexpr int customTitleBarHeight = 52;
        static constexpr int menuBarHeight = 22;

        R1ElectrodeQualityState getElectrodeQualityState(int channelIndex) const noexcept;
        void setElectrodeQualityState(int channelIndex, R1ElectrodeQualityState s);
        void cycleElectrodeQualityState(int channelIndex);
        void notifyElectrodeQualityChanged();

        /** Applique les détecteurs actifs (ex. variance : Z-score robuste médiane/MAD sur les variances inter-canaux). */
        void runR1DetectorPasses();

        /** Survol liste centrale : ligne (-1 = aucune) pour surbrillance + cerclage topo. */
        void setHoveredElectrodeListRow(int rowIndexOrMinus1);
        int getHoveredElectrodeListRow() const noexcept { return hoveredElectrodeListRow_; }

    private:
        /** Topo tête + électrodes : zone supérieure de la colonne gauche (~30 % largeur fenêtre). */
        class TopoPanel : public juce::Component
        {
        public:
            explicit TopoPanel(ContentComponent& owner);
            void paint(juce::Graphics& g) override;

        private:
            ContentComponent& owner_;
        };

        /** Liste défilante des canaux (colonne centrale) : stats, nom, extrait de signal. */
        class CenterElectrodeColumn : public juce::Component
        {
        public:
            explicit CenterElectrodeColumn(ContentComponent& owner);
            ~CenterElectrodeColumn() override;

            void resized() override;
            void paint(juce::Graphics& g) override;

            void rebuildFromRecording();
            void repaintElectrodeList();

        private:
            struct CachedElectrodeRow
            {
                juce::String label;
                float variance = std::numeric_limits<float>::quiet_NaN();
                float corr = std::numeric_limits<float>::quiet_NaN();
                std::vector<float> waveformDs;
            };

            class ListBody;
            void refreshElectrodeRowCache();
            void syncListBodyBounds();

            ContentComponent& owner_;
            ContentComponent* ownerPtr_ = nullptr;
            R1InertialListViewport viewport_;
            std::unique_ptr<ListBody> listBody_;
            std::vector<CachedElectrodeRow> electrodeRowCache_;

            JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CenterElectrodeColumn)
        };

        /** Légende des états sous la topo (pastilles + libellés). */
        class StateLegendPanel : public juce::Component
        {
        public:
            explicit StateLegendPanel(ContentComponent& owner);
            void paint(juce::Graphics& g) override;

        private:
            ContentComponent& owner_;
        };

        /** Colonne droite : bascules détecteurs (2×3) + panneau paramètres (viewport). */
        class RightElectrodeColumn : public juce::Component
        {
        public:
            explicit RightElectrodeColumn(ContentComponent& owner);
            ~RightElectrodeColumn() override;

            void resized() override;
            void paint(juce::Graphics& g) override;
            void parentSizeChanged() override;

            /** 0 = VARIANCE … 5 = RANSAC ; plusieurs peuvent être ON à la fois. */
            bool getDetectorToggle(int index) const noexcept;
            void syncDetectorToggleColours();

            R1SuspectPolicy getSuspectPolicy() const noexcept;

            /** Double seuils : valeur « suspect » puis « reject » (voir tooltips dans l’impl.). */
            double getVarianceZSuspectAbs() const noexcept;
            double getVarianceZRejectAbs() const noexcept;
            double getFlatDurSuspectSec() const noexcept;
            double getFlatDurRejectSec() const noexcept;
            /** Corrélation moyenne avec voisins ; plus r est élevé, meilleur le canal. */
            double getCorrMeanRSuspectMin() const noexcept;
            double getCorrMeanRRejectMin() const noexcept;
            /** SNR ligne ; plus le ratio est grand, plus le défaut est grave. */
            double getLineNoiseSnrSuspect() const noexcept;
            double getLineNoiseSnrReject() const noexcept;
            /** true = 50 Hz, false = 60 Hz (ligne secteur). */
            bool getLineNoiseIs50Hz() const noexcept;
            double getKurtosisZSuspect() const noexcept;
            double getKurtosisZReject() const noexcept;
            double getRansacSampleFraction() const noexcept;
            double getRansacCorrSuspectMin() const noexcept;
            double getRansacCorrRejectMin() const noexcept;

        private:
            friend class DetectorParamsPanel;
            friend class ScrollContent;

            /** Panneau : sliders / combo (impl. .cpp). */
            class DetectorParamsPanel : public juce::Component,
                                        private juce::Slider::Listener
            {
            public:
                explicit DetectorParamsPanel(RightElectrodeColumn& column);
                ~DetectorParamsPanel() override;

                void paint(juce::Graphics& g) override;
                void resized() override;

                int getPreferredHeight() const;
                void syncColours();
                void updateInteractivity();

                double getVarianceZSuspectAbs() const noexcept;
                double getVarianceZRejectAbs() const noexcept;
                double getFlatDurSuspectSec() const noexcept;
                double getFlatDurRejectSec() const noexcept;
                double getCorrMeanRSuspectMin() const noexcept;
                double getCorrMeanRRejectMin() const noexcept;
                double getLineNoiseSnrSuspect() const noexcept;
                double getLineNoiseSnrReject() const noexcept;
                bool getLineNoiseIs50Hz() const noexcept;
                double getKurtosisZSuspect() const noexcept;
                double getKurtosisZReject() const noexcept;
                double getRansacSampleFraction() const noexcept;
                double getRansacCorrSuspectMin() const noexcept;
                double getRansacCorrRejectMin() const noexcept;

            private:
                friend class DetectorWebKnobBrowser;

                void sliderValueChanged(juce::Slider* slider) override;
                void notifyDetectorKnobWebPageLoaded (int knobSlotIndex);
                void syncKnobWebFromSliderIndex (int knobSlotIndex);
                [[nodiscard]] int knobIndexForSlider (const juce::Slider* s) const noexcept;
                [[nodiscard]] juce::Slider* sliderForKnobIndex (int knobSlotIndex) noexcept;
                [[nodiscard]] std::unique_ptr<juce::WebBrowserComponent> createDetectorWebKnobBrowser (int knobSlotIndex);

                RightElectrodeColumn& column_;

                void wireDualSliderPair(juce::Slider& sus,
                                        juce::Slider& rej,
                                        bool susMustStayBelowReject,
                                        int detectorToggleIndex);

                juce::Label varianceSusLabel_;
                juce::Slider varianceSusSlider_;
                juce::Label varianceRejLabel_;
                juce::Slider varianceRejSlider_;
                juce::Label flatSusLabel_;
                juce::Slider flatSusSlider_;
                juce::Label flatRejLabel_;
                juce::Slider flatRejSlider_;
                juce::Label corrSusLabel_;
                juce::Slider corrSusSlider_;
                juce::Label corrRejLabel_;
                juce::Slider corrRejSlider_;
                juce::Label lineSusLabel_;
                juce::Slider lineSusSlider_;
                juce::Label lineRejLabel_;
                juce::Slider lineRejSlider_;
                juce::ComboBox lineFreqCombo_;
                juce::Label kurtSusLabel_;
                juce::Slider kurtSusSlider_;
                juce::Label kurtRejLabel_;
                juce::Slider kurtRejSlider_;
                juce::Label ransacFracLabel_;
                juce::Slider ransacFracSlider_;
                juce::Label ransacCorrSusLabel_;
                juce::Slider ransacCorrSusSlider_;
                juce::Label ransacCorrRejLabel_;
                juce::Slider ransacCorrRejSlider_;

                /** Une WebView html3 par rotatif (Slider masqué = source de vérité). */
                static constexpr int detectorKnobSlotCount = 13;
                class DetectorWebKnobBrowser;

                std::array<std::unique_ptr<juce::WebBrowserComponent>, (size_t) detectorKnobSlotCount> detectorKnobBrowsers_{};

                std::array<juce::Rectangle<int>, 6> sectionBounds_{};

                JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DetectorParamsPanel)
            };

            /** Suspects + 6 bascules + sliders dans une colonne entièrement défilante. */
            class ScrollContent : public juce::Component
            {
            public:
                explicit ScrollContent(RightElectrodeColumn& column);
                void resized() override;

                int computeTotalHeight() const;

                juce::Label suspectPolicyLabel_;
                juce::ComboBox suspectPolicyCombo_;
                std::array<juce::ToggleButton, 6> detectorToggles_;
                std::unique_ptr<DetectorParamsPanel> detectorParams_;

            private:
                RightElectrodeColumn& column_;

                static constexpr int kPolicyRowH = 26;
                /** 3 rangées ; hauteur faible ⇒ police plus petite (LAF : ~0,75 × h ligne). */
                static constexpr int kToggleStripH = 39;

                void layoutSuspectPolicyRow(juce::Rectangle<int> area);
                void layoutDetectorToggles(juce::Rectangle<int> area);

                JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ScrollContent)
            };

            void onAnyDetectorToggleClicked();
            void sizeScrollContentToViewport();
            void scheduleScrollContentCorrection();

            ContentComponent& owner_;
            R1DetectorKnobLookAndFeel detectorParamsLookAndFeel_;
            std::unique_ptr<ScrollContent> scrollContent_;
            juce::Viewport columnViewport_;

            JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RightElectrodeColumn)
        };

        /** Colonne vide avec fond selon le preset (bas gauche sous la légende). */
        class ColumnFiller : public juce::Component
        {
        public:
            explicit ColumnFiller(ContentComponent& owner);
            void paint(juce::Graphics& g) override;
            void setDrawLeftSeparator(bool on) noexcept;

        private:
            ContentComponent& owner_;
            bool drawLeftSeparator_ = false;
        };

        enum class VisualPreset
        {
            Dark,
            Cream,
            White
        };

        void rebuildElectrodesFromRecording();
        void normalizeElectrodePositionsToHeadDisk();
        void applyPreset(VisualPreset p);
        VisualPreset getVisualPreset() const noexcept { return preset_; }

        juce::StringArray getMenuBarNames() override;
        juce::PopupMenu getMenuForIndex(int menuIndex, const juce::String& menuName) override;
        void menuItemSelected(int menuItemID, int topLevelMenuIndex) override;

        juce::MenuBarComponent menuBar_{ this };

        struct Electrode2D
        {
            juce::String name;
            float x = 0.0f;
            float y = 0.0f;
            /** Index dans Recording::channels (pour états / couleurs). */
            int channelIndex = -1;
        };

        bool drawHeadSilhouette_ = true;
        std::vector<Electrode2D> electrodes_;
        VisualPreset preset_ = VisualPreset::Dark;

        static constexpr float headDiskInset = 0.94f;

        TopoPanel topoPanel_;
        StateLegendPanel legendPanel_;
        ColumnFiller leftBottomFiller_;
        std::unique_ptr<CenterElectrodeColumn> centerElectrodeColumn_;
        std::unique_ptr<RightElectrodeColumn> rightElectrodeColumn_;

        std::vector<R1ElectrodeQualityState> electrodeQualityStates_;
        int hoveredElectrodeListRow_ = -1;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ContentComponent)
    };

private:
    Recording* recording_ = nullptr;
    ModernLookAndFeel modernLookAndFeel_;
    ContentComponent content_;
    juce::ComponentDragger windowDragger_;
    bool dragStarted_ = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(R1RejectWindow)
};
