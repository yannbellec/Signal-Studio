#pragma once

#include "NaiveBayesQdaClassifier.h"
#include <JuceHeader.h>

/** Heatmap matrice de confusion (sklearn) + métriques TP/FP/FN par classe. */
class NbQdaConfusionMatrixPlotComponent : public juce::Component
{
public:
    NbQdaConfusionMatrixPlotComponent();

    void setConfusionData (const NbQdaConfusionMatrixViz& data);
    bool setFromJson (const juce::String& json);
    void clear();

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    NbQdaConfusionMatrixViz data_;
    juce::Label emptyLabel_;
};
