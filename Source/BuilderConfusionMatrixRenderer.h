#pragma once

#include "BuilderConfusionMatrixMonitorData.h"
#include <JuceHeader.h>

struct BuilderConfusionMatrixRenderer
{
    struct RenderOptions
    {
        bool showPercentInCells = false;
        bool overlayAccuracy = true;
        bool overlayF1 = true;
        bool overlayKappa = true;
        float accuracyValue = 0.0f;
        float f1Value = 0.0f;
        float kappaValue = 0.0f;
    };

    static bool renderConfusionHeatmap (const BuilderConfusionMatrixMonitorData& data,
                                        const RenderOptions& opts,
                                        int widthPx,
                                        int heightPx,
                                        juce::Image& outImage);
};
