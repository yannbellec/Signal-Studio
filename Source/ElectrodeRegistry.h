#pragma once

#include <JuceHeader.h>

class ElectrodeRegistry final
{
public:
    struct ElectrodeCoords
    {
        float x2d = 0.0f, y2d = 0.0f;  // azimuthal equidistant projected
        float theta = 0.0f, phi = 0.0f; // angular raw (degrees)
        float x3d = 0.0f, y3d = 0.0f, z3d = 0.0f; // unit sphere, MNE_head convention
    };

    static ElectrodeRegistry& getInstance();

    // rawName is matched case-insensitively against canonical keys AND aliases.
    // Returns false if unknown.
    bool resolve(const juce::String& rawName, ElectrodeCoords& out) const;

    [[deprecated("Use resolve(rawName, ElectrodeCoords&) instead")]]
    bool resolve(const juce::String& rawName,
                 float& outX, float& outY,
                 float& outX3d, float& outY3d, float& outZ3d) const;

    // Thin wrapper over resolve() returning only 3D coords.
    bool get3DPosition(const juce::String& rawName, float& x, float& y, float& z) const;

    // Returns canonical key ("FP1") or empty string if unknown.
    juce::String canonicalize(const juce::String& rawName) const;

    // Returns empty string when the registry loaded correctly.
    juce::String getLoadError() const { const juce::ScopedLock lock(mutex_); return loadError_; }

    // Converts MNE_head coords (x=right, y=anterior/nose, z=superior/vertex)
    // into the lh.seghead-derived render space (x=right, y=up, z=anterior).
    // Mapping:
    //   xr =  x_mne   (right stays right)
    //   yr =  z_mne   (vertex becomes up)
    //   zr =  y_mne   (nose becomes anterior, positive)
    static void toRenderSpace(float xm, float ym, float zm,
                              float& xr, float& yr, float& zr)
    {
        xr =  xm;
        yr =  zm;
        zr =  ym;
    }

private:
    ElectrodeRegistry();

    static juce::String normalizeNameForLookup(const juce::String& raw);

    juce::String canonicalizeUnlocked(const juce::String& rawName) const;
    void load();

    mutable juce::CriticalSection mutex_;
    bool loaded_ = false;
    juce::String loadError_;

    // canonical (normalized) -> entry
    juce::HashMap<juce::String, ElectrodeCoords> entriesByCanonical_;

    // normalized alias -> canonical key
    juce::HashMap<juce::String, juce::String> canonicalByAlias_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ElectrodeRegistry)
};

