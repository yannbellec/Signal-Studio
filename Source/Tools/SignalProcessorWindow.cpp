#include "SignalProcessorWindow.h"
#include "SignalProcessorLayout.h" // Inclure pour le système de grille
#include "SignalVisualizerTab.h" // Inclure le nouvel onglet de visualisation

//==============================================================================

//==============================================================================

SignalProcessorWindow::ContentComponent::ContentComponent(const juce::String& name, Recording* initialRecording)
    : toolName(name),
      tabs(juce::TabbedButtonBar::TabsAtTop), // Initialize tabs first
      mainTabContent(), // Initialiser le conteneur de l'onglet principal
      visualizerTabContent(initialRecording) // Initialiser l'onglet de visualisation avec l'enregistrement initial
{
    setLookAndFeel(&modernLookAndFeel);
    startTimerHz(15); // Réduit à 15 Hz pour améliorer les performances
    updateBackgroundSnapshot();
    generateNoiseTexture(); // Générer la texture de bruit au démarrage
    generateFilmGrainTexture(); // Générer la texture de film grain au démarrage
    filmGrainPhase = 0.0f; // Initialiser la phase du grain filmique

    // Ajout des onglets
    tabs.addTab("Overview", SignalProcessorColours::panels(), &mainTabContent, true); // Contenu de l'onglet "Overview"
    tabs.addTab("Visualizer", SignalProcessorColours::panels(), &visualizerTabContent, true); // Contenu de l'onglet "Visualizer"
    tabs.setTabBarDepth(SignalProcessorLayout::getStandardHeight(SignalProcessorLayout::ControlSizeType::Medium) + 4); // Hauteur de la barre d'onglets
    tabs.setIndent(0); tabs.setOutline(0);
    addAndMakeVisible(tabs);

    // Initialiser l'état de chargement
    isLoading = true;
    revealProgress = 0.0f;

    // Ajouter les composants à révéler progressivement (maintenant enfants de mainTabContent)
    visibleComponents.push_back(&mainTabContent.testContainer);
    visibleComponents.push_back(&mainTabContent.testLevelMeter);
    visibleComponents.push_back(&mainTabContent.testCircularTrack);

    // Cacher initialement les composants pour la révélation progressive
    for (auto* comp : visibleComponents)
        comp->setAlpha(0.0f);

    mainTabContent.testPlaceholder.setAlpha(1.0f); // S'assurer que le placeholder est visible au début
}

SignalProcessorWindow::ContentComponent::~ContentComponent()
{
    setLookAndFeel(nullptr);
    stopTimer();
}

void SignalProcessorWindow::ContentComponent::paint(juce::Graphics& g)
{
    // Dessiner le snapshot de l'arrière-plan flou
    if (backgroundSnapshot.isValid())
    {
        g.drawImageAt(backgroundSnapshot, 0, 0);
    }
    else
    {
        // Dessiner un fond simple si le snapshot n'est pas prêt
        g.setColour(SignalProcessorColours::background());
        g.fillAll();
    }

    // Bordure avec couleur secondaire
    auto bounds = getLocalBounds().toFloat();
    g.setColour(SignalProcessorColours::secondaryWithAlpha(100));
    g.drawRoundedRectangle(bounds.reduced(1), 4.0f, 1.0f);

    // Dessiner la texture de bruit superposée
    if (noiseTexture.isValid())
    {
        g.setOpacity(1.0f); // L'opacité est déjà encodée dans la texture
        g.drawImageAt(noiseTexture, 0, 0);
    }

    // Dessiner les scanlines ultra-fines
    g.setColour(juce::Colour::fromFloatRGBA(1.0f, 1.0f, 1.0f, 0.02f)); // Opacité 0.02
    for (float y = 0.5f; y < getHeight(); y += 3.0f)
    {
        g.drawLine(0.0f, y, (float)getWidth(), y, 0.5f); // 0.5px height
    }

    // Dessiner le grain filmique animé
    if (filmGrainTexture.isValid())
    {
        juce::Graphics::ScopedSaveState gssGrain(g);
        g.setOpacity(1.0f);
        // Décaler la texture pour simuler l'animation
        g.drawImageAt(filmGrainTexture, static_cast<int>(filmGrainPhase * getWidth()), 0);
        g.drawImageAt(filmGrainTexture, static_cast<int>(filmGrainPhase * getWidth()) - getWidth(), 0); // Pour le wrapping
    }

    // Dessiner le placeholder si en état de chargement
    if (isLoading)
    {
        mainTabContent.testPlaceholder.paint(g); // Dessiner le placeholder par-dessus tout
    }
}

void SignalProcessorWindow::ContentComponent::resized()
{
    needsSnapshotUpdate = true; // L'arrière-plan doit être mis à jour si la taille change
    generateNoiseTexture(); // Régénérer la texture de bruit si la taille change
    generateFilmGrainTexture(); // Régénérer la texture de film grain si la taille change

    tabs.setBounds(getLocalBounds()); // Les onglets prennent toute la place

    auto tabContentArea = getLocalBounds();
    tabContentArea.removeFromTop(tabs.getTabBarDepth()); // Enlève la hauteur de la barre d'onglets

    // Note: The components within mainTabContent are resized by its own resized() method.
}

void SignalProcessorWindow::ContentComponent::timerCallback()
{
    if (needsSnapshotUpdate)
    {
        updateBackgroundSnapshot();
    }

    // Animer le grain filmique lentement
    filmGrainPhase += 0.005f; // Vitesse d'animation (ajuster au besoin)
    if (filmGrainPhase > 1.0f) // Remettre à zéro pour une boucle continue
        filmGrainPhase -= 1.0f;

    // Animer la révélation progressive si en état de chargement
    if (isLoading)
    {
        revealProgress += 0.01f; // Vitesse de révélation (ajuster au besoin)
        revealProgress = juce::jlimit(0.0f, 1.0f, revealProgress);

        // Révéler les composants progressivement
        float sectionProgress = 1.0f / (float)visibleComponents.size();
        for (size_t i = 0; i < visibleComponents.size(); ++i)
        {
            float startReveal = i * sectionProgress;
            float endReveal = (i + 1) * sectionProgress;
            float currentSectionProgress = juce::jmap(revealProgress, startReveal, endReveal, 0.0f, 1.0f);
            currentSectionProgress = juce::jlimit(0.0f, 1.0f, currentSectionProgress);

            // Utiliser une courbe d'easing pour la transition d'opacité
            float easedAlpha = 0.5f - (std::cos (currentSectionProgress * juce::MathConstants<float>::pi) * 0.5f); // Smooth step 0.0 -> 1.0
            visibleComponents[i]->setAlpha(easedAlpha);
        }

        // Animer la disparition du placeholder
        mainTabContent.testPlaceholder.setAlpha(1.0f - revealProgress);

        if (revealProgress >= 1.0f)
        {
            isLoading = false; // Fin du chargement
            mainTabContent.testPlaceholder.setVisible(false); // Cacher complètement le placeholder
            for (auto* comp : visibleComponents)
                comp->setAlpha(1.0f); // S'assurer que tous les composants sont entièrement visibles
        }
    }

    // Mettre à jour le CircularTrack avec le score de santé global
    // Ne repaint() que si quelque chose a changé ou si on est en train de charger
    bool needsRepaint = isLoading || needsSnapshotUpdate;
    
    if (needsRepaint && isVisible())
    {
    repaint();
    }
}

bool SignalProcessorWindow::ContentComponent::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::tabKey)
    {
        if (juce::Component::getCurrentlyFocusedComponent() == &mainTabContent.skipLinkButton)
        {
            mainTabContent.skipLinkButton.triggerClick(); // Activer le skip link
            return true; // Clé gérée
        }
        else if (! juce::Component::getCurrentlyFocusedComponent())
        {
            // Si aucun composant n'a le focus, donner le focus au skip link
            mainTabContent.skipLinkButton.grabKeyboardFocus();
            return true;
        }
    }
    return false; // Laisser JUCE gérer la touche si ce n'est pas le tab ou si non géré ici
}

void SignalProcessorWindow::ContentComponent::setGlobalHealthScore(float score)
{
    mainTabContent.testCircularTrack.setProgress(score / 100.0f); // Le CircularTrack attend une valeur entre 0.0 et 1.0
}

void SignalProcessorWindow::ContentComponent::setRecording(Recording* newRecording)
{
    currentRecording = newRecording;
    visualizerTabContent.setRecording(newRecording); // Passer l'enregistrement au nouvel onglet

    if (currentRecording)
    {
        // Mettre à jour le CircularTrack avec le score du nouveau recording
        mainTabContent.testCircularTrack.setProgress(currentRecording->globalHealthScore / 100.0f);
    }
    else
    {
        // Réinitialiser le CircularTrack si aucun enregistrement n'est chargé
        mainTabContent.testCircularTrack.setProgress(0.0f);
    }
    repaint();
}

void SignalProcessorWindow::ContentComponent::updateBackgroundSnapshot()
{
    if (getWidth() == 0 || getHeight() == 0) return; // Éviter de créer des images de taille nulle

    // 1. Créer une image de la taille du composant
    backgroundSnapshot = juce::Image(juce::Image::RGB, getWidth(), getHeight(), true);
    juce::Graphics g (backgroundSnapshot);

    // 2. Dessiner le background principal de la fenêtre sur cette image
    g.setColour(SignalProcessorColours::background());
    g.fillAll();

    // 3. Flou désactivé : Le flou d'arrière-plan ne peut pas être implémenté de manière performante et stable dans cet environnement JUCE.
    // Pour obtenir un flou performant, une solution basée sur des shaders OpenGL/DirectX serait requise, ou une version plus récente de JUCE.
    // La saturation est également désactivée pour la même raison.

    needsSnapshotUpdate = false;
}

void SignalProcessorWindow::ContentComponent::generateNoiseTexture()
{
    if (getWidth() == 0 || getHeight() == 0) return;

    noiseTexture = juce::Image(juce::Image::ARGB, getWidth(), getHeight(), true);
    juce::Graphics g (noiseTexture);
    juce::Random random;

    // Remplir avec un bruit subtil (1-2% d'opacité)
    for (int y = 0; y < getHeight(); ++y)
    {
        for (int x = 0; x < getWidth(); ++x)
        {
            float noise = random.nextFloat() * 0.1f; // Intensité du bruit
            juce::Colour noiseColour = juce::Colour::fromFloatRGBA(noise, noise, noise, 0.015f); // 1.5% opacity
            noiseTexture.setPixelAt(x, y, noiseColour);
        }
    }
}

void SignalProcessorWindow::ContentComponent::generateFilmGrainTexture()
{
    if (this->getWidth() == 0 || this->getHeight() == 0) return;

    this->filmGrainTexture = juce::Image(juce::Image::ARGB, this->getWidth(), this->getHeight(), true);
    juce::Graphics g (this->filmGrainTexture);
    juce::Random random;

    for (int y = 0; y < this->getHeight(); ++y)
    {
        for (int x = 0; x < this->getWidth(); ++x)
        {
            float noiseValue = random.nextFloat();
            juce::Colour grainColour = juce::Colour::fromFloatRGBA(noiseValue, noiseValue, noiseValue, 0.01f);
            this->filmGrainTexture.setPixelAt(x, y, grainColour);
        }
    }
}

//==============================================================================
SignalProcessorWindow::SignalProcessorWindow(const juce::String& name, Recording* initialRecording)
    : juce::DocumentWindow("Signal Processor", juce::Colour(0xff1B1B1E), juce::DocumentWindow::allButtons)
{
    setUsingNativeTitleBar(false);
    auto* content = new ContentComponent(name, initialRecording);
    setContentOwned(content, true);
    content->setRecording(initialRecording);
    setResizable(true, true);
    setSize(SignalProcessorLayout::snapToGrid(500.0f), SignalProcessorLayout::snapToGrid(350.0f)); // Taille de fenêtre alignée sur la grille
    centreWithSize(getWidth(), getHeight());
    
    setVisible(true);
    // Ensure window doesn't minimize when another window is opened
    setAlwaysOnTop(false);
    setWantsKeyboardFocus(false);
    // Keep window in background to prevent minimizing others
    toBack();
    setMinimised(false);
}

void SignalProcessorWindow::closeButtonPressed()
{
    if (onClose) onClose();
}

void SignalProcessorWindow::minimiseButtonPressed()
{
    setMinimised(true);
}
