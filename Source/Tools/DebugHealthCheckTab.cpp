#include "DebugHealthCheckTab.h"
#include "SensorHealthCheckColours.h" // Pour les couleurs de texte

DebugHealthCheckTab::DebugHealthCheckTab(Recording* initialRecording)
    : currentRecording(initialRecording)
{
    addAndMakeVisible(globalScoreLabel);
    addAndMakeVisible(impedanceLabel);
    addAndMakeVisible(noiseLabel);
    addAndMakeVisible(artifactsLabel);

    globalScoreLabel.setJustificationType(juce::Justification::centredLeft);
    impedanceLabel.setJustificationType(juce::Justification::centredLeft);
    noiseLabel.setJustificationType(juce::Justification::centredLeft);
    artifactsLabel.setJustificationType(juce::Justification::centredLeft);

    globalScoreLabel.setColour(juce::Label::textColourId, SensorHealthCheckColours::greyText);
    impedanceLabel.setColour(juce::Label::textColourId, SensorHealthCheckColours::greyText);
    noiseLabel.setColour(juce::Label::textColourId, SensorHealthCheckColours::greyText);
    artifactsLabel.setColour(juce::Label::textColourId, SensorHealthCheckColours::greyText);

    juce::Font labelFont("Segoe UI Variable", 16.0f, juce::Font::plain);
    globalScoreLabel.setFont(labelFont);
    impedanceLabel.setFont(labelFont);
    noiseLabel.setFont(labelFont);
    artifactsLabel.setFont(labelFont);

    startTimerHz(10); // Rafraîchir les scores affichés régulièrement

    updateDisplayedScores();
}

DebugHealthCheckTab::~DebugHealthCheckTab()
{
    stopTimer();
}

void DebugHealthCheckTab::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::transparentBlack); // Fond transparent pour ne pas masquer les éléments sous-jacents
    g.setColour(SensorHealthCheckColours::panelBackground.withAlpha(0.6f));
    g.fillRect(getLocalBounds().reduced(5)); // Petite bordure
}

void DebugHealthCheckTab::resized()
{
    juce::Rectangle<int> area = getLocalBounds().reduced(20); // Marge intérieure

    int labelHeight = 25; // Hauteur pour chaque label
    int y = area.getY();

    globalScoreLabel.setBounds(area.getX(), y, area.getWidth(), labelHeight);
    y += labelHeight + 5; // Espacement

    impedanceLabel.setBounds(area.getX(), y, area.getWidth(), labelHeight);
    y += labelHeight + 5;

    noiseLabel.setBounds(area.getX(), y, area.getWidth(), labelHeight);
    y += labelHeight + 5;

    artifactsLabel.setBounds(area.getX(), y, area.getWidth(), labelHeight);
}

void DebugHealthCheckTab::timerCallback()
{
    updateDisplayedScores();
}

void DebugHealthCheckTab::setRecording(Recording* newRecording)
{
    currentRecording = newRecording;
    updateDisplayedScores();
}

void DebugHealthCheckTab::updateDisplayedScores()
{
    if (currentRecording && !currentRecording->channels.empty())
    {
        globalScoreLabel.setText("Global Score: " + juce::String(juce::roundToInt(currentRecording->globalHealthScore * 100.0f)) + "%", juce::dontSendNotification);
        impedanceLabel.setText("Impedance: " + juce::String(juce::roundToInt(currentRecording->impedancePercentage * 100.0f)) + "%", juce::dontSendNotification);
        noiseLabel.setText("Noise: " + juce::String(juce::roundToInt(currentRecording->noisePercentage * 100.0f)) + "%", juce::dontSendNotification);
        artifactsLabel.setText("Artifacts: " + juce::String(juce::roundToInt(currentRecording->artifactsPercentage * 100.0f)) + "%", juce::dontSendNotification);
    }
    else
    {
        globalScoreLabel.setText("Global Score: N/A", juce::dontSendNotification);
        impedanceLabel.setText("Impedance: N/A", juce::dontSendNotification);
        noiseLabel.setText("Noise: N/A", juce::dontSendNotification);
        artifactsLabel.setText("Artifacts: N/A", juce::dontSendNotification);
    }
}






