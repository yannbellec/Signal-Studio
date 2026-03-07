/*
  ==============================================================================

    VerticalLevelMeter.h
    Created: 7 Feb 2026 10:00:00pm
    Author:  Votre Nom

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "SignalProcessorColours.h"
#include "SignalProcessorLayout.h"

//==============================================================================
/*
*/
class VerticalLevelMeter  : public juce::Component
{
public:
    VerticalLevelMeter();
    ~VerticalLevelMeter() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    void setLevel(float newLevel);

private:
    float currentLevel = 0.0f;
    float maximumLevel = 1.0f; // Valeur par défaut

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VerticalLevelMeter)
};
