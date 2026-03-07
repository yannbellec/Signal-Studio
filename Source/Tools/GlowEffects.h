#pragma once
#include <JuceHeader.h>

namespace GlowEffects
{
    /**
     * @brief Structure définissant une couche de glow.
     */
    struct GlowLayer
    {
        juce::Colour colour;    ///< Couleur de la couche de glow.
        float opacity;          ///< Opacité de la couche (0.0 à 1.0).
        float blurRadius;       ///< Rayon de flou (correspond à juce::DropShadow::radius).
        float spreadOffset;     ///< Offset d'étalement. Positif pour étendre, négatif pour contracter (simule l'inner glow).
    };

    /**
     * @brief Dessine un glow multi-couches autour d'un chemin.
     * Le spread est simulé en ajustant le chemin sur lequel l'ombre est appliquée.
     * Un spreadOffset positif étend le glow vers l'extérieur.
     * Un spreadOffset négatif contracte le glow vers l'intérieur (simule l'inner glow).
     * @param g Le contexte graphique.
     * @param path Le chemin de base autour duquel dessiner le glow.
     * @param layers Un tableau des couches de glow à dessiner, de l'intérieur vers l'extérieur de préférence.
     */
    inline void drawMultiLayerGlow(juce::Graphics& g, const juce::Path& path, const juce::Array<GlowLayer>& layers)
    {
        for (const auto& layer : layers)
        {
            juce::Path glowPath = path;
            
            if (layer.spreadOffset != 0.0f)
            {
                // Calculer le facteur de mise à l'échelle pour simuler le spread
                // Un spread positif agrandit le chemin, un spread négatif le réduit
                // L'échelle est appliquée par rapport au centre du chemin
                auto bounds = glowPath.getBounds();
                if (bounds.isEmpty()) continue; // Éviter la division par zéro
                
                float scaleX = (bounds.getWidth() + (layer.spreadOffset * 2.0f)) / bounds.getWidth();
                float scaleY = (bounds.getHeight() + (layer.spreadOffset * 2.0f)) / bounds.getHeight();
                
                glowPath.applyTransform(juce::AffineTransform::scale(scaleX, scaleY, bounds.getCentreX(), bounds.getCentreY()));
            }
            
            // Appliquer le DropShadow
            juce::DropShadow shadow (
                layer.colour.withMultipliedAlpha(layer.opacity),
                static_cast<int>(layer.blurRadius), // blurRadius pour l'effet de flou
                { 0, 0 } // Offset (0,0) pour un glow centré
            );

            shadow.drawForPath(g, glowPath);
        }
    }
}

