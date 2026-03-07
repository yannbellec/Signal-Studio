#pragma once
#include <JuceHeader.h>
#include "Recording.h" // Inclure pour le struct Recording

class DebugHealthCheckTab : public juce::Component,
                            public juce::Timer
{
public:
    DebugHealthCheckTab(Recording* initialRecording = nullptr);
    ~DebugHealthCheckTab() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void timerCallback() override;

    void setRecording(Recording* newRecording);

private:
    Recording* currentRecording; // Pointeur non-owning vers l'enregistrement EEG

    juce::Label globalScoreLabel;
    juce::Label impedanceLabel;
    juce::Label noiseLabel;
    juce::Label artifactsLabel;

    void updateDisplayedScores();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DebugHealthCheckTab)
};






