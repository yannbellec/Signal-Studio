/*
  ==============================================================================

    InnerShadowContainer.h
    Created: 7 Feb 2026 10:00:00pm
    Author:  Votre Nom

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "SignalProcessorColours.h"

//==============================================================================
/*
*/
class InnerShadowContainer  : public juce::Component
{
public:
    InnerShadowContainer();
    ~InnerShadowContainer() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InnerShadowContainer)
};






