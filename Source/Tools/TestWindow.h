#pragma once

#include <JuceHeader.h>
#include "Recording.h"
#include "SignalProcessorColours.h"
#include "SignalProcessorLayout.h"
#include "../Components/RotaryKnob3D.h"
#include "../Components/RotaryKnobWithArc.h"
#include "../Components/RotaryKnobContainer.h"
#include "../Components/FLStudioKnob.h"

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

    private:
        Recording* currentRecording = nullptr;
        juce::String lastAnalyzedRecordingName;
        
        // Composant pour afficher le topoplot
        class TopoplotView : public juce::Component
        {
        public:
            TopoplotView();
            ~TopoplotView() override;
            
            void paint(juce::Graphics& g) override;
            void resized() override;
            void mouseMove(const juce::MouseEvent& e) override;
            void mouseExit(const juce::MouseEvent& e) override;
            
            void setRecording(Recording* rec);
            void updateData();
            void setParentComponent(ContentComponent* parent);
            
            // Allow ContentComponent to access parseFOOOFResults
            friend class ContentComponent;
            
        private:
            Recording* recording = nullptr;
            ContentComponent* parentComponent = nullptr;
            
            // Positions des électrodes (normalisées 0-1)
            struct ElectrodePosition
            {
                float x, y;
                juce::String name;
                int channelIndex; // Index in recording->channels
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
            
            void calculateElectrodePositions();
            void runFOOOFAnalysis();
            void parseFOOOFResults(const juce::String& jsonOutput, ContentComponent* parent, const std::vector<int>& electrodeToChannelMap);
            void loadFOOOFResultsFromRecording(); // Load FOOOF results from Recording object
        };
        
        TopoplotView topoplotView;
        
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


