#include "BuilderGraphGnnPorts.h"
#include "BuilderGraphGnn.h"
#include "BuilderGraphGraphStructureViewer.h"
#include "BuilderGraphMlModelInspector.h"
#include "BuilderGraphMlPorts.h"

namespace BuilderGraphGnnPorts
{
juce::Colour graphWireColour() { return juce::Colour (kGraphWireArgb); }

int mlPortStripHeight (const BuilderGraph::Node& node, const Recording* recording)
{
    juce::ignoreUnused (recording);
    if (BuilderGraphGnn::isGraphAdjacencyBuilderToolNode (node))
        return BuilderGraphMlPorts::stripHeightForRowCount (1);
    if (BuilderGraphGraphStructureViewer::isGraphStructureViewerToolNode (node))
        return BuilderGraphGraphStructureViewer::mlPortStripHeight (node, recording);
    if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (node))
        return BuilderGraphMlModelInspector::mlPortStripHeight (node, recording);
    if (BuilderGraphGnn::isGnnBrainMonitorToolNode (node))
        return BuilderGraphMlPorts::stripHeightForRowCount (2);
    if (BuilderGraphGnn::isGnnArchitectureToolNode (node))
        return BuilderGraphMlPorts::stripHeightForRowCount (1);
    return 0;
}

bool usesGnnStylePortLayout (const BuilderGraph::Node& node)
{
    return BuilderGraphGnn::isGraphAdjacencyBuilderToolNode (node)
           || BuilderGraphGraphStructureViewer::isGraphStructureViewerToolNode (node)
           || BuilderGraphMlModelInspector::isMlModelInspectorToolNode (node)
           || BuilderGraphGnn::isGnnBrainMonitorToolNode (node)
           || BuilderGraphGnn::isGnnArchitectureToolNode (node);
}

juce::Point<int> graphOutPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    const auto band = BuilderGraphMlPorts::computeBand (node, 0, 1, recording);
    return BuilderGraphMlPorts::rightPortAtRow (node, 0, band);
}

juce::Point<int> graphInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    if (BuilderGraphGraphStructureViewer::isGraphStructureViewerToolNode (node))
        return BuilderGraphGraphStructureViewer::graphInPortPosition (node, recording);
    if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (node))
        return BuilderGraphMlModelInspector::graphInPortPosition (node, recording);
    const auto band = BuilderGraphMlPorts::computeBand (node, 2, 0, recording);
    if (BuilderGraphGnn::isGnnBrainMonitorToolNode (node))
        return BuilderGraphMlPorts::leftPortAtRow (node, 1, band);
    return BuilderGraphMlPorts::leftPortAtRow (node, 0, band);
}
} // namespace BuilderGraphGnnPorts
