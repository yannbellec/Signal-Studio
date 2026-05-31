#pragma once

#include "BuilderRejectLogData.h"
#include <JuceHeader.h>

/** autoreject reject_log.plot() style matrix: channels (X) x epochs (Y). */
namespace BuilderRejectLogRenderer
{
struct RenderOptions
{
    bool showChannelNames = true;
};

bool renderRejectLogMatrix (const BuilderRejectLogData& log,
                            const RenderOptions& options,
                            int widthPx,
                            int heightPx,
                            juce::Image& outImage);
} // namespace BuilderRejectLogRenderer
