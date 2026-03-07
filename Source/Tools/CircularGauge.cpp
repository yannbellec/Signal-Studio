#include "CircularGauge.h"
#include "SensorHealthCheckColours.h" // Inclure pour les couleurs
#include <algorithm> // Pour std::min/max
#include "AnimationCurves.h" // Pour l'animation springEase

CircularGauge::CircularGauge()
{
    addAndMakeVisible(qualityLabel);
    qualityLabel.setText(juce::String("QUALITY SCORE").toUpperCase(), juce::dontSendNotification);
    qualityLabel.setJustificationType(juce::Justification::centred);
    qualityLabel.setColour(juce::Label::textColourId, juce::Colour(0xffffffff).withAlpha(0.4f));
    qualityLabel.setFont(juce::Font("Segoe UI Variable", 12.0f, juce::Font::plain));
    // L'animation démarrera via setScore
    animatedCounterValue = 0.0f; // Initialiser la valeur du compteur
    counterStartValue = 0.0f;
    counterTargetValue = 0.0f;
    counterStartTimeMs = 0;
    counterAnimationRunning = false;
    addMouseListener(this, true); // Active le MouseListener pour ce composant
}

CircularGauge::~CircularGauge()
{
    stopTimer(); // S'assurer que le timer est arrêté au cas où
}

void CircularGauge::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    auto side = std::min(bounds.getWidth(), bounds.getHeight());
    auto drawArea = juce::Rectangle<float>(bounds.getCentreX() - side / 2.0f, bounds.getCentreY() - side / 2.0f, side, side);

    float wellRadius = 140.0f; // r="140"
    juce::Point<float> centre = drawArea.getCentre();
    juce::Point<float> wellCentre = drawArea.getCentre(); // Déclarer ici pour être toujours dans la portée

    if (loadingState)
    {
        // Dessiner l'arc animé de chargement
        juce::Path loadingArc;
        float arcLength = juce::MathConstants<float>::halfPi; // Arc de 90 degrés
        float startAngle = loadingArcAngle;
        float endAngle = loadingArcAngle + arcLength;

        loadingArc.addCentredArc(centre.getX(), centre.getY(), wellRadius, wellRadius, 0.0f, startAngle, endAngle, true);

        juce::PathStrokeType loadingStroke(24.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        g.setColour(SensorHealthCheckColours::cyanAccent.withAlpha(0.7f)); // Couleur cyan pour l'arc de chargement
        g.strokePath(loadingArc, loadingStroke);

        // Dessiner le label "Analyzing..."
        g.setColour(SensorHealthCheckColours::greyText); // Couleur du texte
        g.setFont(juce::Font("Segoe UI Variable", 14.0f, juce::Font::bold)); // Police pour "Analyzing..."
        juce::Rectangle<int> labelBounds = drawArea.toNearestInt().withCentre(juce::Point<int>(juce::roundToInt(centre.getX()), juce::roundToInt(centre.getY())));
        g.drawText("Analyzing...", labelBounds, juce::Justification::centred, true);

        return; // Ne pas dessiner le reste si en état de chargement
    }

    // TEMPORARY DEBUGGING: Force values if animations are not running
    if (!arcAnimationRunning)
    {
        animatedScore = arcTargetScore; // Assurez-vous qu'il est à la cible si l'animation est arrêtée
    }
    if (!counterAnimationRunning)
    {
        animatedCounterValue = counterTargetValue; // Assurez-vous qu'il est à la cible si l'animation est arrêtée
    }

    float lineThickness = ModernLookAndFeel::gridUnit * 2.0f; // 16px
    float radius = (drawArea.getWidth() / 2.0f) - (lineThickness / 2.0f);

    // Dégradé radial pour le remplissage
    juce::ColourGradient wellFillGradient(
        juce::Colours::white.withAlpha(0.02f), // rgba(255,255,255,0.02) centre
        wellCentre.getX(), wellCentre.getY(),
        juce::Colours::transparentWhite, // transparent
        wellCentre.getX() + wellRadius, wellCentre.getY(), true);

    g.setGradientFill(wellFillGradient);
    g.fillEllipse(wellCentre.getX() - wellRadius, wellCentre.getY() - wellRadius, wellRadius * 2.0f, wellRadius * 2.0f);

    // Contour du cercle (stroke #0F0F11 width 24)
    float wellStrokeThickness = 24.0f;
    g.setColour(SensorHealthCheckColours::titleBarBackground); // #0F0F11
    g.drawEllipse(wellCentre.getX() - wellRadius, wellCentre.getY() - wellRadius, wellRadius * 2.0f, wellRadius * 2.0f, wellStrokeThickness);

    // Simulation d'ombre interne (drawing inner shadows is tricky in JUCE, often done by overlaying blurred shapes)
    // Pour une simulation simple, on peut dessiner un cercle légèrement plus petit avec un alpha plus faible
    float innerShadowRadius = wellRadius - (wellStrokeThickness / 2.0f);
    g.setColour(juce::Colours::black.withAlpha(0.4f)); // Darker shade for shadow
    g.drawEllipse(wellCentre.getX() - innerShadowRadius, wellCentre.getY() - innerShadowRadius, innerShadowRadius * 2.0f, innerShadowRadius * 2.0f, 1.0f);

    // Track inactif (Z-layer 20: gauge/ring, au-dessus du well, en dessous de l'arc actif)
    float inactiveTrackRadius = wellRadius; // r="140"
    float inactiveTrackThickness = wellStrokeThickness; // width 24
    juce::Colour inactiveTrackColour = juce::Colour(0xff1A1A1E).withAlpha(0.4f); // #1A1A1E opacity 0.4
    
    juce::Path inactivePath;
    inactivePath.addCentredArc(centre.getX(), centre.getY(), inactiveTrackRadius, inactiveTrackRadius, 0.0f, 0.0f, juce::MathConstants<float>::twoPi); // Cercle complet

    juce::PathStrokeType inactiveStroke(inactiveTrackThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    float dashLengths[] = {4.0f, 2.0f}; // dasharray "4 2"
    inactiveStroke.createDashedStroke(inactivePath, inactivePath, dashLengths, 2); // Appliquer le motif de tirets

    g.setColour(inactiveTrackColour);
    g.strokePath(inactivePath, inactiveStroke);


    // Background track (layer 20: gauge/ring)
    g.setColour(juce::Colours::white.withAlpha(0.08f)); // Couleur de fond du cercle
    g.drawEllipse(centre.getX() - radius, centre.getY() - radius, radius * 2.0f, radius * 2.0f, lineThickness);

    // Value arc
    if (animatedScore > 0.0f)
    {
        juce::Path arcPath;
        float startAngle = -juce::MathConstants<float>::halfPi; // Start from top (-90 degrees)
        float endAngle = startAngle + (animatedScore * juce::MathConstants<float>::twoPi * 0.75f); // 0.75 du cercle pour 1.0 score
        
        // Dégradé conique (simulé par linéaire) avec 4 stops
        // Nous allons déterminer la couleur principale de l'arc en fonction du score animé,
        // puis construire le dégradé autour de cette couleur.
        juce::Colour currentArcColour = SensorHealthCheckColours::redCritical; // Default
        float scoreValue100 = animatedScore * 100.0f;

        if (scoreValue100 >= 80.0f)
        {
            currentArcColour = SensorHealthCheckColours::greenHealth;
        }
        else if (scoreValue100 >= 60.0f)
        {
            float t = (scoreValue100 - 60.0f) / 20.0f; // Normaliser entre 0 et 1
            currentArcColour = SensorHealthCheckColours::orangeWarning.interpolatedWith(SensorHealthCheckColours::yellowWarning, t);
        }
        else if (scoreValue100 >= 40.0f)
        {
            float t = (scoreValue100 - 40.0f) / 20.0f; // Normaliser entre 0 et 1
            currentArcColour = SensorHealthCheckColours::redCritical.interpolatedWith(SensorHealthCheckColours::orangeWarning, t);
        }
        else
        {
            currentArcColour = SensorHealthCheckColours::redCritical;
        }

        // Créer le dégradé conique avec des couleurs ajustées dynamiquement
        juce::ColourGradient gradient(
            currentArcColour.withAlpha(0.8f),   // Couleur avec alpha pour le début du dégradé
            centre.getX(), centre.getY() + wellRadius, // Point de départ bas
            currentArcColour.withAlpha(0.8f),   // Couleur avec alpha pour la fin du dégradé
            centre.getX(), centre.getY() - wellRadius, // Point de fin haut
            false); // Pas radial

        // Nous ajoutons des points de couleur pour un effet plus doux, sans appeler darker/lighter directement ici.
        gradient.addColour(0.0f, currentArcColour.withAlpha(0.6f)); // Plus transparent au début
        gradient.addColour(0.5f, currentArcColour.withAlpha(0.9f)); // Plus opaque au milieu
        gradient.addColour(1.0f, currentArcColour.withAlpha(0.6f)); // Plus transparent à la fin

        g.setGradientFill(gradient);

        // Calcul du dasharray/offset pour l'arc de progression (270 degrés)
        float circumference = 2.0f * juce::MathConstants<float>::pi * wellRadius; // 2πr
        float arcLength270 = circumference * 0.75f; // Arc de 270° (0.75 du cercle)

        juce::PathStrokeType activeStroke(wellStrokeThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        arcPath.addCentredArc(centre.getX(), centre.getY(), wellRadius, wellRadius, 0.0f, startAngle, endAngle, true);
        
        // Dessiner l'arc de progression
        g.strokePath(arcPath, activeStroke);

        // Multi-layer glow sur arc
        juce::Colour glowColour = currentArcColour; // Utiliser la couleur dynamique de l'arc

        // Créer un Path rempli à partir de l'arc tracé pour les ombres
        juce::Path strokedArcPath;
        activeStroke.createStrokedPath(strokedArcPath, arcPath);
        
        // Glow layer 1: blur 6, opacity 0.8
        juce::DropShadow shadow1 ({glowColour.withAlpha(0.8f), 6, {0, 0}});
        shadow1.drawForPath(g, strokedArcPath);

        // Glow layer 2: blur 16, opacity 0.5
        juce::DropShadow shadow2 ({glowColour.withAlpha(0.5f), 16, {0, 0}});
        shadow2.drawForPath(g, strokedArcPath);

        // Glow layer 3: blur 32, opacity 0.3
        juce::DropShadow shadow3 ({glowColour.withAlpha(0.3f), 32, {0, 0}});
        shadow3.drawForPath(g, strokedArcPath);
    }

    // Graduations: 24 rectangles 2x6px espacés 15° rayon 165px, fill rgba(255,255,255,0.15)
    g.setColour(juce::Colour(0xffffffff).withAlpha(0.15f));
    float graduationRadius = 165.0f;
    float graduationWidth = 2.0f;
    float graduationHeight = 6.0f;
    float angleIncrement = juce::MathConstants<float>::pi / 12.0f; // 15 degrees in radians (360 / 24 = 15)

    for (int i = 0; i < 24; ++i)
    {
        float currentAngle = -juce::MathConstants<float>::halfPi + (i * angleIncrement); // Start at -90 deg (top)

        // Calculate the center of the graduation rectangle
        float gradCenterX = centre.getX() + (graduationRadius * std::cos(currentAngle));
        float gradCenterY = centre.getY() + (graduationRadius * std::sin(currentAngle));

        // Create the rectangle, centered around its calculated position
        juce::Rectangle<float> graduationRect (gradCenterX - graduationWidth / 2.0f,
                                               gradCenterY - graduationHeight / 2.0f,
                                               graduationWidth,
                                               graduationHeight);

        // Apply rotation to align the rectangle radially
        g.saveState();
        g.addTransform(juce::AffineTransform::rotation(currentAngle + juce::MathConstants<float>::halfPi, gradCenterX, gradCenterY));
        g.fillRect(graduationRect);
        g.restoreState();
    }

    // LED status: circle r="5" cy="30", fill selon score, box-shadow glow, pulse si <40
    float ledRadius = 5.0f;
    // La position Y doit être relative au haut du composant, pas au centre du drawArea.
    // Pour cy="30" dans un viewBox 360x360, si le drawArea est centré,
    // la position Y relative au top du drawArea est (drawArea.getHeight() / 2) - 180 + 30 = -150 + 30 = -120 par rapport au centre
    // ou plus simplement : drawArea.getY() + 30.0f
    float ledYPosition = drawArea.getY() + 30.0f; 
    juce::Point<float> ledCentre = juce::Point<float>(centre.getX(), ledYPosition);

    // Déterminer la couleur de la LED
    juce::Colour ledColour;
    float scoreValue100Led = animatedCounterValue * 100.0f; // Utiliser animatedCounterValue pour la LED

    if (scoreValue100Led >= 80.0f)
        ledColour = SensorHealthCheckColours::greenHealth;
    else if (scoreValue100Led >= 60.0f)
        ledColour = SensorHealthCheckColours::orangeWarning.interpolatedWith(SensorHealthCheckColours::yellowWarning, (scoreValue100Led - 60.0f) / 20.0f);
    else if (scoreValue100Led >= 40.0f)
        ledColour = SensorHealthCheckColours::redCritical.interpolatedWith(SensorHealthCheckColours::orangeWarning, (scoreValue100Led - 40.0f) / 20.0f);
    else
        ledColour = SensorHealthCheckColours::redCritical;

    // Dessiner la LED
    g.setColour(ledColour);
    g.fillEllipse(ledCentre.getX() - ledRadius, ledCentre.getY() - ledRadius, ledRadius * 2.0f, ledRadius * 2.0f);

    // Box-shadow glow pour la LED
    juce::DropShadow ledShadow({ledColour, 8, {0, 0}}); // Blur 8px, décalage 0,0
    juce::Path ledPath;
    ledPath.addEllipse(ledCentre.getX() - ledRadius, ledCentre.getY() - ledRadius, ledRadius * 2.0f, ledRadius * 2.0f);
    ledShadow.drawForPath(g, ledPath);

    // Animation de pulsation si score < 40
    if (scoreValue100Led < 40.0f)
    {
        // Dessiner un second cercle pour l'effet de pulsation
        juce::Colour pulseColour = ledColour.withAlpha(pulseAlpha);
        g.setColour(pulseColour);
        g.fillEllipse(ledCentre.getX() - (ledRadius + pulseAlpha * 5.0f),
                      ledCentre.getY() - (ledRadius + pulseAlpha * 5.0f),
                      (ledRadius + pulseAlpha * 5.0f) * 2.0f,
                      (ledRadius + pulseAlpha * 5.0f) * 2.0f);
    }

    // Display score percentage (Layer 30: controls/text)
    if (displayBreakdown)
    {
        // Afficher la répartition (impedance, noise, artifacts)
        g.setColour(SensorHealthCheckColours::greyText); // Couleur du texte
        g.setFont(juce::Font("Segoe UI Variable", 11.0f, juce::Font::plain)); // Police pour les valeurs

        juce::Rectangle<int> textBounds = drawArea.toNearestInt();
        int yOffset = -20; // Position initiale pour le premier élément

        juce::String impedanceText = "Impedance: " + juce::String(juce::roundToInt(impedancePercentage * 100)) + "%";
        g.drawText(impedanceText, textBounds.withY(textBounds.getCentreY() + yOffset), juce::Justification::centred, true);

        yOffset += 15; // Espacement
        juce::String noiseText = "Noise: " + juce::String(juce::roundToInt(noisePercentage * 100)) + "%";
        g.drawText(noiseText, textBounds.withY(textBounds.getCentreY() + yOffset), juce::Justification::centred, true);

        yOffset += 15; // Espacement
        juce::String artifactsText = "Artifacts: " + juce::String(juce::roundToInt(artifactsPercentage * 100)) + "%";
        g.drawText(artifactsText, textBounds.withY(textBounds.getCentreY() + yOffset), juce::Justification::centred, true);
    }
    else
    {
        int scorePercentage = juce::roundToInt(animatedCounterValue * 100.0f); // Utiliser animatedCounterValue
        juce::String scoreText = juce::String(scorePercentage);

        // Choisir la couleur dynamiquement
        juce::Colour scoreColour;
        float scoreValue100 = animatedCounterValue * 100.0f; // Utiliser animatedCounterValue

        if (scoreValue100 >= 80.0f)
            scoreColour = SensorHealthCheckColours::greenHealth; // Vert
        else if (scoreValue100 >= 60.0f)
            scoreColour = SensorHealthCheckColours::orangeWarning.interpolatedWith(SensorHealthCheckColours::yellowWarning, (scoreValue100 - 60.0f) / 20.0f); // Vert -> Jaune
        else if (scoreValue100 >= 40.0f)
            scoreColour = SensorHealthCheckColours::redCritical.interpolatedWith(SensorHealthCheckColours::orangeWarning, (scoreValue100 - 40.0f) / 20.0f); // Jaune -> Orange
        else
            scoreColour = SensorHealthCheckColours::redCritical; // Rouge

        g.setColour(scoreColour); // Couleur dynamique
        g.setFont(static_cast<ModernLookAndFeel&>(getLookAndFeel()).getLargeScoreFont()); // Nouvelle police

        // Positionnement du texte (simulant x="180" y="185" dans un viewBox 360x360)
        // Le drawArea est déjà centré, donc centre.getX() est l'équivalent de 180.
        // Pour y="185", on ajoute un léger décalage vers le bas par rapport au centre.
        float textYOffset = 5.0f; // Ajustement basé sur 185 - 180 = 5
        juce::Rectangle<int> textBounds = drawArea.toNearestInt().withCentre(juce::Point<int>(juce::roundToInt(centre.getX()), juce::roundToInt(centre.getY() + textYOffset)));

        g.drawText(scoreText, textBounds, juce::Justification::centred, true);
    }


    // Reflet spéculaire: arc blanc opacity 0.08 top-left 25° span
    float specularRadius = wellRadius; // Utiliser le même rayon que le well/arc
    float specularArcStartAngle = juce::MathConstants<float>::pi * 0.7f; // Environ 126 degrés (top-left)
    float specularArcEndAngle = specularArcStartAngle + (juce::MathConstants<float>::twoPi / (360.0f / 25.0f)); // 25 degrés
    float specularArcThickness = wellStrokeThickness; // Même épaisseur que l'arc principal

    juce::Path specularPath;
    // L'arc sera tracé en haut à gauche
    specularPath.addCentredArc(centre.getX(), centre.getY(), 
                               specularRadius, specularRadius, 
                               0.0f, // pas de rotation supplémentaire
                               specularArcStartAngle, specularArcEndAngle, 
                               true); // dessiner dans le sens horaire

    g.setColour(juce::Colours::white.withAlpha(0.08f));
    juce::PathStrokeType specularStroke(specularArcThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.strokePath(specularPath, specularStroke);

    // Zones danger overlay: pattern diagonal rouge si <40, dots orange si 40-60
    float scoreForOverlay = animatedCounterValue * 100.0f; // Utiliser animatedCounterValue pour les overlays
    if (scoreForOverlay < 40.0f)
    {
        // Pattern diagonal rouge
        g.setColour(SensorHealthCheckColours::redCritical.withAlpha(0.2f)); // Rouge transparent
        for (float x = -wellRadius; x < wellRadius; x += 10.0f) // Espacement des diagonales
        {
            g.drawLine(centre.getX() + x - wellRadius, centre.getY() - wellRadius,
                       centre.getX() + x + wellRadius, centre.getY() + wellRadius, 2.0f); // Épaisseur 2px
        }
    }
    else if (scoreForOverlay >= 40.0f && scoreForOverlay < 60.0f)
    {
        // Pattern dots orange
        g.setColour(SensorHealthCheckColours::orangeWarning.withAlpha(0.2f)); // Orange transparent
        float dotRadius = 2.0f;
        float dotSpacing = 10.0f;
        for (float y = centre.getY() - wellRadius; y < centre.getY() + wellRadius; y += dotSpacing)
        {
            for (float x = centre.getX() - wellRadius; x < centre.getX() + wellRadius; x += dotSpacing)
            {
                // Dessiner un point seulement s'il est dans le cercle de la jauge
                if (centre.getDistanceFrom(juce::Point<float>(x, y)) < wellRadius - dotRadius)
                {
                    g.fillEllipse(x - dotRadius, y - dotRadius, dotRadius * 2.0f, dotRadius * 2.0f);
                }
            }
        }
    }

    // Rivet central: circle r="10" radialGradient #4A4A52->#2A2A2E
    float rivetRadius = 10.0f;
    juce::ColourGradient rivetGradient(
        juce::Colour::fromString("#FF4A4A52"), // #4A4A52
        centre.getX(), centre.getY(),
        juce::Colour::fromString("#FF2A2A2E"), // #2A2A2E
        centre.getX() + rivetRadius, centre.getY() + rivetRadius, true);

    g.setGradientFill(rivetGradient);
    g.fillEllipse(centre.getX() - rivetRadius, centre.getY() - rivetRadius, rivetRadius * 2.0f, rivetRadius * 2.0f);
}

void CircularGauge::resized()
{
    auto bounds = getLocalBounds().toFloat();
    auto side = std::min(bounds.getWidth(), bounds.getHeight());
    auto drawArea = juce::Rectangle<float>(bounds.getCentreX() - side / 2.0f, bounds.getCentreY() - side / 2.0f, side, side);
    juce::Point<float> centre = drawArea.getCentre();

    // Calculer la position du score numérique (similaire à paint)
    float textYOffset = 5.0f; // Ajustement basé sur 185 - 180 = 5
    // La hauteur estimée de la grande police du score est d'environ 64px, donc 32px au-dessus du centre vertical et 32px en dessous.
    // Le centre du texte sera à centre.getY() + textYOffset.
    // Le bas du texte sera donc (centre.getY() + textYOffset) + (64.0f / 2.0f) = centre.getY() + 5.0f + 32.0f = centre.getY() + 37.0f

    // Positionner le qualityLabel directement en dessous du centre de la jauge
    int labelWidth = juce::roundToInt(drawArea.getWidth() * 0.6f); // Largeur relative
    int labelHeight = 12; // Hauteur fixe

    juce::Rectangle<int> labelBounds (0, 0, labelWidth, labelHeight);
    labelBounds.setCentre(juce::roundToInt(centre.getX()), juce::roundToInt(centre.getY() + 60)); // 60px sous le centre pour être visible

    qualityLabel.setBounds(labelBounds);
}

void CircularGauge::timerCallback()
{
    // Ne rien faire si le composant n'est pas visible
    if (!isVisible())
        return;
        
    if (loadingState)
    {
        loadingArcAngle = fmodf(loadingArcAngle + 0.05f, juce::MathConstants<float>::twoPi); // Vitesse de rotation
        repaint();
        return; // Ne pas exécuter les autres animations si en chargement
    }

    // Animation de l'arc principal
    if (arcAnimationRunning)
    {
        long long currentTimeMs = juce::Time::getMillisecondCounterHiRes();
        long long elapsedTimeMs = currentTimeMs - arcStartTimeMs;

        if (elapsedTimeMs >= arcDurationMs)
        {
            animatedScore = arcTargetScore;
            arcAnimationRunning = false;
        }
        else
        {
            float progress = (float)elapsedTimeMs / (float)arcDurationMs;
            float easedProgress = AnimationCurves::springEase(progress, 400.0f, 30.0f, 1.0f, 0.6f); // Stiffness, Damping, Mass, Duration Factor
            animatedScore = arcStartScore + (arcTargetScore - arcStartScore) * easedProgress;
        }
        repaint();
    }

    // Animation du compteur numérique
    if (counterAnimationRunning)
    {
        long long currentTimeMs = juce::Time::getMillisecondCounterHiRes();
        long long elapsedTimeMs = currentTimeMs - counterStartTimeMs;

        if (elapsedTimeMs >= counterDurationMs)
        {
            animatedCounterValue = counterTargetValue;
            counterAnimationRunning = false;
        }
        else
        {
            float progress = (float)elapsedTimeMs / (float)counterDurationMs;
            // Animation linéaire pour le compteur
            animatedCounterValue = counterStartValue + (counterTargetValue - counterStartValue) * progress;
        }
        repaint();
    }

    // Gérer l'animation de pulsation de la LED si le score est inférieur à 40
    if (juce::roundToInt(animatedCounterValue * 100.0f) < 40) // Utiliser animatedCounterValue
    {
        float pulseSpeed = 0.05f; // Ajustez la vitesse de pulsation ici
        if (pulseIncreasing)
        {
            pulseAlpha += pulseSpeed;
            if (pulseAlpha >= 1.0f)
            {
                pulseAlpha = 1.0f;
                pulseIncreasing = false;
            }
        }
        else
        {
            pulseAlpha -= pulseSpeed;
            if (pulseAlpha <= 0.0f)
            {
                pulseAlpha = 0.0f;
                pulseIncreasing = true;
            }
        }
        repaint(); // Rafraîchir pour l'animation de pulsation
    }
    else if (pulseAlpha != 0.0f) // S'assurer que l'animation s'arrête et que la LED ne pulse plus si le score est >= 40
    {
        pulseAlpha = 0.0f;
        pulseIncreasing = true;
        repaint();
    }

    // Arrêter le timer uniquement si toutes les animations sont terminées et que la LED ne pulse pas
    if (!arcAnimationRunning && !counterAnimationRunning && pulseAlpha == 0.0f)
        stopTimer();
}

void CircularGauge::setLoadingState(bool isLoading)
{
    if (loadingState != isLoading)
    {
        loadingState = isLoading;
        if (loadingState)
        {
            startTimerHz(30); // Réduit à 30 Hz pour améliorer les performances
            arcAnimationRunning = false; // Arrêter l'animation de l'arc
            counterAnimationRunning = false; // Arrêter l'animation du compteur
            repaint();
        }
        else
        {
            // Lorsque le chargement se termine, initialiser les valeurs animées à 0 et lancer les animations
            animatedScore = 0.0f; 
            animatedCounterValue = 0.0f;
            // setScore(arcTargetScore); // arcTargetScore et counterTargetValue sont déjà mis à jour pendant le loadingState
            // Le timer est déjà actif, il n'est pas nécessaire de le redémarrer ici.
            repaint();
        }
    }
}

void CircularGauge::setScore (float newScore)
{
    newScore = juce::jlimit (0.0f, 1.0f, newScore);

    if (loadingState)
    {
        // Si en état de chargement, mettre à jour la valeur cible mais ne pas animer tout de suite
        arcTargetScore = newScore;
        counterTargetValue = newScore;
        return;
    }

    // Lancement de l'animation de l'arc
    if (newScore != arcTargetScore)
    {
        arcStartScore = animatedScore;
        arcTargetScore = newScore;
        arcStartTimeMs = juce::Time::getMillisecondCounterHiRes();
        arcAnimationRunning = true;
        startTimerHz(30); // Réduit à 30 Hz pour améliorer les performances
        repaint();
    }

    // Lancement de l'animation du compteur numérique
    if (newScore != counterTargetValue)
    {
        counterStartValue = animatedCounterValue; // Le compteur part de sa valeur actuelle
        // Pour l'animation d'entrée, nous voulons toujours partir de zéro.
        // Si c'est la première fois que le score est défini (par exemple, après le chargement), 
        // ou si la jauge était à 0, alors on part de 0. Sinon, de la valeur actuelle.
        if (animatedCounterValue == 0.0f) 
            counterStartValue = 0.0f;
        
        counterTargetValue = newScore;
        counterStartTimeMs = juce::Time::getMillisecondCounterHiRes();
        counterAnimationRunning = true;
        startTimerHz(30); // Réduit à 30 Hz pour améliorer les performances
        repaint();
    }

    // Réinitialiser l'animation de pulsation si le score devient >= 40 (en utilisant la valeur cible du compteur)
    if (newScore * 100.0f >= 40.0f)
    {
        if (pulseAlpha != 0.0f || !pulseIncreasing)
        {
            pulseAlpha = 0.0f;
            pulseIncreasing = true;
            repaint();
        }
    }
}

void CircularGauge::mouseDown (const juce::MouseEvent& event)
{
    if (event.mods.isPopupMenu())
    {
        // Clic droit, ne rien faire ici (ou implémenter un menu contextuel si désiré)
    }
    else if (event.getNumberOfClicks() == 2) // Détecter le double-clic
    {
        displayBreakdown = !displayBreakdown; // Basculer l'état d'affichage de la répartition
        repaint(); // Forcer le rafraîchissement pour afficher la nouvelle vue
    }
}

juce::String CircularGauge::getTooltip()
{
    if (displayBreakdown)
    {
        return "Impedance: " + juce::String(juce::roundToInt(impedancePercentage * 100)) + "%, " +
               "Noise: " + juce::String(juce::roundToInt(noisePercentage * 100)) + "%, " +
               "Artifacts: " + juce::String(juce::roundToInt(artifactsPercentage * 100)) + "%";
    }
    else
    {
        return juce::String ("Global Quality: ") + juce::String (juce::roundToInt(animatedCounterValue * 100.0f)) + "% - Calculated from 64 channels";
    }
}
