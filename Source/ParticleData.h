#pragma once

/** Données pures pour un nœud du graphe RELATION (aucune dépendance JUCE). */
struct Node
{
    int id = 0;
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float radius = 7.0f;
    /** Centre autour duquel le nœud flotte (idle) ; à l’init : x = y = anchorX = anchorY. */
    float anchorX = 0.0f;
    float anchorY = 0.0f;
    /** Phase orbitale accumulée (double évite la perte de précision sur gros time mural). */
    double orbitAngle = 0.0;
};
