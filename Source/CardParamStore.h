#pragma once

#include "BuilderGraph.h"
#include "CardManifest.h"

/** Validated read/write of node.paramsJson against manifest param keys (v1: by key only, never by index). */
namespace CardParamStore
{
juce::var mergedParamsObject (const BuilderGraph::Node& node, const CardManifest& manifest);
juce::String paramsJsonString (const BuilderGraph::Node& node, const CardManifest& manifest);

/** Returns empty string on success, else error message. */
juce::String setParam (BuilderGraph::Node& node,
                       const CardManifest& manifest,
                       const juce::String& key,
                       const juce::var& value);

juce::var getParam (const BuilderGraph::Node& node, const CardManifest& manifest, const juce::String& key);
bool isDeclaredParamKey (const CardManifest& manifest, const juce::String& key);
juce::Array<juce::String> declaredParamKeys (const CardManifest& manifest);
}
