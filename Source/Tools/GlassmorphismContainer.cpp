/*
  ==============================================================================

    GlassmorphismContainer.cpp
    Created: 7 Feb 2026 10:00:00pm
    Author:  Votre Nom

  ==============================================================================
*/

#include "GlassmorphismContainer.h"
#include "SignalProcessorLayout.h" // Inclure pour le système de grille

//==============================================================================
GlassmorphismContainer::GlassmorphismContainer()
{
    // Définir une taille par défaut, alignée sur la grille, qui sera ajustée par le parent
    setSize(SignalProcessorLayout::snapToGrid(200.0f), SignalProcessorLayout::snapToGrid(150.0f));
}

GlassmorphismContainer::~GlassmorphismContainer()
{
}

void GlassmorphismContainer::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    // border-radius 12px, aligné sur la grille si possible
    float cornerSize = SignalProcessorLayout::snapToGrid(12.0f);

    // Background color rgba très subtil (alpha 0.03-0.08)
    g.setColour(juce::Colour::fromFloatRGBA(0.145f, 0.145f, 0.156f, 0.05f)); // #252528 avec alpha 0.05
    g.fillRoundedRectangle(bounds, cornerSize);

    // Micro-bevels: border-top et border-bottom
    // border-top 1px rgba(255,255,255,0.12)
    g.setColour(juce::Colour::fromFloatRGBA(1.0f, 1.0f, 1.0f, 0.12f));
    g.fillRect(bounds.removeFromTop(1.0f));

    // border-bottom 1px rgba(0,0,0,0.4)
    g.setColour(juce::Colour::fromFloatRGBA(0.0f, 0.0f, 0.0f, 0.4f));
    g.fillRect(bounds.removeFromBottom(1.0f));

    // Inner highlight 1px de padding avec gradient vertical léger
    auto innerBounds = bounds.reduced(1.0f); // 1px de padding
    juce::ColourGradient innerHighlightGradient (
        juce::Colour::fromFloatRGBA(1.0f, 1.0f, 1.0f, 0.05f), innerBounds.getCentreX(), innerBounds.getY(),
        juce::Colour::fromFloatRGBA(1.0f, 1.0f, 1.0f, 0.0f),  innerBounds.getCentreX(), innerBounds.getBottom(),
        false // false pour linéaire
    );
    g.setGradientFill(innerHighlightGradient);
    g.fillRoundedRectangle(innerBounds, cornerSize);
}

void GlassmorphismContainer::resized()
{
}
