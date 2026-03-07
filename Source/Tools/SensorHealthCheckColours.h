#pragma once
#include <JuceHeader.h>

namespace SensorHealthCheckColours
{
    // Couleurs définies pour le tool Sensor Health Check
    const juce::Colour greenHealth = juce::Colour(0xff39FF14);   // Vert santé
    const juce::Colour orangeWarning = juce::Colour(0xffff6B35); // Orange avertissement
    const juce::Colour redCritical = juce::Colour(0xffff2E63);   // Rouge critique
    const juce::Colour yellowWarning = juce::Colour(0xffFFD93D); // Jaune avertissement
    const juce::Colour cyanAccent = juce::Colour(0xff00D9FF);    // Cyan accent
    const juce::Colour greyText = juce::Colour(0xffa0a0a0);      // Gris texte

    // Couleurs de fond spécifiques au tool
    const juce::Colour windowBackground = juce::Colour(0xff1B1B1E); // Noir bleuté
    const juce::Colour titleBarBackground = juce::Colour(0xff0F0F11); // Fond barre de titre
    const juce::Colour panelBackground = juce::Colour(0xff252528); // Fond panneau (avec alpha)

    // Bordure
    const juce::Colour windowBorder = juce::Colour(0xffffffff).withAlpha(0.08f); // Bordure fenêtre

}

