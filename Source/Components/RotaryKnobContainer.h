#pragma once

#include <JuceHeader.h>
#include "RotaryKnobWithArc.h"

//==============================================================================
/**
    A container component that wraps a rotary knob with a label below it.
    Provides a panel background with rounded corners and proper spacing.
*/
class RotaryKnobContainer : public juce::Component
{
public:
    RotaryKnobContainer();
    ~RotaryKnobContainer() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;
    
    // Access to the knob
    RotaryKnobWithArc& getKnob() { return knob; }
    
    // Label management
    void setLabel(const juce::String& labelText);
    juce::String getLabel() const { return labelText; }

private:
    RotaryKnobWithArc knob;
    juce::String labelText;
    
    // Container properties
    static constexpr int containerWidth = 80;
    static constexpr int containerHeight = 100;
    static constexpr int knobSize = 80;
    static constexpr float borderRadius = 4.0f;
    juce::Colour panelColor = juce::Colour(0xFF2D2F33); // #2d2f33
    juce::Colour labelColor = juce::Colour(0xFF888888); // #888
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RotaryKnobContainer)
};

