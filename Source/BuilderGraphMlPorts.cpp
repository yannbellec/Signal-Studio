#include "BuilderGraphMlPorts.h"

namespace BuilderGraphMlPorts
{
int stripHeightForRowCount (const int rowCount)
{
    const int rows = juce::jmax (1, rowCount);
    return rows * kLaneHeight + kStripVerticalPad * 2;
}

BandMetrics computeBand (const BuilderGraph::Node& node,
                         const int leftPortCount,
                         const int rightPortCount,
                         const Recording* recording)
{
    juce::ignoreUnused (recording);
    BandMetrics m;
    m.rowCount = juce::jmax (leftPortCount, rightPortCount, 1);
    m.stripHeight = stripHeightForRowCount (m.rowCount);
    const int bodyH = BuilderGraph::headerHeight + BuilderGraph::outPortRowHeight + BuilderGraph::bodyTopGap
                      + BuilderGraph::paramBodyHeightForNode (node, recording) + BuilderGraph::cardPaddingBottom;
    m.bandTopY = node.position.y + bodyH;
    return m;
}

int rowCentreY (const BandMetrics& band, const int rowIndex)
{
    const int row = juce::jlimit (0, juce::jmax (0, band.rowCount - 1), rowIndex);
    if (band.rowCount <= 1)
        return band.bandTopY + band.stripHeight / 2;
    const int usable = band.stripHeight - kStripVerticalPad * 2;
    return band.bandTopY + kStripVerticalPad + (row * usable) / (band.rowCount - 1);
}

juce::Point<int> leftPortAtRow (const BuilderGraph::Node& node, const int rowIndex, const BandMetrics& band)
{
    return { node.position.x + kPortInsetX, rowCentreY (band, rowIndex) };
}

juce::Point<int> rightPortAtRow (const BuilderGraph::Node& node, const int rowIndex, const BandMetrics& band)
{
    return { node.position.x + BuilderGraph::cardWidth - kPortInsetX, rowCentreY (band, rowIndex) };
}

int rightRowForOutputSlot (const int slotIndex, const int rowCount)
{
    juce::ignoreUnused (rowCount);
    return slotIndex;
}
} // namespace BuilderGraphMlPorts
