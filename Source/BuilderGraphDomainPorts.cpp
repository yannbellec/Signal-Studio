#include "BuilderGraphDomainPorts.h"
#include "BuilderGraphDomainSplitter.h"
#include "BuilderGraphDomainAlignmentMonitor.h"
#include "BuilderGraphDl.h"
#include "BuilderGraphMlPorts.h"
#include "BuilderGraphMl.h"

namespace BuilderGraphDomainPorts
{
juce::Colour targetDomainWireColour() { return juce::Colour (kTargetDomainWireArgb); }
juce::Colour sourceDomainWireColour() { return BuilderGraphMl::dataWireColour(); }

int mlPortStripHeight (const BuilderGraph::Node& node, const Recording* recording)
{
    juce::ignoreUnused (recording);
    if (BuilderGraphDomainSplitter::isDomainSplitterToolNode (node))
        return BuilderGraphMlPorts::stripHeightForRowCount (2);
    if (BuilderGraphDomainAlignmentMonitor::isDomainAlignmentMonitorToolNode (node))
        return BuilderGraphMlPorts::stripHeightForRowCount (3);
    if (BuilderGraphDl::acceptsMlDomainTargetDataInput (node))
        return BuilderGraphMlPorts::stripHeightForRowCount (1);
    return 0;
}

bool usesDomainStylePortLayout (const BuilderGraph::Node& node)
{
    return BuilderGraphDomainSplitter::isDomainSplitterToolNode (node)
           || BuilderGraphDomainAlignmentMonitor::isDomainAlignmentMonitorToolNode (node)
           || BuilderGraphDl::acceptsMlDomainTargetDataInput (node);
}

juce::Point<int> domainTargetDataInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    if (BuilderGraphDomainAlignmentMonitor::isDomainAlignmentMonitorToolNode (node))
        return BuilderGraphDomainAlignmentMonitor::targetDataInPortPosition (node, recording);
    const auto band = BuilderGraphMlPorts::computeBand (node, 4, 0, recording);
    int slot = 0;
    if (BuilderGraphDl::acceptsModelInput (node))
        ++slot;
    if (BuilderGraphDl::acceptsMlDataInput (node))
        ++slot;
    if (BuilderGraphDl::acceptsMlSpikesInput (node))
        ++slot;
    if (BuilderGraphDl::acceptsMlTargetInput (node))
        ++slot;
    return BuilderGraphMlPorts::leftPortAtRow (node, slot, band);
}
} // namespace BuilderGraphDomainPorts
