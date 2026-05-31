#pragma once

#include "Tools/Recording.h"
#include <JuceHeader.h>
#include <vector>

/** Instantaneous scalp topo (IDW) for BUILDER monitor cards. */
namespace BuilderTopoRenderer
{
bool renderSnapshotTopo (const std::vector<Recording::Channel>& channels,
                         int widthPx,
                         int heightPx,
                         juce::Image& outImage);
} // namespace BuilderTopoRenderer
