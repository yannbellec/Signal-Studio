#include "GraphEngine.h"
#include <algorithm>
#include <cmath>

void GraphEngine::updatePhysics(float /*timeSeconds*/, float dtSeconds)
{
    const float dt = std::clamp(dtSeconds, 0.001f, 0.05f);
    constexpr double kTwoPi = 6.28318530717958647692;

    for (auto& n : nodes)
    {
        // Incrémenter la phase avec dt (stable) — ne pas utiliser t_mural*ω en float : après
        // quelques heures, t est si grand que ω*Δt tombe sous le pas ULP de θ → point figé.
        n.orbitAngle += static_cast<double>(kOmega) * static_cast<double>(dt);
        const double theta = std::fmod(n.orbitAngle, kTwoPi);
        n.x = n.anchorX + kOrbitRadius * static_cast<float>(std::cos(theta));
        n.y = n.anchorY + kOrbitRadius * static_cast<float>(std::sin(theta));
        n.vx = 0.0f;
        n.vy = 0.0f;
    }
}
