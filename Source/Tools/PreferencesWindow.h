#pragma once

#include <JuceHeader.h>
#include <functional>

//==============================================================================
/** Fenêtre Préférences ouverte depuis le menu File. */
class PreferencesWindow : public juce::DocumentWindow
{
public:
    /** @param initialPanSensitivity 1–16 (Shift + drag)
        @param initialPanButtonSensitivity 1–16 (secondary bar pan button)
        @param initialZoomSensitivity scroll wheel % (1–25)
        @param initialZoomButtonPercent secondary bar +/- step % (10–50)
        @param initialPipelineStripEnabled afficher la barre de pipeline (outils) en bas */
    PreferencesWindow(int initialPanSensitivity,
                      int initialPanButtonSensitivity,
                      int initialZoomSensitivity,
                      int initialZoomButtonPercent,
                      bool initialPipelineStripEnabled,
                      std::function<void(int)> onPanSensitivityChanged,
                      std::function<void(int)> onPanButtonSensitivityChanged,
                      std::function<void(int)> onZoomSensitivityChanged,
                      std::function<void(int)> onZoomButtonFactorChanged,
                      std::function<void(bool)> onPipelineStripEnabledChanged);
    ~PreferencesWindow() override;

    void closeButtonPressed() override;

    std::function<void()> onClose;

    /** Contenu de l’onglet UI : barre de pipeline, etc. */
    class UITab : public juce::Component
    {
    public:
        UITab(bool initialPipelineStripEnabled, std::function<void(bool)> onPipelineStripEnabledChanged);
        void paint(juce::Graphics& g) override;
        void resized() override;

    private:
        juce::Label pipelineStripLabel_;
        juce::ToggleButton pipelineStripToggle_;
        std::function<void(bool)> onPipelineStripEnabledChanged_;
    };

    /** Contenu de l'onglet Moving : sensibilité pan et zoom molette. */
    class MovingTab : public juce::Component
    {
    public:
        MovingTab(int initialPan, int initialPanButton, int initialZoom, int initialZoomButtonPercent,
                  std::function<void(int)> onPanChanged,
                  std::function<void(int)> onPanButtonChanged,
                  std::function<void(int)> onZoomChanged,
                  std::function<void(int)> onZoomButtonChanged);
        void paint(juce::Graphics& g) override;
        void resized() override;

    private:
        juce::Label panLabel_;
        juce::Label panInfo_;
        juce::Slider panSlider_;   // case numérique 1–16
        juce::Label panButtonLabel_;
        juce::Label panButtonInfo_;
        juce::Slider panButtonSlider_;   // 1–16 (bouton pan barre secondaire)
        juce::Label zoomLabel_;
        juce::Label zoomInfo_;
        juce::Slider zoomSlider_;  // 1–25 (%)
        juce::Label zoomButtonLabel_;
        juce::Label zoomButtonInfo_;
        juce::Slider zoomButtonSlider_;  // 10–50 (%)
        std::function<void(int)> onPanChanged_;
        std::function<void(int)> onPanButtonChanged_;
        std::function<void(int)> onZoomChanged_;
        std::function<void(int)> onZoomButtonChanged_;
    };

    class ContentComponent : public juce::Component
    {
    public:
        ContentComponent(int initialPan, int initialPanButton, int initialZoom, int initialZoomButtonPercent,
                         bool initialPipelineStripEnabled,
                         std::function<void(int)> onPanChanged,
                         std::function<void(int)> onPanButtonChanged,
                         std::function<void(int)> onZoomChanged,
                         std::function<void(int)> onZoomButtonChanged,
                         std::function<void(bool)> onPipelineStripEnabledChanged);
        void paint(juce::Graphics& g) override;
        void resized() override;

    private:
        juce::TabbedComponent tabs_ { juce::TabbedButtonBar::TabsAtTop };
        UITab uiTab_;
        MovingTab movingTab_;
    };

private:
    ContentComponent content;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PreferencesWindow)
};
