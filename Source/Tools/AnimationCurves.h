#pragma once
#include <JuceHeader.h>
#include <cmath> // Pour std::sqrt et std::cos

namespace AnimationCurves
{
    /**
     * @brief Easing function for a cubic Bezier curve.
     * @param t The linear time input, from 0.0 to 1.0.
     * @param p1x X-coordinate of the first control point.
     * @param p1y Y-coordinate of the first control point.
     * @param p2x X-coordinate of the second control point.
     * @param p2y Y-coordinate of the second control point.
     * @return The eased value, typically between 0.0 and 1.0 (can exceed for overshoot).
     *
     * This function implements the de Casteljau's algorithm for a cubic Bezier curve,
     * but specifically for the Y-component, assuming P0(0,0) and P3(1,1).
     * The X-component is implicitly handled by the input 't' as linear time.
     */
    inline float cubicBezierEase (float t, float p1x, float p1y, float p2x, float p2y)
    {
        // Clamp t to be within 0 and 1
        t = juce::jlimit (0.0f, 1.0f, t);

        // For cubic-bezier easing, we assume P0(0,0) and P3(1,1).
        // We are solving for the Y value given the input time 't'.
        // The Bezier curve equation is:
        // B(t) = (1-t)^3 * P0 + 3 * (1-t)^2 * t * P1 + 3 * (1-t) * t^2 * P2 + t^3 * P3

        // Y component (P0.y = 0, P3.y = 1)
        float y = 3.0f * (1.0f - t) * (1.0f - t) * t * p1y
                + 3.0f * (1.0f - t) * t * t * p2y
                + t * t * t; // P3.y = 1

        return y;
    }

    // You can add more easing functions here, e.g., for spring physics approximation.

    /**
     * @brief Easing function for spring physics animation.
     * @param t The linear time input, from 0.0 to 1.0 (duration of the spring effect).
     * @param stiffness The stiffness coefficient of the spring.
     * @param damping The damping coefficient of the spring.
     * @param mass The mass attached to the spring (default to 1.0f).
     * @param duration The total duration over which the spring effect should approximately complete.
     * @return The eased value, typically between 0.0 and 1.0, with overshoot/bounce.
     */
    inline float springEase (float t, float stiffness, float damping, float mass = 1.0f, float duration = 0.2f)
    {
        // Normaliser t par rapport à la durée pour avoir un t effectif entre 0 et 1 pour la courbe de ressort
        float normalisedTime = t / duration;

        // Clamp t to be within 0 and 1 for the spring curve calculation
        normalisedTime = juce::jlimit (0.0f, 1.0f, normalisedTime);

        // Simplification de l'équation de ressort pour l'easing
        // On peut utiliser une approximation basée sur un mouvement harmonique amorti.
        // Ceci est une approximation et non une simulation physique exacte.
        float w0 = juce::jmax (0.001f, std::sqrt (stiffness / mass)); // Fréquence naturelle
        float zeta = damping / (2.0f * std::sqrt (stiffness * mass)); // Ratio d'amortissement

        float easedValue = 0.0f;

        if (zeta < 1.0f) // Underdamped (oscillation)
        {
            float wd = w0 * std::sqrt (1.0f - zeta * zeta); // Fréquence amortie
            easedValue = 1.0f - (std::exp (-zeta * w0 * normalisedTime) * std::cos (wd * normalisedTime));
        }
        else // Overdamped or Critically damped (pas d'oscillation)
        {
            float r1 = -zeta * w0 + w0 * std::sqrt (zeta * zeta - 1.0f);
            float r2 = -zeta * w0 - w0 * std::sqrt (zeta * zeta - 1.0f);
            
            float A = (1.0f - r2) / (r1 - r2);
            float B = (1.0f - r1) / (r2 - r1);

            easedValue = A * std::exp (r1 * normalisedTime) + B * std::exp (r2 * normalisedTime);
        }
        
        return easedValue;
    }
}

