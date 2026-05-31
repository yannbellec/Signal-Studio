#include "BuilderGraphSpikesPorts.h"
#include "BuilderGraphSpikeEncoder.h"
#include "BuilderGraphSnnRasterMonitor.h"
#include "BuilderGraphDl.h"
#include "BuilderGraphMlPorts.h"

namespace BuilderGraphSpikesPorts
{
juce::Colour spikesWireColour() { return juce::Colour (kSpikesWireArgb); }

int mlPortStripHeight (const BuilderGraph::Node& node, const Recording* recording)
{
    juce::ignoreUnused (recording);
    if (BuilderGraphSpikeEncoder::isSpikeEncoderToolNode (node))
        return BuilderGraphMlPorts::stripHeightForRowCount (1);
    if (BuilderGraphSnnRasterMonitor::isSnnRasterMonitorToolNode (node))
        return BuilderGraphMlPorts::stripHeightForRowCount (2);
    if (BuilderGraphDl::acceptsMlSpikesInput (node))
        return BuilderGraphMlPorts::stripHeightForRowCount (1);
    return 0;
}

bool usesSpikesStylePortLayout (const BuilderGraph::Node& node)
{
    return BuilderGraphSpikeEncoder::isSpikeEncoderToolNode (node)
           || BuilderGraphSnnRasterMonitor::isSnnRasterMonitorToolNode (node)
           || BuilderGraphDl::acceptsMlSpikesInput (node);
}

juce::Point<int> spikesOutPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    const auto band = BuilderGraphMlPorts::computeBand (node, 1, 1, recording);
    return BuilderGraphMlPorts::rightPortAtRow (node, 0, band);
}

juce::Point<int> spikesInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    if (BuilderGraphSnnRasterMonitor::isSnnRasterMonitorToolNode (node))
        return BuilderGraphSnnRasterMonitor::spikesInPortPosition (node, recording);
    const auto band = BuilderGraphMlPorts::computeBand (node, 3, 0, recording);
    return BuilderGraphMlPorts::leftPortAtRow (node, 2, band);
}
} // namespace BuilderGraphSpikesPorts
