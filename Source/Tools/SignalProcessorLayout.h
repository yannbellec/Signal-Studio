#pragma once
#include <JuceHeader.h>

namespace SignalProcessorLayout
{
    // Unités de base pour la grille et les espacements
    static constexpr float gridUnit = 8.0f;
    static constexpr float marginUnit = 4.0f; // Pour les marges et paddings (multiples de 4)

    // Hauteurs standardisées pour les contrôles
    static constexpr float controlHeightSmall = 24.0f;
    static constexpr float controlHeightMedium = 32.0f;
    static constexpr float controlHeightLarge = 40.0f;
    static constexpr float controlHeightXLarge = 48.0f;

    // Couches Z-Index strictes
    enum class ZIndex
    {
        Backgrounds = 0,
        Containers = 10,
        DataViz = 20,
        ControlsInactive = 30,
        ControlsActive = 40,
        Labels = 50,
        TooltipsOverlays = 60,
        Modals = 70,
        Notifications = 80,
        Cursor = 90
    };

    /**
     * @brief Aligne une valeur sur le multiple le plus proche de l'unité de grille.
     * @param value La valeur à aligner.
     * @return La valeur alignée.
     */
    inline float snapToGrid (float value)
    {
        return std::round (value / gridUnit) * gridUnit;
    }

    /**
     * @brief Aligne une valeur sur le multiple le plus proche de l'unité de marge.
     * @param value La valeur à aligner.
     * @return La valeur alignée.
     */
    inline float snapToMargin (float value)
    {
        return std::round (value / marginUnit) * marginUnit;
    }

    /**
     * @brief Retourne une hauteur de contrôle standardisée.
     * @param size L'énumération de la taille de contrôle désirée.
     * @return La hauteur de contrôle correspondante.
     */
    enum ControlSizeType
    {
        Small,
        Medium,
        Large,
        XLarge
    };

    inline float getStandardHeight (ControlSizeType size)
    {
        switch (size)
        {
            case Small:  return controlHeightSmall;
            case Medium: return controlHeightMedium;
            case Large:  return controlHeightLarge;
            case XLarge: return controlHeightXLarge;
            default:     return controlHeightMedium; // Par défaut
        }
    }

    /**
     * @brief Retourne une hauteur standardisée, alignée sur la grille.
     * @param baseHeight La hauteur de base à aligner.
     * @return La hauteur alignée sur la grille.
     */
    inline float getStandardHeight (float baseHeight)
    {
        return snapToGrid(baseHeight); 
    }

    /**
     * @brief Crée un rectangle aligné sur la grille, avec des marges.
     * @param x X de départ.
     * @param y Y de départ.
     * @param width Largeur.
     * @param height Hauteur.
     * @return juce::Rectangle<float> aligné.
     */
    inline juce::Rectangle<float> createGridRect (float x, float y, float width, float height)
    {
        return { snapToGrid(x), snapToGrid(y), snapToGrid(width), snapToGrid(height) };
    }

    /**
     * @brief Crée un rectangle aligné sur la grille avec une largeur et hauteur de contrôle standardisées.
     * @param x X de départ.
     * @param y Y de départ.
     * @param width Largeur.
     * @param size Taille de contrôle standardisée.
     * @return juce::Rectangle<float> aligné.
     */
    inline juce::Rectangle<float> createControlRect (float x, float y, float width, ControlSizeType size)
    {
        return { snapToGrid(x), snapToGrid(y), snapToGrid(width), getStandardHeight(size) };
    }

}

