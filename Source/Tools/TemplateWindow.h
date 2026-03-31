#pragma once

#include <JuceHeader.h>
#include "Recording.h"
#include "SignalProcessorColours.h"
#include "SignalProcessorLayout.h"

//==============================================================================
/*
    Cette classe représente la fenêtre Template pour afficher des cartes topographiques 2D.
*/
class TemplateWindow : public juce::DocumentWindow
{
public:
    TemplateWindow(const juce::String& name, Recording* initialRecording);
    ~TemplateWindow() override;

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

    private:
        Recording* currentRecording = nullptr;
        
        // Composant pour afficher le topoplot
        class TopoplotView : public juce::Component
        {
        public:
            TopoplotView();
            ~TopoplotView() override = default;
            
            void paint(juce::Graphics& g) override;
            void resized() override;
            
            void setRecording(Recording* rec);
            void updateData();
            
        private:
            Recording* recording = nullptr;
            
            // Positions des électrodes (normalisées 0-1)
            struct ElectrodePosition
            {
                float x, y;
                juce::String name;
                juce::String originalName;
                int channelIndex = -1;
                bool hasPosition = false;
            };
            
            std::vector<ElectrodePosition> electrodePositions;
            
            void calculateElectrodePositions();
        };
        
        TopoplotView topoplotView;
    };

    std::function<void()> onClose;
    ContentComponent content;
};




