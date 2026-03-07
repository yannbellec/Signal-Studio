#include "CircularTrack.h"
#include "GlowEffects.h"
#include "ModernLookAndFeel.h" // Inclure la LookAndFeel personnalisée
#include "AnimationCurves.h" // Pour les courbes d'animation personnalisées

//==============================================================================
CircularTrack::CircularTrack()
{
    setSize(SignalProcessorLayout::snapToGrid(320), SignalProcessorLayout::snapToGrid(320)); // Rayon 160px -> Diamètre 320px
    currentProgress = 0.0f;
    targetProgress = 0.0f;
    animationVelocity = 0.0f;
    digitAnimationProgress = 1.0f; // Commencer avec les chiffres déjà affichés (pas d'animation au début)
    decorativeRingRotation = 0.0f; // Initialiser l'angle de rotation
    isCriticalPulseActive = false;
    criticalPulseScale = 1.0f;
    criticalPulseGlowIntensity = 1.0f;
    needleTrembleOffset = 0.0f;

    lastParticleEmissionTime = juce::Time::getMillisecondCounterHiRes() * 0.001;
    isWarningParticleActive = false;

    // Initialisation des variables de l'easter egg
    isEasterEggActive = false;
    easterEggNeedleRotation = 0.0f;
    easterEggNeedleVelocity = 0.0f;
    easterEggDigitAnimationProgress = 0.0f;
    easterEggTargetProgress = 0.0f;
    easterEggStartTime = 0.0f;
    lastExplosionParticleEmissionTime = juce::Time::getMillisecondCounterHiRes() * 0.001;

    // Initialisation des variables de l'indicateur LED
    ledColour = SignalProcessorColours::green(); // Couleur initiale
    ledGlowIntensity = 1.0f; // Intensité initiale du glow


    startTimerHz(30); // Réduit à 30 Hz pour améliorer les performances
}

CircularTrack::~CircularTrack()
{
    stopTimer();
}


void CircularTrack::paint(juce::Graphics& g)
{
    juce::Graphics::ScopedSaveState totalGraphicsState(g); // Sauvegarder l'état initial de g

    // Appliquer une transformation d'échelle globale si le pulse critique est actif
    if (isCriticalPulseActive)
    {
        auto bounds = getLocalBounds().toFloat();
        juce::AffineTransform scaleTransform; // Crée une transformation d'identité
        scaleTransform = scaleTransform.scaled(criticalPulseScale, criticalPulseScale, bounds.getCentreX(), bounds.getCentreY()); // Applique l'échelle
        g.addTransform(scaleTransform);
    }

    auto bounds = getLocalBounds().toFloat();
    float centerX = bounds.getCentreX();
    float centerY = bounds.getCentreY();
    float outerRadius = 160.0f; // Rayon externe du track
    float strokeWidth = 28.0f;  // Largeur du trait

    float totalAngle = juce::MathConstants<float>::twoPi * 0.75f; // Arc couvre 270° (0.75 du cercle)
    float numSegments = 360.0f; // Nombre de segments pour une simulation fluide
    float angleIncrement = totalAngle / numSegments; 

    // Couleurs du dégradé conique
    juce::Colour red = juce::Colour(0xffFF2E63);
    juce::Colour orange = juce::Colour(0xffFF6B35);
    juce::Colour yellow = juce::Colour(0xffFFD93D);
    juce::Colour green = juce::Colour(0xff39FF14);

    // Couche de base du track (couleur ultra-sombre #0F0F11)
    juce::Colour trackBaseColour = juce::Colour(0xff0F0F11); // Couleur ultra-sombre


    juce::Path trackPath;
    trackPath.addArc(centerX - outerRadius, centerY - outerRadius, outerRadius * 2.0f, outerRadius * 2.0f, 0.0f, juce::MathConstants<float>::twoPi);

    g.setColour(trackBaseColour);
    g.strokePath(trackPath, juce::PathStrokeType(strokeWidth, juce::PathStrokeType::mitered, juce::PathStrokeType::butt));

    // Simuler l'effet "canal" creusé avec ombre interne et micro-bevels
    juce::Path innerBevelPath;
    float innerRadius = outerRadius - strokeWidth * 0.5f; // Rayon au centre du canal
    innerBevelPath.addArc(centerX - innerRadius, centerY - innerRadius, innerRadius * 2.0f, innerRadius * 2.0f, 0.0f, juce::MathConstants<float>::twoPi);

    // Micro-bevels (haut clair, bas sombre) pour le bord extérieur du canal
    // Bords extérieurs du canal (simule la partie haute du creux)
    g.setColour(juce::Colour::fromFloatRGBA(1.0f, 1.0f, 1.0f, 0.12f)); // Lumière du haut
    g.strokePath(trackPath, juce::PathStrokeType(1.0f));

    g.setColour(juce::Colour::fromFloatRGBA(0.0f, 0.0f, 0.0f, 0.4f)); // Ombre du bas
    juce::Graphics::ScopedSaveState gss1(g); // Sauvegarder l'état
    g.addTransform(juce::AffineTransform::translation(0.0f, 0.5f)); // Decalage leger pour l'ombre
    g.strokePath(trackPath, juce::PathStrokeType(1.0f));

    // Micro-bevels pour le bord intérieur du canal (simule la partie basse du creux)
    juce::Path outerBevelPath;
    float outerBevelRadius = outerRadius - strokeWidth; // Rayon du bord intérieur du canal
    outerBevelPath.addArc(centerX - outerBevelRadius, centerY - outerBevelRadius, outerBevelRadius * 2.0f, outerBevelRadius * 2.0f, 0.0f, juce::MathConstants<float>::twoPi);

    g.setColour(juce::Colour::fromFloatRGBA(0.0f, 0.0f, 0.0f, 0.4f)); // Ombre du bas
    g.strokePath(outerBevelPath, juce::PathStrokeType(1.0f));

    g.setColour(juce::Colour::fromFloatRGBA(1.0f, 1.0f, 1.0f, 0.12f)); // Lumière du haut
    juce::Graphics::ScopedSaveState gss2(g); // Sauvegarder l'état
    g.addTransform(juce::AffineTransform::translation(0.0f, -0.5f)); // Decalage leger pour la lumière
    g.strokePath(outerBevelPath, juce::PathStrokeType(1.0f));
    // Ombre interne simulée avec un dégradé radial au milieu du canal
    // Cela donne l'impression que le canal est creusé vers l'intérieur
    juce::ColourGradient innerCanalShadow (
        juce::Colours::transparentBlack, centerX, centerY, // Transparent au centre
        juce::Colours::black.withAlpha(0.2f), centerX + innerRadius, centerY + innerRadius,
        true // Radial
    );
    
    // Ajuster les stops pour que l'ombre soit concentrée au milieu de la stroke
    innerCanalShadow.addColour(0.0, juce::Colours::transparentBlack);
    innerCanalShadow.addColour(0.6, juce::Colours::transparentBlack); // Commence à s'assombrir après 60% du rayon
    innerCanalShadow.addColour(0.8, juce::Colours::black.withAlpha(0.2f)); // Plus sombre au milieu de la stroke
    innerCanalShadow.addColour(1.0, juce::Colours::transparentBlack); // Re-transparent à l'extérieur


    g.setGradientFill(innerCanalShadow);
    // Dessiner un cercle légèrement plus petit que le outerRadius pour que le gradient se concentre dans la stroke
    g.fillEllipse(centerX - outerRadius + (strokeWidth * 0.25f), centerY - outerRadius + (strokeWidth * 0.25f),
                  (outerRadius - (strokeWidth * 0.25f)) * 2.0f, (outerRadius - (strokeWidth * 0.25f)) * 2.0f);

    // ----- Créer cercle intérieur "zone score" rayon 110px -----
    float scoreZoneRadius = 110.0f;
    juce::Rectangle<float> scoreZoneBounds (centerX - scoreZoneRadius, centerY - scoreZoneRadius, scoreZoneRadius * 2.0f, scoreZoneRadius * 2.0f);

    // Remplissage radial gradient
    juce::ColourGradient scoreZoneFillGradient (
        juce::Colour::fromFloatRGBA(1.0f, 1.0f, 1.0f, 0.04f), // Centre
        scoreZoneBounds.getCentreX(), scoreZoneBounds.getCentreY(),
        juce::Colour::fromFloatRGBA(0.0f, 0.0f, 0.0f, 0.02f), // Edge
        scoreZoneBounds.getRight(), scoreZoneBounds.getCentreY(),
        true // Radial
    );
    g.setGradientFill(scoreZoneFillGradient);
    g.fillEllipse(scoreZoneBounds);

    // Bordure subtile
    g.setColour(juce::Colour::fromFloatRGBA(1.0f, 1.0f, 1.0f, 0.06f));
    g.drawEllipse(scoreZoneBounds, 1.0f);
    // ----- Fin du cercle intérieur "zone score" -----

    // ----- Créer anneaux décoratifs concentriques -----
    juce::Graphics::ScopedSaveState gssRings(g);
    g.addTransform(juce::AffineTransform::rotation(decorativeRingRotation, centerX, centerY));

    float ringRadii[] = {140.0f, 145.0f, 150.0f};
    juce::Colour ringColour = juce::Colour::fromFloatRGBA(0.0f, 1.0f, 1.0f, 0.08f); // rgba(0,255,255,0.08) cyan
    float dashLength = 2.0f; 
    float gapLength = 8.0f;
    float segmentLength = dashLength + gapLength;

    g.setColour(ringColour);
    for (float radius : ringRadii)
    {
        float circumference = juce::MathConstants<float>::twoPi * radius;
        int numSegments = static_cast<int>(circumference / segmentLength);
        float actualDashAngle = (dashLength / circumference) * juce::MathConstants<float>::twoPi;
        float actualSegmentAngle = (segmentLength / circumference) * juce::MathConstants<float>::twoPi;

        for (int i = 0; i < numSegments; ++i)
        {
            float startAngle = i * actualSegmentAngle;
            float endAngle = startAngle + actualDashAngle;
            juce::Path ringSegmentPath;
            ringSegmentPath.addArc(centerX - radius, centerY - radius, radius * 2.0f, radius * 2.0f, startAngle, endAngle);
            g.strokePath(ringSegmentPath, juce::PathStrokeType(1.0f));
        }
    }
    // ----- Fin des anneaux décoratifs concentriques -----

    // Ajouter les mini graduations tous les 15° (24 total)
    float tickRadius = outerRadius + 15.0f; // Positionné sur rayon 175px (160 + 15)
    float tickWidth = 2.0f;
    float tickHeight = 6.0f;
    float opacity = 0.15f;
    float blurAmount = 0.5f; // Simulation de flou

    juce::Colour greenZone = SignalProcessorColours::green();
    juce::Colour orangeZone = SignalProcessorColours::orange();
    juce::Colour redZone = SignalProcessorColours::red();

    for (int i = 0; i < 24; ++i)
    {
        float angleDegrees = i * 15.0f; // Tous les 15 degrés
        float angleRadians = juce::degreesToRadians(angleDegrees) - juce::MathConstants<float>::halfPi; // Rotation pour commencer en bas

        // Calculer la position du centre de la graduation
        float currentTickRadius = tickRadius; // 175px du centre
        juce::Point<float> tickCentre (centerX + currentTickRadius * std::cos(angleRadians),
                                       centerY + currentTickRadius * std::sin(angleRadians));

        // Déterminer la couleur selon la zone (exemple: 1/3 vert, 1/3 orange, 1/3 rouge)
        juce::Colour tickColour;
        if (angleDegrees <= 120) // Environ le premier tiers
            tickColour = greenZone;
        else if (angleDegrees <= 240) // Environ le deuxième tiers
            tickColour = orangeZone;
        else
            tickColour = redZone; // Le dernier tiers
        
        // Opacité globale pour les graduations
        tickColour = tickColour.withAlpha(opacity);

        juce::Graphics::ScopedSaveState gss3(g);
        // Appliquer une rotation pour orienter la graduation
        g.addTransform(juce::AffineTransform::rotation(angleRadians + juce::MathConstants<float>::halfPi, tickCentre.x, tickCentre.y));

        // Simulation de flou (en dessinant une version légèrement plus grande et plus transparente en dessous)
        juce::Rectangle<float> blurredRect (tickCentre.x - tickWidth * 0.5f, tickCentre.y - tickHeight * 0.5f,
                                            tickWidth, tickHeight);
        blurredRect = blurredRect.expanded(blurAmount);
        g.setColour(tickColour.withAlpha(opacity * 0.5f)); // Moins opaque pour le flou
        g.fillRect(blurredRect);

        // Dessiner le petit rectangle de graduation
        juce::Rectangle<float> tickRect (tickCentre.x - tickWidth * 0.5f, tickCentre.y - tickHeight * 0.5f,
                                         tickWidth, tickHeight);
        g.setColour(tickColour);
        g.fillRect(tickRect);
    }

    // ----- Créer ticks majeurs pour repères visuels -----
    float majorTickRadius = 185.0f; // Rayon où les ticks sont positionnés
    float majorTickWidth = 4.0f;
    float majorTickHeight = 12.0f;
    juce::Colour majorTickColour = juce::Colours::white.withAlpha(0.25f);
    
    // Déclarer laf et startAngle ici pour qu'ils soient accessibles
    if (auto* laf = dynamic_cast<ModernLookAndFeel*>(&getLookAndFeel()))
    {
        juce::Font labelFont = laf->getLabelFont(9.0f); // Font 9px, weight 600
        labelFont.setBold(true);
        juce::Colour labelColour = juce::Colours::white.withAlpha(0.5f); // Opacité légère pour les labels

        float startAngle = -juce::MathConstants<float>::halfPi; // Commencer à midi

        float percentages[] = {0.0f, 0.25f, 0.50f, 0.75f, 1.0f};
        juce::String percentageLabels[] = {"0%", "25%", "50%", "75%", "100%"};

        for (int i = 0; i < juce::numElementsInArray(percentages); ++i)
        {
            float currentPercentage = percentages[i];
            float angleRadians = startAngle + (totalAngle * currentPercentage);

            juce::Point<float> tickCentre (centerX + majorTickRadius * std::cos(angleRadians),
                                           centerY + majorTickRadius * std::sin(angleRadians));

            juce::Graphics::ScopedSaveState gssMajorTick(g);
            g.addTransform(juce::AffineTransform::rotation(angleRadians + juce::MathConstants<float>::halfPi, tickCentre.x, tickCentre.y));

            // Dessiner le tick
            juce::Rectangle<float> majorTickRect (tickCentre.x - majorTickWidth * 0.5f, tickCentre.y - majorTickHeight * 0.5f,
                                                  majorTickWidth, majorTickHeight);
            g.setColour(majorTickColour);
            g.fillRect(majorTickRect);

            // Dessiner le label numérique
            juce::String labelText = percentageLabels[i];
            float labelWidth = labelFont.getStringWidth(labelText);
            float labelHeight = labelFont.getHeight();

            // Positionner le label un peu plus loin du tick, aligné radialement
            float labelOffsetRadius = majorTickRadius + (majorTickHeight * 0.5f) + 5.0f; // 5px de marge
            juce::Point<float> labelPos (centerX + labelOffsetRadius * std::cos(angleRadians),
                                         centerY + labelOffsetRadius * std::sin(angleRadians));

            juce::Rectangle<float> labelBoundsF (labelPos.x - labelWidth * 0.5f, labelPos.y - labelHeight * 0.5f, labelWidth, labelHeight);
            juce::Rectangle<int> labelBounds = labelBoundsF.toNearestInt();

            g.setColour(labelColour);
            g.setFont(labelFont);
            g.drawFittedText(labelText, labelBounds, juce::Justification::centred, 1);
        }
    }
    // ----- Fin des ticks majeurs -----

    // Dessiner l'arc de progression principal rayon 160px: stroke-width 28px, stroke-linecap "round"
    // Dégradé conique simulé : 0° rouge #FF2E63, 120° orange #FF6B35, 180° jaune #FFD93D, 270° vert lime #39FF14


    float startAngle = -juce::MathConstants<float>::halfPi; // Commencer à midi
    float endAngle = startAngle + (totalAngle * currentProgress); // Angle en fonction de la progression


    float arcRadius = outerRadius - (strokeWidth * 0.5f); // Rayon central de la stroke


    // ----- Dessin du Multi-Layer Glow pour l'arc de progression -----
    juce::Graphics::ScopedSaveState gssGlow(g);
    float glowCurrentAngle = startAngle;


    while (glowCurrentAngle < endAngle)
    {
        float segmentEndAngle = juce::jmin(endAngle, glowCurrentAngle + angleIncrement);
        float currentLerpAngle = glowCurrentAngle - startAngle; 
        if (currentLerpAngle < 0) currentLerpAngle += totalAngle; 


        juce::Colour interpolatedColour;
        if (currentLerpAngle < juce::degreesToRadians(120.0f))
        {
            interpolatedColour = red.interpolatedWith(orange, currentLerpAngle / juce::degreesToRadians(120.0f));
        }
        else if (currentLerpAngle < juce::degreesToRadians(180.0f))
        {
            interpolatedColour = orange.interpolatedWith(yellow, (currentLerpAngle - juce::degreesToRadians(120.0f)) / juce::degreesToRadians(60.0f));
        }
        else if (currentLerpAngle < juce::degreesToRadians(270.0f))
        {
            interpolatedColour = yellow.interpolatedWith(green, (currentLerpAngle - juce::degreesToRadians(180.0f)) / juce::degreesToRadians(90.0f));
        }
        else
        {
            interpolatedColour = green.interpolatedWith(red, (currentLerpAngle - juce::degreesToRadians(270.0f)) / juce::degreesToRadians(90.0f));
        }


        juce::Path glowSegmentPath;
        glowSegmentPath.addArc(centerX - arcRadius, centerY - arcRadius, arcRadius * 2.0f, arcRadius * 2.0f, glowCurrentAngle, segmentEndAngle);


        juce::Array<GlowEffects::GlowLayer> glowLayers;
        float currentGlowIntensity = isCriticalPulseActive ? criticalPulseGlowIntensity : 1.0f; // Appliquer l'intensité du pulse si actif
        glowLayers.add({interpolatedColour.withAlpha(0.8f * currentGlowIntensity), 4.0f, 0.0f});   // Layer 1 tight
        glowLayers.add({interpolatedColour.withAlpha(0.5f * currentGlowIntensity), 12.0f, 2.0f}); // Layer 2 medium
        glowLayers.add({interpolatedColour.withAlpha(0.3f * currentGlowIntensity), 28.0f, 4.0f}); // Layer 3 wide


        GlowEffects::drawMultiLayerGlow(g, glowSegmentPath, glowLayers);


        glowCurrentAngle = segmentEndAngle;
    }
    // ----- Fin du dessin du Multi-Layer Glow -----

    juce::Graphics::ScopedSaveState gssProgress(g);
    float currentAngle = startAngle;
    while (currentAngle < endAngle)
    {
        float segmentEndAngle = juce::jmin(endAngle, currentAngle + angleIncrement);
        
        float currentLerpAngle = currentAngle - startAngle; // Angle relatif au départ (0 à totalAngle)
        if (currentLerpAngle < 0) currentLerpAngle += totalAngle; // S'assurer qu'il est positif


        juce::Colour interpolatedColour;
        if (currentLerpAngle < juce::degreesToRadians(120.0f))
        {
            interpolatedColour = red.interpolatedWith(orange, currentLerpAngle / juce::degreesToRadians(120.0f));
        }
        else if (currentLerpAngle < juce::degreesToRadians(180.0f))
        {
            interpolatedColour = orange.interpolatedWith(yellow, (currentLerpAngle - juce::degreesToRadians(120.0f)) / juce::degreesToRadians(60.0f));
        }
        else if (currentLerpAngle < juce::degreesToRadians(270.0f))
        {
            interpolatedColour = yellow.interpolatedWith(green, (currentLerpAngle - juce::degreesToRadians(180.0f)) / juce::degreesToRadians(90.0f));
        }
        else
        {
            interpolatedColour = green.interpolatedWith(red, (currentLerpAngle - juce::degreesToRadians(270.0f)) / juce::degreesToRadians(90.0f));
        }
        
        g.setColour(interpolatedColour);


        // Dessiner le petit segment d'arc avec strokePath
        juce::Path segmentPath;
        segmentPath.addArc(centerX - arcRadius, centerY - arcRadius, arcRadius * 2.0f, arcRadius * 2.0f, currentAngle, segmentEndAngle);
        g.strokePath(segmentPath, juce::PathStrokeType(strokeWidth, juce::PathStrokeType::mitered, juce::PathStrokeType::butt));


        currentAngle = segmentEndAngle;
    }

    // Dessiner les "round caps" aux extrémités de l'arc
    if (currentProgress > 0.0f)
    {
        // Cap de début
        juce::Point<float> startPoint (centerX + arcRadius * std::cos(startAngle), centerY + arcRadius * std::sin(startAngle));
        g.setColour(red); // Couleur du début de l'arc
        g.fillEllipse(startPoint.x - strokeWidth * 0.5f, startPoint.y - strokeWidth * 0.5f, strokeWidth, strokeWidth);

        // Cap de fin
        juce::Point<float> endPoint (centerX + arcRadius * std::cos(endAngle), centerY + arcRadius * std::sin(endAngle));
        // Récupérer la couleur à la fin de l'arc pour le cap
        juce::Colour endCapColour;
        float endAngleRelative = endAngle - startAngle;
        if (endAngleRelative < 0) endAngleRelative += totalAngle;

        if (endAngleRelative < juce::degreesToRadians(120.0f))
        {
            endCapColour = red.interpolatedWith(orange, endAngleRelative / juce::degreesToRadians(120.0f));
        }
        else if (endAngleRelative < juce::degreesToRadians(180.0f))
        {
            endCapColour = orange.interpolatedWith(yellow, (endAngleRelative - juce::degreesToRadians(120.0f)) / juce::degreesToRadians(60.0f));
        }
        else if (endAngleRelative < juce::degreesToRadians(270.0f))
        {
            endCapColour = yellow.interpolatedWith(green, (endAngleRelative - juce::degreesToRadians(180.0f)) / juce::degreesToRadians(90.0f));
        }
        else
        {
            endCapColour = green.interpolatedWith(red, (endAngleRelative - juce::degreesToRadians(270.0f)) / juce::degreesToRadians(90.0f));
        }
        g.setColour(endCapColour);
        g.fillEllipse(endPoint.x - strokeWidth * 0.5f, endPoint.y - strokeWidth * 0.5f, strokeWidth, strokeWidth);
    }

    // ----- Créer effet de profondeur: arc de progression projette ombre interne sur track -----
    juce::Graphics::ScopedSaveState gssArcInnerShadow(g);
    float innerShadowRadius = outerRadius - (strokeWidth * 0.5f); // Rayon central de la stroke
    juce::Colour innerShadowColour = juce::Colours::black.withAlpha(0.2f); // Ombre interne subtile

    // Pour une ombre interne, nous pouvons dessiner un arc légèrement plus petit et plus sombre
    // ou utiliser des techniques de convolution si supportées par JUCE (ici, une approche simple)
    juce::Path innerShadowPath;
    innerShadowPath.addArc(centerX - innerShadowRadius + 1.0f, centerY - innerShadowRadius + 1.0f, // Légèrement décalé
                           (innerShadowRadius - 1.0f) * 2.0f, (innerShadowRadius - 1.0f) * 2.0f, startAngle, endAngle);
    
    g.setColour(innerShadowColour);
    g.strokePath(innerShadowPath, juce::PathStrokeType(strokeWidth * 0.8f, juce::PathStrokeType::mitered, juce::PathStrokeType::butt)); // Largeur un peu plus petite

    // ----- Fin de l'ombre interne de l'arc de progression -----

    // ----- Implémenter "danger zones" visuelles -----
    float dangerZoneRadius = outerRadius - (strokeWidth * 0.5f); // Même rayon que l'arc de progression

    // Zone rouge: 0-30% avec pattern stripes diagonal
    if (currentProgress <= 0.3f)
    {
        float redZoneEndAngle = startAngle + (totalAngle * 0.3f); // Fin de la zone rouge à 30%
        juce::Path redDangerZonePath;
        redDangerZonePath.addArc(centerX - dangerZoneRadius, centerY - dangerZoneRadius, dangerZoneRadius * 2.0f, dangerZoneRadius * 2.0f, startAngle, redZoneEndAngle);
        
        // Dessiner des stripes diagonales (simplifié, peut être plus complexe avec un shader)
        juce::Graphics::ScopedSaveState gssRedDanger(g);
        g.setColour(red.withAlpha(0.15f)); // Semi-transparent
        g.fillPath(redDangerZonePath, juce::AffineTransform::rotation(juce::degreesToRadians(45.0f), centerX, centerY)); // Rotation pour les diagonales
    }

    // Zone orange: 30-60% avec dots pattern
    if (currentProgress > 0.25f && currentProgress <= 0.60f)
    {
        float orangeZoneStartAngle = startAngle + (totalAngle * 0.25f); // Début de la zone orange à 30%
        float orangeZoneEndAngle = startAngle + (totalAngle * 0.60f); // Fin de la zone orange à 60%
        orangeZoneStartAngle = juce::jmax(orangeZoneStartAngle, startAngle); // S'assurer que la zone commence après le 0%

        juce::Path orangeDangerZonePath;
        orangeDangerZonePath.addArc(centerX - dangerZoneRadius, centerY - dangerZoneRadius, dangerZoneRadius * 2.0f, dangerZoneRadius * 2.0f, orangeZoneStartAngle, orangeZoneEndAngle);

        // Dessiner des points (simplifié, peut être plus complexe avec un shader)
        juce::Graphics::ScopedSaveState gssOrangeDanger(g);
        g.setColour(orange.withAlpha(0.15f)); // Semi-transparent

        // Pour simuler des points, on peut dessiner de petits cercles sur l'arc
        float dotSpacingAngle = juce::degreesToRadians(5.0f); // Tous les 5 degrés
        for (float angle = orangeZoneStartAngle; angle < orangeZoneEndAngle; angle += dotSpacingAngle)
        {
            juce::Point<float> dotCenter (centerX + dangerZoneRadius * std::cos(angle),
                                          centerY + dangerZoneRadius * std::sin(angle));
            g.fillEllipse(dotCenter.x - 1.5f, dotCenter.y - 1.5f, 3.0f, 3.0f); // 3x3px dot
        }
    }
    // ----- Fin des "danger zones" visuelles -----

    // ----- Ajouter reflets spéculaires réalistes sur le track -----
    juce::Graphics::ScopedSaveState gssSpecularTrack(g);
    g.setColour(juce::Colours::white.withAlpha(0.08f)); // Opacité 0.08

    float specularArcRadius = outerRadius - (strokeWidth * 0.5f); // Même rayon que l'arc de progression
    float specularStartAngle = juce::degreesToRadians(200.0f); // Angle de départ (top-left)
    float specularEndAngle = juce::degreesToRadians(230.0f);   // Angle de fin (30° span)

    juce::Path specularTrackPath;
    specularTrackPath.addArc(centerX - specularArcRadius, centerY - specularArcRadius, specularArcRadius * 2.0f, specularArcRadius * 2.0f, specularStartAngle, specularEndAngle);
    g.strokePath(specularTrackPath, juce::PathStrokeType(strokeWidth, juce::PathStrokeType::mitered, juce::PathStrokeType::butt));

    // Simulation de flou (ici, en dessinant plusieurs fois avec des offsets et opacités réduites)
    for (int i = 0; i < 2; ++i)
    {
        g.setColour(juce::Colours::white.withAlpha(0.04f));
        juce::Graphics::ScopedSaveState gssBlur(g);
        g.addTransform(juce::AffineTransform::translation(i * 1.0f, i * 1.0f)); // Léger décalage
        g.strokePath(specularTrackPath, juce::PathStrokeType(strokeWidth, juce::PathStrokeType::mitered, juce::PathStrokeType::butt));
    }
    // ----- Fin des reflets spéculaires sur le track -----

    // ----- Dessin de l'aiguille indicateur style analogique -----
    juce::Graphics::ScopedSaveState gssNeedle(g);
    float needleBaseWidth = 8.0f;
    float needleHeight = 180.0f; // Hauteur depuis le centre

    // L'angle de rotation de l'aiguille suit la progression de l'arc ou l'animation de l'easter egg
    float needleRotationAngle = isEasterEggActive ? easterEggNeedleRotation : (startAngle + (totalAngle * currentProgress) + needleTrembleOffset); // Ajouter le tremblement

    // Créer le path du triangle isocèle (pointe vers le haut initialement)
    juce::Path needlePath;
    needlePath.startNewSubPath(0.0f, -needleHeight); // Pointe
    needlePath.lineTo(-needleBaseWidth * 0.5f, 0.0f); // Base gauche
    needlePath.lineTo(needleBaseWidth * 0.5f, 0.0f); // Base droite
    needlePath.closeSubPath();


    // Appliquer la transformation: translater au centre puis pivoter
    juce::AffineTransform needleTransform;
    needleTransform = needleTransform.translated(centerX, centerY); // Placer le centre à la base de l'aiguille
    needleTransform = needleTransform.rotated(needleRotationAngle); // Pivoter l'aiguille
    
    needlePath.applyTransform(needleTransform);


    // Appliquer la drop-shadow
    juce::DropShadow shadow (juce::Colour::fromFloatRGBA(0.0f, 0.0f, 0.0f, 0.6f), 6, {0, 2});
    shadow.drawForPath(g, needlePath);


    // ----- Simulation du Motion Blur Directionnel -----
    const float motionBlurThreshold = (10.0f / 270.0f); // Seuil de 10 degrés/sec converti en progression/sec
    const int numBlurPasses = 5; // Nombre de "ghosts" à dessiner
    const float maxBlurOffsetAngle = juce::degreesToRadians(5.0f); // Décalage angulaire maximal pour le flou


    if (std::abs(animationVelocity) > motionBlurThreshold)
    {
        float blurStrength = juce::jmin(1.0f, (std::abs(animationVelocity) - motionBlurThreshold) / (2.0f * motionBlurThreshold));
        blurStrength = blurStrength * blurStrength; // Accentuer le flou à haute vitesse


        for (int i = 0; i < numBlurPasses; ++i)
        {
            float blurFactor = (float)(i + 1) / numBlurPasses; // Proche de la tête plus opaque, loin plus transparent
            float currentBlurAngleOffset = maxBlurOffsetAngle * blurStrength * blurFactor * (animationVelocity > 0 ? -1 : 1);

            juce::Path blurredNeedlePath = needlePath; // Copie du path de l'aiguille
            juce::AffineTransform blurTransform;
            blurTransform = blurTransform.rotated(currentBlurAngleOffset, centerX, centerY); // Pivoter légèrement
            blurredNeedlePath.applyTransform(blurTransform);

            // Dessiner le "ghost" avec une transparence décroissante
            juce::Colour blurredColour = juce::Colours::white.withAlpha(0.05f * (1.0f - blurFactor) * blurStrength);
            g.setColour(blurredColour);
            g.fillPath(blurredNeedlePath);
        }
    }
    // ----- Fin du Motion Blur Directionnel -----

    // Appliquer le gradient vertical de remplissage
    // Le gradient est défini sur l'aiguille NON ROTÉE, puis la rotation est appliquée au path.
    // Les points du gradient sont relatifs à la position finale de l'aiguille.
    juce::ColourGradient needleGradient (
        juce::Colour::fromFloatRGBA(1.0f, 1.0f, 1.0f, 0.9f), // Base (plus opaque)
        centerX + (0 * std::cos(needleRotationAngle) - 0 * std::sin(needleRotationAngle)), // X de la base (centre)
        centerY + (0 * std::sin(needleRotationAngle) + 0 * std::cos(needleRotationAngle)), // Y de la base (centre)
        juce::Colour::fromFloatRGBA(1.0f, 1.0f, 1.0f, 0.4f), // Pointe (plus transparent)
        centerX + (0 * std::cos(needleRotationAngle) - (-needleHeight) * std::sin(needleRotationAngle)), // X de la pointe
        centerY + (0 * std::sin(needleRotationAngle) + (-needleHeight) * std::cos(needleRotationAngle)), // Y de la pointe
        false // Linéaire
    );

    g.setGradientFill(needleGradient);
    g.fillPath(needlePath);
    // ----- Fin du dessin de l'aiguille indicateur -----

    // ----- Ajouter reflets spéculaires réalistes sur l'aiguille -----
    juce::Graphics::ScopedSaveState gssSpecularNeedle(g);

    // Créer un arc blanc semi-transparent sur l'aiguille
    juce::Path needleHighlightPath;
    // Dessiner un petit arc sur le côté supérieur gauche de l'aiguille
    // Nous devons le faire après la rotation de l'aiguille
    float needleSpecularHighlightRadius = needleHeight * 0.8f; // Une portion de la hauteur de l'aiguille
    float highlightStartAngle = needleRotationAngle - juce::degreesToRadians(10.0f); // Légèrement à gauche de la pointe
    float highlightEndAngle = needleRotationAngle; // Jusqu'à la pointe

    juce::Path highlightArc;
    // Utiliser une approximation simple d'un arc sur la surface de l'aiguille
    // Cela pourrait être un simple rectangle avec un gradient si l'aiguille est très fine
    // Pour un effet plus réaliste, on peut dessiner un petit triangle ou un ovale à la pointe
    // Ici, je vais dessiner un petit ovale décalé à la pointe de l'aiguille

    juce::Point<float> needleTip (centerX + (needleHeight - 10) * std::sin(needleRotationAngle), // Un peu avant la pointe réelle
                                  centerY - (needleHeight - 10) * std::cos(needleRotationAngle));

    juce::Point<float> needleBase (centerX + 0 * std::sin(needleRotationAngle),
                                   centerY - 0 * std::cos(needleRotationAngle));
    
    juce::Rectangle<float> highlightRect (needleTip.x - 3.0f, needleTip.y - 15.0f, 6.0f, 30.0f); // Petite zone sur la pointe
    highlightRect = highlightRect.transformedBy(juce::AffineTransform::rotation(needleRotationAngle, needleTip.x, needleTip.y));

    juce::ColourGradient needleSpecularGradient (
        juce::Colours::white.withAlpha(0.0f), highlightRect.getCentreX(), highlightRect.getY(),
        juce::Colours::white.withAlpha(0.05f), highlightRect.getCentreX(), highlightRect.getBottom(),
        false // Linéaire
    );
    g.setGradientFill(needleSpecularGradient);
    g.fillEllipse(highlightRect); // Dessine un ovale pour simuler le reflet

    // ----- Fin des reflets spéculaires sur l'aiguille -----

    // ----- Créer effet de profondeur: needle projette ombre sur track -----
    juce::Graphics::ScopedSaveState gssNeedleShadow(g);
    // Calculer l'offset de l'ombre en fonction de l'angle de l'aiguille
    // Pour simuler une source de lumière fixe (par exemple, en haut à gauche)
    float shadowOffsetX = -8.0f * std::cos(needleRotationAngle + juce::degreesToRadians(45.0f)); // Offset de 8px, direction 45° par rapport à l'aiguille
    float shadowOffsetY = 8.0f * std::sin(needleRotationAngle + juce::degreesToRadians(45.0f));

    juce::DropShadow needleTrackShadow (juce::Colours::black.withAlpha(0.3f), 8, {(int)shadowOffsetX, (int)shadowOffsetY});
    needleTrackShadow.drawForPath(g, needlePath); // Utiliser le path de l'aiguille pour projeter l'ombre
    // ----- Fin de l'ombre portée de l'aiguille -----

    // ----- Ajout du rivet central -----
    juce::Graphics::ScopedSaveState gssRivet(g);
    float rivetRadius = 12.0f;
    juce::Rectangle<float> rivetBounds (centerX - rivetRadius, centerY - rivetRadius, rivetRadius * 2.0f, rivetRadius * 2.0f);


    // Remplissage radial gradient
    juce::ColourGradient rivetFillGradient (
        juce::Colour(0xff4A4A52), // Centre
        rivetBounds.getCentreX(), rivetBounds.getCentreY(),
        juce::Colour(0xff2A2A2E), // Edge
        rivetBounds.getRight(), rivetBounds.getCentreY(),
        true // Radial
    );
    g.setGradientFill(rivetFillGradient);
    g.fillEllipse(rivetBounds);

    // Bordure
    g.setColour(juce::Colour(0xff1A1A1E));
    g.drawEllipse(rivetBounds, 1.0f);

    // Inner highlight arc en haut
    juce::Path highlightPath;
    float highlightRadius = rivetRadius - 1.0f; // légèrement plus petit que le rivet
    highlightPath.addArc(centerX - highlightRadius, centerY - highlightRadius, highlightRadius * 2.0f, highlightRadius * 2.0f,
                         juce::degreesToRadians(200.0f), juce::degreesToRadians(340.0f)); // Arc du haut
    
    g.setColour(juce::Colour::fromFloatRGBA(1.0f, 1.0f, 1.0f, 0.15f));
    g.strokePath(highlightPath, juce::PathStrokeType(1.0f));
    // ----- Fin de l'ajout du rivet central -----

    // ----- Afficher valeur numérique centrée (avec animation roll counter) -----
    juce::Graphics::ScopedSaveState gssScoreValue(g);

    if (auto* laf = dynamic_cast<ModernLookAndFeel*>(&getLookAndFeel()))
    {
        juce::Colour scoreColour;
        if (currentProgress < 0.4f)
            scoreColour = green.interpolatedWith(orange, currentProgress / 0.4f);
        else if (currentProgress < 0.7f)
            scoreColour = orange.interpolatedWith(yellow, (currentProgress - 0.4f) / 0.3f);
        else
            scoreColour = yellow.interpolatedWith(red, (currentProgress - 0.7f) / 0.3f);

        juce::Font scoreFont = laf->getScoreValueFont();
        float fontHeight = scoreFont.getHeight();

        juce::Rectangle<float> totalTextBoundsF (centerX - (scoreZoneRadius - 10.0f), 
                                                 centerY - (fontHeight * 0.5f), 
                                                 (scoreZoneRadius - 10.0f) * 2.0f, 
                                                 fontHeight);
        juce::Rectangle<int> totalTextBounds = totalTextBoundsF.toNearestInt();

        // Dessiner l'ombre du texte une seule fois pour tout le bloc
        g.setColour(scoreColour.withAlpha(0.4f));
        g.setFont(scoreFont);
        
        // Calculer la largeur totale du texte pour le centrage des chiffres individuels
        juce::String displayedScoreString;
        if (isEasterEggActive) {
            displayedScoreString = juce::String(juce::roundToInt(easterEggDigitAnimationProgress * 100.0f));
        } else {
            displayedScoreString = juce::String(juce::roundToInt(currentProgress * 100.0f));
        }
        
        float totalTextWidth = scoreFont.getStringWidth(displayedScoreString);
        float startX = centerX - totalTextWidth * 0.5f;

        // Si easter egg est actif, défilement rapide des chiffres
        if (isEasterEggActive)
        {
            for (int i = 0; i < displayedScoreString.length(); ++i)
            {
                juce::String digitText = juce::String(displayedScoreString[i]);
                float digitWidth = scoreFont.getStringWidth(digitText);

                juce::Rectangle<float> digitBoundsF (startX, totalTextBoundsF.getY(), digitWidth, fontHeight);
                juce::Rectangle<int> digitBounds = digitBoundsF.toNearestInt();
                
                // Pas d'animation de slot machine, juste le chiffre direct
                g.setColour(scoreColour);
                g.drawFittedText(digitText, digitBounds, juce::Justification::centred, 1);
                startX += digitWidth; // Déplacer pour le prochain chiffre
            }
        }
        else // Comportement normal avec animation de roll counter
        {
            for (size_t i = 0; i < currentDigits.size(); ++i)
            {
                juce::String digitText = juce::String(currentDigits[i]);
                float digitWidth = scoreFont.getStringWidth(digitText);

                juce::Rectangle<float> digitBoundsF (startX, totalTextBoundsF.getY(), digitWidth, fontHeight);
                juce::Rectangle<int> digitBounds = digitBoundsF.toNearestInt();

                // Appliquer le clip-rect pour l'effet "slot machine"
                juce::Graphics::ScopedSaveState gssDigit(g);
                g.reduceClipRegion(digitBounds);

                // Dessiner le chiffre actuel
                g.setColour(scoreColour);
                g.drawFittedText(digitText, digitBounds.translated(0, static_cast<int>(digitAnimationOffsets[i])), juce::Justification::centred, 1);

                // Si l'animation est en cours, dessiner le chiffre cible juste au-dessus/en dessous
                startX += digitWidth; // Déplacer pour le prochain chiffre
            }
        }

        // ----- Ajout du label "GLOBAL HEALTH" -----
            juce::String globalHealthText = juce::String("GLOBAL HEALTH").toUpperCase();
            juce::Colour labelColour = juce::Colour::fromFloatRGBA(1.0f, 1.0f, 1.0f, 0.4f);
            juce::Font labelFont = laf->getLabelFont(11.0f); // Utiliser la nouvelle méthode avec la hauteur de 11px
            labelFont.setBold(true); // weight 600-700
            labelFont.setExtraKerningFactor(0.12f); // letterspacing 1.2px (approximation)

        float labelHeight = labelFont.getHeight();
        float labelWidth = labelFont.getStringWidth(globalHealthText);

        // Calculer la position du label sous la valeur numérique, avec un petit espacement
        juce::Rectangle<float> labelBoundsF (
            centerX - (labelWidth * 0.5f),
            totalTextBoundsF.getY() + fontHeight + 8.0f, // 8px de marge sous la valeur numérique
            labelWidth,
            labelHeight
        );
        juce::Rectangle<int> labelBounds = labelBoundsF.toNearestInt();

        // Simulation de flou (effet LED)
        g.setColour(labelColour.withAlpha(0.2f)); // Ombre plus diffuse
        g.setFont(labelFont);
        g.drawFittedText(globalHealthText, labelBounds.translated(0, 1), juce::Justification::centred, 1); // Léger décalage pour le flou

        // Dessiner le texte principal du label
        g.setColour(labelColour);
        g.drawFittedText(globalHealthText, labelBounds, juce::Justification::centred, 1);
        // ----- Fin du label "GLOBAL HEALTH" -----
    }
    else // Fallback if ModernLookAndFeel is not active
    {
        // Default font and colors if ModernLookAndFeel is not active
        juce::Colour scoreColour = green; // Default to green
        juce::Font scoreFont("Arial", 72.0f, juce::Font::bold);
        float fontHeight = scoreFont.getHeight();

        juce::Rectangle<float> totalTextBoundsF (centerX - (scoreZoneRadius - 10.0f), 
                                                 centerY - (fontHeight * 0.5f), 
                                                 (scoreZoneRadius - 10.0f) * 2.0f, 
                                                 fontHeight);
        juce::Rectangle<int> totalTextBounds = totalTextBoundsF.toNearestInt();

        g.setColour(scoreColour.withAlpha(0.4f));
        g.setFont(scoreFont);
        juce::String displayedScoreString = juce::String(juce::roundToInt(currentProgress * 100.0f));
        g.drawFittedText(displayedScoreString, totalTextBounds, juce::Justification::centred, 1);

        juce::String globalHealthText = juce::String("GLOBAL HEALTH").toUpperCase();
        juce::Colour labelColour = juce::Colours::white.withAlpha(0.4f);
        juce::Font labelFont("Arial", 11.0f, juce::Font::bold);
        float labelHeight = labelFont.getHeight();
        float labelWidth = labelFont.getStringWidth(globalHealthText);
        juce::Rectangle<float> labelBoundsF (
            centerX - (labelWidth * 0.5f),
            totalTextBoundsF.getY() + fontHeight + 8.0f,
            labelWidth,
            labelHeight
        );
        juce::Rectangle<int> labelBounds = labelBoundsF.toNearestInt();
        g.setColour(labelColour);
        g.setFont(labelFont);
        g.drawFittedText(globalHealthText, labelBounds, juce::Justification::centred, 1);
    }
    // ----- Fin de l'affichage de la valeur numérique (avec animation roll counter) -----


}

void CircularTrack::resized()
{
    // Pas de logique de redimensionnement spécifique, le dessin s'adapte à la taille
}

void CircularTrack::setProgress(float newProgress)
{
    float oldProgress = targetProgress;
    targetProgress = juce::jlimit(0.0f, 1.0f, newProgress);

    // Préparer l'animation des chiffres
    int oldScore = juce::roundToInt(oldProgress * 100.0f);
    int newScore = juce::roundToInt(targetProgress * 100.0f);

    isCriticalPulseActive = (newScore < 40);
    isWarningParticleActive = (newScore < 30); // Activer les particules si score < 30


    if (oldScore != newScore)
    {
        currentDigits.clear();
        juce::String oldScoreString = juce::String(oldScore);
        for (int i = 0; i < oldScoreString.length(); ++i)
        {
            currentDigits.push_back(oldScoreString[i] - '0');
        }

        targetDigits.clear();
        juce::String newScoreString = juce::String(newScore);
        for (int i = 0; i < newScoreString.length(); ++i)
        {
            targetDigits.push_back(newScoreString[i] - '0');
        }

        // S'assurer que les vecteurs ont la même taille pour l'animation
        size_t maxSize = juce::jmax(currentDigits.size(), targetDigits.size());
        while (currentDigits.size() < maxSize) currentDigits.insert(currentDigits.begin(), 0);
        while (targetDigits.size() < maxSize) targetDigits.insert(targetDigits.begin(), 0);

        digitAnimationOffsets.assign(currentDigits.size(), 0.0f); // Réinitialiser les offsets
        digitAnimationProgress = 0.0f; // Démarrer l'animation des chiffres
    }

    if (!isTimerRunning()) {
        startTimerHz(30); // Réduit à 30 Hz pour améliorer les performances
    }
}

void CircularTrack::timerCallback()
{
    // Ne rien faire si le composant n'est pas visible
    if (!isVisible())
        return;
        
    auto bounds = getLocalBounds().toFloat();
    float centerX = bounds.getCentreX();
    float centerY = bounds.getCentreY();
    const float dt = 1.0f / 30.0f; // Delta time for 30 FPS (mis à jour pour correspondre au nouveau timer)

    // Constantes pour le ressort amorti (ajustées pour une réponse snappy mais pas brutale, comme demandé)
    const float stiffness = 400.0f; 
    const float damping = 30.0f;   
    const float mass = 1.0f;       


    bool needsRepaint = false; // Flag pour optimiser les repaint

    if (isEasterEggActive)
    {
        float currentTime = (float) juce::Time::getMillisecondCounterHiRes() / 1000.0f;
        float elapsed = currentTime - easterEggStartTime;
        const float easterEggDuration = 4.0f; // Durée totale de l'easter egg

        // Animation de l'aiguille (2 tours complets)
        const float needleSpinDuration = 2.0f; // Durée pour les 2 tours
        if (elapsed < needleSpinDuration)
        {
            easterEggNeedleRotation += easterEggNeedleVelocity * dt;
            // Réduire la vitesse progressivement
            easterEggNeedleVelocity = juce::jmax(0.0f, easterEggNeedleVelocity - juce::degreesToRadians(360.0f) * dt); // Décélération
        }
        else if (elapsed < easterEggDuration)
        {
            // Retour à la valeur normale en spring
            float displacement = easterEggTargetProgress - currentProgress;
            float springForce = displacement * stiffness; // Stiffness
            float dampingForce = -animationVelocity * damping; // Damping
            float acceleration = (springForce + dampingForce) / mass; // Mass
            animationVelocity += acceleration * dt;
            currentProgress += animationVelocity * dt;
            float totalAngle = juce::MathConstants<float>::twoPi * 0.75f;
            float startAngle = -juce::MathConstants<float>::halfPi;
            easterEggNeedleRotation = startAngle + (totalAngle * currentProgress); // Aiguille suit la progression normale
        }
        else
        {
            // Fin de l'easter egg
            isEasterEggActive = false;
            setProgress(easterEggTargetProgress); // Retour à la valeur normale
            explosionParticles.clear();
        }

        // Animation des chiffres (défilement rapide)
        const float digitScrollDuration = 1.5f;
        if (elapsed < digitScrollDuration)
        {
            easterEggDigitAnimationProgress = random.nextFloat(); // Chiffres aléatoires rapides
        }
        else if (elapsed < easterEggDuration)
        {
            // Transition vers la valeur cible
            float progressToTarget = (elapsed - digitScrollDuration) / (easterEggDuration - digitScrollDuration);
            easterEggDigitAnimationProgress = juce::jmap(progressToTarget, random.nextFloat(), easterEggTargetProgress);
        }
        else
        {
            easterEggDigitAnimationProgress = easterEggTargetProgress;
        }

        // Particules explosent du centre
        double currentParticleTime = juce::Time::getMillisecondCounterHiRes() * 0.001;
        if (currentParticleTime - lastExplosionParticleEmissionTime >= 0.02 && elapsed < 1.0f) // Émettre pendant la première seconde
        {
            ExplosionParticle newParticle;
            newParticle.colour = juce::Colour::fromHSV(random.nextFloat(), 0.8f, 0.9f, 1.0f); // Couleurs vives aléatoires
            newParticle.initialSize = 5.0f + random.nextFloat() * 10.0f;
            newParticle.maxLifeTime = 0.5f + random.nextFloat() * 0.5f; // Durée de vie courte
            newParticle.position = {centerX, centerY};

            float emissionAngle = random.nextFloat() * juce::MathConstants<float>::twoPi;
            float speed = 50.0f + random.nextFloat() * 50.0f; // Vitesse élevée
            newParticle.velocity = {speed * std::cos(emissionAngle), speed * std::sin(emissionAngle)};

            explosionParticles.push_back(newParticle);
            lastExplosionParticleEmissionTime = currentParticleTime;
        }

        // Mettre à jour et nettoyer les particules d'explosion
        for (int i = (int)explosionParticles.size() - 1; i >= 0; --i)
        {
            explosionParticles[i].lifeTime += dt;
            explosionParticles[i].position += explosionParticles[i].velocity * dt;

            if (explosionParticles[i].lifeTime >= explosionParticles[i].maxLifeTime)
            {
                explosionParticles.erase(explosionParticles.begin() + i);
            }
        }
        needsRepaint = true;
    }
    else // Logique normale si l'easter egg n'est pas actif
    {
        float displacement = targetProgress - currentProgress;
        float springForce = displacement * stiffness;
        float dampingForce = -animationVelocity * damping;
        float acceleration = (springForce + dampingForce) / mass;

        animationVelocity += acceleration * dt;
        currentProgress += animationVelocity * dt;

        // Seuil de détection pour l'arrêt de l'animation du progress bar
        const float stopThreshold = 0.001f; 

        // Animation des chiffres
        if (digitAnimationProgress < 1.0f)
        {
            // Durée de l'animation totale pour les chiffres (par exemple, 500ms)
            const float digitAnimationDuration = 0.5f; 
            const float staggerTime = 0.03f; // 30ms de décalage entre les chiffres

            digitAnimationProgress += dt / digitAnimationDuration;
            digitAnimationProgress = juce::jmin(1.0f, digitAnimationProgress);

            if (auto* laf = dynamic_cast<ModernLookAndFeel*>(&getLookAndFeel()))
            {
                juce::Font scoreFont = laf->getScoreValueFont();
                float fontHeight = scoreFont.getHeight();

                for (size_t i = 0; i < currentDigits.size(); ++i)
                {
                    float digitStaggerProgress = juce::jlimit(0.0f, 1.0f, digitAnimationProgress - (i * staggerTime));
                    
                    // Utiliser une courbe elastic-out pour l'animation des chiffres
                    // cubic-bezier(0.34, 1.56, 0.64, 1) pour overshoot subtil
                    float easedProgress = AnimationCurves::cubicBezierEase(digitStaggerProgress, 0.34f, 1.56f, 0.64f, 1.0f); 

                    if (currentDigits[i] != targetDigits[i])
                    {
                        // Calculer l'offset vertical pour l'animation "slot machine"
                        // Animé de 0 à -fontHeight pour un chiffre qui monte (par exemple, de 0 à 9)
                        // Ou de 0 à +fontHeight pour un chiffre qui descend (par exemple, de 9 à 0)
                        // Pour l'overshoot, l'animation ira au-delà de -fontHeight ou +fontHeight puis reviendra.
                        float startOffset = (currentDigits[i] < targetDigits[i]) ? 0.0f : fontHeight; 
                        float endOffset = (currentDigits[i] < targetDigits[i]) ? -fontHeight : fontHeight;

                        digitAnimationOffsets[i] = juce::jmap(easedProgress, startOffset, endOffset);

                        // Quand l'animation est presque finie pour ce chiffre, snap à la cible
                        if (easedProgress >= 1.0f)
                        {
                            currentDigits[i] = targetDigits[i];
                            digitAnimationOffsets[i] = 0.0f; // Réinitialiser pour éviter de dessiner hors de propos
                        }
                    }
                    else
                    {
                        digitAnimationOffsets[i] = 0.0f; // Pas d'animation si le chiffre est le même
                    }
                    needsRepaint = true;
                }
            }
        }

        // Si on s'approche de la cible et que la vélocité est faible, on peut considérer l'animation comme terminée.
        if (std::abs(targetProgress - currentProgress) < stopThreshold && std::abs(animationVelocity) < stopThreshold)
        {
            currentProgress = targetProgress; // Snap à la valeur cible finale
            animationVelocity = 0.0f;
            
            // Si l'animation des chiffres est également terminée, on peut arrêter le timer
            if (digitAnimationProgress >= 1.0f) {
                // stopTimer(); // Keep timer running for frozen overlay animation
            }
            needsRepaint = true;
        }


        // Animer le pulse critique si actif
        if (isCriticalPulseActive)
        {
            const float pulsePeriodSeconds = 1.2f; // Période de 1200ms
            const float pulseFrequency = 1.0f / pulsePeriodSeconds;
            float time = (float) juce::Time::getMillisecondCounterHiRes() / 1000.0f;
            
            // Animation de l'échelle (sinus inversé pour 1.0 -> 1.02 -> 1.0)
            float sineValue = std::sin(time * juce::MathConstants<float>::twoPi * pulseFrequency);
            criticalPulseScale = juce::jmap(sineValue, -1.0f, 1.0f, 1.0f, 1.02f); // Scale de 1.0 à 1.02

            // Glow rouge intensity ×2 sync avec pulse
            criticalPulseGlowIntensity = juce::jmap(sineValue, -1.0f, 1.0f, 1.0f, 2.0f); // Intensité de 1.0 à 2.0


            // Needle tremble légèrement ±0.5°
            needleTrembleOffset = juce::degreesToRadians(random.nextFloat() * 1.0f - 0.5f); // ±0.5 degrés
            needsRepaint = true;
        }
        else
        {
            // Réinitialiser les valeurs si le pulse critique n'est pas actif
            criticalPulseScale = 1.0f;
            criticalPulseGlowIntensity = 1.0f;
            needleTrembleOffset = 0.0f;
        }


    }
    

    if (needsRepaint)
    {
        repaint();
    }
}

void CircularTrack::mouseDoubleClick(const juce::MouseEvent& event)
{
    if (event.mods.isLeftButtonDown())
    {
        isEasterEggActive = true;
        easterEggNeedleRotation = -juce::MathConstants<float>::halfPi; // Commencer à midi
        easterEggNeedleVelocity = juce::degreesToRadians(720.0f); // 2 tours/sec (360*2)
        easterEggDigitAnimationProgress = 0.0f; // Réinitialiser l'animation des chiffres
        easterEggTargetProgress = 0.75f; // Retour à 75% après l'animation
        easterEggStartTime = (float) juce::Time::getMillisecondCounterHiRes() / 1000.0f;
        
        explosionParticles.clear(); // Nettoyer les anciennes particules
        lastExplosionParticleEmissionTime = juce::Time::getMillisecondCounterHiRes() * 0.001; // Réinitialiser le temps d'émission

        // Changer l'état critique et les particules d'avertissement
        isCriticalPulseActive = false;
        isWarningParticleActive = false;

        startTimerHz(30); // Réduit à 30 Hz pour améliorer les performances
    }
}
