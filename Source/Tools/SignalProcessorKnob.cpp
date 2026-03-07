/*
  ==============================================================================

    SignalProcessorKnob.cpp
    Created: 7 Feb 2026 10:00:00pm
    Author:  Votre Nom

  ==============================================================================
*/

#include "SignalProcessorKnob.h"

//==============================================================================
SignalProcessorKnob::SignalProcessorKnob()
{
    // In your constructor, you should add any child components, and
    // set any fixed size
    setSize(48, 48); // Diamètre fixe de 48px
}

SignalProcessorKnob::~SignalProcessorKnob()
{
}

void SignalProcessorKnob::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    auto centreX = bounds.getCentreX();
    auto centreY = bounds.getCentreY();
    float radius = juce::jmin(centreX, centreY);

    // Ombre colorée pour glows (0, 0, 20px couleur×0.6 alpha)
    juce::DropShadow glowShadow (SignalProcessorColours::cyan().withAlpha(0.6f), 20, {0, 0});
    glowShadow.drawForRectangle(g, bounds.toNearestInt());

    // Créer le dégradé radial pour l'effet métallique
    juce::ColourGradient radialGradient (
        SignalProcessorColours::secondary(),
        centreX,
        centreY,
        SignalProcessorColours::secondary().darker(0.1f),
        centreX,
        centreY,
        true
    );

    g.setGradientFill(radialGradient);
    g.fillEllipse(bounds);

    // Micro-bevels pour le knob (simulé avec des arcs)
    // border-top arc 1px rgba(255,255,255,0.12)
    juce::Path topBevelPath;
    topBevelPath.addArc(bounds.getX(), bounds.getY(), bounds.getWidth(), bounds.getHeight(),
                        juce::degreesToRadians(225.0f), juce::degreesToRadians(315.0f));
    g.setColour(juce::Colour::fromFloatRGBA(1.0f, 1.0f, 1.0f, 0.12f));
    g.strokePath(topBevelPath, juce::PathStrokeType(1.0f));

    // border-bottom arc 1px rgba(0,0,0,0.4)
    juce::Path bottomBevelPath;
    bottomBevelPath.addArc(bounds.getX(), bounds.getY(), bounds.getWidth(), bounds.getHeight(),
                           juce::degreesToRadians(45.0f), juce::degreesToRadians(135.0f));
    g.setColour(juce::Colour::fromFloatRGBA(0.0f, 0.0f, 0.0f, 0.4f));
    g.strokePath(bottomBevelPath, juce::PathStrokeType(1.0f));

    // Inner highlight 1px de padding avec gradient radial léger
    auto innerBounds = bounds.reduced(1.0f); // 1px de padding
    juce::ColourGradient innerHighlightGradient (
        juce::Colour::fromFloatRGBA(1.0f, 1.0f, 1.0f, 0.05f), innerBounds.getCentreX(), innerBounds.getCentreY(),
        juce::Colour::fromFloatRGBA(1.0f, 1.0f, 1.0f, 0.0f),  innerBounds.getCentreX() + innerBounds.getWidth() / 2.0f, innerBounds.getCentreY() + innerBounds.getHeight() / 2.0f,
        true // Radial
    );
    g.setGradientFill(innerHighlightGradient);
    g.fillEllipse(innerBounds);

    // Dessiner une bordure pour accentuer l'effet (ceci est l'ancienne bordure noire)
    g.setColour(juce::Colours::black.withAlpha(0.2f));
    g.drawEllipse(bounds, 1.0f);
}

void SignalProcessorKnob::resized()
{
    // This method is where you should set the bounds of any child
    // components that you have added.
}

