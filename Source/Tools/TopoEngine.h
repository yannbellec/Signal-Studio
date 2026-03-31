#pragma once

#include <JuceHeader.h>
#include <vector>
#include <utility>

// Moteur générique pour interpolation IDW des topos scalp.
// Partagé entre le tool template (TopoplotView) et la fenêtre RE-REF.
class TopoEngine
{
public:
    TopoEngine() = default;
    ~TopoEngine() = default;

    // positions : coordonnées normalisées [0..1] dans le carré topo (x,y).
    // includeFlags : même taille que positions, true = inclus dans l'IDW.
    void setElectrodes(const std::vector<std::pair<float, float>>& positions,
                       const std::vector<bool>& includeFlags);

    // values : une valeur par électrode (même ordre que positions).
    void setValues(const std::vector<float>& values);

    // Palette divergente (Delta) ou standard (Before/After).
    void setMode(bool isDeltaMode);

    // Construit la matrice de poids IDW + masque de tête si nécessaire.
    void ensureIdwReady();

    // Remplit une image ARGB sur la grille topo interne et renvoie true si succès.
    bool render(juce::Image& outImage);

private:
    // Paramètres de grille (repris du TopoplotView original).
    static constexpr int topoGridW = 200;
    static constexpr int topoGridH = 200;

    // État courant
    std::vector<std::pair<float, float>> electrodePositions_; // normalisées [0..1]
    std::vector<bool> includeFlags_;
    std::vector<float> values_; // une valeur par électrode

    bool isDeltaMode_ = false;

    // Cache IDW (repris de TopoplotView)
    std::vector<float> idwWeights_;      // size = topoGridW*topoGridH*nEl (row-major: px*nEl + e)
    std::vector<uint8_t> headMask_;     // size = topoGridW*topoGridH (1=in head ellipse)
    int idwNumElectrodes_ = 0;
    std::vector<int> idwElectrodeToAll_; // size=nEl, maps IDW electrode index -> electrodePositions index
    bool idwValid_ = false;

    juce::Image topoImage_; // rendu RGBA sur la grille topo

    void buildIdwWeightMatrix();
    void renderTopoImage();
};

