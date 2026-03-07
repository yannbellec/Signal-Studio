#include "TemplateWindow.h"
#include "ModernLookAndFeel.h"
#include <map>
#include <limits>
#include <cmath>

//==============================================================================
TemplateWindow::TemplateWindow(const juce::String& name, Recording* initialRecording)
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

TemplateWindow::~TemplateWindow()
{
}

void TemplateWindow::closeButtonPressed()
{
    if (onClose)
        onClose();
}

void TemplateWindow::minimiseButtonPressed()
{
    setMinimised(true);
}

//==============================================================================
TemplateWindow::ContentComponent::ContentComponent(const juce::String& name, Recording* initialRecording)
    : currentRecording(initialRecording)
{
    setOpaque(true);
    
    addAndMakeVisible(topoplotView);
    
    if (currentRecording)
        setRecording(currentRecording);
    
    startTimer(100); // Update every 100ms
}

TemplateWindow::ContentComponent::~ContentComponent()
{
    stopTimer();
}

void TemplateWindow::ContentComponent::paint(juce::Graphics& g)
{
    g.fillAll(SignalProcessorColours::background());
}

void TemplateWindow::ContentComponent::resized()
{
    topoplotView.setBounds(getLocalBounds());
}

void TemplateWindow::ContentComponent::timerCallback()
{
    if (currentRecording)
    {
        topoplotView.updateData();
        repaint();
    }
}

void TemplateWindow::ContentComponent::setRecording(Recording* newRecording)
{
    currentRecording = newRecording;
    topoplotView.setRecording(newRecording);
}

//==============================================================================
TemplateWindow::ContentComponent::TopoplotView::TopoplotView()
{
    setOpaque(false);
}

void TemplateWindow::ContentComponent::TopoplotView::paint(juce::Graphics& g)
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
    
    // Dessiner les électrodes comme des cercles (points) avec leurs noms
    for (size_t i = 0; i < electrodePositions.size(); ++i)
    {
        float x = centerX + (electrodePositions[i].x - 0.5f) * radius * 2;
        float y = centerY + (electrodePositions[i].y - 0.5f) * radius * 2;
        
        // Cercle de l'électrode (point)
        g.setColour(juce::Colours::white);
        g.fillEllipse(x - 4, y - 4, 8, 8);
        
        // Bordure noire pour contraste
        g.setColour(juce::Colours::black);
        g.drawEllipse(x - 4, y - 4, 8, 8, 1.0f);
        
        // Nom de l'électrode (show_names=True comme dans MNE)
        g.setFont(9.0f);
        auto textBounds = juce::Rectangle<int>((int)(x - 20), (int)(y + 10), 40, 12);
        g.setColour(juce::Colours::black.withAlpha(0.6f));
        g.fillRoundedRectangle(textBounds.toFloat(), 2.0f);
        g.setColour(juce::Colours::white);
        g.drawText(electrodePositions[i].name, textBounds, juce::Justification::centred, false);
    }
}

void TemplateWindow::ContentComponent::TopoplotView::resized()
{
    // Pas besoin de repositionner quoi que ce soit, tout est dessiné dans paint()
}

void TemplateWindow::ContentComponent::TopoplotView::setRecording(Recording* rec)
{
    recording = rec;
    electrodePositions.clear();
    
    if (recording)
    {
        calculateElectrodePositions();
    }
    
    repaint();
}

void TemplateWindow::ContentComponent::TopoplotView::updateData()
{
    if (recording)
    {
        repaint();
    }
}

void TemplateWindow::ContentComponent::TopoplotView::calculateElectrodePositions()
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
    
    for (const auto& channel : recording->channels)
    {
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
            electrodePositions.push_back(pos);
        }
        // Si pas trouvé, ne pas l'ajouter (ne pas utiliser de position par défaut pour éviter les chevauchements)
    }
}




