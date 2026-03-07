#pragma once
#include <JuceHeader.h>
#include "ModernLookAndFeel.h"
#include <vector>
#include <algorithm>
#include <complex>

struct Recording;

class FilterParametersWindow : public juce::DocumentWindow
{
public:
    void minimiseButtonPressed() override;
    
public:
    std::function<void()> onParameterChanged;

    struct GraphicalSettings
    {
        enum class SpectrumMode { Original, Filtered, Both };
        SpectrumMode spectrumMode = SpectrumMode::Both;

        bool showBands = true;
        bool showVignette = true;
        bool showBackground = true;
        bool showGrid = true;
        bool showFill = true;
        bool showGlow = true;
        bool showFilterResponse = true;
        bool showPeakMeter = false; // Désactivé par défaut
        bool showAnimatedBars = false; // Désactivé par défaut
        float filterCutoff = 50.0f; // Initialisation à 50Hz
        float filterGain = 0.0f; // Gain en dB, initialisation à 0dB
        float sampleRate = 250.0f;
        int filterOrder = 2;
        float filterQ = 5.0f; // Initialisation à Q=5
        float filterSlope = 12.0f;
    };

    struct SpectrumGraph : public juce::Component, public juce::Timer
    {
        SpectrumGraph(GraphicalSettings& s, const juce::String& name);
        
        std::function<juce::String()> getActiveType;
        
        void timerCallback() override;
        void mouseMove(const juce::MouseEvent& e) override;
        void mouseDown(const juce::MouseEvent& e) override;
        void mouseDrag(const juce::MouseEvent& e) override;
        void mouseUp(const juce::MouseEvent& e) override;
        void paint(juce::Graphics& g) override;

        void triggerMorph(const juce::String& newType);
        juce::IIRCoefficients getCoefficientsForType(const juce::String& type, bool& valid);
        float calculateFilterResponseAt(float freq, float centerFreq, float gainDb, const juce::String& type, float q);

        GraphicalSettings& settings;
        juce::String toolName;
        juce::String currentType, previousType;
        float morphStartTime = 0;
        float morphProgress = 1.0f;
        juce::Point<float> lastPointPos;
        bool isMouseOverPoint = false;
        bool isDragging = false;
        float hoverProgress = 0.0f; 
        float releaseAnimStartTime = 0;
        float shakeOffset = 0;
        float flashOpacity = 0;
        float releaseScaleProgress = 1.0f;

        // Spectrums Cross-fade Animation
        float originalOpacity = 1.0f;
        float filteredOpacity = 1.0f;
        float targetOriginalOpacity = 1.0f;
        float targetFilteredOpacity = 1.0f;

        // Badge Animation Progress (0.0 to 1.0)
        float originalBadgePos = 1.0f; // 1.0 = in view, 0.0 = off screen
        float filteredBadgePos = 1.0f;
        // Visual EQ Bars
        std::vector<float> visualBars;
        float barScrollOffset = 0.0f;
        float rmsLevel = 0.0f;
        float minDb = 0.0f, maxDb = 0.0f, currentRmsDb = 0.0f;
        juce::uint32 lastStatUpdateTime = 0;
        
        float mapFreqToX(float freq, float width);
        float mapXToFreq(float x, float width);
        double getMagnitude(const juce::IIRCoefficients& c, double freq, double sr);
        float easeBounce(float t);
        float easeElasticOut(float t);

        std::vector<float> actualFftFreqs;
        std::vector<float> actualFftDataDb;
        std::vector<float> originalFftDataDb;
    };

    struct ContentComponent : public juce::Component, public juce::MenuBarModel
    {
        GraphicalSettings settings;
        SpectrumGraph spectrumGraph;
        juce::String toolName;
        juce::Component topBar;
        juce::TextButton settingsButton;
        juce::ComboBox typeSelector;
        ModernLookAndFeel modernLookAndFeel;
        juce::Component mainContainer;
        juce::Label debugLabel;
        juce::ComponentDragger windowDragger;
        bool windowDragStarted = false;
        /** Barre de titre style Notch (36px): pastilles, séparateur, "EEG PROCESSOR SUITE", View. */
        static constexpr int customTitleBarHeight = 36;

        juce::Rectangle<int> getDraggableTitleBarBounds() const;
        int getTitleBarButtonIndexAt(int x, int y) const;
        juce::Rectangle<int> getViewMenuBounds() const;
        void showTitleBarViewMenu();

        // MenuBarModel implementation (pour le popup View)
        juce::StringArray getMenuBarNames() override;
        juce::PopupMenu getMenuForIndex(int topLevelMenuIndex, const juce::String& menuName) override;
        void menuItemSelected(int menuItemID, int topLevelMenuIndex) override;

        struct MomentumRotarySlider : public juce::Slider, private juce::Timer
        {
            MomentumRotarySlider();
            void mouseDoubleClick(const juce::MouseEvent& e) override;
            void mouseDown(const juce::MouseEvent& e) override;
            void mouseDrag(const juce::MouseEvent& e) override;
            void mouseUp(const juce::MouseEvent& e) override;
            void timerCallback() override;
            void paint(juce::Graphics& g) override;

            float flashAlpha = 0.0f;
            bool isResetting = false;
            double targetValue = 0.0;
            double startValue = 0.0;
            double velocity = 0;
            double lastValue = 0;
            double lastTime = 0;
            double startTime = 0;
        };

        struct RightPanel : public juce::Component
        {
            ContentComponent& parent;
            RightPanel(ContentComponent& p);
            void paint(juce::Graphics& g) override;
            void resized() override;
            juce::Slider orderSlider, slopeSlider;
            MomentumRotarySlider qSlider;
            juce::Label orderLabel, qLabel, slopeLabel;
        } rightPanel;

        struct SpectrumModeSelector : public juce::Component
        {
            ContentComponent& parent;
            SpectrumModeSelector(ContentComponent& p);
            void paint(juce::Graphics& g) override;
            void resized() override;
            
            struct ModeButton : public juce::TextButton
            {
                bool isSelected = false;
                void paintButton(juce::Graphics& g, bool isMouseOverButton, bool isButtonDown) override;
            };
            
            ModeButton originalBtn, filteredBtn, bothBtn;
        } modeSelector;

        ContentComponent(const juce::String& name);
        ~ContentComponent() override;

        void mouseDown(const juce::MouseEvent& e) override;
        void mouseDrag(const juce::MouseEvent& e) override;
        void mouseUp(const juce::MouseEvent& e) override;

        void setRecording(Recording* newRecording);

        void showSettingsMenu();
        void updateActualSpectrum(const std::vector<float>& freqs, const std::vector<float>& filtered, const std::vector<float>& original);
        void updateParameterVisibility();
        void toggleSpectrumMode();
        bool keyPressed(const juce::KeyPress& key) override;
        void paint(juce::Graphics& g) override;
        void resized() override;
    };

    FilterParametersWindow(const juce::String& name);
    void closeButtonPressed() override;
    std::function<void()> onClose;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FilterParametersWindow)
};
