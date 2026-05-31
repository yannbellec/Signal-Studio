#pragma once

#include "BuilderGraph.h"

namespace BuilderMlEvaluationRunner
{
juce::File resolveScript();
bool ensureEvaluationJson (const BuilderGraph& graph, BuilderGraph::Node& node, const juce::File& pipelineWorkDir);
} // namespace BuilderMlEvaluationRunner
