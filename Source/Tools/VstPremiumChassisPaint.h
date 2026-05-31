#pragma once

#include <JuceHeader.h>
#include <cmath>

/** Fond châssis VST premium (équivalent CSS .vst-chassis-perfect). */
namespace VstPremiumChassisPaint
{
inline juce::Colour outerBackground() { return juce::Colour (0xff0a0b0d); }
inline juce::Colour gradientHighlight() { return juce::Colour (0xff363940); }
inline juce::Colour gradientBase() { return juce::Colour (0xff0f1012); }
inline juce::Colour gradientLighterHighlight() { return juce::Colour (0xff484c55); }
inline juce::Colour gradientLighterBase() { return juce::Colour (0xff1c1e22); }

inline void drawChassis (juce::Graphics& g, juce::Rectangle<float> bounds, float cornerRadius = 8.0f)
{
    if (bounds.isEmpty())
        return;

    const float cx = bounds.getCentreX();
    const float cy = bounds.getY() - bounds.getHeight();
    const float reach = std::sqrt (bounds.getWidth() * bounds.getWidth()
                                   + 4.0f * bounds.getHeight() * bounds.getHeight());

    juce::ColourGradient plate (
        gradientHighlight(), cx, cy,
        gradientBase(), cx, cy + reach,
        true);
    g.setGradientFill (plate);
    g.fillRoundedRectangle (bounds, cornerRadius);

    juce::ColourGradient vignette (
        juce::Colours::transparentBlack,
        bounds.getCentreX(), bounds.getCentreY(),
        juce::Colours::black.withAlpha (0.6f),
        bounds.getCentreX(), bounds.getBottom(),
        true);
    g.setGradientFill (vignette);
    g.fillRoundedRectangle (bounds, cornerRadius);

    juce::ColourGradient vignetteTop (
        juce::Colours::transparentBlack,
        bounds.getCentreX(), bounds.getCentreY(),
        juce::Colours::black.withAlpha (0.45f),
        bounds.getCentreX(), bounds.getY(),
        true);
    g.setGradientFill (vignetteTop);
    g.fillRoundedRectangle (bounds, cornerRadius);

    g.setColour (juce::Colours::black);
    g.drawRoundedRectangle (bounds, cornerRadius, 1.0f);
}

/** Châssis VST éclairci (.vst-chassis-lighter). */
inline void drawChassisLighter (juce::Graphics& g, juce::Rectangle<float> bounds, float cornerRadius = 8.0f)
{
    if (bounds.isEmpty())
        return;

    const float cx = bounds.getCentreX();
    const float cy = bounds.getY() - bounds.getHeight();
    const float reach = std::sqrt (bounds.getWidth() * bounds.getWidth()
                                   + 4.0f * bounds.getHeight() * bounds.getHeight());

    juce::ColourGradient plate (
        gradientLighterHighlight(), cx, cy,
        gradientLighterBase(), cx, cy + reach,
        true);
    g.setGradientFill (plate);
    g.fillRoundedRectangle (bounds, cornerRadius);

    juce::ColourGradient vignette (
        juce::Colours::transparentBlack,
        bounds.getCentreX(), bounds.getCentreY(),
        juce::Colours::black.withAlpha (0.4f),
        bounds.getCentreX(), bounds.getBottom(),
        true);
    g.setGradientFill (vignette);
    g.fillRoundedRectangle (bounds, cornerRadius);

    juce::ColourGradient vignetteTop (
        juce::Colours::transparentBlack,
        bounds.getCentreX(), bounds.getCentreY(),
        juce::Colours::black.withAlpha (0.3f),
        bounds.getCentreX(), bounds.getY(),
        true);
    g.setGradientFill (vignetteTop);
    g.fillRoundedRectangle (bounds, cornerRadius);

    g.setColour (juce::Colour (0xff111111));
    g.drawRoundedRectangle (bounds, cornerRadius, 1.0f);
}

inline juce::Image createNoiseGrainImage (int width, int height, uint32_t seed = 0x9e3779b9u)
{
    if (width <= 0 || height <= 0)
        return {};

    juce::Image img (juce::Image::ARGB, width, height, true);
    juce::Random rng (static_cast<int> (seed ^ (uint32_t) (width * 73856093) ^ (uint32_t) (height * 19349663)));

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            const float n = rng.nextFloat();
            img.setPixelAt (x, y, juce::Colour::fromFloatRGBA (n, n, n, 1.0f));
        }
    }
    return img;
}

inline void drawNoiseGrain (juce::Graphics& g, const juce::Image& noise, float opacity = 0.08f)
{
    if (! noise.isValid())
        return;

    juce::Graphics::ScopedSaveState ss (g);
    g.setOpacity (opacity);
    g.drawImageAt (noise, 0, 0);
}

} // namespace VstPremiumChassisPaint
