#pragma once

#include <JuceHeader.h>
#include "ElectrodeRegistry.h"
#include <array>
#include <map>
#include <vector>

/** Maillage généré par scripts/generate_head_mesh.py — Documents/Signal Studio/Resources. */
juce::File getHeadMeshFile();

class HeadRenderer final : public juce::Component
{
public:
    HeadRenderer();
    ~HeadRenderer() override = default;

    bool loadMeshFromFile();

    void setElectrodes(const std::vector<juce::String>& channelNames);

    void setElectrodeValues(const std::map<juce::String, float>& values);

    float zoom = 1.0f;

    void paint(juce::Graphics& g) override;
    void resized() override {}

    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

private:
    struct Contour
    {
        std::vector<std::array<float, 2>> points;
    };

    struct Electrode
    {
        juce::String canonical;
        juce::String label;
        ElectrodeRegistry::ElectrodeCoords coords;
        float xr = 0.0f, yr = 0.0f, zr = 0.0f;
        bool hasValue = false;
        float value = 0.0f;
    };

    /** Vue de face orthogonale fixe : échelle uniforme sur X et Y uniquement (pas de perspective). */
    juce::Point<float> projectWorldPoint(float xJson, float yJson, float zJson) const;

    static juce::Colour divergingBlueWhiteRed(float v);

    juce::CriticalSection mutex_;
    std::vector<Contour> contours_;

    std::vector<Electrode> electrodes_;
    std::map<juce::String, float> valuesByCanonical_;

    bool dragging_ = false;
    juce::Point<float> lastMouse_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HeadRenderer)
};
