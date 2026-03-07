#pragma once

#include <JuceHeader.h>
#include "ModernLookAndFeel.h"

struct Recording;

//==============================================================================
// Fenêtre dédiée au filtre Notch (vide pour le moment).
//==============================================================================
class NotchWindow : public juce::DocumentWindow
{
public:
    NotchWindow(const juce::String& name, Recording* initialRecording);
    ~NotchWindow() override;

    void closeButtonPressed() override;
    void minimiseButtonPressed() override;

    class ContentComponent : public juce::Component
    {
    public:
        ContentComponent(const juce::String& name, Recording* initialRecording);
        ~ContentComponent() override = default;

        void paint(juce::Graphics&) override;
        void resized() override;
        void mouseDown(const juce::MouseEvent&) override;
        void mouseDrag(const juce::MouseEvent&) override;
        void mouseUp(const juce::MouseEvent&) override;

        void setRecording(Recording* newRecording);
        void setNotchToolIndex(int index);
        void setBypass(bool bypass);
        bool isBypass() const { return bypass_; }
        void applyParamsToRecording();

        /** Hauteur de la barre de titre custom (gradient, 3 dots, SS FILTERS PROCESSOR SUITE, LED). */
        static constexpr int customTitleBarHeight = 36;
        /** Hauteur totale de la zone d'en-tête (title bar + bande NOTCH N1 / 50-60 / power). */
        static constexpr int titleBarHeight = 100;
        /** Hauteur de la barre de statut en bas (FREQ, Q, ATTN, BW | LED + 256 Hz 24-bit). */
        static constexpr int statusBarHeight = 26;
        static constexpr float titleFontSize = 36.0f;

        /** Canvas 540x200 : réponse en fréquence biquad notch (1–128 Hz log, -60 à +6 dB). */
        struct FrequencyResponseCanvas : public juce::Component
        {
            FrequencyResponseCanvas() = default;
            void paint(juce::Graphics& g) override;
            void setCenterFrequency(float hz);
            void setQ(float q);
            void setSampleRate(float fs) { sampleRate_ = fs; }
            void setHarmonics(int n) { harmonics_ = juce::jlimit(1, 10, n); repaint(); }
            /** Notch Gain en dB (-24 à 0). 0 dB = atténuation max, courbe creuse ; < 0 = notch plus shallow. */
            void setGain(float gainDb) { gainDb_ = juce::jlimit(-24.0f, 0.0f, gainDb); repaint(); }
            /** true = plage 0-500 Hz echelle lineaire, false = 1-128 Hz log. */
            void setHarmonicsView(bool v) { harmonicsView_ = v; repaint(); }
            bool isHarmonicsView() const { return harmonicsView_; }
            /** true = produit des magnitudes (courbe plate entre notches, pedagogique); false = cascade complexe (reponse reelle, ondulations). */
            void setMagnitudeOnlyResponse(bool v) { magnitudeOnlyResponse_ = v; repaint(); }
            bool isMagnitudeOnlyResponse() const { return magnitudeOnlyResponse_; }
            static constexpr int preferredWidth = 540;
            static constexpr int preferredHeight = 200;
        private:
            float centerFreqHz_ = 50.0f;
            float q_ = 30.0f;
            int harmonics_ = 1;
            float gainDb_ = 0.0f;
            bool harmonicsView_ = false;
            float sampleRate_ = 256.0f;
            void singleNotchComplexHAt(float freqHz, float notchCenterHz, float& outRe, float& outIm, float useSampleRate = -1) const;
            float singleNotchMagnitudeAt(float freqHz, float notchCenterHz, float useSampleRate = -1) const;
            /** useSampleRate <= 0 = sampleRate_. maxHarmonic <= 0 = use all harmonics_. */
            float notchMagnitudeAt(float freqHz, float useSampleRate = -1, int maxHarmonic = -1) const;
            bool magnitudeOnlyResponse_ = false;
        };

        /** VU Meters L/R : 20 segments 8x3px, espace entre les deux colonnes. */
        struct VUMeters : public juce::Component, private juce::Timer
        {
            VUMeters() { setOpaque(false); startTimer(80); }
            void paint(juce::Graphics& g) override;
            static constexpr int numSegments = 20;
            static constexpr int segmentW = 8;
            static constexpr int segmentH = 3;
            static constexpr int segmentGap = 12;
        private:
            void timerCallback() override;
            float levelL_ = 0.5f;
            float levelR_ = 0.5f;
        };

    private:
        Recording* currentRecording = nullptr;
        FrequencyResponseCanvas frequencyResponseCanvas;
        juce::Component filterParamsPanel;
        juce::Label filterParamsLabel;
        juce::Slider qFactorKnob;
        juce::Slider harmonicsKnob;
        juce::Slider notchGainKnob;
        juce::Label qFactorValueLabel;
        juce::Label harmonicsValueLabel;
        juce::Label notchGainValueLabel;
        juce::Component ioGainPanel;
        juce::Label ioGainLabel;
        juce::Slider inputGainKnob;
        juce::Slider outputGainKnob;
        VUMeters vuMeters;
        juce::Label mainsLabel;
        juce::TextButton freq50Button;
        juce::TextButton freq60Button;
        juce::ShapeButton powerButton;
        juce::TextButton graphModeNormalButton;
        juce::TextButton graphModeHarmonicsButton;
        bool harmonicsGraphMode_ = false;
        bool mains50Hz = true;
        bool powerOn = true;
        bool bypass_ = false;
        bool showVuMeters_ = false;
        juce::ComponentDragger windowDragger;
        bool dragStarted = false;
        int notchToolIndex_ = -1;

        /** Zone draggable : entre les 3 pastilles et le menu View (évite conflits LED/View/boutons). */
        juce::Rectangle<int> getDraggableTitleBarBounds() const;
        void updateFreqButtonColours();
        void updateGraphModeButtonColours();
        void updatePowerButtonAppearance();
        int getTitleBarButtonIndexAt(int x, int y) const;
        bool hitTestLedArea(int x, int y) const;
        juce::Rectangle<int> getViewMenuBounds() const;
        void showViewMenu();
    };

    std::function<void()> onClose;
    std::function<void()> onParameterChanged;
    ContentComponent content;

private:
    ModernLookAndFeel modernLookAndFeel;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NotchWindow)
};
