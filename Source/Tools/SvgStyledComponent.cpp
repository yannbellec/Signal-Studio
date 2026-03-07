#include "SvgStyledComponent.h"

//==============================================================================
SvgStyledComponent::SvgStyledComponent()
{
    setSize(SignalProcessorLayout::snapToGrid(400), SignalProcessorLayout::snapToGrid(400)); // Taille par défaut 400x400px
}

SvgStyledComponent::~SvgStyledComponent()
{
}

void SvgStyledComponent::paint(juce::Graphics& g)
{
    // Définir la zone de dessin interne de 400x400px (viewBox)
    juce::Rectangle<float> viewBox (0, 0, 400, 400);
    
    // Centrer le viewBox dans les limites du composant
    auto componentBounds = getLocalBounds().toFloat();
    viewBox.setCentre (componentBounds.getCentre());

    // Sauvegarder l'état du Graphics pour appliquer des transformations temporaires
    juce::Graphics::ScopedSaveState gss (g);
    g.reduceClipRegion (viewBox.toNearestInt()); // Limiter le dessin au viewBox

    // 1. Background radialGradient de rgba(255,255,255,0.02) centre vers transparent edge
    juce::ColourGradient backgroundRadialGradient (
        juce::Colour::fromFloatRGBA(1.0f, 1.0f, 1.0f, 0.02f), viewBox.getCentreX(), viewBox.getCentreY(),
        juce::Colours::transparentBlack,             viewBox.getCentreX() + viewBox.getWidth() * 0.5f, viewBox.getCentreY() + viewBox.getHeight() * 0.5f,
        true // Radial
    );
    g.setGradientFill(backgroundRadialGradient);
    g.fillRect(viewBox);

    // 2. Cercle de fond "well" inset avec inner shadow forte
    float circleRadius = 150.0f; // Rayon du cercle
    juce::Point<float> circleCentre = viewBox.getCentre();
    juce::Rectangle<float> circleBounds (circleCentre.x - circleRadius, circleCentre.y - circleRadius,
                                         circleRadius * 2.0f, circleRadius * 2.0f);
    
    // Dessiner le fond du cercle (couleur sombre)
    g.setColour(SignalProcessorColours::secondary().darker(0.3f)); // Plus foncé pour un effet de puits
    g.fillEllipse(circleBounds);

    // Simuler l'inner shadow forte avec un dégradé radial sombre depuis le bord
    // Ce dégradé aura une très faible opacité pour un effet subtil d'ombre interne.
    juce::ColourGradient innerShadowGradient (
        juce::Colours::black.withAlpha(0.4f), circleCentre.x, circleCentre.y, // Centre plus clair/transparent
        juce::Colours::black.withAlpha(0.0f),  circleCentre.x + circleRadius * 0.8f, circleCentre.y + circleRadius * 0.8f,
        true // Radial
    );
    innerShadowGradient.setColour(0, juce::Colours::black.withAlpha(0.0f)); // Au centre, c'est transparent
    innerShadowGradient.setColour(0.8, juce::Colours::black.withAlpha(0.4f)); // Vers le bord, ça s'assombrit
    innerShadowGradient.setColour(1, juce::Colours::black.withAlpha(0.6f)); // Au bord, plus sombre
    
    g.setGradientFill(innerShadowGradient);
    g.fillEllipse(circleBounds);

    // Micro-bevels pour le cercle (comme pour les autres contrôles)
    juce::Path circlePath;
    circlePath.addEllipse(circleBounds);

    // Top bevel (light)
    g.setColour(juce::Colour::fromFloatRGBA(1.0f, 1.0f, 1.0f, 0.12f));
    g.strokePath(circlePath, juce::PathStrokeType(1.0f));

    // Bottom bevel (dark)
    g.setColour(juce::Colour::fromFloatRGBA(0.0f, 0.0f, 0.0f, 0.4f));
    g.strokePath(circlePath, juce::PathStrokeType(1.0f));
}

void SvgStyledComponent::resized()
{
    // Adapter la taille si nécessaire, mais le viewBox reste 400x400 centré
    // La logique de centering est dans paint()
}

