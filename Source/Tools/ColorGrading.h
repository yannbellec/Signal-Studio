#pragma once
#include <JuceHeader.h>

namespace ColorGrading
{
    /**
     * @brief Applique un ajustement subtil de la température de couleur (teinte cyan froide).
     * @param color La couleur originale.
     * @param tintFactor Un facteur où 0 est neutre, >0 ajoute une teinte cyan froide. (ex: 0.05f pour -5%)
     * @return La couleur avec la température ajustée.
     */
    inline juce::Colour applyColorTemperature(juce::Colour color, float tintFactor)
    {
        // Approximation d'une teinte cyan froide en mélangeant avec un cyan subtil.
        // Le tintFactor contrôle l'intensité de ce mélange.
        juce::Colour cyanTint = juce::Colour::fromFloatRGBA(0.0f, 1.0f, 1.0f, juce::jlimit(0.0f, 0.2f, tintFactor * 0.5f)); // Alpha limité pour la subtilité
        return color.overlaidWith(cyanTint);
    }

    /**
     * @brief Ajuste la saturation d'une couleur.
     * @param color La couleur originale.
     * @param saturationFactor Un facteur par lequel multiplier la saturation actuelle. (ex: 1.08f pour +8%)
     * @return La couleur avec la saturation ajustée.
     */
    inline juce::Colour applySaturation(juce::Colour color, float saturationFactor)
    {
        float h = color.getHue();
        float s = color.getSaturation();
        float v = color.getBrightness();
        float a = color.getAlpha();

        s = juce::jlimit(0.0f, 1.0f, s * saturationFactor);

        return juce::Colour::fromHSV(h, s, v, a);
    }

    // Variable globale pour le facteur de luminosité adaptative.
    // Pour l'instant, ce sera une valeur manuellement ajustable ou via une heuristique simple.
    inline float globalBrightnessFactor = 1.0f; // 1.0 est la luminosité normale

    /**
     * @brief Applique un ajustement de luminosité global à une couleur.
     * @param color La couleur originale.
     * @return La couleur avec la luminosité ajustée.
     */
    inline juce::Colour applyGlobalBrightness(juce::Colour color)
    {
        float h = color.getHue();
        float s = color.getSaturation();
        float v = color.getBrightness();
        float a = color.getAlpha();

        v = juce::jlimit(0.0f, 1.0f, v * globalBrightnessFactor);

        return juce::Colour::fromHSV(h, s, v, a);
    }
}

