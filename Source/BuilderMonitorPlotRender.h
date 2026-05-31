#pragma once

#include <JuceHeader.h>

/** Hi-DPI sizing and drawing for embedded BUILDER card plots. */
namespace BuilderMonitorPlotRender
{
/** Card layout height for universal ML monitor plot bands (logical px). */
constexpr int universalMonitorPlotLayoutHeightPx = 360;
/** Minimum bitmap dimension when rasterizing monitor plots (crisp text/lines). */
constexpr int universalMonitorPlotRenderMinPx = 700;

float displayScaleFactor();

/** Pixels per point for plot bitmaps (display scale × canvas zoom). */
float pixelsPerPoint (const juce::Graphics& g, float viewZoom);

int plotPixelWidth (float logicalWidthPx, float viewZoom, const juce::Graphics& g);
int plotPixelHeight (float logicalHeightPx, float viewZoom, const juce::Graphics& g);

void plotPixelSize (int logicalWidthPx,
                    int logicalHeightPx,
                    float viewZoom,
                    const juce::Graphics& g,
                    int& outWidthPx,
                    int& outHeightPx);

void plotPixelSize (juce::Rectangle<int> logicalBounds,
                    float viewZoom,
                    const juce::Graphics& g,
                    int& outWidthPx,
                    int& outHeightPx);

/** Like plotPixelSize but enforces universalMonitorPlotRenderMinPx on each axis. */
void monitorPlotPixelSize (float logicalWidthPx,
                           float logicalHeightPx,
                           float viewZoom,
                           const juce::Graphics& g,
                           int& outWidthPx,
                           int& outHeightPx);

/** Scale layout constants designed for ~240 pt reference card width. */
float layoutScaleForBounds (juce::Rectangle<float> bounds);

float layoutScaleForWidth (int imageWidthPx);

juce::Image resampleToSize (const juce::Image& source, int targetWidthPx, int targetHeightPx);

/** Scale to fit inside maxW x maxH without stretching aspect ratio. */
juce::Image resampleAspectFit (const juce::Image& source, int maxWidthPx, int maxHeightPx);

void drawIntoBounds (juce::Graphics& g, const juce::Image& plot, juce::Rectangle<float> destBounds);

/** Letterbox image inside destBounds (no stretch). */
void drawAspectFitIntoBounds (juce::Graphics& g, const juce::Image& plot, juce::Rectangle<float> destBounds);

/** Rounded plot panel with subtle drop shadow (BUILDER card plot areas). */
void drawPlotAreaChrome (juce::Graphics& g,
                         juce::Rectangle<float> plotBounds,
                         juce::Colour fillColour = juce::Colour (0xff232428),
                         juce::Colour borderColour = juce::Colour (0xff3e3f45),
                         float cornerRadius = 6.0f);
} // namespace BuilderMonitorPlotRender
