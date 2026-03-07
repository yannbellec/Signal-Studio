#include "SensorHealthCheckWindow.h"
#include "SignalProcessorLayout.h" // Inclure pour le système de grille
#include "SensorHealthCheckTab.h" // Inclure le nouvel onglet de visualisation
#include "SensorHealthCheckColours.h" // Inclure le fichier de couleurs

//==============================================================================

//==============================================================================

SensorHealthCheckWindow::ContentComponent::ContentComponent(const juce::String& name, Recording* initialRecording)
    : toolName(name),
      tabs(juce::TabbedButtonBar::TabsAtTop),
      sensorHealthCheckTabContent(initialRecording ? initialRecording : localDummyRecording.get())
{
    if (initialRecording == nullptr)
    {
        localDummyRecording = std::make_unique<Recording>();
        localDummyRecording->globalHealthScore = 0.75f; // Score factice pour test

        localDummyRecording->channels.resize(64); // Simuler 64 canaux
        for (auto& channel : localDummyRecording->channels)
        {
            channel.samples.resize(100); // 100 échantillons
            for (int i = 0; i < 100; ++i)
            {
                channel.samples[i] = juce::Random::getSystemRandom().nextFloat() * 100.0f; // Valeurs aléatoires entre 0 et 100
            }
        }

        localDummyRecording->impedanceData.resize(64);
        for (int i = 0; i < 64; ++i)
        {
            localDummyRecording->impedanceData[i] = 1.0f + (juce::Random::getSystemRandom().nextFloat() * 14.0f); // Entre 1 et 15 kΩ
        }

        localDummyRecording->calculateHealthScores(); // Calculer tous les scores de santé des électrodes
        currentRecording = localDummyRecording.get();
        sensorHealthCheckTabContent.setRecording(currentRecording); // S'assurer que le tab est mis à jour
    }
    else
    {
        currentRecording = initialRecording;
    }

    setLookAndFeel(&modernLookAndFeel);
    startTimerHz(15); // Réduit à 15 Hz pour améliorer les performances
    updateBackgroundSnapshot();
    generateNoiseTexture(); // Générer la texture de bruit au démarrage
    generateFilmGrainTexture(); // Générer la texture de film grain au démarrage
    filmGrainPhase = 0.0f; // Initialiser la phase du grain filmique

    // Ajout des onglets
    tabs.addTab("Sensor Health Check", juce::Colour(0xff252528), &sensorHealthCheckTabContent, true); // Contenu de l'onglet "Sensor Health Check" avec couleur directe
    tabs.setTabBarDepth(ModernLookAndFeel::getControlHeight(2) + ModernLookAndFeel::getMargin()); // Hauteur de la barre d'onglets
    tabs.setIndent(0); tabs.setOutline(0);
    addAndMakeVisible(tabs);
    addAndMakeVisible(windowControlStrip);

    // Initialiser l'état de chargement
    isLoading = true;
    revealProgress = 0.0f;

    // Visible components are not needed here since there is no overview tab

    // Cacher initialement les composants pour la révélation progressive
}

SensorHealthCheckWindow::ContentComponent::~ContentComponent()
{
    setLookAndFeel(nullptr);
    stopTimer();
}

void SensorHealthCheckWindow::ContentComponent::paint(juce::Graphics& g)
{
    // Dessiner le snapshot de l'arrière-plan flou en premier
    if (backgroundSnapshot.isValid())
    {
        g.drawImageAt(backgroundSnapshot, 0, 0);
    }
    else
    {
        // Dessiner le fond principal de la fenêtre
        g.setColour(juce::Colour(0xff1B1B1E));
        g.fillAll();
    }

    // Dessiner la barre de titre personnalisée
    juce::Rectangle<int> titleBarBounds(0, 0, getWidth(), 48);
    g.setColour(juce::Colour(0xff0F0F11)); // Background #0F0F11
    g.fillRect(titleBarBounds);

    // Dessiner le titre
    g.setColour(juce::Colour(0xff00D9FF)); // Color #00D9FF
    g.setFont(juce::Font("Segoe UI Variable", 14.0f, juce::Font::FontStyleFlags::bold)); // Font 14px, weight 600
    g.drawText("Sensor Health Check", titleBarBounds.withLeft(ModernLookAndFeel::getMargin(4)), juce::Justification::centredLeft, true);

    // Dessiner la bordure de la fenêtre (autour de la fenêtre, pas seulement le contenu)
    auto windowBounds = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xffffffff).withAlpha(0.08f)); // Border 1px rgba(255,255,255,0.08)
    g.drawRoundedRectangle(windowBounds.reduced(0.5f), 4.0f, 1.0f); // Réduit de 0.5 pour que la bordure de 1px soit à l'intérieur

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
    }
}

void SensorHealthCheckWindow::ContentComponent::resized()
{
    needsSnapshotUpdate = true; // L'arrière-plan doit être mis à jour si la taille change
    generateNoiseTexture(); // Régénérer la texture de bruit si la taille change
    generateFilmGrainTexture(); // Régénérer la texture de film grain si la taille change

    const int titleBarHeight = 48;
    const int stripW = WindowControlStrip::getPreferredWidth();
    windowControlStrip.setBounds(getWidth() - stripW, (titleBarHeight - WindowControlStrip::buttonSize) / 2, stripW, WindowControlStrip::buttonSize);

    tabs.setBounds(getLocalBounds().withTrimmedTop(titleBarHeight)); // Les onglets sous la barre de titre

    auto tabContentArea = getLocalBounds();
    tabContentArea.removeFromTop(tabs.getTabBarDepth()); // Enlève la hauteur de la barre d'onglets

    // Note: The components within mainTabContent are resized by its own resized() method.
}

void SensorHealthCheckWindow::ContentComponent::timerCallback()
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
        // float sectionProgress = 1.0f / (float)visibleComponents.size();
        // for (size_t i = 0; i < visibleComponents.size(); ++i)
        // {
        //     float startReveal = i * sectionProgress;
        //     float endReveal = (i + 1) * sectionProgress;
        //     float currentSectionProgress = juce::jmap(revealProgress, startReveal, endReveal, 0.0f, 1.0f);
        //     currentSectionProgress = juce::jlimit(0.0f, 1.0f, currentSectionProgress);

        //     // Utiliser une courbe d'easing pour la transition d'opacité
        //     float easedAlpha = 0.5f - (std::cos (currentSectionProgress * juce::MathConstants<float>::pi) * 0.5f); // Smooth step 0.0 -> 1.0
        //     visibleComponents[i]->setAlpha(easedAlpha);
        // }

        if (revealProgress >= 1.0f)
        {
            isLoading = false; // Fin du chargement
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

bool SensorHealthCheckWindow::ContentComponent::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::tabKey)
    {
    }
    return false; // Laisser JUCE gérer la touche si ce n'est pas le tab ou si non géré ici
}

void SensorHealthCheckWindow::ContentComponent::setGlobalHealthScore(float score)
{
}

void SensorHealthCheckWindow::ContentComponent::setRecording(Recording* newRecording)
{
    currentRecording = newRecording;
    sensorHealthCheckTabContent.setRecording(newRecording); // Passer l'enregistrement au nouvel onglet

    if (currentRecording)
    {
    }
    else
    {
    }
    repaint();
}

void SensorHealthCheckWindow::ContentComponent::updateBackgroundSnapshot()
{
    if (getWidth() == 0 || getHeight() == 0) return; // Éviter de créer des images de taille nulle

    // 1. Créer une image de la taille du composant
    backgroundSnapshot = juce::Image(juce::Image::RGB, getWidth(), getHeight(), true);
    juce::Graphics g (backgroundSnapshot);

    // 2. Dessiner le background principal de la fenêtre sur cette image avec un dégradé subtil
    juce::Colour topColour = juce::Colour(0xff1B1B1E).darker(0.1f); // Un peu plus sombre en haut
    juce::Colour bottomColour = juce::Colour(0xff1B1B1E).brighter(0.1f); // Un peu plus clair en bas
    juce::ColourGradient backgroundGradient (topColour, 0.0f, 0.0f, bottomColour, 0.0f, (float)getHeight(), false);
    g.setGradientFill(backgroundGradient);
    g.fillRect(backgroundSnapshot.getBounds().toFloat());

    // 3. Flou désactivé pour l'instant en raison de problèmes de compilation/compatibilité.
    // Pour obtenir un flou performant, une solution basée sur des shaders OpenGL/DirectX serait requise,
    // ou une version plus récente de JUCE/configuration spécifique.

    needsSnapshotUpdate = false;
}

void SensorHealthCheckWindow::ContentComponent::generateNoiseTexture()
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

void SensorHealthCheckWindow::ContentComponent::generateFilmGrainTexture()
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
SensorHealthCheckWindow::SensorHealthCheckWindow(const juce::String& name, Recording* initialRecording)
    : juce::DocumentWindow("Sensor Health Check", juce::Colour(0xff1B1B1E), 0)
{
    setUsingNativeTitleBar(false);
    setTitleBarHeight(0); // Une seule barre : titre "Sensor Health Check" + boutons fenêtre dans le contenu
    auto* content = new ContentComponent(name, initialRecording);
    setContentOwned(content, true);
    setResizable(true, true);
    setSize(1200, 800);
    centreWithSize(getWidth(), getHeight());

    setVisible(true);
    setAlwaysOnTop(false);
    setWantsKeyboardFocus(false);
    toBack();
    setMinimised(false);
}

void SensorHealthCheckWindow::closeButtonPressed()
{
    if (onClose) onClose();
}

void SensorHealthCheckWindow::minimiseButtonPressed()
{
    setMinimised(true);
}
