#pragma once
#include <JuceHeader.h>
#include "SignalProcessorColours.h"
#include "SignalProcessorLayout.h"

/**
 * @brief Composant affichant un SVG haute qualité avec des propriétés spécifiques.
 */
class SvgStyledComponent : public juce::Component
{
public:
    SvgStyledComponent();
    ~SvgStyledComponent() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SvgStyledComponent)
};







