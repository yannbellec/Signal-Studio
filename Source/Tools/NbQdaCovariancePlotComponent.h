#pragma once

#include "NaiveBayesQdaClassifier.h"
#include <JuceHeader.h>

/** Scatter 2D Fisher + ellipses 1σ/2σ (sklearn) + frontières GNB/QDA — rendu natif JUCE. */
class NbQdaCovariancePlotComponent : public juce::Component,
                                     private juce::ToggleButton::Listener
{
public:
    NbQdaCovariancePlotComponent();

    void setScatterData (const NbQdaCovarianceScatterViz& data);
    bool setFromJson (const juce::String& json);
    void clear();

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    void buttonClicked (juce::Button*) override;

    NbQdaCovarianceScatterViz data_;
    bool showBoundaries_ = true;
    bool showEllipses2Sigma_ = true;

    juce::ToggleButton showBoundariesToggle_ { "Boundaries" };
    juce::ToggleButton show2SigmaToggle_ { "2s ellipses" };
    juce::Label emptyLabel_;
};
