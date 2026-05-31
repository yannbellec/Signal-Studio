#pragma once

#include "NaiveBayesQdaClassifier.h"
#include <JuceHeader.h>

/** Bar chart ratio signal/bruit par feature (mean_diff² / mean variance) + f_classif sklearn. */
class NbQdaFeatureImportancePlotComponent : public juce::Component
{
public:
    NbQdaFeatureImportancePlotComponent();

    void setFeatureImportanceData (const NbQdaFeatureImportanceViz& data);
    bool setFromJson (const juce::String& json);
    void clear();

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    NbQdaFeatureImportanceViz data_;
    juce::Label emptyLabel_;
};
