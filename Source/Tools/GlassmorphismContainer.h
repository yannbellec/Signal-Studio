/*
  ==============================================================================

    GlassmorphismContainer.h
    Created: 7 Feb 2026 10:00:00pm
    Author:  Votre Nom

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "SignalProcessorColours.h"
#include "SignalProcessorLayout.h" // Inclure pour le système de grille

//==============================================================================
/*
*/
class GlassmorphismContainer  : public juce::Component
{
public:
    GlassmorphismContainer();
    ~GlassmorphismContainer() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GlassmorphismContainer)
};
