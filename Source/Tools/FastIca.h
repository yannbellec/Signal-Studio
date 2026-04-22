#pragma once
#include "Recording.h"

/**
 * FastICA (Hyvärinen & Oja, non-linéarité tanh, déflation).
 * — **Ne remplace plus** les traces capteur par les IC : les sources vont dans
 *   `Recording::icaTimeCourses`, la matrice W (blanchi) et la topographie dans
 *   `Recording::icaWOnWhitened`, `icaTopography`, etc.
 * — L’EEG en `channels` est restauré tel qu’au moment du RUN (pour ICLabel / RECON).
 *
 * Limites : PCA/ICA « maison » (itérations de puissance + déflation) — pour production
 * haute densité, prévoir Eigen/LAPACK et critère de convergence.
 * Le nombre de points de temps utilisés pour l’ajustement est plafonné (sous-échantillonnage
 * régulier au-delà) pour éviter des durées de calcul prohibitives sur de longs fichiers.
 */
struct FastIca
{
    /** Réinitialise uniquement les champs ICA du `Recording`. */
    static void clearIcaInRecording (Recording& rec);

    /** Calcule l’ICA à partir de `rec.channels`, restaure les mêmes traces, remplit `ica*`. */
    static bool runOnRecording (Recording& rec, juce::String& errorMessage);
};
