#include "ModernLookAndFeel.h"
#include "AnimationCurves.h" // Inclure pour les fonctions d'easing
#include "SensorHealthCheckColours.h" // Inclure le fichier de couleurs personnalisées

namespace
{
void drawSideBarFolderGlyph (juce::Graphics& g, juce::Rectangle<float> inner, juce::Colour strokeColour, float stroke)
{
    const float w = inner.getWidth();
    const float h = inner.getHeight();
    const float x = inner.getX();
    const float y = inner.getY();
    auto tab = juce::Rectangle<float> (x + w * 0.08f, y + h * 0.12f, w * 0.52f, h * 0.30f);
    auto body = juce::Rectangle<float> (x + w * 0.08f, y + h * 0.30f, w * 0.84f, h * 0.58f);
    g.setColour (strokeColour);
    g.drawRoundedRectangle (tab, 2.5f, stroke);
    g.drawRoundedRectangle (body, 3.0f, stroke);
}

void drawSideBarHammerGlyph (juce::Graphics& g, juce::Rectangle<float> inner, juce::Colour strokeColour, float stroke)
{
    const float x = inner.getX();
    const float y = inner.getY();
    const float w = inner.getWidth();
    const float h = inner.getHeight();
    const float headY = y + h * 0.22f;
    const float headL = x + w * 0.10f;
    const float headR = x + w * 0.90f;
    g.setColour (strokeColour);
    g.drawLine (headL, headY, headR, headY, stroke);
    g.drawLine (headL, headY, headL + w * 0.08f, headY + h * 0.12f, stroke);
    g.drawLine (headR, headY, headR - w * 0.08f, headY + h * 0.12f, stroke);
    const float cx = x + w * 0.54f;
    g.drawLine (cx - w * 0.02f, headY, cx, y + h * 0.40f, stroke);
    juce::Path handle;
    handle.startNewSubPath (cx, y + h * 0.40f);
    handle.lineTo (x + w * 0.36f, y + h * 0.90f);
    g.strokePath (handle, juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void drawSignalStudioSideBarTabImpl (juce::TabBarButton& button, juce::Graphics& g, bool isMouseOver, bool isMouseDown)
{
    auto area = button.getLocalBounds().toFloat();
    const bool isSelected = button.isFrontTab();
    const juce::Colour selectedBg (0xff2a2d36);
    // Aligne le ratio d'espace avec les icones de la barre horizontale du dessus.
    constexpr float iconBox = 34.0f;
    constexpr float corner = 5.0f;
    auto iconBounds = juce::Rectangle<float> (area.getCentreX() - iconBox * 0.5f, area.getCentreY() - iconBox * 0.5f,
                                                iconBox, iconBox);
    const bool hover = isMouseOver && !isSelected;

    if (isSelected)
    {
        g.setColour (selectedBg);
        g.fillRoundedRectangle (iconBounds, corner);
    }
    else if (hover || (isMouseDown && !isSelected))
    {
        g.setColour (selectedBg.withAlpha (0.5f));
        g.fillRoundedRectangle (iconBounds, corner);
        g.setColour (juce::Colours::white.withAlpha (0.26f));
        g.drawRoundedRectangle (iconBounds.reduced (0.5f), corner, 1.0f);
    }

    const juce::Colour iconColour = juce::Colours::white.withAlpha (isSelected ? 0.92f : 0.45f);
    auto inner = iconBounds.reduced (iconBox * 0.18f);
    const float stroke = 1.65f;
    if (button.getIndex() == 0)
        drawSideBarFolderGlyph (g, inner, iconColour, stroke);
    else
        drawSideBarHammerGlyph (g, inner, iconColour, stroke);

    if (isSelected)
    {
        auto indicatorArea = area.removeFromBottom (2.0f).reduced (15.0f, 0.0f);
        g.setColour (juce::Colours::white.withAlpha (0.78f));
        g.fillRoundedRectangle (indicatorArea, 1.0f);
    }
}
} // namespace

ModernLookAndFeel::ModernLookAndFeel()
    : mainFont ("Segoe UI Variable", 14.0f, juce::Font::plain),
      titleFont ("Segoe UI Variable", 14.0f, juce::Font::bold),
      labelFont ("Segoe UI Variable", 10.0f, juce::Font::plain),
      monoFont ("JetBrains Mono", 11.0f, juce::Font::plain),
      scoreValueFont ("JetBrains Mono", 72.0f, juce::Font::bold),
      largeScoreFont ("Segoe UI Variable", 64.0f, juce::Font::bold),
      menuBarFont ("Segoe UI Variable", 12.0f, juce::Font::plain),    // File, View, Visualizer : même style que titre
      windowTitleFont ("Segoe UI Variable", 12.0f, juce::Font::plain) // "Signal Studio" : même style
{
    setColour (juce::ResizableWindow::backgroundColourId, juce::Colour (0xff1a1a1e)); // Fond sombre fenêtre principale
    setColour (juce::DocumentWindow::textColourId, juce::Colours::white.withAlpha (0.9f)); // Titre + barre File/View/Visualizer
    setDefaultSansSerifTypefaceName ("Segoe UI Variable"); // Police par défaut (menu bar, etc.)

    // Initialisation des polices. JUCE gérera automatiquement les fallbacks si les polices spécifiées ne sont pas trouvées sur le système.
    // Il n'y aura aucune vérification manuelle qui a causé des erreurs précédemment.
    // Si "Inter" n'est pas disponible, JUCE utilisera sa police sans-serif par défaut.
    // Si "JetBrains Mono" n'est pas disponible, JUCE utilisera sa police monospace par défaut.
    
    setColour (juce::TabbedComponent::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TabbedComponent::backgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.7f));
    setColour (juce::ComboBox::backgroundColourId, juce::Colours::black.withAlpha (0.2f));
    setColour (juce::ComboBox::outlineColourId, juce::Colours::white.withAlpha (0.1f));
    setColour (juce::TextButton::buttonColourId, juce::Colours::black.withAlpha (0.2f));
    setColour (juce::TextButton::textColourOffId, juce::Colours::white.withAlpha (0.6f));
    setColour (documentWindowTitleBarButtonBgColourId, juce::Colour (0xff0f0f11)); // défaut barre de titre
    
    // Crucial pour les angles arrondis des menus sans bords blancs
    setColour (juce::PopupMenu::backgroundColourId, juce::Colours::transparentBlack);

    focusAnimationTimer.startTimerHz(30); // Réduit à 30 Hz pour améliorer les performances

    currentFocusBounds = juce::Rectangle<float>(); // Initialisation vide
    targetFocusBounds = juce::Rectangle<float>(); // Initialisation vide
    focusAnimationStartTime = 0;
}
    
void ModernLookAndFeel::animateLookAndFeelUpdates()
{
    auto now = juce::Time::getMillisecondCounterHiRes();

    // 1. Animer le glow de focus
    static constexpr float pulseAnimationDuration = 2000.0f; // 2 secondes pour le pulse
    
    float tPulse = std::fmod (now, pulseAnimationDuration) / pulseAnimationDuration; // 0.0 -> 1.0 sur la durée
    focusGlowPulse = 0.5f - (std::cos (tPulse * juce::MathConstants<float>::twoPi) * 0.5f); // 0.0 -> 1.0 -> 0.0

    if (focusAnimationStartTime != 0)
    {
        float elapsed = (float)(now - focusAnimationStartTime);
        float progress = juce::jlimit (0.0f, 1.0f, elapsed / focusAnimationDuration);
        
        float easedProgress = AnimationCurves::cubicBezierEase(progress, 0.34f, 1.56f, 0.64f, 1.0f);

        float x = juce::jmap (easedProgress, currentFocusBounds.getX(), targetFocusBounds.getX());
        float y = juce::jmap (easedProgress, currentFocusBounds.getY(), targetFocusBounds.getY());
        float w = juce::jmap (easedProgress, currentFocusBounds.getWidth(), targetFocusBounds.getWidth());
        float h = juce::jmap (easedProgress, currentFocusBounds.getHeight(), targetFocusBounds.getHeight());
        currentFocusBounds = {x, y, w, h};

        if (progress >= 1.0f)
        {
            currentFocusBounds = targetFocusBounds; // Snap à la fin de l'animation
            focusAnimationStartTime = 0; // Arrêter l'animation
        }
    }

    // 2. Animer les hovers (effets de survol avec spring physics)
    juce::Array<juce::Component*> componentsToRemove;

    for (auto it = activeHoverAnimations.begin(); it != activeHoverAnimations.end(); ++it)
    {
        juce::Component* component = it.getKey();
        HoverAnimationState& state = activeHoverAnimations.getReference (component); // Get or create reference

        if (component != nullptr)
        {
            float elapsed = (float)(now - state.startTime);
            float progress = juce::jlimit (0.0f, 1.0f, elapsed / (hoverTransitionDuration * 1000.0f)); // Convertir en ms

            float easedValue = AnimationCurves::springEase(progress, hoverSpringStiffness, hoverSpringDamping, 1.0f, hoverTransitionDuration);
            state.currentScale = juce::jmap (easedValue, 0.0f, 1.0f, 1.0f, state.targetScale);

            // Si l'animation est terminée, la marquer pour suppression
            if (progress >= 1.0f && std::abs(state.currentScale - state.targetScale) < 0.001f)
            {
                state.currentScale = state.targetScale; // Assurer la valeur finale
                componentsToRemove.add (component);
            }
            component->repaint();
        }
        else
        {
            // Le composant n'existe plus, le marquer pour suppression
            componentsToRemove.add (component);
        }
    }

    // Supprimer les composants dont l'animation est terminée ou qui n'existent plus
    for (juce::Component* componentRef : componentsToRemove)
    {
        activeHoverAnimations.remove (componentRef);
    }
    
    // Déclencher un repaint sur tous les composants visibles qui pourraient avoir le focus
    if (auto* focusedComponent = juce::Component::getCurrentlyFocusedComponent())
    {
        focusedComponent->repaint();
    }
    
    // Force un repaint sur toutes les fenêtres du bureau pour les éléments non directement liés au focus
    for (int i = 0; i < juce::Desktop::getInstance().getNumComponents(); ++i)
    {
        if (auto* comp = dynamic_cast<juce::TopLevelWindow*>(juce::Desktop::getInstance().getComponent(i)))
        {
            comp->repaint();
        }
    }
}


void ModernLookAndFeel::drawTabbedButtonBarBackground (juce::TabbedButtonBar& bar, juce::Graphics& g)
{
    if (auto* tc = bar.findParentComponentOfClass<juce::TabbedComponent>())
    {
        if (tc->getName() == ModernLookAndFeel::sideBarTabbedComponentName)
        {
            g.fillAll (getSidePanelChromeColour());
            return;
        }
    }

    LookAndFeel_V2::drawTabbedButtonBarBackground (bar, g);
}

void ModernLookAndFeel::drawTabButton (juce::TabBarButton& button, juce::Graphics& g, bool isMouseOver, bool isMouseDown)
{
    if (auto* tc = button.getTabbedButtonBar().findParentComponentOfClass<juce::TabbedComponent>())
    {
        if (tc->getName() == ModernLookAndFeel::sideBarTabbedComponentName)
        {
            drawSignalStudioSideBarTabImpl (button, g, isMouseOver, isMouseDown);
            return;
        }
    }

    auto area = button.getLocalBounds().toFloat();
    auto isSelected = button.isFrontTab();

    // Gérer l'animation de survol
    juce::Component* compPtr = &button;
    HoverAnimationState& state = activeHoverAnimations.getReference (compPtr); // Get or create
    
    float targetScale = isMouseOver ? (1.0f + hoverOvershootFactor) : 1.0f;

    if (state.targetScale != targetScale)
    {
        state.targetScale = targetScale;
        state.startTime = juce::Time::getMillisecondCounterHiRes();
    }
    float currentScale = (state.startTime != 0) ? state.currentScale : state.targetScale;

    // Appliquer la transformation d'échelle centrée
    juce::Graphics::ScopedSaveState savedState (g);
    juce::AffineTransform scaleTransform = juce::AffineTransform::scale (currentScale, currentScale, area.getCentreX(), area.getCentreY());
    g.addTransform (scaleTransform);

    if (isMouseOver && !isSelected) { 
        g.setColour (juce::Colours::white.withAlpha (0.03f)); 
        g.fillRect (area); 
    }

    // Micro-biseaux
    g.setColour(juce::Colour(0xffffffff).withAlpha(0.12f)); // Top border
    g.fillRect(area.getX(), area.getY(), area.getWidth(), 1.0f);
    g.setColour(juce::Colour(0xff000000).withAlpha(0.4f)); // Bottom border
    g.fillRect(area.getX(), area.getBottom() - 1.0f, area.getWidth(), 1.0f);

    if (isSelected) {
        auto indicatorArea = area.removeFromBottom (2.0f).reduced (15.0f, 0.0f);
        g.setColour (SensorHealthCheckColours::cyanAccent.withAlpha (0.8f));
        g.fillRoundedRectangle (indicatorArea, 1.0f);
    }
    g.setColour (isSelected ? SensorHealthCheckColours::cyanAccent : SensorHealthCheckColours::greyText.withAlpha (0.4f));
    g.setFont (titleFont.withHeight(14.0f).withStyle (isSelected ? juce::Font::bold : juce::Font::plain));
    g.drawText (button.getButtonText(), area, juce::Justification::centred);
}

void ModernLookAndFeel::drawComboBox (juce::Graphics& g, int /*width*/, int /*height*/, bool /*isButtonDown*/,
                                     int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                                     juce::ComboBox& box)
{
    // Fix global pour les angles arrondis : forcer la transparence du composant ComboBox
    if (box.isOpaque())
        const_cast<juce::ComboBox&>(box).setOpaque (false);

    auto area = box.getLocalBounds().toFloat();
    
    // Background: rgba(26,26,38,0.8)
    g.setColour (juce::Colour (26, 26, 38).withAlpha (0.8f));
    g.fillRoundedRectangle (area, 12.0f);
    
    // Border: 1px rgba(255,255,255,0.08)
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.drawRoundedRectangle (area.reduced (0.5f), 12.0f, 1.0f);

    // Micro-biseaux
    g.setColour(juce::Colour(0xffffffff).withAlpha(0.12f)); // Top border
    g.fillRect(area.getX(), area.getY(), area.getWidth(), 1.0f);
    g.setColour(juce::Colour(0xff000000).withAlpha(0.4f)); // Bottom border
    g.fillRect(area.getX(), area.getBottom() - 1.0f, area.getWidth(), 1.0f);
    
    // Icon Area
    auto iconArea = area.removeFromLeft (44).reduced (12);
    auto text = box.getText();

    // Color detection
    juce::Colour itemColor = juce::Colours::transparentBlack;
    if (text.containsIgnoreCase ("Cyan")) itemColor = juce::Colour (0xff4da3ff);
    else if (text.containsIgnoreCase ("Electric Blue")) itemColor = juce::Colour (0xff0055ff);
    else if (text.containsIgnoreCase ("Emerald Green")) itemColor = juce::Colour (0xff00ff88);
    else if (text.containsIgnoreCase ("Neon Orange")) itemColor = juce::Colour (0xffffaa00);
    else if (text.containsIgnoreCase ("Hot Pink")) itemColor = juce::Colour (0xffff0066);
    else if (text.containsIgnoreCase ("Bright Yellow")) itemColor = juce::Colour (0xffffff00);
    else if (text.containsIgnoreCase ("Pure White")) itemColor = juce::Colours::white;
    else if (text.containsIgnoreCase ("Deep Red")) itemColor = juce::Colour (0xffff0000);
    else if (text.containsIgnoreCase ("Violet")) itemColor = juce::Colour (0xffaa00ff);
    else if (text.containsIgnoreCase ("Lime")) itemColor = juce::Colour (0xffaaff00);

    if (itemColor != juce::Colours::transparentBlack)
    {
        g.setColour (itemColor);
        
        // Dessin d'une sinusoïde
        juce::Path sinePath;
        float w = iconArea.getWidth();
        float h = iconArea.getHeight();
        float cx = iconArea.getX();
        float cy = iconArea.getY();
        
        sinePath.startNewSubPath (cx, cy + h * 0.5f);
        for (float sx = 0; sx <= w; sx += 1.0f)
        {
            float sy = std::sin ((sx / w) * juce::MathConstants<float>::twoPi) * (h * 0.3f);
            sinePath.lineTo (cx + sx, cy + h * 0.5f + sy);
        }
        
        g.strokePath (sinePath, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        
        // Petit éclat pour la profondeur
        g.setColour (juce::Colours::white.withAlpha (0.4f));
        g.strokePath (sinePath, juce::PathStrokeType (0.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    else
    {
        drawFilterIcon (g, iconArea, text);
    }
    
    // Dropdown Arrow
    auto arrowArea = box.getLocalBounds().toFloat().removeFromRight (40).reduced (15, 18);
    juce::Path path;
    path.startNewSubPath (arrowArea.getX(), arrowArea.getY());
    path.lineTo (arrowArea.getCentreX(), arrowArea.getBottom());
    path.lineTo (arrowArea.getRight(), arrowArea.getY());
    
    g.setColour (juce::Colours::white.withAlpha (0.5f));
    g.strokePath (path, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

juce::Font ModernLookAndFeel::getComboBoxFont (juce::ComboBox& /*box*/)
{
    return labelFont;
}

juce::Font ModernLookAndFeel::getPopupMenuFont ()
{
    return menuBarFont;  // Même police que la barre (File, View, Visualizer)
}

juce::Font ModernLookAndFeel::getLabelFont (juce::Label& label)
{
    // Pour les labels de valeurs numériques, utiliser la police monospace
    if (label.getText().containsOnly("0123456789.- ")) // Heuristique simple
        return monoFont.withHeight(11.0f); // Taille légèrement plus grande pour les valeurs
    return labelFont;
}

juce::Font ModernLookAndFeel::getLabelFont(float height) const
{
    return labelFont.withHeight(height);
}

juce::Font ModernLookAndFeel::getSliderPopupFont (juce::Slider& /*slider*/)
{
    return monoFont.withHeight(11.0f);
}

void ModernLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    g.fillAll (juce::Colours::transparentBlack);
    auto area = juce::Rectangle<int> (0, 0, width, height).toFloat();
    g.setColour (juce::Colour (0xff0f0f11));  // Même fond sombre que la barre
    g.fillRoundedRectangle (area, 4.0f);
    g.setColour (juce::Colours::white.withAlpha (0.1f));
    g.drawRoundedRectangle (area.reduced (0.5f), 4.0f, 1.0f);
}

void ModernLookAndFeel::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area,
                                          bool isSeparator, bool /*isActive*/, bool isHighlighted, bool isChecked, bool /*hasSubMenu*/,
                                          const juce::String& text, const juce::String& /*shortcutKeyText*/,
                                          const juce::Drawable* /*icon*/, const juce::Colour* textColour)
{
    if (isSeparator)
    {
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.fillRect (area.reduced (8, area.getHeight() / 2 - 1).withHeight (1));
        return;
    }

    auto r = area.toFloat().reduced (2, 0);

    if (isHighlighted)
    {
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.fillRoundedRectangle (r, 3.0f);
    }

    g.setFont (menuBarFont);
    g.setColour (textColour != nullptr ? *textColour : juce::Colours::white.withAlpha (isHighlighted ? 0.95f : 0.75f));
    g.drawText (text, r.reduced (10, 0), juce::Justification::centredLeft, true);

    if (isChecked)
    {
        g.setColour (juce::Colours::cyan.withAlpha (0.8f));
        g.fillEllipse (r.getRight() - 14, r.getCentreY() - 2, 4, 4);
    }
}

void ModernLookAndFeel::getIdealPopupMenuItemSize (const juce::String& /*text*/, bool isSeparator,
                                                  int /*standardMenuItemHeight*/, int& width, int& height)
{
    width = 180;
    height = isSeparator ? 4 : 24;  // Menus déroulants compacts
}

void ModernLookAndFeel::drawMenuBarBackground (juce::Graphics& g, int width, int height, bool isMouseOverBar, juce::MenuBarComponent&)
{
    juce::ignoreUnused (isMouseOverBar);
    g.fillAll (juce::Colour (0xff0f0f11)); // Barre File sombre
}

juce::Font ModernLookAndFeel::getMenuBarFont (juce::MenuBarComponent&, int, const juce::String&)
{
    return menuBarFont;  // Même police que "Signal Studio"
}

int ModernLookAndFeel::getMenuBarItemWidth (juce::MenuBarComponent& menuBar, int itemIndex, const juce::String& itemText)
{
    return juce::GlyphArrangement::getStringWidthInt (getMenuBarFont (menuBar, itemIndex, itemText), itemText) + menuBar.getHeight();
}

juce::Button* ModernLookAndFeel::createDocumentWindowButton (int buttonType)
{
    juce::String text;
    if (buttonType == juce::DocumentWindow::minimiseButton)
        text = "-";
    else if (buttonType == juce::DocumentWindow::maximiseButton)
        text = "+";
    else if (buttonType == juce::DocumentWindow::closeButton)
        text = "x";
    else
        return nullptr;
    auto* b = new juce::TextButton (text);
    b->setColour (documentWindowTitleBarButtonBgColourId, findColour (documentWindowTitleBarButtonBgColourId));
    return b;
}

void ModernLookAndFeel::positionDocumentWindowButtons (juce::DocumentWindow& window, int titleBarX, int titleBarY,
                                                       int titleBarW, int titleBarH,
                                                       juce::Button* minimiseButton, juce::Button* maximiseButton, juce::Button* closeButton,
                                                       bool positionTitleBarButtonsOnLeft)
{
    juce::ignoreUnused (window, positionTitleBarButtonsOnLeft);
    const int buttonW = juce::jmax (36, static_cast<int> (titleBarH * 1.0f));
    int x = titleBarX + titleBarW - buttonW;

    if (closeButton != nullptr)
    {
        closeButton->setBounds (x, titleBarY, buttonW, titleBarH);
        x -= buttonW;
    }
    if (maximiseButton != nullptr)
    {
        maximiseButton->setBounds (x, titleBarY, buttonW, titleBarH);
        x -= buttonW;
    }
    if (minimiseButton != nullptr)
        minimiseButton->setBounds (x, titleBarY, buttonW, titleBarH);
}

static bool isDocumentWindowTitleBarButton (juce::Component* comp)
{
    if (comp == nullptr || ! dynamic_cast<juce::Button*>(comp)) return false;
    // Remonter jusqu'à trouver un DocumentWindow (hiérarchie JUCE peut varier : bouton -> barre -> chrome -> DocumentWindow)
    juce::Component* p = comp->getParentComponent();
    juce::DocumentWindow* docWin = nullptr;
    while (p != nullptr)
    {
        docWin = dynamic_cast<juce::DocumentWindow*>(p);
        if (docWin != nullptr) break;
        p = p->getParentComponent();
    }
    if (docWin == nullptr) return false;
    // S'assurer que le bouton est bien dans la zone barre de titre (en haut de la fenêtre, hauteur typique < 50)
    juce::Point<int> btnCentre = comp->localPointToGlobal (comp->getLocalBounds().getCentre());
    juce::Point<int> inWindow = docWin->getLocalPoint (nullptr, btnCentre);
    int titleBarHeight = docWin->getTitleBarHeight();
    return inWindow.y >= 0 && inWindow.y < titleBarHeight + 2 && comp->getHeight() <= titleBarHeight + 4;
}

void ModernLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour,
                                              bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    if (! isDocumentWindowTitleBarButton (&button))
    {
        juce::LookAndFeel_V4::drawButtonBackground (g, button, backgroundColour, shouldDrawButtonAsHighlighted, shouldDrawButtonAsDown);
        return;
    }
    // Couleur depuis le bouton (permet à NotchWindow etc. de la surcharger pour matcher le background)
    juce::Colour barColour = button.findColour (documentWindowTitleBarButtonBgColourId);
    juce::Colour bg = barColour;
    if (shouldDrawButtonAsDown)
        bg = barColour.overlaidWith (juce::Colours::white.withAlpha (0.08f));
    else if (shouldDrawButtonAsHighlighted)
        bg = barColour.overlaidWith (juce::Colours::white.withAlpha (0.05f));
    auto bounds = button.getLocalBounds().toFloat();
    g.setColour (bg);
    g.fillRect (bounds);
}

void ModernLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    if (! isDocumentWindowTitleBarButton (&button))
    {
        juce::LookAndFeel_V4::drawButtonText (g, button, shouldDrawButtonAsHighlighted, shouldDrawButtonAsDown);
        return;
    }
    juce::String text = button.getButtonText().trim();
    if (text.isEmpty()) return;
    juce::Colour iconColour;
    if (text == "-") // minimise
        iconColour = juce::Colour (0xffe0b020); // jaune / or
    else if (text == "+") // maximise
        iconColour = juce::Colour (0xff30c030); // vert
    else if (text.equalsIgnoreCase ("x") || (text.length() == 1 && text[0] == 0x00D7)) // close (x ou ×)
        iconColour = juce::Colour (0xffe05050); // rouge
    else
        iconColour = juce::Colours::white.withAlpha (0.85f);
    if (shouldDrawButtonAsDown)
        iconColour = iconColour.darker (0.15f);
    g.setColour (iconColour);
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawText (text, button.getLocalBounds(), juce::Justification::centred, true);
}

void ModernLookAndFeel::drawDocumentWindowTitleBar (juce::DocumentWindow& window, juce::Graphics& g,
                                                    int w, int h, int titleSpaceX, int titleSpaceW,
                                                    const juce::Image* icon, bool drawTitleTextOnLeft)
{
    juce::ignoreUnused (icon, drawTitleTextOnLeft, w, titleSpaceX, titleSpaceW);
    // Fond uniquement : logo + titre sont dans la 2e barre (MainComponent)
    g.fillAll (juce::Colour (0xff0f0f11));
}

void ModernLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float minSliderPos, float maxSliderPos,
                                         const juce::Slider::SliderStyle style, juce::Slider& slider)
{
    if (style == juce::Slider::LinearVertical)
    {
        auto trackWidth = 4.0f;
        auto area = juce::Rectangle<float> ((float)x, (float)y, (float)width, (float)height);
        auto center = area.getCentreX();
        
        // Track: rgba(160,160,184,0.12)
        g.setColour (juce::Colour (160, 160, 184).withAlpha (0.12f));
        g.fillRoundedRectangle (center - trackWidth * 0.5f, (float)y, trackWidth, (float)height, trackWidth * 0.5f);
        
        // Fill: gradient vertical #ff6b35 -> #ff8c5a
        auto fillRect = juce::Rectangle<float> (center - trackWidth * 0.5f, sliderPos, trackWidth, (float)height - (sliderPos - (float)y));
        juce::ColourGradient grad (juce::Colour (0xffff6b35), 0, (float)height + (float)y,
                                  juce::Colour (0xffff8c5a), 0, (float)y, false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (fillRect, trackWidth * 0.5f);
        
        // Thumb (16x24px rounded)
        float thumbW = 16.0f;
        float thumbH = 24.0f;

        // Gérer l'animation de survol pour le pouce du slider
        juce::Component* compPtr = &slider;
        HoverAnimationState& state = activeHoverAnimations.getReference (compPtr); // Get or create

        bool isHover = slider.isMouseOverOrDragging();
        float targetScale = isHover ? (1.0f + hoverOvershootFactor) : 1.0f;

        if (state.targetScale != targetScale)
        {
            state.targetScale = targetScale;
            state.startTime = juce::Time::getMillisecondCounterHiRes();
        }
        float currentScale = (state.startTime != 0) ? state.currentScale : state.targetScale;

        // Appliquer la transformation d'échelle centrée pour le pouce
        juce::Graphics::ScopedSaveState savedState (g);
        juce::Rectangle<float> scaledThumbBounds (center - thumbW * 0.5f, sliderPos - thumbH * 0.5f, thumbW, thumbH);
        scaledThumbBounds = scaledThumbBounds.expanded ((thumbW * currentScale - thumbW) * 0.5f, (thumbH * currentScale - thumbH) * 0.5f);
        g.addTransform (juce::AffineTransform::scale (currentScale, currentScale, scaledThumbBounds.getCentreX(), scaledThumbBounds.getCentreY()));

        juce::Rectangle<float> thumbBounds (center - thumbW * 0.5f, sliderPos - thumbH * 0.5f, thumbW, thumbH);
        
        // Shadow & Glow
        if (isHover)
        {
            g.setColour (juce::Colour (255, 107, 53).withAlpha (0.3f));
            g.fillRoundedRectangle (thumbBounds.expanded (6.0f), 6.0f);
        }
        
        // Box-shadow 0 2px 8px rgba(255,107,53,0.4)
        g.setColour (juce::Colour (255, 107, 53).withAlpha (0.4f));
        g.fillRoundedRectangle (thumbBounds.translated (0, 2).expanded (2.0f), 6.0f);

        // Background #ff8c5a
        g.setColour (juce::Colour (0xffff8c5a));
        g.fillRoundedRectangle (thumbBounds, 6.0f);
        
        // Border 2px #ff6b35
        g.setColour (juce::Colour (0xffff6b35));
        g.drawRoundedRectangle (thumbBounds.reduced (0.5f), 6.0f, 2.0f);

        // Micro-biseaux pour le pouce du slider
        g.setColour(juce::Colour(0xffffffff).withAlpha(0.12f)); // Top border
        g.fillRect(thumbBounds.getX(), thumbBounds.getY(), thumbBounds.getWidth(), 1.0f);
        g.setColour(juce::Colour(0xff000000).withAlpha(0.4f)); // Bottom border
        g.fillRect(thumbBounds.getX(), thumbBounds.getBottom() - 1.0f, thumbBounds.getWidth(), 1.0f);
    }
    else if (style == juce::Slider::LinearHorizontal)
    {
        auto trackHeight = 4.0f;
        auto area = juce::Rectangle<float> ((float)x, (float)y, (float)width, (float)height);
        auto centerY = area.getCentreY();
        
        // Track: rgba(160,160,184,0.12)
        g.setColour (juce::Colour (160, 160, 184).withAlpha (0.12f));
        g.fillRoundedRectangle ((float)x, centerY - trackHeight * 0.5f, (float)width, trackHeight, trackHeight * 0.5f);
        
        // Fill: gradient horizontal #ff6b35 -> #ff8c5a
        auto fillRect = juce::Rectangle<float> ((float)x, centerY - trackHeight * 0.5f, sliderPos - (float)x, trackHeight);
        juce::ColourGradient grad (juce::Colour (0xffff6b35), (float)x, 0,
                                  juce::Colour (0xffff8c5a), sliderPos, 0, false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (fillRect, trackHeight * 0.5f);
        
        // Thumb (24x16px rounded for horizontal)
        float thumbW = 24.0f;
        float thumbH = 16.0f;

        // Gérer l'animation de survol pour le pouce du slider
        juce::Component* compPtr = &slider;
        HoverAnimationState& state = activeHoverAnimations.getReference (compPtr); // Get or create
        
        bool isHover = slider.isMouseOverOrDragging();
        float targetScale = isHover ? (1.0f + hoverOvershootFactor) : 1.0f;

        if (state.targetScale != targetScale)
        {
            state.targetScale = targetScale;
            state.startTime = juce::Time::getMillisecondCounterHiRes();
        }
        float currentScale = (state.startTime != 0) ? state.currentScale : state.targetScale;

        // Appliquer la transformation d'échelle centrée pour le pouce
        juce::Graphics::ScopedSaveState savedState (g);
        juce::Rectangle<float> scaledThumbBounds (sliderPos - thumbW * 0.5f, centerY - thumbH * 0.5f, thumbW, thumbH);
        scaledThumbBounds = scaledThumbBounds.expanded ((thumbW * currentScale - thumbW) * 0.5f, (thumbH * currentScale - thumbH) * 0.5f);
        g.addTransform (juce::AffineTransform::scale (currentScale, currentScale, scaledThumbBounds.getCentreX(), scaledThumbBounds.getCentreY()));

        juce::Rectangle<float> thumbBounds (sliderPos - thumbW * 0.5f, centerY - thumbH * 0.5f, thumbW, thumbH);
        
        // Shadow & Glow
        if (isHover)
        {
            g.setColour (juce::Colour (255, 107, 53).withAlpha (0.3f));
            g.fillRoundedRectangle (thumbBounds.expanded (6.0f), 6.0f);
        }
        
        // Box-shadow 0 2px 8px rgba(255,107,53,0.4)
        g.setColour (juce::Colour (255, 107, 53).withAlpha (0.4f));
        g.fillRoundedRectangle (thumbBounds.translated (0, 2).expanded (2.0f), 6.0f);

        // Background #ff8c5a
        g.setColour (juce::Colour (0xffff8c5a));
        g.fillRoundedRectangle (thumbBounds, 6.0f);
        
        // Border 2px #ff6b35
        g.setColour (juce::Colour (0xffff6b35));
        g.drawRoundedRectangle (thumbBounds.reduced (0.5f), 6.0f, 2.0f);

        // Micro-biseaux pour le pouce du slider
        g.setColour(juce::Colour(0xffffffff).withAlpha(0.12f)); // Top border
        g.fillRect(thumbBounds.getX(), thumbBounds.getY(), thumbBounds.getWidth(), 1.0f);
        g.setColour(juce::Colour(0xff000000).withAlpha(0.4f)); // Bottom border
        g.fillRect(thumbBounds.getX(), thumbBounds.getBottom() - 1.0f, thumbBounds.getWidth(), 1.0f);
    }
    else
    {
        juce::LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, minSliderPos, maxSliderPos, style, slider);
    }
}

void ModernLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
                                         juce::Slider& slider)
{
    // Gérer l'animation de survol pour le rotary slider
    juce::Component* compPtr = &slider;
    HoverAnimationState& state = activeHoverAnimations.getReference (compPtr); // Get or create

    float targetScale = slider.isMouseOverOrDragging() ? (1.0f + hoverOvershootFactor) : 1.0f;

    if (state.targetScale != targetScale)
    {
        state.targetScale = targetScale;
        state.startTime = juce::Time::getMillisecondCounterHiRes();
    }
    float currentScale = (state.startTime != 0) ? state.currentScale : state.targetScale;

    // Appliquer la transformation d'échelle centrée pour tout le rotary slider
    juce::Graphics::ScopedSaveState savedState (g);
    juce::Rectangle<float> originalArea = juce::Rectangle<float> ((float)x, (float)y, (float)width, (float)height);
    juce::AffineTransform scaleTransform = juce::AffineTransform::scale (currentScale, currentScale, originalArea.getCentreX(), originalArea.getCentreY());
    g.addTransform (scaleTransform);

    auto area = originalArea.reduced (2.0f * currentScale);
    auto radius = juce::jmin (area.getWidth(), area.getHeight()) / 2.0f;
    auto centerX = area.getCentreX();
    auto centerY = area.getCentreY();
    auto angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
    
    // 1. Cercle base: rgba(26,26,38,0.8)
    g.setColour (juce::Colour (26, 26, 38).withAlpha (0.8f));
    g.fillEllipse (centerX - radius, centerY - radius, radius * 2.0f, radius * 2.0f);
    
    // 2. Ring track: rgba(160,160,184,0.15) width 4px
    float trackWidth = 4.0f;
    juce::Path trackPath;
    trackPath.addCentredArc (centerX, centerY, radius - trackWidth, radius - trackWidth, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (juce::Colour (160, 160, 184).withAlpha (0.15f));
    g.strokePath (trackPath, juce::PathStrokeType (trackWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    
    // 3. Ring value: gradient shift towards red if value high, towards cyan if low
    float valueWidth = 6.0f;
    juce::Path valuePath;
    valuePath.addCentredArc (centerX, centerY, radius - trackWidth, radius - trackWidth, 0.0f, rotaryStartAngle, angle, true);
    
    // Interpolation des couleurs selon l'intensité (sliderPosProportional)
    auto cyanCol = juce::Colour (0xff00e5ff);  // Cyan vibrant
    auto orangeCol = juce::Colour (0xffff8c5a); // Orange central
    auto redCol = juce::Colour (0xffff1744);    // Rouge vibrant
    
    juce::Colour baseColor;
    if (sliderPosProportional < 0.5f)
        baseColor = cyanCol.interpolatedWith (orangeCol, sliderPosProportional * 2.0f);
    else
        baseColor = orangeCol.interpolatedWith (redCol, (sliderPosProportional - 0.5f) * 2.0f);

    juce::ColourGradient grad (baseColor.withMultipliedBrightness (0.9f), centerX - radius, centerY + radius,
                              baseColor.withMultipliedBrightness (1.2f), centerX + radius, centerY - radius, false);
    
    g.setGradientFill (grad);
    g.strokePath (valuePath, juce::PathStrokeType (valueWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    
    // --- Graduation Ticks & Labels ---
    float tickRadius = radius + 4.0f;
    float labelRadius = radius + 14.0f;
    g.setFont (labelFont.withHeight(10.0f));

    for (int i = 0; i <= 5; ++i)
    {
        float pct = i * 0.2f;
        float ang = rotaryStartAngle + pct * (rotaryEndAngle - rotaryStartAngle);
        float cosA = std::cos (ang - juce::MathConstants<float>::halfPi);
        float sinA = std::sin (ang - juce::MathConstants<float>::halfPi);

        g.setColour (juce::Colours::white.withAlpha (0.3f));
        g.drawLine (centerX + tickRadius * cosA, centerY + sinA * tickRadius,
                    centerX + (tickRadius + 2.0f) * cosA, centerY + sinA * (tickRadius + 2.0f), 1.5f);
    }

    float keyPcts[] = { 0.0f, 0.5f, 1.0f };
    auto range = slider.getRange();
    for (int k = 0; k < 3; ++k)
    {
        juce::String labelText;
        if (k == 0) labelText = juce::String (range.getStart(), 1);
        else if (k == 1) labelText = juce::String ((range.getStart() + range.getEnd()) * 0.5, 1);
        else labelText = juce::String (range.getEnd(), 0);

        float ang = rotaryStartAngle + keyPcts[k] * (rotaryEndAngle - rotaryStartAngle);
        float cosA = std::cos (ang - juce::MathConstants<float>::halfPi);
        float sinA = std::sin (ang - juce::MathConstants<float>::halfPi);

        g.setColour (juce::Colours::white.withAlpha (0.5f));
        juce::Rectangle<float> labelArea (0, 0, 24, 10);
        labelArea.setCentre (centerX + labelRadius * cosA, centerY + labelRadius * sinA);
        g.drawText (labelText, labelArea, juce::Justification::centred, false);
    }

    // Pointer or Thumb on the knob
    if (slider.isMouseOverOrDragging())
    {
        g.setColour (juce::Colour (0xffff8c5a).withAlpha (0.2f));
        g.fillEllipse (area.expanded (2.0f));
    }
    
    // Tiny indicator dot
    float dotRadius = 2.0f;
    juce::Point<float> dotPos (centerX + (radius - 12.0f) * std::cos (angle - juce::MathConstants<float>::halfPi),
                               centerY + (radius - 12.0f) * std::sin (angle - juce::MathConstants<float>::halfPi));
    g.setColour (juce::Colours::white.withAlpha (0.8f));
    g.fillEllipse (dotPos.x - dotRadius, dotPos.y - dotRadius, dotRadius * 2.0f, dotRadius * 2.0f);

    // Micro-biseaux pour le bouton rotatif
    float bevelOffset = 0.5f; // Très léger décalage pour l'effet de biseau
    float innerRadius = radius - bevelOffset;
    float outerRadius = radius + bevelOffset;

    // Bordure supérieure (lumière)
    g.setColour(juce::Colour(0xffffffff).withAlpha(0.12f));
    juce::Path topBevelPath;
    topBevelPath.addCentredArc(centerX, centerY, innerRadius, innerRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.strokePath(topBevelPath, juce::PathStrokeType(1.0f));

    // Bordure inférieure (ombre)
    g.setColour(juce::Colour(0xff000000).withAlpha(0.4f));
    juce::Path bottomBevelPath;
    bottomBevelPath.addCentredArc(centerX, centerY, outerRadius, outerRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.strokePath(bottomBevelPath, juce::PathStrokeType(1.0f));

    // --- Value Display in Center ---
    const bool hideCenterValue = slider.getProperties().getWithDefault("hideRotaryValueText", false);
    if (! hideCenterValue)
    {
        auto valueText = juce::String (slider.getValue(), 2);

        // Value: JetBrains Mono 16px weight 600 color #e8e8f0
        g.setColour (juce::Colour (0xffe8e8f0));
        g.setFont (monoFont.withHeight(11.0f).withStyle (juce::Font::bold));
        auto valueArea = area.withSizeKeepingCentre (width, 20);
        g.drawText (valueText, valueArea, juce::Justification::centred, true);
    }
}

void ModernLookAndFeel::drawFilterIcon (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& type)
{
    if (type.isEmpty()) return;

    juce::Path p;
    juce::Colour col = juce::Colours::white;
    float w = area.getWidth();
    float h = area.getHeight();
    float x = area.getX();
    float y = area.getY();

    if (type.containsIgnoreCase ("LOW PASS") || type.containsIgnoreCase ("Low-Pass"))
    {
        p.startNewSubPath (x, y + h * 0.2f);
        p.lineTo (x + w * 0.4f, y + h * 0.2f);
        p.quadraticTo (x + w * 0.7f, y + h * 0.2f, x + w, y + h * 0.9f);
        col = juce::Colour (0xff00e676); // Green
    }
    else if (type.containsIgnoreCase ("HIGH PASS") || type.containsIgnoreCase ("High-Pass"))
    {
        p.startNewSubPath (x, y + h * 0.9f);
        p.quadraticTo (x + w * 0.3f, y + h * 0.2f, x + w * 0.6f, y + h * 0.2f);
        p.lineTo (x + w, y + h * 0.2f);
        col = juce::Colour (0xffff1744); // Red
    }
    else if (type.containsIgnoreCase ("NOTCH"))
    {
        p.startNewSubPath (x, y + h * 0.2f);
        p.lineTo (x + w * 0.4f, y + h * 0.2f);
        p.lineTo (x + w * 0.5f, y + h * 0.8f);
        p.lineTo (x + w * 0.6f, y + h * 0.2f);
        p.lineTo (x + w, y + h * 0.2f);
        col = juce::Colour (0xffd500f9); // Purple
    }
    else if (type.containsIgnoreCase ("BAND B1") || type.containsIgnoreCase("BAND B2"))
    {
        p.startNewSubPath (x, y + h * 0.2f);
        p.lineTo (x + w * 0.4f, y + h * 0.2f);
        p.lineTo (x + w * 0.5f, y + h * 0.8f);
        p.lineTo (x + w * 0.6f, y + h * 0.2f);
        p.lineTo (x + w, y + h * 0.2f);
        col = juce::Colour (0xff00bcd4); // Cyan
    }
    else if (type.containsIgnoreCase ("PEAKING EQ") || type.containsIgnoreCase ("Bell"))
    {
        p.startNewSubPath (x, y + h * 0.6f);
        p.lineTo (x + w * 0.3f, y + h * 0.6f);
        p.quadraticTo (x + w * 0.5f, y + h * 0.1f, x + w * 0.7f, y + h * 0.6f);
        p.lineTo (x + w, y + h * 0.6f);
        col = juce::Colour (0xffffea00); // Yellow
    }
    else if (type.containsIgnoreCase ("BAND PASS") || type.containsIgnoreCase ("Band-Pass"))
    {
        p.startNewSubPath (x, y + h * 0.9f);
        p.quadraticTo (x + w * 0.5f, y + h * 0.1f, x + w, y + h * 0.9f);
        col = juce::Colour (0xff2979ff); // Blue
    }
    else if (type.containsIgnoreCase ("Low-Shelf"))
    {
        p.startNewSubPath (x, y + h * 0.7f);
        p.quadraticTo (x + w * 0.4f, y + h * 0.7f, x + w * 0.5f, y + h * 0.3f);
        p.lineTo (x + w, y + h * 0.3f);
        col = juce::Colour (0xff00bcd4); // Cyan
    }
    else if (type.containsIgnoreCase ("High-Shelf"))
    {
        p.startNewSubPath (x, y + h * 0.3f);
        p.quadraticTo (x + w * 0.4f, y + h * 0.3f, x + w * 0.5f, y + h * 0.7f);
        p.lineTo (x + w, y + h * 0.7f);
        col = juce::Colour (0xffffab40); // Orange
    }
    else
    {
        return; // Pas d'icône pour les autres types
    }

    g.setColour (col.withAlpha (0.4f));
    g.strokePath (p, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (col);
    g.strokePath (p, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

#include "GlowEffects.h" // Pour le système de glow multi-couches

void ModernLookAndFeel::drawFocusOutline (juce::Graphics& g, juce::Component& component, const juce::Colour& colour, float thickness, float offset)
{
    if (component.getWidth() == 0 || component.getHeight() == 0) return;

    auto newTargetBounds = component.getLocalBounds().toFloat().expanded(offset);
    
    // Si le composant focusé a changé, ou si la cible est différente des bounds actuels
    if (targetFocusBounds != newTargetBounds)
    {
        targetFocusBounds = newTargetBounds; // Mettre à jour la cible
        focusAnimationStartTime = juce::Time::getMillisecondCounterHiRes(); // Démarrer l'animation

        // Si c'est la première fois ou si on sort d'une zone sans focus, snapper les bounds actuels à la cible
        if (currentFocusBounds.isEmpty() || currentFocusBounds != newTargetBounds)
        {
            currentFocusBounds = newTargetBounds;
        }
    }

    // Si l'animation est en cours, utiliser les bounds interpolés, sinon utiliser les bounds cibles
    juce::Rectangle<float> animatedBounds = (focusAnimationStartTime != 0) ? currentFocusBounds : targetFocusBounds;
    
    // 1. Dessiner l'anneau de focus
    g.setColour (colour);
    g.drawRoundedRectangle (animatedBounds, 4.0f, thickness); // Bordure arrondie de 4px

    // 2. Dessiner le glow pulsant
    juce::Path focusPath;
    focusPath.addRoundedRectangle (animatedBounds, 4.0f);

    // Interpoler le blur et l'opacité pour l'effet de pulse
    // blur: de 4px à 12px, opacité: de 0.2 à 0.6
    float currentBlur = juce::jmap (focusGlowPulse, 4.0f, 12.0f);
    float currentOpacity = juce::jmap (focusGlowPulse, 0.2f, 0.6f);
    float currentSpread = juce::jmap (focusGlowPulse, -2.0f, 2.0f); // Simuler un léger spread pulsant

    juce::Array<GlowEffects::GlowLayer> layers;
    // Inner glow (spread négatif pour contracter le chemin)
    layers.add ({ colour, currentOpacity * 0.5f, currentBlur * 0.5f, -currentSpread * 0.5f }); // Moins intense
    // Mid glow (spread 0, blur plus prononcé)
    layers.add ({ colour, currentOpacity, currentBlur, 0.0f });
    // Outer glow (spread positif pour étendre le chemin)
    layers.add ({ colour, currentOpacity * 0.75f, currentBlur * 1.5f, currentSpread }); // Plus diffus

    GlowEffects::drawMultiLayerGlow (g, focusPath, layers);
}

juce::Font ModernLookAndFeel::getScoreValueFont() const
{
    return scoreValueFont;
}

juce::Font ModernLookAndFeel::getTitleFont() const
{
    return titleFont;
}

juce::Font ModernLookAndFeel::getLargeScoreFont() const
{
    return largeScoreFont;
}
