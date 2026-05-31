#pragma once

#include "NaiveBayesQdaClassifier.h"
#include <JuceHeader.h>

/** Heatmap log-probabilités sklearn par trial/époque (predict_log_proba). */
class NbQdaLogProbaPlotComponent : public juce::Component
{
public:
    NbQdaLogProbaPlotComponent();

    void setLogProbaData (const NbQdaLogProbaTrialsViz& data);
    bool setFromJson (const juce::String& json);
    void clear();

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    NbQdaLogProbaTrialsViz data_;
    juce::Label emptyLabel_;
};
