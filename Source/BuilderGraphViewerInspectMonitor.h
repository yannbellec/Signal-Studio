#pragma once

#include "BuilderGraph.h"

/** Compact plot controls for TOPO / PSD dual-port (EEGNet) monitors. */
namespace BuilderGraphViewerInspectMonitor
{
int paramRowCount (const BuilderGraph::Node& node);
int paramsPixelHeight (const BuilderGraph::Node& node);

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);

juce::String paramLabel (const BuilderGraph::Node& node, int paramIndex);
bool paramIsToggle (const BuilderGraph::Node& node, int paramIndex);
bool paramIsDropdown (const BuilderGraph::Node& node, int paramIndex);

juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

void syncInspectMonitorNodeState (BuilderGraph::Node& node);
void invalidatePlotCache (BuilderGraph::Node& node);

juce::String colormapName (const BuilderGraph::Node& node);
int contourCount (const BuilderGraph::Node& node);
} // namespace BuilderGraphViewerInspectMonitor
