#pragma once

#include "NaiveBayesQdaClassifier.h"
#include <JuceHeader.h>
#include <vector>

/** Courbes gaussiennes μ±σ (sklearn + empirique) — rendu natif JUCE, sans WebView. */
class NbQdaGaussianPlotComponent : public juce::Component,
                                  private juce::ComboBox::Listener,
                                  private juce::Button::Listener
{
public:
    NbQdaGaussianPlotComponent();

    void setGaussianData (const std::vector<NbQdaGaussianFeatureViz>& features,
                          const juce::String& modelKey);
    bool setFromJson (const juce::String& json);
    void clear();

    void paint (juce::Graphics& g) override;
    void resized() override;

    static juce::Colour colourForClass (int index);
    static double gaussianPdf (double x, double mean, double stdDev);

private:
    void comboBoxChanged (juce::ComboBox*) override;
    void buttonClicked (juce::Button*) override;
    void refreshFeatureList();

    std::vector<NbQdaGaussianFeatureViz> features_;
    juce::String modelKey_;
    int featureIndex_ = 0;
    bool showEmpirical_ = true;

    juce::ComboBox featureCombo_;
    juce::ToggleButton showEmpiricalToggle_ { "Empirical" };
    juce::Label emptyLabel_;
};
