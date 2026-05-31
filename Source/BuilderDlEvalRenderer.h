#pragma once

#include <JuceHeader.h>

struct BuilderDlEvalRenderer
{
    struct RenderOptions
    {
        bool showPercent = false;
        bool showF1 = true;
        bool showAccuracy = true;
        bool showKappa = true;
        bool showPrecision = false;
        bool showRecall = false;
    };

    static bool renderEvalPanel (const juce::File& evalJson, int widthPx, int heightPx, juce::Image& outImage);
    static bool renderEvalPanel (const juce::File& evalJson,
                                 int widthPx,
                                 int heightPx,
                                 juce::Image& outImage,
                                 const RenderOptions& opts);
};
