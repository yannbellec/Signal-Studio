#include "SensorHealthCheckTab.h"
#include "SensorHealthCheckColours.h" // Inclure le fichier de couleurs
#include "GlowEffects.h"          // Inclure le fichier d'effets de glow
#include "Recording.h"            // Inclure la définition de la structure Recording

//==============================================================================

SensorHealthCheckTab::SensorHealthCheckTab(Recording* initialRecording)
    : currentRecording(initialRecording)
{
    addAndMakeVisible(circularGauge);
    circularGauge.setScore(0.0f); // Initialiser à 0, sera mis à jour par setRecording

    startTimerHz(15); // Réduit à 15 Hz pour améliorer les performances
    
    setRecording(currentRecording); // Initialiser le signal et mettre à jour le score
    updateStatusMessage(); // Mettre à jour le message initial
}

SensorHealthCheckTab::~SensorHealthCheckTab()
{
    stopTimer();
}

void SensorHealthCheckTab::paint(juce::Graphics& g)
{
    juce::Rectangle<float> panelBounds = getLocalBounds().toFloat().reduced(32); // Padding 32px

    // 1. Dessiner le fond du panneau (semi-transparent)
    g.setColour(SensorHealthCheckColours::panelBackground.withAlpha(0.6f)); // Background rgba(37,37,40,0.6)
    g.fillRoundedRectangle(panelBounds, 12.0f); // Border-radius 12px

    // 2. Dessiner les glows (sombres et fixes)
    juce::Colour glowColour = currentRecording && !currentRecording->channels.empty() 
                                 ? SensorHealthCheckColours::greenHealth.withAlpha(0.2f) // Vert avec faible opacité si chargé
                                 : SensorHealthCheckColours::greyText.withAlpha(0.1f);  // Gris avec faible opacité si vide

    juce::Path panelPath;
    panelPath.addRoundedRectangle(panelBounds, 12.0f); // Border-radius 12px

    // Définition des couches de glow (inner, mid, outer)
    juce::Array<GlowEffects::GlowLayer> layers;
    layers.add({glowColour, 0.4f, 4.0f, -2.0f});  // Inner glow (blur 4px, légèrement contracté)
    layers.add({glowColour, 0.25f, 12.0f, 0.0f}); // Mid glow (blur 12px)
    layers.add({glowColour, 0.1f, 24.0f, 2.0f});  // Outer glow (blur 24px, légèrement étendu)

    GlowEffects::drawMultiLayerGlow(g, panelPath, layers);

    // Le statusLabel est dessiné séparément dans sa propre méthode paint, il est visible sur ce fond
}

void SensorHealthCheckTab::resized()
{
    juce::Rectangle<int> paddedBounds = getLocalBounds().reduced(32);

    // Taille et positionnement de la jauge (360x360px, centré horizontalement)
    int gaugeSize = 360;
    // Assurer que la jauge ne dépasse pas la hauteur disponible
    gaugeSize = juce::jmin(gaugeSize, paddedBounds.getHeight());
    
    juce::Rectangle<int> gaugeBounds (gaugeSize, gaugeSize);
    gaugeBounds.setCentre(paddedBounds.getCentreX(), paddedBounds.getCentreY()); // Centrer la jauge dans l'espace disponible
    
    circularGauge.setBounds(gaugeBounds);
}

void SensorHealthCheckTab::timerCallback()
{
    // Si vous avez des animations ou des mises à jour régulières, elles iraient ici.
    // Pour l'instant, nous nous contentons de rafraîchir le message si l'enregistrement change.
    updateStatusMessage();
}

void SensorHealthCheckTab::setRecording(Recording* newRecording)
{
    currentRecording = newRecording;
    updateStatusMessage(); // Mettre à jour le message lorsque l'enregistrement change
}

void SensorHealthCheckTab::updateStatusMessage()
{
    if (currentRecording && !currentRecording->channels.empty())
    {
        circularGauge.setLoadingState(false); // Arrêter l'état de chargement
        jassert(currentRecording->globalHealthScore >= 0.0f && currentRecording->globalHealthScore <= 1.0f); // S'assurer que le score est dans la bonne plage
        // juce::String debugMessage = "Global Health Score: " + juce::String(currentRecording->globalHealthScore); // Créer le message de débogage
        // juce::NativeMessageBox::showMessageBoxAsync(juce::MessageBoxIconType::NoIcon, "Debug Info", debugMessage); // ANCIENNE LIGNE QUI CAUSE LE PROBLÈME
        circularGauge.setScore(currentRecording->globalHealthScore); // Utiliser le score réel de l'enregistrement
    }
    else
    {
        circularGauge.setLoadingState(true);  // Activer l'état de chargement
        circularGauge.setScore(0.0f); // Score à 0% initialement, mais l'overlay de chargement est prioritaire
    }
}