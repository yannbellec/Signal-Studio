#pragma once

#include <JuceHeader.h>
#include <memory>
#include "Recording.h"
#include "SignalProcessorColours.h"
#include "SignalProcessorLayout.h"

//==============================================================================
/*
    Fenêtre « template » : carte topo pour TEMPLATE ; pour EEGNET interface Web « Micro Drive » (Resources/EEGNet). KNOB → KnobWindow.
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
        juce::String windowTitle_;

        std::unique_ptr<juce::WebBrowserComponent> eegnetBrowser_;

        bool shouldShowTopoplot() const noexcept
        {
            return ! windowTitle_.equalsIgnoreCase("EEGNET");
        }

        // Composant pour afficher le topoplot (désactivé pour KNOB / EEGNET)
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




