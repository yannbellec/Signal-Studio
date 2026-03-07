#include "Recording.h"
#include <numeric> // Pour std::accumulate
#include <cmath>   // Pour std::sqrt
#include <algorithm> // Pour std::min/max

void Recording::calculateMeanPerElectrode()
{
    electrodeHealthScores.clear(); // Effacer les anciens scores
    electrodeHealthScores.reserve(channels.size()); // Réserver de l'espace

    for (const auto& channel : channels)
    {
        if (!channel.samples.empty())
        {
            float sum = std::accumulate(channel.samples.begin(), channel.samples.end(), 0.0f);
            float mean = sum / (float)channel.samples.size();
            electrodeHealthScores.push_back(mean); // Stocker la moyenne comme score (en μV)
        }
        else
        {
            electrodeHealthScores.push_back(0.0f); // Si le canal est vide, la moyenne est 0
        }
    }
}

void Recording::calculateNoiseLevel()
{
    electrodeNoiseScores.clear(); // Effacer les anciens scores de bruit
    electrodeNoiseScores.reserve(channels.size()); // Réserver de l'espace

    const float noiseThreshold = 50.0f; // 50μV typique EEG

    // Assurez-vous que les moyennes ont déjà été calculées
    if (electrodeHealthScores.empty() || electrodeHealthScores.size() != channels.size())
    {
        // Cela devrait idéalement déclencher une erreur ou un avertissement plus robuste.
        // Pour l'instant, nous allons recalculer les moyennes si nécessaire.
        calculateMeanPerElectrode();
    }

    for (size_t i = 0; i < channels.size(); ++i)
    {
        const auto& channel = channels[i];
        if (!channel.samples.empty())
        {
            float mean = electrodeHealthScores[i];
            float varianceSum = 0.0f;
            for (float sample : channel.samples)
            {
                varianceSum += (sample - mean) * (sample - mean);
            }
            float variance = varianceSum / (float)channel.samples.size();
            float stdDev = std::sqrt(variance); // RMS noise en μV

            // Calcul du score de bruit, clamper entre 0 et 100
            float noiseScore = 100.0f * (1.0f - stdDev / noiseThreshold);
            noiseScore = juce::jlimit(0.0f, 100.0f, noiseScore);
            
            electrodeNoiseScores.push_back(noiseScore);
        }
        else
        {
            electrodeNoiseScores.push_back(0.0f); // Si le canal est vide, le score de bruit est 0
        }
    }
}

void Recording::calculateBaselineDrift()
{
    electrodeDriftCounts.clear();
    electrodeDriftCounts.reserve(channels.size());
    totalWindowsPerElectrode.clear(); // Clear and reserve for total windows
    totalWindowsPerElectrode.reserve(channels.size());

    const float driftThreshold = 10.0f; // 10μV/s
    const int windowDurationSeconds = 5; // Fenêtre de 5 secondes

    // S'assurer que sampleRate est valide avant de calculer windowSize
    if (sampleRate <= 0.0)
    {
        // Gérer le cas où sampleRate n'est pas valide (par exemple, logger une erreur ou ignorer le calcul)
        for (size_t i = 0; i < channels.size(); ++i) { electrodeDriftCounts.push_back(0); totalWindowsPerElectrode.push_back(0);}
        return;
    }
    
    const int windowSize = static_cast<int>(sampleRate * windowDurationSeconds);

    // Calculer mean_t et variance_t une seule fois pour une fenêtre donnée (t = [0, 1, ..., windowSize-1])
    float sum_t = 0.0f;
    for (int t_val = 0; t_val < windowSize; ++t_val) { sum_t += t_val; }
    float mean_t = sum_t / (float)windowSize;

    float variance_t = 0.0f;
    for (int t_val = 0; t_val < windowSize; ++t_val) { variance_t += (t_val - mean_t) * (t_val - mean_t); }
    variance_t /= (float)windowSize; // Variance de t

    for (const auto& channel : channels)
    {
        int driftCount = 0;
        int totalWindows = 0;
        if (channel.samples.size() >= windowSize)
        {
            for (size_t i = 0; i <= channel.samples.size() - windowSize; i += windowSize)
            {
                totalWindows++;
                // Extraire la fenêtre de signal
                std::vector<float> windowSamples (channel.samples.begin() + i, channel.samples.begin() + i + windowSize);

                // Calculer mean_s pour la fenêtre
                float sum_s = std::accumulate(windowSamples.begin(), windowSamples.end(), 0.0f);
                float mean_s = sum_s / (float)windowSize;

                // Calculer la covariance(t, signal)
                float covariance_ts = 0.0f;
                for (int j = 0; j < windowSize; ++j)
                {
                    covariance_ts += (j - mean_t) * (windowSamples[j] - mean_s);
                }
                covariance_ts /= (float)windowSize;

                // Calculer la pente
                if (variance_t > 1.0e-6f) // Éviter la division par zéro
                {
                    float slope = covariance_ts / variance_t; // Pente en μV / (unité de temps interne, ici échantillon)

                    // Convertir la pente en μV/s. La pente est actuellement en μV par échantillon.
                    // Pour l'avoir en μV par seconde, on multiplie par le nombre d'échantillons par seconde (sampleRate).
                    float slopePerSecond = slope * (float)sampleRate;

                    if (std::abs(slopePerSecond) > driftThreshold)
                    {
                        driftCount++;
                    }
                }
            }
        }
        electrodeDriftCounts.push_back(driftCount);
        totalWindowsPerElectrode.push_back(totalWindows);
    }
}

void Recording::calculateImpedanceScores()
{
    electrodeImpedanceScores.clear();
    electrodeImpedanceScores.reserve(channels.size());

    const float impedanceThreshold = 5.0f; // Typiquement, >5kOhm est mauvais
    
    if (!impedanceData.empty() && impedanceData.size() == channels.size())
    {
        // Si les données d'impédance sont disponibles, calculer directement le score
        for (size_t i = 0; i < channels.size(); ++i)
        {
            float impedance = impedanceData[i]; // Impédance en kΩ
            float score = 100.0f - (impedance * 5.0f); // Pénalité: 5 points par kΩ
            electrodeImpedanceScores.push_back(juce::jlimit(0.0f, 100.0f, score));
        }
    }
    else
    {
        // Si pas d'impédance directe, estimer via corrélation avec voisins
        // Pour le dummy data, nous allons simuler un score de corrélation.
        // Dans une implémentation réelle, cela impliquerait des calculs complexes avec les voisins.
        // Pour l'instant, nous allons attribuer un score aléatoire pour la simulation.
        for (size_t i = 0; i < channels.size(); ++i)
        {
            // Simuler une corrélation moyenne avec des voisins entre 0.6 et 0.95
            float simulatedCorrScore = 0.6f + (juce::Random::getSystemRandom().nextFloat() * 0.35f);
            float impedanceScore = 100.0f * simulatedCorrScore;
            electrodeImpedanceScores.push_back(juce::jlimit(0.0f, 100.0f, impedanceScore));
        }
    }
}

void Recording::calculateFlatlineScores()
{
    electrodeFlatScores.clear();
    electrodeFlatScores.reserve(channels.size());

    // Simulation pour les données factices
    for (size_t i = 0; i < channels.size(); ++i)
    {
        // Simuler un score de flatline aléatoire (0-100)
        float flatScore = juce::Random::getSystemRandom().nextFloat() * 100.0f;
        electrodeFlatScores.push_back(juce::jlimit(0.0f, 100.0f, flatScore));
    }
}

void Recording::calculateClippingScores()
{
    electrodeClipScores.clear();
    electrodeClipScores.reserve(channels.size());

    // Simulation pour les données factices
    for (size_t i = 0; i < channels.size(); ++i)
    {
        // Simuler un score de clipping aléatoire (0-100)
        float clipScore = juce::Random::getSystemRandom().nextFloat() * 100.0f;
        electrodeClipScores.push_back(juce::jlimit(0.0f, 100.0f, clipScore));
    }
}

void Recording::calculateHealthScores()
{
    // 1. Calculer les moyennes par électrode
    calculateMeanPerElectrode();

    // 2. Calculer le niveau de bruit par électrode
    calculateNoiseLevel();

    // 3. Calculer la dérive de la ligne de base par électrode
    calculateBaselineDrift();

    // 4. Calculer les scores d'impédance (si applicable)
    calculateImpedanceScores();

    // 5. Calculer les scores de flatline
    calculateFlatlineScores();

    // 6. Calculer les scores de clipping
    calculateClippingScores();

    // 7. Calculer le score de dérive (driftScore)
    electrodeDriftScores.clear();
    electrodeDriftScores.reserve(channels.size());
    // const float driftPenaltyThreshold = 0.10f; // Pénalise si >10% windows ont drift - Moved to individual score calculation if needed

    for (size_t i = 0; i < channels.size(); ++i)
    {
        float driftScore = 100.0f; // Score par défaut parfait
        if (totalWindowsPerElectrode[i] > 0)
        {
            float driftRatio = (float)electrodeDriftCounts[i] / (float)totalWindowsPerElectrode[i];
            driftScore = 100.0f * (1.0f - driftRatio);
        }
        electrodeDriftScores.push_back(juce::jlimit(0.0f, 100.0f, driftScore));
    }

    // 8. Détection des outliers et calcul du score d'outliers
    electrodeOutlierScores.clear();
    electrodeOutlierScores.reserve(channels.size());
    // const float zScoreThreshold = 3.0f; // Si |zScore[j]| > 3.0
    // const float outlierPenaltyThreshold = 0.01f; // Pénalise si >1% points sont outliers - Moved to individual score calculation if needed

    for (size_t i = 0; i < channels.size(); ++i)
    {
        const auto& channel = channels[i];
        float outlierScore = 100.0f; // Score par défaut parfait

        if (!channel.samples.empty() && electrodeHealthScores[i] != 0.0f)
        {
            float mean = electrodeHealthScores[i]; // Utiliser la moyenne déjà calculée
            
            // Recalculer stdDev car calculateNoiseLevel ne la stocke pas directement
            float varianceSum = 0.0f;
            for (float sample : channel.samples)
            {
                varianceSum += (sample - mean) * (sample - mean);
            }
            float variance = varianceSum / (float)channel.samples.size();
            float stdDev = std::sqrt(variance);

            if (stdDev > 1.0e-6f) // Éviter la division par zéro
            {
                int outlierCount = 0;
                const float zScoreThreshold = 3.0f; // Déplacé ici pour éviter la redéfinition
                for (float sample : channel.samples)
                {
                    float zScore = (sample - mean) / stdDev;
                    if (std::abs(zScore) > zScoreThreshold)
                    {
                        outlierCount++;
                    }
                }
                float outlierRatio = (float)outlierCount / (float)channel.samples.size();
                outlierScore = 100.0f * (1.0f - outlierRatio);
            }
        }
        electrodeOutlierScores.push_back(juce::jlimit(0.0f, 100.0f, outlierScore));
    }

    // 9. Calcul du score composite par électrode (qualityScore)
    electrodeQualityScores.clear();
    electrodeQualityScores.reserve(channels.size());

    // Pondérations typiques
    const float w_noise = 0.30f;
    const float w_drift = 0.25f;
    const float w_outlier = 0.20f;
    const float w_flat = 0.10f;
    const float w_clip = 0.10f;
    const float w_impedance = 0.05f;

    for (size_t i = 0; i < channels.size(); ++i)
    {
        float noise = (i < electrodeNoiseScores.size()) ? electrodeNoiseScores[i] : 100.0f;
        float drift = (i < electrodeDriftScores.size()) ? electrodeDriftScores[i] : 100.0f;
        float outlier = (i < electrodeOutlierScores.size()) ? electrodeOutlierScores[i] : 100.0f;
        float flat = (i < electrodeFlatScores.size()) ? electrodeFlatScores[i] : 100.0f;
        float clip = (i < electrodeClipScores.size()) ? electrodeClipScores[i] : 100.0f;
        float impedance = (i < electrodeImpedanceScores.size()) ? electrodeImpedanceScores[i] : 100.0f;

        float qualityScore = (
            w_noise * noise +
            w_drift * drift +
            w_outlier * outlier +
            w_flat * flat +
            w_clip * clip +
            w_impedance * impedance
        );
        electrodeQualityScores.push_back(juce::jlimit(0.0f, 100.0f, qualityScore));
    }

    // 10. Calcul du globalHealthScore et des pourcentages de répartition
    if (channels.empty() || electrodeQualityScores.empty())
    {
        globalHealthScore = 0.0f;
        impedancePercentage = 0.0f;
        noisePercentage = 0.0f;
        artifactsPercentage = 0.0f;
        return;
    }

    // Global Health Score est la moyenne des electrodeQualityScores
    float sumQualityScores = 0.0f;
    for (float score : electrodeQualityScores) { sumQualityScores += score; }
    globalHealthScore = (sumQualityScores / (float)electrodeQualityScores.size()) / 100.0f; // Convertir en 0.0-1.0
    globalHealthScore = juce::jlimit(0.0f, 1.0f, globalHealthScore);

    // Calcul des pourcentages de répartition (plus grande pénalité = plus grand pourcentage)
    // Pour les pourcentages, nous voulons la "mauvaise" qualité, donc (100 - score) / 100
    float avgImpedanceBadness = 0.0f;
    if (!electrodeImpedanceScores.empty())
    {
        float sumBadness = 0.0f;
        for (float score : electrodeImpedanceScores) { sumBadness += (100.0f - score); }
        avgImpedanceBadness = sumBadness / (float)electrodeImpedanceScores.size();
    }
    impedancePercentage = juce::jlimit(0.0f, 1.0f, avgImpedanceBadness / 100.0f);

    float avgNoiseBadness = 0.0f;
    if (!electrodeNoiseScores.empty())
    {
        float sumBadness = 0.0f;
        for (float score : electrodeNoiseScores) { sumBadness += (100.0f - score); }
        avgNoiseBadness = sumBadness / (float)electrodeNoiseScores.size();
    }
    noisePercentage = juce::jlimit(0.0f, 1.0f, avgNoiseBadness / 100.0f);

    // Pour les artéfacts, nous combinons la dérive, les outliers, flatline et clipping
    float sumArtifactBadness = 0.0f;
    int artifactScoresCount = 0;
    for (size_t i = 0; i < channels.size(); ++i)
    {
        float currentArtifactBadness = 0.0f;
        if (i < electrodeDriftScores.size()) currentArtifactBadness += (100.0f - electrodeDriftScores[i]) * w_drift;
        if (i < electrodeOutlierScores.size()) currentArtifactBadness += (100.0f - electrodeOutlierScores[i]) * w_outlier;
        if (i < electrodeFlatScores.size()) currentArtifactBadness += (100.0f - electrodeFlatScores[i]) * w_flat;
        if (i < electrodeClipScores.size()) currentArtifactBadness += (100.0f - electrodeClipScores[i]) * w_clip;

        // Normaliser ce score combiné par la somme des poids utilisés
        float sumWeights = 0.0f;
        if (i < electrodeDriftScores.size()) sumWeights += w_drift;
        if (i < electrodeOutlierScores.size()) sumWeights += w_outlier;
        if (i < electrodeFlatScores.size()) sumWeights += w_flat;
        if (i < electrodeClipScores.size()) sumWeights += w_clip;

        if (sumWeights > 0.0f)
        {
            sumArtifactBadness += currentArtifactBadness / sumWeights; // Normalisation
            artifactScoresCount++;
        }
    }

    float avgArtifactBadness = 0.0f;
    if (artifactScoresCount > 0) { avgArtifactBadness = sumArtifactBadness / (float)artifactScoresCount; }
    artifactsPercentage = juce::jlimit(0.0f, 1.0f, avgArtifactBadness / 100.0f);}