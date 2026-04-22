#pragma once
#include <JuceHeader.h>
#include "Recording.h"

class SignalVisualizerTab : public juce::Component, public juce::Timer, public juce::ScrollBar::Listener
{

public:
    SignalVisualizerTab(Recording* initialRecording = nullptr);
    ~SignalVisualizerTab() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void timerCallback() override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;

    void setRecording(Recording* newRecording);
    void scrollBarMoved (juce::ScrollBar* scrollBarThatHasMoved, double newRangeStart) override; // Declared here

    // Internal data for visualization (copied from Recording)
    std::vector<Recording::Channel> channels;
    std::vector<Recording::Marker> markers;
    double totalDuration = 0.0;
    int totalSamples = 0;
    double sampleRate = 250.0; // Default sample rate
    // Listener id for recording electrode quality changes
    int qualityListenerId_ = -1;
private:
    Recording* currentRecording;
    void loadDataFromRecording(); // New method to load data from currentRecording
    int getChannelIndexAtPosition(int x, int y); // Trouve l'index du canal à la position donnée
    juce::Rectangle<int> getChannelNameBounds(int channelIndex); // Retourne les bounds du nom du canal
    void startRenamingChannel(int channelIndex); // Démarre le renommage d'un canal

    // Add visualization specific members here
    juce::ScrollBar scrollBar {true}; // Horizontal scroll bar
    juce::ScrollBar vScrollBar {false}; // Vertical scroll bar
    double visibleStartTime = 0.0;
    int vScrollOffset = 0;
    float timeScale = 200.0f; // Pixels per second
    float verticalZoom = 1.0f;
    float amplitudeMultiplier = 1.0f;
    bool useAntiAliasing = true;
    bool showStats = false;
    
    // Pour le renommage des canaux
    int editingChannelIndex = -1; // Index du canal en cours d'édition (-1 si aucun)
    std::unique_ptr<juce::TextEditor> channelNameEditor; // Éditeur de texte pour renommer

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SignalVisualizerTab)
};
