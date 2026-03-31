#pragma once

#include <JuceHeader.h>
#include <algorithm>
#include <cmath>
#include <limits>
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
                       const std::vector<bool>& includeFlags)
    {
        electrodePositions_ = positions;
        includeFlags_ = includeFlags;
        idwValid_ = false;
    }

    // values : une valeur par électrode (même ordre que positions).
    void setValues(const std::vector<float>& values)
    {
        values_ = values;
    }

    // Palette divergente (Delta) ou standard (Before/After).
    void setMode(bool isDeltaMode)
    {
        isDeltaMode_ = isDeltaMode;
    }

    // Construit la matrice de poids IDW + masque de tête si nécessaire.
    void ensureIdwReady()
    {
        buildIdwWeightMatrix();
    }

    // Remplit une image ARGB sur la grille topo interne et renvoie true si succès.
    bool render(juce::Image& outImage)
    {
        if (!idwValid_ || electrodePositions_.empty() || values_.empty() || idwNumElectrodes_ <= 0)
            return false;

        renderTopoImage();
        if (!topoImage_.isValid())
            return false;

        outImage = topoImage_;
        return true;
    }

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

    void buildIdwWeightMatrix()
    {
        idwElectrodeToAll_.clear();
        idwElectrodeToAll_.reserve(electrodePositions_.size());

        // Utiliser uniquement les électrodes marquées includeFlags_ pour l'IDW.
        const int nAll = (int)electrodePositions_.size();
        for (int i = 0; i < nAll; ++i)
        {
            const bool include = (i < (int)includeFlags_.size()) ? includeFlags_[(size_t)i] : true;
            if (include)
                idwElectrodeToAll_.push_back(i);
        }

        const int nEl = (int)idwElectrodeToAll_.size();
        if (nEl <= 0)
            return;

        if (idwValid_ && idwNumElectrodes_ == nEl && !idwWeights_.empty() && !headMask_.empty())
            return;

        idwNumElectrodes_ = nEl;
        idwValid_ = false;

        const int W = topoGridW;
        const int H = topoGridH;
        const int nPx = W * H;
        idwWeights_.assign((size_t)nPx * (size_t)nEl, 0.0f);
        headMask_.assign((size_t)nPx, 0);

        // Ellipse head mask in topo grid coordinates (mêmes paramètres que TopoplotView).
        const float cx = W * 0.5f;
        const float cy = H * 0.51f;
        const float rx = W * 0.42f;
        const float ry = H * 0.44f;

        // Precompute electrode pixel positions on topo grid
        std::vector<float> ex((size_t)nEl), ey((size_t)nEl);
        for (int e = 0; e < nEl; ++e)
        {
            const int allIdx = idwElectrodeToAll_[(size_t)e];
            const auto& pos = electrodePositions_[(size_t)allIdx];
            ex[(size_t)e] = pos.first  * (float)W;
            ey[(size_t)e] = pos.second * (float)H;
        }

        // IDW power p=2 => weight = 1/(d^2 + 0.5)
        for (int py = 0; py < H; ++py)
        {
            for (int px = 0; px < W; ++px)
            {
                const float nx = ((float)px - cx) / rx;
                const float ny = ((float)py - cy) / ry;
                const int pxIdx = py * W + px;
                if (nx * nx + ny * ny > 1.0f)
                    continue;
                headMask_[(size_t)pxIdx] = 1;

                float sumW = 0.0f;
                float* row = idwWeights_.data() + (size_t)pxIdx * (size_t)nEl;
                for (int e = 0; e < nEl; ++e)
                {
                    const float dx = (float)px - ex[(size_t)e];
                    const float dy = (float)py - ey[(size_t)e];
                    const float d2 = dx * dx + dy * dy;
                    const float w  = 1.0f / (d2 + 0.5f);
                    row[(size_t)e] = w;
                    sumW += w;
                }
                const float inv = (sumW > 0.0f) ? (1.0f / sumW) : 0.0f;
                for (int e = 0; e < nEl; ++e)
                    row[(size_t)e] *= inv;
            }
        }

        topoImage_ = juce::Image(juce::Image::ARGB, W, H, true);
        idwValid_ = true;
    }

    static void jetColormapLocal(float v01, uint8_t& r, uint8_t& g, uint8_t& b)
    {
        v01 = juce::jlimit(0.0f, 1.0f, v01);
        const float four = 4.0f;
        float rF = juce::jlimit(0.0f, 1.0f, juce::jmin(four * v01 - 1.5f, -four * v01 + 4.5f));
        float gF = juce::jlimit(0.0f, 1.0f, juce::jmin(four * v01 - 0.5f, -four * v01 + 3.5f));
        float bF = juce::jlimit(0.0f, 1.0f, juce::jmin(four * v01 + 0.5f, -four * v01 + 2.5f));

        auto clamp8 = [](int x) { return (uint8_t) juce::jlimit(0, 255, x); };
        r = clamp8((int)std::round(rF * 255.0f));
        g = clamp8((int)std::round(gF * 255.0f));
        b = clamp8((int)std::round(bF * 255.0f));
    }

    void renderTopoImage()
    {
        if (!idwValid_ || values_.empty() || idwNumElectrodes_ <= 0 || electrodePositions_.empty())
            return;

        const int W   = topoGridW;
        const int H   = topoGridH;
        const int nEl = idwNumElectrodes_;

        // Cas spécial Delta : palette divergente bleu/rouge centrée sur 0.
        if (isDeltaMode_)
        {
            float vMin = std::numeric_limits<float>::infinity();
            float vMax = -std::numeric_limits<float>::infinity();
            for (int e = 0; e < nEl; ++e)
            {
                const int allIdx = idwElectrodeToAll_[(size_t)e];
                const float v    = values_[(size_t)allIdx]; // delta[i]
                vMin = std::min(vMin, v);
                vMax = std::max(vMax, v);
            }

            if (!std::isfinite(vMin) || !std::isfinite(vMax))
                return;

            const float deltaMax = std::max(std::abs(vMin), std::abs(vMax));
            if (deltaMax < 1.0e-6f)
                return;

            const float neutralThresh = 0.05f * deltaMax;

            std::vector<float> deltas((size_t)nEl, 0.0f);
            for (int e = 0; e < nEl; ++e)
            {
                const int allIdx = idwElectrodeToAll_[(size_t)e];
                deltas[(size_t)e] = values_[(size_t)allIdx];
            }

            juce::Image::BitmapData bd(topoImage_, juce::Image::BitmapData::writeOnly);
            for (int py = 0; py < H; ++py)
            {
                auto* line = bd.getLinePointer(py);
                for (int px = 0; px < W; ++px)
                {
                    const int idx = py * W + px;
                    if (!headMask_[(size_t)idx])
                    {
                        line[px * 4 + 0] = 0;
                        line[px * 4 + 1] = 0;
                        line[px * 4 + 2] = 0;
                        line[px * 4 + 3] = 0;
                        continue;
                    }

                    const float* row = idwWeights_.data() + (size_t)idx * (size_t)nEl;
                    float d = 0.0f;
                    for (int e = 0; e < nEl; ++e)
                        d += row[(size_t)e] * deltas[(size_t)e]; // interpolation IDW

                    const float mag = std::abs(d);
                    if (mag < neutralThresh)
                    {
                        // zone quasi nulle = gris neutre
                        line[px * 4 + 0] = 0x20;
                        line[px * 4 + 1] = 0x20;
                        line[px * 4 + 2] = 0x20;
                        line[px * 4 + 3] = 0xff;
                        continue;
                    }

                    const float v01 = juce::jlimit(0.0f, 1.0f, mag / deltaMax);
                    uint8_t r, g, b;
                    // Palette divergente simple: bleu pour négatif, rouge pour positif.
                    if (d > 0.0f)
                    {
                        // rouge
                        r = (uint8_t) juce::jlimit(0, 255, (int)std::round(128.0f + 127.0f * v01));
                        g = (uint8_t) juce::jlimit(0, 255, (int)std::round(32.0f  * (1.0f - v01)));
                        b = (uint8_t) juce::jlimit(0, 255, (int)std::round(32.0f  * (1.0f - v01)));
                    }
                    else
                    {
                        // bleu
                        r = (uint8_t) juce::jlimit(0, 255, (int)std::round(32.0f  * (1.0f - v01)));
                        g = (uint8_t) juce::jlimit(0, 255, (int)std::round(32.0f  * (1.0f - v01)));
                        b = (uint8_t) juce::jlimit(0, 255, (int)std::round(128.0f + 127.0f * v01));
                    }

                    line[px * 4 + 0] = b;
                    line[px * 4 + 1] = g;
                    line[px * 4 + 2] = r;
                    line[px * 4 + 3] = 0xff;
                }
            }

            return;
        }

        // Cas standard (Before / After): palette jet classique.
        float vMin = std::numeric_limits<float>::infinity();
        float vMax = -std::numeric_limits<float>::infinity();
        const int nAll = (int)electrodePositions_.size();
        for (int allIdx = 0; allIdx < nAll; ++allIdx)
        {
            const bool include = (allIdx < (int)includeFlags_.size()) ? includeFlags_[(size_t)allIdx] : true;
            if (!include)
                continue;
            if (allIdx >= (int)values_.size())
                continue;
            const float v = values_[(size_t)allIdx];
            vMin = std::min(vMin, v);
            vMax = std::max(vMax, v);
        }

        if (!std::isfinite(vMin) || !std::isfinite(vMax) || std::abs(vMax - vMin) < 1.0e-6f)
            return;

        // Préparer un tableau des valeurs normalisées [0..1] pour les électrodes IDW.
        std::vector<float> normVals((size_t)nEl, 0.0f);
        const float denom = (vMax - vMin) + 1.0e-6f;
        for (int e = 0; e < nEl; ++e)
        {
            const int allIdx = idwElectrodeToAll_[(size_t)e];
            if (allIdx < 0 || allIdx >= (int)values_.size())
                continue;
            const float v = values_[(size_t)allIdx];
            normVals[(size_t)e] = (v - vMin) / denom;
        }

        juce::Image::BitmapData bd(topoImage_, juce::Image::BitmapData::writeOnly);
        for (int py = 0; py < H; ++py)
        {
            auto* line = bd.getLinePointer(py);
            for (int px = 0; px < W; ++px)
            {
                const int idx = py * W + px;
                if (!headMask_[(size_t)idx])
                {
                    line[px * 4 + 0] = 0;
                    line[px * 4 + 1] = 0;
                    line[px * 4 + 2] = 0;
                    line[px * 4 + 3] = 0;
                    continue;
                }

                const float* row = idwWeights_.data() + (size_t)idx * (size_t)nEl;
                float s = 0.0f;
                for (int e = 0; e < nEl; ++e)
                    s += row[(size_t)e] * normVals[(size_t)e];

                const float v01 = juce::jlimit(0.0f, 1.0f, s);
                uint8_t r, g, b;
                jetColormapLocal(v01, r, g, b);

                line[px * 4 + 0] = b;
                line[px * 4 + 1] = g;
                line[px * 4 + 2] = r;
                line[px * 4 + 3] = 0xff;
            }
        }
    }
};

