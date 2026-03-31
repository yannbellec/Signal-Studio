#pragma once

#include <JuceHeader.h>
#include "Recording.h"
#include "SignalProcessorColours.h"
#include "SignalProcessorLayout.h"
#include "TopoEngine.h"
#include "../Components/RotaryKnob3D.h"
#include "../Components/RotaryKnobWithArc.h"
#include "../Components/RotaryKnobContainer.h"
#include "../Components/FLStudioKnob.h"
#include <functional>

//==============================================================================
/*
    Cette classe représente la fenêtre Test pour afficher des cartes topographiques 2D.
*/
class TestWindow : public juce::DocumentWindow
{
public:
    TestWindow(const juce::String& name, Recording* initialRecording);
    ~TestWindow() override;

    void closeButtonPressed() override;
    void minimiseButtonPressed() override;

    /** Callback: click électrode -> sélection canal de référence (PSD BAND). */
    void setOnElectrodeClicked(std::function<void(int channelIndex)> cb) { content.onElectrodeClicked = std::move(cb); }

    // Classe interne pour le composant de contenu de la fenêtre
    class ContentComponent : public juce::Component,
                             public juce::Timer
    {
    public:
        ContentComponent(const juce::String& name, Recording* initialRecording);
        ~ContentComponent() override;

        void paint(juce::Graphics&) override;
        void resized() override;
        void timerCallback() override;

        void setRecording(Recording* newRecording);
        void updateQualitySummary(const juce::String& summary);
        void updateStatus(const juce::String& status);
        void updateFromFOOOFResults(const juce::String& jsonOutput, const std::vector<int>& electrodeToChannelMap);
        void showFOOOFInfoDialog(); // Show info dialog about FOOOF
        void setActiveBand(float lowHz, float highHz);
        void setShowDeltaHead(bool show);
        void setShowContaminationLinesAfter(bool show);

    private:
        Recording* currentRecording = nullptr;
        juce::String lastAnalyzedRecordingName;
        std::function<void(int channelIndex)> onElectrodeClicked;
        friend class TestWindow;
        
        // Composant pour afficher le topoplot
        class TopoplotView : public juce::Component
        {
        public:
            enum class DataSource { Before, After, Delta };

            explicit TopoplotView(DataSource src);
            ~TopoplotView() override;
            
            void paint(juce::Graphics& g) override;
            void resized() override;
            void mouseMove(const juce::MouseEvent& e) override;
            void mouseExit(const juce::MouseEvent& e) override;
            void mouseDown(const juce::MouseEvent& e) override;
            
            void setRecording(Recording* rec);
            void updateData();
            void setParentComponent(ContentComponent* parent);

            enum class TopoMode { BandPower, RMS, ZScore };
            void setTopoMode(TopoMode m);
            void setBand(float lowHz, float highHz);
            void setShowContaminationLines(bool show);
            void setAbMix(float mix) { abMix_ = juce::jlimit(0.0f, 1.0f, mix); }
            
            // Allow ContentComponent to access parseFOOOFResults
            friend class ContentComponent;
            
        private:
            Recording* recording = nullptr;
            ContentComponent* parentComponent = nullptr;
            DataSource dataSource_ = DataSource::After;
            bool showContaminationLines_ = false;
            
            // Positions des électrodes (normalisées 0-1)
            struct ElectrodePosition
            {
                float x, y;
                juce::String name;
                int channelIndex; // Index in recording->channels
                bool includeInTopo = true; // false for non-EEG / unlocalized channels (shown in grey, excluded from IDW)
            };
            
            // FOOOF quality analysis results
            struct QualityData
            {
                float exponent = 0.0f;
                bool isGood = false;
            };
            
            std::vector<ElectrodePosition> electrodePositions;
            std::vector<QualityData> qualityData; // Indexed by electrodePositions index
            std::atomic<bool> qualityAnalysisInProgress{false};
            bool qualityDataAvailable = false;
            juce::CriticalSection dataLock; // Thread-safe access to electrodePositions and qualityData
            std::shared_ptr<std::atomic<bool>> shouldContinueAnalysis; // For thread safety - signals thread to stop if window destroyed
            
            // Tooltip management
            int hoveredElectrodeIndex = -1;
            juce::Point<float> tooltipPosition;
            juce::String tooltipText;

            // Topo scalar values (one per electrodePosition, smoothed)
            std::vector<float> topoValuesSmoothed;
            std::vector<float> baselineMean;
            std::vector<float> baselineStd;
            bool baselineValid = false;
            TopoMode topoMode = TopoMode::BandPower;
            float bandLowHz = 8.0f;
            float bandHighHz = 13.0f;
            float abMix_ = 1.0f; // 0.0 = AVANT, 1.0 = APRÈS (par défaut 100% APRÈS)

            // Moteur d'interpolation topo partagé (IDW + colormap).
            TopoEngine topoEngine;

            // IDW legacy cache (utilisé par l'implémentation actuelle dans TestWindow.cpp).
            // TODO: migrer entièrement vers TopoEngine et supprimer ce cache.
            static constexpr int topoGridW = 200;
            static constexpr int topoGridH = 200;
            std::vector<float> idwWeights;      // topoGridW*topoGridH*nEl
            std::vector<uint8_t> headMask;      // topoGridW*topoGridH
            int idwNumElectrodes = 0;
            std::vector<int> idwElectrodeToAll; // maps IDW electrode index -> electrodePositions index
            bool idwValid = false;
            juce::Image topoImage;

            void calculateElectrodePositions();
            void runFOOOFAnalysis();
            void parseFOOOFResults(const juce::String& jsonOutput, ContentComponent* parent, const std::vector<int>& electrodeToChannelMap);
            void loadFOOOFResultsFromRecording(); // Load FOOOF results from Recording object

            void buildIdwWeightMatrix();
            void renderTopoImage();

            void ensureTopoStateSized();
            void computeBaselineIfNeeded();
            void updateTopoValues();
        };
        
        TopoplotView topoplotViewBefore { TopoplotView::DataSource::Before };
        TopoplotView topoplotViewAfter  { TopoplotView::DataSource::After };
        TopoplotView topoplotViewDelta  { TopoplotView::DataSource::Delta };
        bool showDeltaHead_ = true;
        bool showContaminationLinesAfter_ = false;
        
        // UI components for quality summary
        juce::Label statusLabel;
        juce::TextEditor summaryText;
        juce::TextButton infoButton; // Info button for FOOOF explanation
        
        // 3D Rotary Knob (not connected to any value yet)
        RotaryKnob3D rotaryKnob;
        
        // Rotary Knob with Colored Arc in container (not connected to any value yet)
        RotaryKnobContainer rotaryKnobContainer;
        
        // FL Studio style knob (new)
        FLStudioKnob flStudioKnob;
        
        // Progress bar for FOOOF analysis
        float analysisProgress = 0.0f; // 0.0 to 1.0
        bool analysisInProgress = false;
        
        void updateProgress(float progress); // Update progress bar (0.0 to 1.0)
    };

    std::function<void()> onClose;
    ContentComponent content;
};


