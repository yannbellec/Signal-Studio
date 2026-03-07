/*
  ==============================================================================

    VerticalLevelMeter.cpp
    Created: 7 Feb 2026 10:00:00pm
    Author:  Votre Nom

  ==============================================================================
*/

#include "VerticalLevelMeter.h"
#include "SignalProcessorLayout.h" // Inclure pour le système de grille

//==============================================================================
VerticalLevelMeter::VerticalLevelMeter()
{
    // Largeur fixe 16px, hauteur variable (ex: 200px), alignées sur la grille
    setSize(SignalProcessorLayout::snapToGrid(16.0f), SignalProcessorLayout::snapToGrid(200.0f));
    currentLevel = 0.0f;
    maximumLevel = 1.0f;
}

VerticalLevelMeter::~VerticalLevelMeter()
{
}

void VerticalLevelMeter::setLevel(float newLevel)
{
    if (newLevel != currentLevel)
    {
        currentLevel = juce::jlimit(0.0f, maximumLevel, newLevel);
        repaint();
    }
}

void VerticalLevelMeter::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    // cornerSize devrait aussi être un multiple de marginUnit ou gridUnit
    float cornerSize = SignalProcessorLayout::snapToMargin(2.0f); // border-radius 2px

    // Background noir #000000
    g.setColour(SignalProcessorColours::black());
    g.fillRoundedRectangle(bounds, cornerSize);

    // Micro-bevels pour le conteneur
    // border-top 1px rgba(255,255,255,0.12)
    g.setColour(juce::Colour::fromFloatRGBA(1.0f, 1.0f, 1.0f, 0.12f));
    g.fillRect(bounds.removeFromTop(1.0f));

    // border-bottom 1px rgba(0,0,0,0.4)
    g.setColour(juce::Colour::fromFloatRGBA(0.0f, 0.0f, 0.0f, 0.4f));
    g.fillRect(bounds.removeFromBottom(1.0f));

    // Inner highlight 1px de padding avec gradient vertical léger
    auto innerContainerBounds = bounds.reduced(1.0f); // 1px de padding
    juce::ColourGradient innerContainerHighlightGradient (
        juce::Colour::fromFloatRGBA(1.0f, 1.0f, 1.0f, 0.05f), innerContainerBounds.getCentreX(), innerContainerBounds.getY(),
        juce::Colour::fromFloatRGBA(1.0f, 1.0f, 1.0f, 0.0f),  innerContainerBounds.getCentreX(), innerContainerBounds.getBottom(),
        false // false pour linéaire
    );
    g.setGradientFill(innerContainerHighlightGradient);
    g.fillRoundedRectangle(innerContainerBounds, cornerSize);

    // Remplissage progressif de la barre
    if (currentLevel > 0.0f)
    {
        float fillHeight = innerContainerBounds.getHeight() * (currentLevel / maximumLevel);
        juce::Rectangle<float> fillRect = innerContainerBounds.withHeight(fillHeight).withBottom(innerContainerBounds.getBottom());

        juce::ColourGradient fillGradient (
            SignalProcessorColours::red(), fillRect.getX(), fillRect.getY(), // top
            SignalProcessorColours::green(), fillRect.getX(), fillRect.getBottom(), // bottom
            false // false pour linéaire
        );
        fillGradient.addColour(0.4, SignalProcessorColours::orange());
        fillGradient.addColour(0.7, SignalProcessorColours::yellow());
        
        g.setGradientFill(fillGradient);
        g.fillRoundedRectangle(fillRect, cornerSize);
    }
}

void VerticalLevelMeter::resized()
{
}
