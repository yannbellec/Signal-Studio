#pragma once

#include "NaiveBayesQdaClassifier.h"
#include <JuceHeader.h>

/** Courbes ROC OvR + AUC (sklearn roc_curve / roc_auc_score) — rendu natif JUCE. */
class NbQdaRocPlotComponent : public juce::Component
{
public:
    NbQdaRocPlotComponent();

    void setRocData (const NbQdaRocCurveViz& data);
    bool setFromJson (const juce::String& json);
    void clear();

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    NbQdaRocCurveViz data_;
    juce::Label emptyLabel_;
};
