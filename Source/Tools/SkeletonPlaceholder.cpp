#include "SkeletonPlaceholder.h"
#include "SignalProcessorColours.h"

//==============================================================================
SkeletonPlaceholder::SkeletonPlaceholder()
    : pulsePhase(0.0f) // Initialiser la phase du pulse
{
    startTimerHz(30); // Réduit à 30 Hz pour améliorer les performances
}

SkeletonPlaceholder::~SkeletonPlaceholder()
{
    stopTimer();
}

void SkeletonPlaceholder::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.fillAll(SignalProcessorColours::secondary().withAlpha(0.6f)); // Couleur de fond du placeholder

    // Couleurs du shimmer
    juce::Colour shimmerDark = SignalProcessorColours::secondary().darker(0.1f).withAlpha(0.0f);
    juce::Colour shimmerLight = SignalProcessorColours::secondary().brighter(0.2f).withAlpha(0.2f);

    // Calcul de la position du gradient animé (de -width à +width pour couvrir complètement)
    float gradientStart = juce::jmap(shimmerProgress, -bounds.getWidth(), bounds.getWidth() * 2.0f); // Déplace de gauche à droite

    // Créer un rectangle pour le gradient qui sera ensuite tourné
    juce::Rectangle<float> gradientRect (gradientStart - bounds.getWidth() * 0.5f, bounds.getY(), bounds.getWidth(), bounds.getHeight());

    juce::ColourGradient gradient (
        shimmerDark,   gradientRect.getX(), gradientRect.getY(),
        shimmerLight,  gradientRect.getRight(), gradientRect.getY(),
        false
    );
    gradient.addColour(0.5, shimmerLight);

    // Appliquer la rotation de 45°
    juce::Graphics::ScopedSaveState gss(g);
    g.addTransform(juce::AffineTransform::rotation(juce::MathConstants<float>::pi / 4.0f, bounds.getCentreX(), bounds.getCentreY()));
    g.setGradientFill(gradient);
    g.fillRect(bounds); // Remplir l'ensemble du composant avec le gradient tourné

    // Appliquer l'effet de pulse subtil sur l'opacité du fond
    float pulseOpacity = 0.6f + (0.1f * std::sin(pulsePhase * juce::MathConstants<float>::twoPi)); // Pulser de 0.6 à 0.7
    g.setColour(SignalProcessorColours::secondary().withAlpha(pulseOpacity));
    g.fillRoundedRectangle(bounds, 4.0f); // Dessiner un rectangle arrondi pour le pulse
}

void SkeletonPlaceholder::resized()
{
    // La taille du placeholder s'adapte à son parent, pas de logique spéciale ici
}

void SkeletonPlaceholder::timerCallback()
{
    // Ne rien faire si le composant n'est pas visible
    if (!isVisible())
        return;
        
    // Mettre à jour la progression du shimmer
    shimmerProgress += (float)getTimerInterval() / animationDuration;
    if (shimmerProgress >= 1.0f)
        shimmerProgress = 0.0f; // Boucle de l'animation

    // Mettre à jour la progression du pulse
    pulsePhase += (float)getTimerInterval() / 1000.0f; // Animer le pulse sur 1 seconde
    if (pulsePhase >= 1.0f)
        pulsePhase = 0.0f; // Boucle de l'animation

    repaint(); // Demander un repaint pour animer le shimmer et le pulse
}

