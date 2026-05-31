#pragma once

#include "BuilderGraph.h"

namespace BuilderGraphAdversarialFit
{
bool isAdversarialFitToolNode (const BuilderGraph::Node& node);
bool acceptsMlDataInput (const BuilderGraph::Node& node);
bool acceptsGeneratorModelInput (const BuilderGraph::Node& node);
bool canEmitGeneratorModelOut (const BuilderGraph::Node& node);
void syncAdversarialFitNodeState (BuilderGraph::Node& node);

int paramRowCount (const BuilderGraph::Node& node);
std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramSliderEnabled (int paramIndex);
float sliderNormalised (const BuilderGraph::Node& node, int paramIndex);
void setSliderFromNormalised (BuilderGraph::Node& node, int paramIndex, float t);
BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);

juce::Point<int> dataInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> generatorModelInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> generatorModelOutPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
} // namespace BuilderGraphAdversarialFit
