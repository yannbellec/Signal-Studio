#include "TestWindow.h"
#include "ModernLookAndFeel.h"
#include <map>
#include <limits>
#include <cmath>

//==============================================================================
TestWindow::TestWindow(const juce::String& name, Recording* initialRecording)
    : DocumentWindow(name, juce::Colours::darkgrey, DocumentWindow::allButtons),
      content(name, initialRecording)
{
    setUsingNativeTitleBar(false);
    setAlwaysOnTop(false);
    setWantsKeyboardFocus(false);
    setContentNonOwned(&content, true);
    setResizable(true, true);
    setResizeLimits(400, 300, 2000, 1500);
    
    centreWithSize(800, 600);
    setVisible(true);
    toBack();
    setMinimised(false);
}

TestWindow::~TestWindow()
{
}

void TestWindow::closeButtonPressed()
{
    if (onClose)
        onClose();
}

void TestWindow::minimiseButtonPressed()
{
    setMinimised(true);
}

//==============================================================================
TestWindow::ContentComponent::ContentComponent(const juce::String& name, Recording* initialRecording)
    : currentRecording(initialRecording)
{
    setOpaque(true);
    
    addAndMakeVisible(topoplotView);
    addAndMakeVisible(statusLabel);
    addAndMakeVisible(summaryText);
    addAndMakeVisible(rotaryKnob);
    addAndMakeVisible(rotaryKnobContainer);
    addAndMakeVisible(flStudioKnob);
    addAndMakeVisible(infoButton);
    
    statusLabel.setText("Ready", juce::dontSendNotification);
    statusLabel.setJustificationType(juce::Justification::centred);
    statusLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    
    summaryText.setMultiLine(true);
    summaryText.setReadOnly(true);
    summaryText.setFont(juce::Font(12.0f));
    
    // Setup info button for FOOOF explanation
    infoButton.setButtonText("i");
    infoButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF3A3A3A));
    infoButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xFF888888));
    infoButton.setColour(juce::TextButton::textColourOnId, juce::Colour(0xFFCCCCCC));
    infoButton.setSize(20, 20);
    infoButton.onClick = [this]() {
        showFOOOFInfoDialog();
    };
    infoButton.setTooltip("Click for FOOOF information and credits");
    
    // Setup rotary knob (not connected to any value yet)
    rotaryKnob.setKnobSize(80);
    rotaryKnob.setMetallicColor(juce::Colour(0xFF5A5A5A));
    rotaryKnob.setRange(0.0, 1.0);
    rotaryKnob.setValue(0.5);
    rotaryKnob.setTooltip("3D Rotary Knob (not connected)");
    
    // Setup rotary knob container with arc (not connected to any value yet)
    RotaryKnobWithArc& knobWithArc = rotaryKnobContainer.getKnob();
    knobWithArc.setKnobSize(80);
    knobWithArc.setArcColor(juce::Colour(0xFF4DA3FF)); // Blue accent
    knobWithArc.setArcThickness(4.0f);
    knobWithArc.setRange(0.0, 1.0);
    knobWithArc.setValue(0.3);
    knobWithArc.setTooltip("Rotary Knob with Arc (not connected)");
    rotaryKnobContainer.setLabel("Parameter");
    
    // Setup FL Studio knob
    flStudioKnob.setLabel("FL Knob");
    flStudioKnob.setRange(0.0, 1.0);
    flStudioKnob.setValue(0.5);
    flStudioKnob.setDefaultValue(0.5);
    
    topoplotView.setParentComponent(this);
    
    if (currentRecording)
        setRecording(currentRecording);
    
    startTimer(33); // Update every 33ms (~30 FPS) for smooth pulsing animation
}

TestWindow::ContentComponent::~ContentComponent()
{
    stopTimer();
}

void TestWindow::ContentComponent::paint(juce::Graphics& g)
{
    g.fillAll(SignalProcessorColours::background());
}

void TestWindow::ContentComponent::resized()
{
    auto bounds = getLocalBounds();
    int summaryHeight = bounds.getHeight() / 3;
    int topoplotHeight = bounds.getHeight() - summaryHeight - 30;
    
    topoplotView.setBounds(0, 0, bounds.getWidth(), topoplotHeight);
    
    // Position rotary knobs in top-right corner (side by side)
    int knobSize = 80;
    int containerWidth = 80;
    int containerHeight = 100;
    int knobSpacing = 10;
    rotaryKnob.setBounds(bounds.getWidth() - knobSize - knobSpacing, knobSpacing, knobSize, knobSize);
    rotaryKnobContainer.setBounds(bounds.getWidth() - containerWidth - knobSpacing, knobSpacing, containerWidth, containerHeight);
    
    // Position FL Studio knob next to the other knobs
    int flKnobWidth = 80;
    int flKnobHeight = 100; // 80px knob + 20px label
    flStudioKnob.setBounds(bounds.getWidth() - flKnobWidth - containerWidth - knobSpacing * 2, 
                          knobSpacing, flKnobWidth, flKnobHeight);
    
    summaryText.setBounds(5, topoplotHeight + 5, bounds.getWidth() - 10, summaryHeight - 25);
    
    // Position info button in top-left corner of summary area
    int infoButtonSize = 20;
    infoButton.setBounds(5, topoplotHeight + 5, infoButtonSize, infoButtonSize);
    
    statusLabel.setBounds(5, bounds.getHeight() - 20, bounds.getWidth() - 10, 15);
}

void TestWindow::ContentComponent::timerCallback()
{
    if (currentRecording)
    {
        topoplotView.updateData();
        repaint();
    }
}

void TestWindow::ContentComponent::setRecording(Recording* newRecording)
{
    currentRecording = newRecording;
    topoplotView.setRecording(newRecording);
}

void TestWindow::ContentComponent::updateQualitySummary(const juce::String& summary)
{
    summaryText.setText(summary, juce::dontSendNotification);
}

void TestWindow::ContentComponent::updateStatus(const juce::String& status)
{
    statusLabel.setText(status, juce::dontSendNotification);
}

void TestWindow::ContentComponent::showFOOOFInfoDialog()
{
    juce::String infoText = 
        "FOOOF (Fitting Oscillations & One Over F)\n\n"
        "FOOOF is a method for parameterizing neural power spectra into periodic and aperiodic components. "
        "The aperiodic component (1/f slope) is used here as a proxy for signal quality and electrode impedance.\n\n"
        "The exponent value indicates the decay rate of the background noise:\n"
        "- Good channels: exponent between 0.7 and 2.5\n"
        "- Bad channels: exponent < 0.5 or > 3.0\n\n"
        "Credits:\n"
        "Developed by Dr. Bradley Voytek and colleagues\n"
        "Donoghue T, Haller M, Peterson EJ, et al. (2020). "
        "Parameterizing neural power spectra into periodic and aperiodic components. "
        "Nature Neuroscience, 23, 1655-1665.\n\n"
        "GitHub: https://github.com/fooof-tools/fooof\n"
        "Documentation: https://fooof-tools.github.io/fooof/";
    
    juce::AlertWindow::showMessageBoxAsync(
        juce::AlertWindow::InfoIcon,
        "About FOOOF",
        infoText);
}

void TestWindow::ContentComponent::updateFromFOOOFResults(const juce::String& jsonOutput, const std::vector<int>& electrodeToChannelMap)
{
    topoplotView.parseFOOOFResults(jsonOutput, this, electrodeToChannelMap);
}

void TestWindow::ContentComponent::updateProgress(float progress)
{
    analysisProgress = juce::jlimit(0.0f, 1.0f, progress);
    analysisInProgress = (progress > 0.0f && progress < 1.0f);
    repaint();
}

//==============================================================================
TestWindow::ContentComponent::TopoplotView::TopoplotView()
    : shouldContinueAnalysis(std::make_shared<std::atomic<bool>>(true))
{
    setOpaque(false);
}

TestWindow::ContentComponent::TopoplotView::~TopoplotView()
{
    if (shouldContinueAnalysis)
        shouldContinueAnalysis->store(false);
    
    int timeout = 0;
    while (qualityAnalysisInProgress.load() && timeout < 100)
    {
        juce::Thread::sleep(10);
        timeout++;
    }
}

void TestWindow::ContentComponent::TopoplotView::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    
    if (recording == nullptr || recording->channels.empty())
    {
        g.setColour(juce::Colours::white.withAlpha(0.5f));
        g.drawText("No data available", bounds, juce::Justification::centred);
        return;
    }
    
    if (electrodePositions.empty())
    {
        calculateElectrodePositions();
    }
    
    if (electrodePositions.empty())
    {
        g.setColour(juce::Colours::white.withAlpha(0.5f));
        g.drawText("Could not calculate electrode positions", bounds, juce::Justification::centred);
        return;
    }
    
    // Dessiner le fond (cercle représentant la tête)
    float centerX = bounds.getCentreX();
    float centerY = bounds.getCentreY();
    float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.4f;
    
    // Cercle de la tête (fond)
    g.setColour(SignalProcessorColours::panels().darker(0.2f));
    g.fillEllipse(centerX - radius, centerY - radius, radius * 2, radius * 2);
    
    // Dessiner le contour de la tête avec nez et oreilles (comme MNE)
    g.setColour(juce::Colours::white.withAlpha(0.8f));
    g.drawEllipse(centerX - radius, centerY - radius, radius * 2, radius * 2, 2.0f);
    
    // Dessiner le nez (petit triangle en haut, comme dans MNE)
    juce::Path nose;
    float noseX = centerX;
    float noseY = centerY - radius;
    float noseSize = radius * 0.12f;
    nose.startNewSubPath(noseX, noseY);
    nose.lineTo(noseX - noseSize * 0.5f, noseY - noseSize);
    nose.lineTo(noseX + noseSize * 0.5f, noseY - noseSize);
    nose.closeSubPath();
    g.setColour(juce::Colours::white.withAlpha(0.8f));
    g.strokePath(nose, juce::PathStrokeType(2.0f));
    
    // Dessiner les oreilles (cercles sur les côtés, comme dans MNE)
    float earRadius = radius * 0.18f;
    float earY = centerY;
    
    // Oreille gauche
    g.setColour(juce::Colours::white.withAlpha(0.8f));
    g.drawEllipse(centerX - radius - earRadius * 0.5f, earY - earRadius, earRadius * 2, earRadius * 2, 2.0f);
    
    // Oreille droite
    g.drawEllipse(centerX + radius - earRadius * 1.5f, earY - earRadius, earRadius * 2, earRadius * 2, 2.0f);
    
    // Get quality data if available
    std::vector<QualityData> localQualityData;
    bool localQualityDataAvailable = false;
    {
        juce::ScopedLock lock(dataLock);
        localQualityDataAvailable = qualityDataAvailable;
        if (localQualityDataAvailable)
            localQualityData = qualityData;
    }
    
    // Get current time for pulsing effect (for bad channels)
    auto currentTime = juce::Time::getMillisecondCounterHiRes() / 1000.0;
    float pulsePhase = std::sin(currentTime * 2.0 * juce::MathConstants<float>::pi * 1.5f) * 0.5f + 0.5f; // 1.5 Hz pulse
    
    // Dessiner les électrodes comme des cercles avec gradient radial glow
    for (size_t i = 0; i < electrodePositions.size(); ++i)
    {
        float x = centerX + (electrodePositions[i].x - 0.5f) * radius * 2;
        float y = centerY + (electrodePositions[i].y - 0.5f) * radius * 2;
        
        float electrodeRadius = 6.0f;
        float glowRadius = 12.0f;
        
        // Determine colors based on quality
        juce::Colour centerColor = juce::Colours::white;
        juce::Colour glowColor = juce::Colours::white.withAlpha(0.0f);
        
        if (localQualityDataAvailable && i < localQualityData.size())
        {
            if (localQualityData[i].isGood)
            {
                // Green stable glow for good channels
                centerColor = juce::Colour(0xFF4CAF50); // Material Green
                glowColor = juce::Colour(0xFF4CAF50).withAlpha(0.6f);
            }
            else
            {
                // Red pulsating glow for bad channels
                float pulseAlpha = 0.4f + pulsePhase * 0.4f; // Pulse between 0.4 and 0.8
                centerColor = juce::Colour(0xFFF44336); // Material Red
                glowColor = juce::Colour(0xFFF44336).withAlpha(pulseAlpha);
            }
        }
        
        // Draw glow effect (outer gradient) - radial from center to edge
        juce::ColourGradient glowGradient(glowColor, x, y,
                                         glowColor.withAlpha(0.0f), x + glowRadius, y, true);
        g.setGradientFill(glowGradient);
        g.fillEllipse(x - glowRadius, y - glowRadius, glowRadius * 2, glowRadius * 2);
        
        // Draw main electrode circle
        g.setColour(centerColor);
        g.fillEllipse(x - electrodeRadius, y - electrodeRadius, electrodeRadius * 2, electrodeRadius * 2);
        
        // Draw border for contrast
        g.setColour(juce::Colours::black.withAlpha(0.7f));
        g.drawEllipse(x - electrodeRadius, y - electrodeRadius, electrodeRadius * 2, electrodeRadius * 2, 1.5f);
        
        // Nom de l'électrode (show_names=True comme dans MNE)
        g.setFont(9.0f);
        auto textBounds = juce::Rectangle<int>((int)(x - 20), (int)(y + 10), 40, 12);
        g.setColour(juce::Colours::black.withAlpha(0.6f));
        g.fillRoundedRectangle(textBounds.toFloat(), 2.0f);
        g.setColour(juce::Colours::white);
        g.drawText(electrodePositions[i].name, textBounds, juce::Justification::centred, false);
    }
}

void TestWindow::ContentComponent::TopoplotView::resized()
{
    // Pas besoin de repositionner quoi que ce soit, tout est dessiné dans paint()
}

void TestWindow::ContentComponent::TopoplotView::mouseMove(const juce::MouseEvent& e)
{
    auto bounds = getLocalBounds().toFloat();
    float centerX = bounds.getCentreX();
    float centerY = bounds.getCentreY();
    float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.4f;
    
    float mouseX = (float)e.x;
    float mouseY = (float)e.y;
    
    // Check if mouse is over any electrode
    int closestElectrode = -1;
    float minDistance = 20.0f; // Maximum distance to consider hover (in pixels)
    
    juce::ScopedLock lock(dataLock);
    
    for (size_t i = 0; i < electrodePositions.size(); ++i)
    {
        float x = centerX + (electrodePositions[i].x - 0.5f) * radius * 2;
        float y = centerY + (electrodePositions[i].y - 0.5f) * radius * 2;
        
        float distance = std::sqrt((mouseX - x) * (mouseX - x) + (mouseY - y) * (mouseY - y));
        
        if (distance < minDistance)
        {
            minDistance = distance;
            closestElectrode = (int)i;
        }
    }
    
    if (closestElectrode != hoveredElectrodeIndex)
    {
        hoveredElectrodeIndex = closestElectrode;
        
        if (hoveredElectrodeIndex >= 0 && hoveredElectrodeIndex < (int)electrodePositions.size())
        {
            // Build tooltip text
            const auto& electrode = electrodePositions[hoveredElectrodeIndex];
            tooltipText = electrode.name;
            
            // Add FOOOF data if available
            if (qualityDataAvailable && hoveredElectrodeIndex < (int)qualityData.size())
            {
                const auto& qd = qualityData[hoveredElectrodeIndex];
                tooltipText += "\nExponent: " + juce::String(qd.exponent, 3);
                
                // Add R² if available
                if (recording && recording->fooofResults.available)
                {
                    int channelIndex = electrode.channelIndex;
                    const auto& rSquared = recording->fooofResults.rSquared;
                    if (channelIndex >= 0 && channelIndex < (int)rSquared.size() && rSquared[channelIndex] >= 0.0f)
                    {
                        tooltipText += "\nR²: " + juce::String(rSquared[channelIndex], 3);
                        
                        // Add quality indicator
                        if (rSquared[channelIndex] > 0.95f)
                            tooltipText += " (Excellent)";
                        else if (rSquared[channelIndex] > 0.90f)
                            tooltipText += " (Good)";
                        else
                            tooltipText += " (Poor)";
                    }
                }
                
                // Add quality status
                tooltipText += "\nStatus: " + juce::String(qd.isGood ? "GOOD" : "BAD");
            }
            
            // Set tooltip position (slightly offset from electrode)
            float x = centerX + (electrode.x - 0.5f) * radius * 2;
            float y = centerY + (electrode.y - 0.5f) * radius * 2;
            tooltipPosition = juce::Point<float>(x + 15, y - 15);
        }
        else
        {
            tooltipText = "";
        }
        
        repaint();
    }
}

void TestWindow::ContentComponent::TopoplotView::mouseExit(const juce::MouseEvent&)
{
    hoveredElectrodeIndex = -1;
    tooltipText = "";
    repaint();
}

void TestWindow::ContentComponent::TopoplotView::setRecording(Recording* rec)
{
    recording = rec;
    electrodePositions.clear();
    
    {
        juce::ScopedLock lock(dataLock);
        qualityData.clear();
        qualityDataAvailable = false;
        qualityAnalysisInProgress.store(false);
    }
    
    if (recording)
    {
        calculateElectrodePositions();
        
        // Always try to load FOOOF results (will show message if not available)
        loadFOOOFResultsFromRecording();
    }
    
    repaint();
}

void TestWindow::ContentComponent::TopoplotView::updateData()
{
    if (recording)
    {
        repaint();
    }
}

void TestWindow::ContentComponent::TopoplotView::setParentComponent(ContentComponent* parent)
{
    parentComponent = parent;
}

void TestWindow::ContentComponent::TopoplotView::calculateElectrodePositions()
{
    electrodePositions.clear();
    
    if (recording == nullptr)
        return;
    
    // Mapping standard 10-05 pour les positions des électrodes
    // Positions exactes de MNE standard_1005 montage (projection azimuthale équidistante)
    // Y inversé: MNE a 0=nez (haut), 1=nuque (bas) -> nous avons 0=bas, 1=haut (nez)
    std::map<juce::String, std::pair<float, float>> standardPositions = {
        // Frontaux (Frontopolar)
        {"FP1", {0.3680f, 0.1237f}}, {"FPZ", {0.5005f, 0.1001f}}, {"FP2", {0.6324f, 0.1238f}},
        {"Fp1", {0.3680f, 0.1237f}}, {"Fpz", {0.5005f, 0.1001f}}, {"Fp2", {0.6324f, 0.1238f}},
        
        // Anterior Frontal
        {"AF7", {0.2520f, 0.1899f}}, {"AF3", {0.3478f, 0.1529f}}, {"AFZ", {0.5009f, 0.1684f}}, {"AF4", {0.6578f, 0.1565f}}, {"AF8", {0.7481f, 0.1899f}},
        {"Af7", {0.2520f, 0.1899f}}, {"Af3", {0.3478f, 0.1529f}}, {"Afz", {0.5009f, 0.1684f}}, {"Af4", {0.6578f, 0.1565f}}, {"Af8", {0.7481f, 0.1899f}},
        
        // Frontal - Système 10-20 standard
        {"F9", {0.2068f, 0.3258f}}, {"F7", {0.1609f, 0.2950f}}, {"F5", {0.1868f, 0.2666f}}, {"F3", {0.2938f, 0.2820f}}, {"F1", {0.3992f, 0.2914f}}, 
        {"FZ", {0.5011f, 0.2932f}}, {"F2", {0.6080f, 0.2891f}}, {"F4", {0.7122f, 0.2777f}}, {"F6", {0.8185f, 0.2663f}}, {"F8", {0.8384f, 0.2942f}}, {"F10", {0.7957f, 0.3275f}},
        {"Fz", {0.5011f, 0.2932f}},
        
        // Frontotemporal / Frontocentral
        {"FT9", {0.1607f, 0.4412f}}, {"FT7", {0.1096f, 0.4317f}}, {"FC5", {0.1458f, 0.4145f}}, {"FC3", {0.2699f, 0.4131f}}, {"FC1", {0.3880f, 0.4145f}}, 
        {"FCZ", {0.5012f, 0.4142f}}, {"FC2", {0.6155f, 0.4122f}}, {"FC4", {0.7343f, 0.4108f}}, {"FC6", {0.8560f, 0.4108f}}, {"FT8", {0.8895f, 0.4266f}}, {"FT10", {0.8393f, 0.4421f}},
        {"Fcz", {0.5012f, 0.4142f}},
        
        // Temporal / Central - Système 10-20 standard
        {"T9", {0.1557f, 0.5634f}}, {"T7", {0.1094f, 0.5743f}}, {"C5", {0.1535f, 0.5594f}}, {"C3", {0.2741f, 0.5402f}}, {"C1", {0.3907f, 0.5302f}}, 
        {"CZ", {0.5011f, 0.5261f}}, {"C2", {0.6150f, 0.5294f}}, {"C4", {0.7316f, 0.5376f}}, {"C6", {0.8505f, 0.5537f}}, {"T8", {0.8916f, 0.5691f}}, {"T10", {0.8436f, 0.5657f}},
        {"Cz", {0.5011f, 0.5261f}},
        
        // Temporoparietal / Centroparietal
        {"TP9", {0.1818f, 0.6729f}}, {"TP7", {0.1493f, 0.6902f}}, {"CP5", {0.1916f, 0.6803f}}, {"CP3", {0.2978f, 0.6496f}}, {"CP1", {0.4011f, 0.6317f}}, 
        {"CPZ", {0.5010f, 0.6272f}}, {"CP2", {0.6068f, 0.6310f}}, {"CP4", {0.7094f, 0.6466f}}, {"CP6", {0.8144f, 0.6739f}}, {"TP8", {0.8521f, 0.6875f}}, {"TP10", {0.8181f, 0.6736f}},
        {"Cpz", {0.5010f, 0.6272f}},
        
        // Parietal - Système 10-20 standard
        {"P9", {0.2383f, 0.7644f}}, {"P7", {0.2192f, 0.7847f}}, {"P5", {0.2539f, 0.7791f}}, {"P3", {0.3339f, 0.7468f}}, {"P1", {0.4187f, 0.7288f}}, 
        {"PZ", {0.5009f, 0.7224f}}, {"P2", {0.5893f, 0.7252f}}, {"P4", {0.6722f, 0.7430f}}, {"P6", {0.7486f, 0.7779f}}, {"P8", {0.7827f, 0.7828f}}, {"P10", {0.7624f, 0.7641f}},
        {"Pz", {0.5009f, 0.7224f}},
        
        // Parieto-occipital - Positions exactes de MNE
        {"PO7", {0.2829f, 0.8860f}}, {"PO3", {0.3793f, 0.8333f}}, {"POZ", {0.5007f, 0.8183f}}, {"PO4", {0.6221f, 0.8348f}}, {"PO8", {0.7195f, 0.8849f}},
        {"Poz", {0.5007f, 0.8183f}},
        // PO9 et PO10 ne sont pas dans standard_1005, positions approximatives basées sur PO7/PO8
        {"PO9", {0.2600f, 0.8900f}}, {"PO10", {0.7400f, 0.8900f}},
        
        // Occipital - Positions exactes de MNE
        {"O1", {0.3916f, 0.9143f}}, {"OZ", {0.5004f, 0.9136f}}, {"O2", {0.6101f, 0.9139f}},
        {"Oz", {0.5004f, 0.9136f}},
        {"OI1", {0.4400f, 0.8800f}}, {"OI2", {0.5600f, 0.8800f}}, {"IZ", {0.5000f, 0.9000f}},
        {"Iz", {0.5000f, 0.9000f}},
        {"I1", {0.4400f, 0.8800f}}, {"I2", {0.5600f, 0.8800f}}
    };
    
    for (size_t i = 0; i < recording->channels.size(); ++i)
    {
        const auto& channel = recording->channels[i];
        juce::String channelName = channel.name.toUpperCase().trim();
        
        // Filtrer les canaux AUX (auxiliaires) - ne pas les afficher
        if (channelName.startsWith("AUX") || channelName.contains("AUX") || 
            channelName.startsWith("EOG") || channelName.startsWith("EMG") ||
            channelName.startsWith("ECG") || channelName.startsWith("REF"))
        {
            continue; // Ignorer les canaux auxiliaires
        }
        
        // Chercher dans les positions standard
        auto it = standardPositions.find(channelName);
        if (it != standardPositions.end())
        {
            ElectrodePosition pos;
            pos.x = it->second.first;
            pos.y = it->second.second;
            pos.name = channel.name;
            pos.channelIndex = (int)i;
            electrodePositions.push_back(pos);
        }
        else
        {
            // Fallback: Si le canal n'est pas trouvé dans le mapping standard,
            // utiliser une position générique basée sur l'index pour permettre l'affichage
            // Cela permet d'afficher les canaux même s'ils n'ont pas de noms standards
            ElectrodePosition pos;
            // Distribuer les canaux non reconnus en cercle autour du centre
            float angle = (float)i / (float)recording->channels.size() * juce::MathConstants<float>::twoPi;
            float radius = 0.3f + (float)(i % 3) * 0.1f; // Légère variation de rayon pour éviter les chevauchements
            pos.x = 0.5f + std::cos(angle) * radius;
            pos.y = 0.5f + std::sin(angle) * radius;
            pos.name = channel.name;
            pos.channelIndex = (int)i;
            electrodePositions.push_back(pos);
        }
    }
}

void TestWindow::ContentComponent::TopoplotView::runFOOOFAnalysis()
{
    // Not used - FOOOF is calculated in xdf_loader.py
}

void TestWindow::ContentComponent::TopoplotView::parseFOOOFResults(const juce::String& jsonOutput, ContentComponent* parent, const std::vector<int>& electrodeToChannelMap)
{
    // Not used - FOOOF results are loaded from Recording object
}

void TestWindow::ContentComponent::TopoplotView::loadFOOOFResultsFromRecording()
{
    juce::ScopedLock lock(dataLock);
    
    if (recording == nullptr)
    {
        qualityData.clear();
        qualityDataAvailable = false;
        if (parentComponent != nullptr)
        {
            parentComponent->updateQualitySummary("No recording loaded.");
            parentComponent->updateStatus("No data");
        }
        return;
    }
    
    if (!recording->fooofResults.available)
    {
        qualityData.clear();
        qualityDataAvailable = false;
        if (parentComponent != nullptr)
        {
            juce::String summary = "FOOOF Signal Quality Analysis:\n\n";
            summary += "FOOOF analysis is not available.\n\n";
            summary += "Possible reasons:\n";
            summary += "1. specparam/fooof library is not installed in Python\n";
            summary += "2. FOOOF analysis failed during file loading\n";
            summary += "3. No FOOOF results in the loaded file\n\n";
            summary += "To enable FOOOF analysis:\n";
            summary += "Install specparam: pip install specparam\n\n";
            summary += "Electrode positions are displayed, but quality colors are not available.";
            parentComponent->updateQualitySummary(summary);
            parentComponent->updateStatus("FOOOF not available");
        }
        return;
    }
    
    // Map FOOOF results to electrode positions
    qualityData.clear();
    qualityData.resize(electrodePositions.size());
    
    const auto& exponents = recording->fooofResults.exponents;
    const auto& qualityFlags = recording->fooofResults.qualityFlags;
    
    for (size_t i = 0; i < electrodePositions.size(); ++i)
    {
        int channelIndex = electrodePositions[i].channelIndex;
        if (channelIndex >= 0 && channelIndex < (int)exponents.size() && channelIndex < (int)qualityFlags.size())
        {
            QualityData qd;
            qd.exponent = exponents[channelIndex];
            qd.isGood = qualityFlags[channelIndex];
            qualityData[i] = qd;
        }
        else
        {
            QualityData qd;
            qd.exponent = 1.0f;
            qd.isGood = false;
            qualityData[i] = qd;
        }
    }
    
    qualityDataAvailable = true;
    
    // Update summary if parent component exists
    if (parentComponent != nullptr)
    {
        std::vector<ElectrodePosition> localElectrodePositions;
        std::vector<QualityData> localQualityData;
        {
            localElectrodePositions = electrodePositions;
            localQualityData = qualityData;
        }
        
        int goodCount = 0;
        int totalCount = 0;
        juce::String summary = "FOOOF Signal Quality Analysis Results:\n\n";
        
        for (size_t i = 0; i < localElectrodePositions.size() && i < localQualityData.size(); ++i)
        {
            if (localQualityData[i].isGood)
                goodCount++;
            totalCount++;
        }
        
        summary += "Good Channels: " + juce::String(goodCount) + " / " + juce::String(totalCount) + "\n";
        summary += "Bad Channels: " + juce::String(totalCount - goodCount) + " / " + juce::String(totalCount) + "\n\n";
        summary += "Quality Criteria: Exponent between 0.7 and 2.5 = Good\n";
        summary += "Fit Quality: R² > 0.95 = Excellent, R² > 0.90 = Good, R² < 0.90 = Poor\n\n";
        summary += "Channel Details:\n";
        
        const auto& rSquared = recording->fooofResults.rSquared;
        bool hasRSquared = (rSquared.size() > 0);
        
        for (size_t i = 0; i < localElectrodePositions.size() && i < localQualityData.size(); ++i)
        {
            juce::String status = localQualityData[i].isGood ? "GOOD" : "BAD";
            summary += localElectrodePositions[i].name + ": " + status + 
                      " (exponent: " + juce::String(localQualityData[i].exponent, 3) + ")";
            
            // Add R² if available - use channelIndex to access rSquared array
            int channelIndex = localElectrodePositions[i].channelIndex;
            if (hasRSquared && channelIndex >= 0 && channelIndex < (int)rSquared.size() && rSquared[channelIndex] >= 0.0f)
            {
                juce::String r2Quality = "";
                if (rSquared[channelIndex] > 0.95f)
                    r2Quality = " [R²: " + juce::String(rSquared[channelIndex], 3) + " - Excellent]";
                else if (rSquared[channelIndex] > 0.90f)
                    r2Quality = " [R²: " + juce::String(rSquared[channelIndex], 3) + " - Good]";
                else
                    r2Quality = " [R²: " + juce::String(rSquared[channelIndex], 3) + " - Poor]";
                summary += r2Quality;
            }
            summary += "\n";
        }
        
        parentComponent->updateQualitySummary(summary);
        parentComponent->updateStatus("Completed");
    }
    
    repaint();
}
