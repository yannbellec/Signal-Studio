#pragma once
#include <JuceHeader.h>

/**
    Look and Feel personnalisé pour Signal Studio.
*/
class ModernLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ModernLookAndFeel();
    
    /** ID de couleur pour le fond des boutons de la barre de titre des DocumentWindow.
     *  Permet à une fenêtre (ex. NotchWindow) de surcharger la couleur pour matcher son background. */
    static constexpr int documentWindowTitleBarButtonBgColourId = 0x2007f001;

    // UI/UX Constants
    static constexpr int gridUnit = 8;
    static constexpr int marginUnit = 4;
    static constexpr int controlHeightSmall = 32;
    static constexpr int controlHeightMedium = 40;
    static constexpr int controlHeightLarge = 48;

    // Helper methods for alignment
    static int snapToGrid (int value) { return (value / gridUnit) * gridUnit; }
    static int getMargin (int multiplier = 1) { return multiplier * marginUnit; }
    static int getControlHeight (int sizeMultiplier = 1)
    {
        if (sizeMultiplier == 1) return controlHeightSmall;
        if (sizeMultiplier == 2) return controlHeightMedium;
        if (sizeMultiplier == 3) return controlHeightLarge;
        return controlHeightSmall; // Default
    }
    void drawTabButton (juce::TabBarButton&, juce::Graphics&, bool isMouseOver, bool isMouseDown) override;
    void drawTabbedButtonBarBackground (juce::TabbedButtonBar&, juce::Graphics&) override;

    /** Fond chrome de la barre latérale (gris sombre, distinct du noir). */
    static juce::Colour getSidePanelChromeColour() noexcept { return juce::Colour (0xff16161a); }

    /** Identifiant du `TabbedComponent` latéral (onglets Fichiers / Outils). */
    static constexpr const char* sideBarTabbedComponentName = "SignalStudioSideBarTabs";
    
    // ComboBox methods
    void drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox& box) override;
    
    juce::Font getComboBoxFont (juce::ComboBox& box) override;
    juce::Font getPopupMenuFont () override;

    void drawMenuBarBackground (juce::Graphics& g, int width, int height, bool isMouseOverBar, juce::MenuBarComponent& menuBar) override;
    juce::Font getMenuBarFont (juce::MenuBarComponent&, int itemIndex, const juce::String& itemText) override;
    int getMenuBarItemWidth (juce::MenuBarComponent& menuBar, int itemIndex, const juce::String& itemText) override;

    juce::Button* createDocumentWindowButton (int buttonType) override;
    void drawDocumentWindowTitleBar (juce::DocumentWindow& window, juce::Graphics& g,
                                     int w, int h, int titleSpaceX, int titleSpaceW,
                                     const juce::Image* icon, bool drawTitleTextOnLeft) override;
    void positionDocumentWindowButtons (juce::DocumentWindow& window, int titleBarX, int titleBarY,
                                        int titleBarW, int titleBarH,
                                        juce::Button* minimiseButton, juce::Button* maximiseButton, juce::Button* closeButton,
                                        bool positionTitleBarButtonsOnLeft) override;
    void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    void drawButtonText (juce::Graphics& g, juce::TextButton& button, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    juce::Font getLabelFont (juce::Label& label) override;
    juce::Font getLabelFont(float height) const;
    juce::Font getSliderPopupFont (juce::Slider& slider) override;

    juce::Font getScoreValueFont() const;
    juce::Font getLargeScoreFont() const;
    juce::Font getMenuBarFont() const { return menuBarFont; } // Pour barre File / View / Visualizer

    void drawPopupMenuBackground (juce::Graphics& g, int width, int height) override;
    void drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area,
                            bool isSeparator, bool isActive, bool isHighlighted, bool isChecked, bool hasSubMenu,
                            const juce::String& text, const juce::String& shortcutKeyText,
                            const juce::Drawable* icon, const juce::Colour* textColour) override;

    void getIdealPopupMenuItemSize (const juce::String&, bool, int, int&, int&) override;

    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           const juce::Slider::SliderStyle, juce::Slider&) override;

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;

    /**
     * @brief Dessine l'anneau de focus avec un offset et un glow pulsant.
     * @param g Le contexte graphique.
     * @param component Le composant à dessiner le focus.
     * @param colour La couleur de l'anneau de focus (cyan).
     * @param thickness L'épaisseur de l'anneau.
     * @param offset L'offset de l'anneau par rapport au bord du composant.
     */
           void drawFocusOutline (juce::Graphics& g, juce::Component& component, const juce::Colour& colour, float thickness, float offset);

           juce::Font getTitleFont() const; // Public getter for titleFont

       private:
    // Pour l'animation du glow de focus
    class FocusAnimationTimer : public juce::Timer
    {
    public:
        FocusAnimationTimer(ModernLookAndFeel& owner) : lookAndFeel(owner) {}
        void timerCallback() override { lookAndFeel.animateLookAndFeelUpdates(); }
    private:
        ModernLookAndFeel& lookAndFeel;
    };
    
    friend class FocusAnimationTimer; // Permet au timer d'accéder aux méthodes privées

    FocusAnimationTimer focusAnimationTimer {*this};
    float focusGlowPulse = 0.0f; // 0.0 à 1.0 pour l'animation du pulse

    juce::Rectangle<float> currentFocusBounds;
    juce::Rectangle<float> targetFocusBounds;
    juce::uint32 focusAnimationStartTime = 0;
    static constexpr float focusAnimationDuration = 120.0f; // 120ms pour micro-animations

    // Animation de hover
    struct HoverAnimationState
    {
        float currentScale = 1.0f;
        float targetScale = 1.0f;
        juce::uint32 startTime = 0;
    };
    juce::HashMap<juce::Component*, HoverAnimationState> activeHoverAnimations;

    static constexpr float hoverSpringStiffness = 400.0f;
    static constexpr float hoverSpringDamping = 30.0f;
    static constexpr float hoverTransitionDuration = 0.2f; // 200ms
    static constexpr float hoverOvershootFactor = 0.02f; // 2% overshoot

    void animateLookAndFeelUpdates(); // Méthode pour mettre à jour toutes les animations du look and feel (glow et hover)

    void drawFilterIcon (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& type);

    // Polices personnalisées
    juce::Font mainFont;
    juce::Font titleFont;
    juce::Font labelFont;
    juce::Font monoFont;
    juce::Font scoreValueFont;
    juce::Font largeScoreFont; // Nouvelle police pour le grand score numérique
    juce::Font menuBarFont;      // Barre File / View / Visualizer : même style que titre (sans-serif 12pt)
    juce::Font windowTitleFont; // "Signal Studio" en barre : serif, harmonieuse

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModernLookAndFeel)
};


