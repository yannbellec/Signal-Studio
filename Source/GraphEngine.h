#pragma once

#include "ParticleData.h"
#include <vector>

/** Moteur logique : mouvement circulaire lent et régulier autour de l’ancre (pas d’aléatoire). */
class GraphEngine
{
public:
    std::vector<Node> nodes;

    /** timeSeconds : ignoré (compat). dtSeconds : pas réel (s) — intégration de la phase orbitale. */
    void updatePhysics(float timeSeconds, float dtSeconds);

private:
    /** Rayon du petit cercle autour de chaque ancre (px), volontairement modeste. */
    static constexpr float kOrbitRadius = 11.0f;
    /** Vitesse angulaire (rad/s) — faible = mouvement calme et lent. */
    static constexpr float kOmega = 0.055f;
};
