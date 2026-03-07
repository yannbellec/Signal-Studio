#pragma once
#include <JuceHeader.h>
#include "Recording.h"
#include "CircularGauge.h"

class SensorHealthCheckTab : public juce::Component,
                      public juce::Timer
{

public:
    SensorHealthCheckTab(Recording* initialRecording = nullptr);
    ~SensorHealthCheckTab() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void timerCallback() override; // Peut être utilisé pour animer le message ou d'autres éléments

    void setRecording(Recording* newRecording);

private:
    Recording* currentRecording; // Pointeur non-owning vers l'enregistrement EEG
    CircularGauge circularGauge;

    void updateStatusMessage(); // Met à jour le texte du label

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SensorHealthCheckTab)
};

