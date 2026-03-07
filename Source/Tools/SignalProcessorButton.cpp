#include "SignalProcessorButton.h"
#include "SignalProcessorLayout.h" // Inclure pour le système de grille
#include "ColorGrading.h" // Inclure pour le color grading
#include "GlowEffects.h" // Inclure pour le système de glow multi-couches
#include "ModernLookAndFeel.h" // Inclure pour la LookAndFeel personnalisée


//==============================================================================

SignalProcessorButton::SignalProcessorButton(const juce::String& text) : buttonText(text)
{

    setInterceptsMouseClicks(true, false);
    setSize(100, SignalProcessorLayout::getStandardHeight(SignalProcessorLayout::Medium)); // width variable, height standardisée
    setWantsKeyboardFocus(true); // Permettre au bouton de recevoir le focus clavier
    startTimerHz(30); // Réduit à 30 Hz pour améliorer les performances
}

SignalProcessorButton::~SignalProcessorButton()
{
    stopTimer();
}

void SignalProcessorButton::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    
    // Background de base #2d2d30 (secondary)
    juce::Colour baseColour = enabled ? SignalProcessorColours::secondary() :
                                        SignalProcessorColours::secondary().withAlpha(0.5f);
    
    // Couleur hover : brightness +8%, saturation +12%
    juce::Colour hoverTargetColour = baseColour;
    if (enabled)
    {
        hoverTargetColour = ColorGrading::applySaturation(hoverTargetColour, 1.12f); // +12% saturation
        hoverTargetColour = hoverTargetColour.withMultipliedBrightness(1.08f); // +8% brightness
    }
    
    // Interpolation entre baseColour et hoverTargetColour selon hoverProgress
    juce::Colour bgColour = baseColour.interpolatedWith(hoverTargetColour, hoverProgress);
    
    // Couleur pressed : brightness -10% (multiplier RGB par 0.9)
    juce::Colour pressedColour = bgColour;
    if (enabled)
    {
        pressedColour = pressedColour.withMultipliedBrightness(0.9f);
    }
    
    // Interpolation entre bgColour et pressedColour selon pressProgress
    bgColour = bgColour.interpolatedWith(pressedColour, pressProgress);
    
    // Calcul du lift effect (translateY -1px) et shadow expansion
    float translateY = -1.0f * hoverProgress; // Soulève le bouton de 0 à -1px
    float shadowBlur = juce::jmap(hoverProgress, 16.0f, 24.0f); // Blur de l'ombre de 16px à 24px
    float shadowOffsetY = juce::jmap(hoverProgress, 4.0f, 6.0f); // Offset Y de l'ombre de 4px à 6px

    // Appliquer transform scale(0.98) selon pressProgress
    float scale = 1.0f - (pressProgress * 0.02f); // 0.98 quand pressProgress = 1.0
    auto centre = bounds.getCentre();
    
    // Sauvegarder l'état du Graphics
    juce::Graphics::ScopedSaveState state(g);
    
    // Appliquer la transformation de scale et de translation pour le lift effect
    juce::AffineTransform transform = juce::AffineTransform::scale(scale, scale, centre.x, centre.y)
                                      .translated(0.0f, translateY); // Apply lift effect
    g.addTransform(transform);
    
    // Drop-shadow 0px 4px 16px rgba(0,0,0,0.8), s'étend sur hover
    juce::DropShadow dropShadow (juce::Colour::fromFloatRGBA(0.0f, 0.0f, 0.0f, 0.8f), static_cast<int>(shadowBlur), {0, static_cast<int>(shadowOffsetY)});
    dropShadow.drawForRectangle(g, bounds.toNearestInt());

    // Dessiner le glow pulsant sur hover (nouvel effet)
    if (enabled && hoverProgress > 0.0f)
    {
        juce::Path buttonPath;
        buttonPath.addRoundedRectangle(bounds, 4.0f);

        // Glow intensity ×1.5 sur hover, plus léger hors hover
        float baseGlowOpacity = 0.4f;
        float glowOpacity = juce::jmap(hoverProgress, baseGlowOpacity, baseGlowOpacity * 1.5f); // Intensité ×1.5
        float glowBlur = juce::jmap(hoverProgress, 8.0f, 16.0f); // Blur du glow sur hover
        float glowSpread = juce::jmap(hoverProgress, 0.0f, 2.0f); // Spread du glow sur hover

        juce::Array<GlowEffects::GlowLayer> layers;
        layers.add ({ SignalProcessorColours::cyan().withMultipliedAlpha(0.6f), glowOpacity * 0.5f, glowBlur * 0.5f, -glowSpread * 0.5f }); // Inner glow
        layers.add ({ SignalProcessorColours::cyan().withMultipliedAlpha(0.6f), glowOpacity, glowBlur, 0.0f }); // Mid glow
        layers.add ({ SignalProcessorColours::cyan().withMultipliedAlpha(0.6f), glowOpacity * 0.75f, glowBlur * 1.5f, glowSpread }); // Outer glow

        GlowEffects::drawMultiLayerGlow(g, buttonPath, layers);
    }

    g.setColour(bgColour);
    g.fillRoundedRectangle(bounds, 4.0f); // border-radius 4px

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
    g.fillRoundedRectangle(innerBounds, 4.0f); // Appliquer au rectangle interne

    // Texte
    g.setColour(enabled ? SignalProcessorColours::white() :
                          SignalProcessorColours::textSecondary70());
    g.setFont(juce::FontOptions(14.0f, juce::Font::plain));
    g.drawText(buttonText, bounds, juce::Justification::centred);
}

void SignalProcessorButton::mouseMove(const juce::MouseEvent& e)
{
    bool wasHovered = isHovered;
    isHovered = enabled && getLocalBounds().contains(e.getPosition());
    
    if (wasHovered != isHovered)
    {
        // Démarrer l'animation de transition depuis la valeur actuelle
        startProgress = hoverProgress;
        hoverStartTime = juce::Time::getMillisecondCounterHiRes();
        
        if (!isHovered)
        {
            isPressed = false;
        }

        // Changer le curseur
        if (isHovered)
            setMouseCursor(juce::MouseCursor::PointingHandCursor);
        else
            setMouseCursor(juce::MouseCursor::ParentCursor);
    }
}

void SignalProcessorButton::mouseDown(const juce::MouseEvent& e)
{
    // Détecter si bouton souris enfoncé ET curseur dans bounds
    if (enabled && e.mods.isLeftButtonDown() && getLocalBounds().contains(e.getPosition()))
    {
        isPressed = true;
        // Démarrer l'animation de transition pressed
        pressStartProgress = pressProgress;
        pressStartTime = juce::Time::getMillisecondCounterHiRes();
        repaint();
    }
}

void SignalProcessorButton::mouseUp(const juce::MouseEvent& e)
{
    if (enabled && isPressed)
    {
        isPressed = false;
        // Démarrer l'animation de transition pour sortir du pressed
        pressStartProgress = pressProgress;
        pressStartTime = juce::Time::getMillisecondCounterHiRes();
        
        // Vérifier si le clic est toujours dans les bounds pour déclencher onClick
        if (getLocalBounds().contains(e.getPosition()))
        {
            if (onClick) onClick();
        }
    }
}

void SignalProcessorButton::setText(const juce::String& newText)
{
    buttonText = newText;
    repaint();
}

void SignalProcessorButton::setEnabled(bool shouldBeEnabled)
{
    enabled = shouldBeEnabled;
    if (!enabled)
    {
        isHovered = false;
        isPressed = false;
        setMouseCursor(juce::MouseCursor::ParentCursor); // Réinitialiser le curseur si désactivé
    }
    repaint();
}

void SignalProcessorButton::timerCallback()
{
    // Ne rien faire si le composant n'est pas visible
    if (!isVisible())
        return;
        
    bool needsRepaint = false;
    
    // Animation hover
    float targetHoverProgress = isHovered ? 1.0f : 0.0f;
    
    if (std::abs(hoverProgress - targetHoverProgress) > 0.001f)
    {
        auto now = juce::Time::getMillisecondCounterHiRes();
        float elapsed = (float)(now - hoverStartTime);
        
        // Transition CSS-like ease-in-out sur 150ms
        float t = juce::jlimit(0.0f, 1.0f, elapsed / transitionDuration);
        
        // Cubic Bezier avec overshoot subtil
        float easeT = AnimationCurves::cubicBezierEase(t, 0.34f, 1.56f, 0.64f, 1.0f);
        
        // Interpoler depuis la valeur de départ (startProgress) vers la cible
        hoverProgress = startProgress + (targetHoverProgress - startProgress) * easeT;
        
        // Si la transition est terminée, fixer la valeur exacte
        if (t >= 1.0f)
        {
            hoverProgress = targetHoverProgress;
        }
        
        needsRepaint = true;
    }
    
    // Animation pressed
    float targetPressProgress = isPressed ? 1.0f : 0.0f;
    
    if (std::abs(pressProgress - targetPressProgress) > 0.001f)
    {
        auto now = juce::Time::getMillisecondCounterHiRes();
        float elapsed = (float)(now - pressStartTime);
        
        // Transition CSS-like ease-in-out sur 100ms
        float t = juce::jlimit(0.0f, 1.0f, elapsed / pressTransitionDuration);
        
        // Cubic Bezier avec overshoot subtil
        float easeT = AnimationCurves::cubicBezierEase(t, 0.34f, 1.56f, 0.64f, 1.0f);
        
        // Interpoler depuis la valeur de départ (pressStartProgress) vers la cible
        pressProgress = pressStartProgress + (targetPressProgress - pressStartProgress) * easeT;
        
        // Si la transition est terminée, fixer la valeur exacte
        if (t >= 1.0f)
        {
            pressProgress = targetPressProgress;
        }
        
        needsRepaint = true;
    }
    
    if (needsRepaint)
        repaint();
}

void SignalProcessorButton::paintOverChildren(juce::Graphics& g)
{
    if (isFocused && isButtonEnabled())
    {
        if (auto* laf = dynamic_cast<ModernLookAndFeel*>(&getLookAndFeel()))
        {
            // Utiliser la couleur cyan électrique et l'offset/thickness définis
            laf->drawFocusOutline(g, *this, SignalProcessorColours::highlightCyan(), 2.0f, 4.0f);
        }
    }
}

void SignalProcessorButton::focusGained(juce::Component::FocusChangeType /*cause*/)
{
    isFocused = true;
    repaint();
}

void SignalProcessorButton::focusLost(juce::Component::FocusChangeType /*cause*/)
{
    isFocused = false;
    repaint();
}
