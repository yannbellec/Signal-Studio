#pragma once

#include "BuilderGraph.h"
#include "CardManifest.h"
#include <JuceHeader.h>

struct CardEditorRenderState
{
    bool runActive = false;
    juce::String runStatus;
    juce::var meters; // object keyed by meter id
};

/** Strict WebView ↔ core bridge (editor contract v1). WebView may only read/write declared params by key. */
namespace CardEditorBridge
{
constexpr const char* kEventSetParam = "ssCardSetParam";
constexpr const char* kEventReady = "ssCardReady";

juce::var buildEditorStateMessage (const BuilderGraph::Node& node,
                                   const CardManifest& manifest,
                                   const CardEditorRenderState& render = {});

juce::String buildPushStateJavascript (const juce::var& stateMessage);

juce::String buildRenderEventJavascript (const juce::var& renderEvent);

/** Handle inbound WebView event. Returns error string if rejected. */
juce::String handleWebEvent (BuilderGraph::Node& node,
                             const CardManifest& manifest,
                             const juce::Identifier& eventId,
                             const juce::var& payload);

juce::File resolveSharedBridgeScript();
juce::File resolvePanelHtml (const CardManifest& manifest);
}
