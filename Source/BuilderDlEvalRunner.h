#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>

namespace BuilderDlEvalRunner
{
bool ensureDlEvalJson (const BuilderGraph& graph, BuilderGraph::Node& node, const juce::File& pipelineWorkDir);
}
