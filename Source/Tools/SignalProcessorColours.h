#pragma once
#include <JuceHeader.h>
#include "ColorGrading.h" // Inclure pour le color grading

/**
 * Système de couleurs complet pour Signal Processor
 * Palette avec support gradients et alpha channel
 */
namespace SignalProcessorColours
{
    // Facteurs de color grading
    static constexpr float cyanTintFactor = 0.05f; // Légère teinte cyan froide (-5% température)
    static constexpr float accentSaturationFactor = 1.08f; // Saturation +8% sur les accents
    
    // Couleurs principales
    inline juce::Colour background() { return ColorGrading::applyGlobalBrightness(juce::Colour(0xff1B1B1E)); }        // Quasi-noir bleuté (FL Studio 21)
    inline juce::Colour secondary() { return ColorGrading::applyGlobalBrightness(juce::Colour(0xff252528)); }          // Gris anthracite (FL Studio 21)
    inline juce::Colour panels() { return ColorGrading::applyGlobalBrightness(juce::Colour(0xff252528)); }           // Couleur pour les panneaux, identique au secondary pour FL Studio 21
    
    // Couleurs d'accentuation avec grading
    inline juce::Colour green()
    {
        return ColorGrading::applyColorTemperature(
               ColorGrading::applySaturation(
               ColorGrading::applyGlobalBrightness(juce::Colour(0xff39FF14)), accentSaturationFactor), cyanTintFactor);
    }
    inline juce::Colour orange()
    {
        return ColorGrading::applyColorTemperature(
               ColorGrading::applySaturation(
               ColorGrading::applyGlobalBrightness(juce::Colour(0xffFF6B35)), accentSaturationFactor), cyanTintFactor);
    }
    inline juce::Colour yellow()
    {
        return ColorGrading::applyColorTemperature(
               ColorGrading::applySaturation(
               ColorGrading::applyGlobalBrightness(juce::Colour(0xfffbbf24)), accentSaturationFactor), cyanTintFactor);
    }
    inline juce::Colour red()
    {
        return ColorGrading::applyColorTemperature(
               ColorGrading::applySaturation(
               ColorGrading::applyGlobalBrightness(juce::Colour(0xffFF2E63)), accentSaturationFactor), cyanTintFactor);
    }
    inline juce::Colour cyan()
    {
        return ColorGrading::applyColorTemperature(
               ColorGrading::applySaturation(
               ColorGrading::applyGlobalBrightness(juce::Colour(0xff00D9FF)), accentSaturationFactor), cyanTintFactor);
    }
    inline juce::Colour highlightCyan() { return ColorGrading::applyColorTemperature(ColorGrading::applySaturation(ColorGrading::applyGlobalBrightness(juce::Colour(0xff00D9FF)), accentSaturationFactor), cyanTintFactor); }
    inline juce::Colour blue() { return ColorGrading::applyColorTemperature(ColorGrading::applySaturation(ColorGrading::applyGlobalBrightness(juce::Colour(0xff2196F3)), accentSaturationFactor), cyanTintFactor); } // Added blue color
    
    inline juce::Colour white() { return ColorGrading::applyGlobalBrightness(juce::Colour(0xffffffff)); }              // Blanc texte
    inline juce::Colour textSecondary() { return ColorGrading::applyGlobalBrightness(juce::Colour(0xffa0a0a0)); }      // Gris texte secondaire
    inline juce::Colour black() { return ColorGrading::applyGlobalBrightness(juce::Colour(0xff000000)); }              // Noir pur
    inline juce::Colour accents() { return ColorGrading::applyGlobalBrightness(juce::Colour(0xff2D2D32)); }             // Accents (FL Studio 21)
    
    // Couleurs avec alpha personnalisé (0-255)
    inline juce::Colour backgroundWithAlpha(uint8_t alpha) { return background().withAlpha((float)alpha / 255.0f); }
    inline juce::Colour secondaryWithAlpha(uint8_t alpha) { return secondary().withAlpha((float)alpha / 255.0f); }
    inline juce::Colour greenWithAlpha(uint8_t alpha) { return green().withAlpha((float)alpha / 255.0f); }
    inline juce::Colour orangeWithAlpha(uint8_t alpha) { return orange().withAlpha((float)alpha / 255.0f); }
    inline juce::Colour redWithAlpha(uint8_t alpha) { return red().withAlpha((float)alpha / 255.0f); }
    inline juce::Colour cyanWithAlpha(uint8_t alpha) { return cyan().withAlpha((float)alpha / 255.0f); }
    inline juce::Colour whiteWithAlpha(uint8_t alpha) { return white().withAlpha((float)alpha / 255.0f); }
    inline juce::Colour textSecondaryWithAlpha(uint8_t alpha) { return textSecondary().withAlpha((float)alpha / 255.0f); }
    inline juce::Colour blackWithAlpha(uint8_t alpha) { return black().withAlpha((float)alpha / 255.0f); }
    inline juce::Colour accentsWithAlpha(uint8_t alpha) { return accents().withAlpha((float)alpha / 255.0f); }
    
    // Texte secondaire avec opacity 70% (178/255)
    inline juce::Colour textSecondary70() { return textSecondaryWithAlpha(178); }
    
    /**
     * Crée un gradient linéaire horizontal
     * @param startColour Couleur de départ
     * @param endColour Couleur de fin
     * @param x1 Position X de départ
     * @param y1 Position Y de départ
     * @param x2 Position X de fin
     * @param y2 Position Y de fin
     * @return Gradient linéaire
     */
    inline juce::ColourGradient createLinearGradient(juce::Colour startColour, juce::Colour endColour,
                                                      float x1, float y1, float x2, float y2)
    {
        return juce::ColourGradient(startColour, x1, y1, endColour, x2, y2, false);
    }
    
    /**
     * Crée un gradient linéaire vertical
     * @param startColour Couleur de départ (haut)
     * @param endColour Couleur de fin (bas)
     * @param width Largeur de la zone
     * @param height Hauteur de la zone
     * @return Gradient linéaire vertical
     */
    inline juce::ColourGradient createVerticalGradient(juce::Colour startColour, juce::Colour endColour,
                                                        float width, float height)
    {
        return juce::ColourGradient(startColour, width / 2.0f, 0.0f, endColour, width / 2.0f, height, false);
    }
    
    /**
     * Crée un gradient linéaire horizontal
     * @param startColour Couleur de départ (gauche)
     * @param endColour Couleur de fin (droite)
     * @param width Largeur de la zone
     * @param height Hauteur de la zone
     * @return Gradient linéaire horizontal
     */
    inline juce::ColourGradient createHorizontalGradient(juce::Colour startColour, juce::Colour endColour,
                                                          float width, float height)
    {
        return juce::ColourGradient(startColour, 0.0f, height / 2.0f, endColour, width, height / 2.0f, false);
    }
    
    /**
     * Crée un gradient radial
     * @param centreColour Couleur au centre
     * @param edgeColour Couleur au bord
     * @param centreX Position X du centre
     * @param centreY Position Y du centre
     * @param radius Rayon du gradient
     * @return Gradient radial
     */
    inline juce::ColourGradient createRadialGradient(juce::Colour centreColour, juce::Colour edgeColour,
                                                      float centreX, float centreY, float radius)
    {
        return juce::ColourGradient(centreColour, centreX, centreY, edgeColour, centreX + radius, centreY + radius, true);
    }
    
    /**
     * Crée un gradient radial centré dans un rectangle
     * @param centreColour Couleur au centre
     * @param edgeColour Couleur au bord
     * @param bounds Rectangle de la zone
     * @return Gradient radial centré
     */
    inline juce::ColourGradient createCenteredRadialGradient(juce::Colour centreColour, juce::Colour edgeColour,
                                                               juce::Rectangle<float> bounds)
    {
        auto centre = bounds.getCentre();
        float radius = juce::jmax(bounds.getWidth(), bounds.getHeight()) / 2.0f;
        return juce::ColourGradient(centreColour, centre.x, centre.y, edgeColour, centre.x + radius, centre.y + radius, true);
    }
    
    /**
     * Gradient de fond standard (background vers plus foncé)
     */
    inline juce::ColourGradient createBackgroundGradient(float width, float height)
    {
        return createVerticalGradient(background(), background().darker(0.1f), width, height);
    }
    
    /**
     * Gradient d'accent avec cyan
     */
    inline juce::ColourGradient createAccentGradient(float width, float height)
    {
        return createVerticalGradient(cyanWithAlpha(100), cyanWithAlpha(50), width, height);
    }
    
    /**
     * Gradient de warning avec orange
     */
    inline juce::ColourGradient createWarningGradient(float width, float height)
    {
        return createVerticalGradient(orangeWithAlpha(150), orangeWithAlpha(80), width, height);
    }
    
    /**
     * Gradient de danger avec rouge
     */
    inline juce::ColourGradient createDangerGradient(float width, float height)
    {
        return createVerticalGradient(redWithAlpha(150), redWithAlpha(80), width, height);
    }
    
    /**
     * Gradient de succès avec vert
     */
    inline juce::ColourGradient createSuccessGradient(float width, float height)
    {
        return createVerticalGradient(greenWithAlpha(150), greenWithAlpha(80), width, height);
    }

}

