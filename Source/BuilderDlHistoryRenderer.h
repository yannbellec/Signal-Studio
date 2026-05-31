#pragma once

#include <JuceHeader.h>

struct BuilderDlHistoryRenderer
{
    struct RenderOptions
    {
        int curveDisplay = 2;
        float smoothing = 0.0f;
        bool logScale = false;
        int batchSize = 32;
    };

    static bool renderHistoryPlot (const juce::File& historyJson,
                                   int widthPx,
                                   int heightPx,
                                   juce::Image& outImage);
    static bool renderHistoryPlot (const juce::File& historyJson,
                                   int widthPx,
                                   int heightPx,
                                   juce::Image& outImage,
                                   const RenderOptions& opts);
    static bool renderNotApplicable (int widthPx, int heightPx, juce::Image& outImage);
};
