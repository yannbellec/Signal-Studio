#pragma once

#include "BuilderClassificationReportMonitorData.h"
#include <JuceHeader.h>

struct BuilderClassificationReportRenderer
{
    static bool renderClassificationReport (const BuilderClassificationReportMonitorData& data,
                                              int widthPx,
                                              int heightPx,
                                              juce::Image& outImage);
};
