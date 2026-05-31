#pragma once

#include "NaiveBayesQdaClassifier.h"
#include <JuceHeader.h>

/** Reliability diagram (calibration_curve sklearn) + aperçu CalibratedClassifierCV. */
class NbQdaCalibrationPlotComponent : public juce::Component
{
public:
    NbQdaCalibrationPlotComponent();

    void setCalibrationData (const NbQdaCalibrationViz& data);
    bool setFromJson (const juce::String& json);
    void clear();

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    NbQdaCalibrationViz data_;
    juce::Label emptyLabel_;
};
