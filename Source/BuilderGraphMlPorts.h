#pragma once

#include "BuilderGraph.h"

class Recording;

/** Shared ML/DL port band layout — aligned rows, symmetric insets. */
namespace BuilderGraphMlPorts
{
constexpr int kLaneHeight = 22;
constexpr int kStripVerticalPad = 12;
constexpr int kPortInsetX = 24;

struct BandMetrics
{
    int bandTopY = 0;
    int stripHeight = 0;
    int rowCount = 1;
};

int stripHeightForRowCount (int rowCount);
BandMetrics computeBand (const BuilderGraph::Node& node,
                         int leftPortCount,
                         int rightPortCount,
                         const Recording* recording = nullptr);
int rowCentreY (const BandMetrics& band, int rowIndex);
juce::Point<int> leftPortAtRow (const BuilderGraph::Node& node, int rowIndex, const BandMetrics& band);
juce::Point<int> rightPortAtRow (const BuilderGraph::Node& node, int rowIndex, const BandMetrics& band);

/** Default: slot index == row index (Split, Tensorizer, …). */
int rightRowForOutputSlot (int slotIndex, int rowCount);
} // namespace BuilderGraphMlPorts
