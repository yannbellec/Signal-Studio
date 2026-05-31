#include "BuilderGraphSyntheticPorts.h"
#include "BuilderGraphSyntheticInjector.h"
#include "BuilderGraphSyntheticInspector.h"
#include "BuilderGraphMlPorts.h"

namespace BuilderGraphSyntheticPorts
{
juce::Colour syntheticWireColour() { return juce::Colour (kSyntheticWireArgb); }

int mlPortStripHeight (const BuilderGraph::Node& node, const Recording* recording)
{
    juce::ignoreUnused (recording);
    if (BuilderGraphSyntheticInjector::isSyntheticInjectorToolNode (node))
        return BuilderGraphMlPorts::stripHeightForRowCount (2);
    if (BuilderGraphSyntheticInspector::isSyntheticInspectorToolNode (node))
        return BuilderGraphMlPorts::stripHeightForRowCount (2);
    return 0;
}

bool usesSyntheticStylePortLayout (const BuilderGraph::Node& node)
{
    return BuilderGraphSyntheticInjector::isSyntheticInjectorToolNode (node)
           || BuilderGraphSyntheticInspector::isSyntheticInspectorToolNode (node);
}

juce::Point<int> syntheticDataInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    if (BuilderGraphSyntheticInspector::isSyntheticInspectorToolNode (node))
        return BuilderGraphSyntheticInspector::syntheticDataInPortPosition (node, recording);
    const auto band = BuilderGraphMlPorts::computeBand (node, 3, 2, recording);
    int slot = 0;
    if (BuilderGraphSyntheticInjector::acceptsGeneratorModelInput (node))
        ++slot;
    if (BuilderGraphSyntheticInjector::acceptsMlDataInput (node))
        ++slot;
    return BuilderGraphMlPorts::leftPortAtRow (node, slot, band);
}
} // namespace BuilderGraphSyntheticPorts
