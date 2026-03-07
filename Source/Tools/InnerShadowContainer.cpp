/*
  ==============================================================================

    InnerShadowContainer.cpp
    Created: 7 Feb 2026 10:00:00pm
    Author:  Votre Nom

  ==============================================================================
*/

#include "InnerShadowContainer.h"

//==============================================================================
InnerShadowContainer::InnerShadowContainer()
{
    setSize(100, 50);
}

InnerShadowContainer::~InnerShadowContainer()
{
}

void InnerShadowContainer::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    float cornerSize = 4.0f;

    // Dessiner le fond du conteneur
    g.setColour(SignalProcessorColours::accents());
    g.fillRoundedRectangle(bounds, cornerSize);

    // Simuler l'inner shadow
    // Créer une ombre qui sera dessinée à l'extérieur, puis nous allons la clippée
    juce::DropShadow innerShadow (juce::Colour::fromFloatRGBA(0.0f, 0.0f, 0.0f, 0.6f), 8, {0, 2});

    // Créer un path pour la forme interne pour le clipping
    juce::Path innerPath;
    innerPath.addRoundedRectangle(bounds.reduced(1.0f), cornerSize);

    juce::Graphics::ScopedSaveState state (g);
    g.reduceClipRegion(innerPath); // Cliper le dessin à l'intérieur de la forme interne

    // Dessiner une ombre portée sur la forme extérieure pour simuler l'inner shadow
    juce::Rectangle<int> shadowRect = bounds.expanded(innerShadow.radius).toNearestInt(); // Agrandir la zone de l'ombre
    innerShadow.drawForRectangle(g, shadowRect);
}

void InnerShadowContainer::resized()
{
}







