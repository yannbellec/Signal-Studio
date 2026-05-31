#pragma once

#include "BuilderClusterPermutationMonitorData.h"
#include "BuilderErpRenderer.h"
#include <JuceHeader.h>

namespace BuilderClusterPermutationErpRenderer
{
bool renderMaskedErpPlot (const BuilderClusterPermutationMonitorData& data,
                          const BuilderErpRenderer::RenderOptions& erpOpts,
                          int widthPx,
                          int heightPx,
                          juce::Image& outImage);
} // namespace BuilderClusterPermutationErpRenderer
