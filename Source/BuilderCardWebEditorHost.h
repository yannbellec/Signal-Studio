#pragma once

#include "BuilderCardWebEditor.h"
#include "BuilderGraph.h"
#include <functional>
#include <map>
#include <memory>

/** Positions WebView param editors over card bodies for ui.kind == webview nodes. */
class BuilderCardWebEditorHost : public juce::Component
{
public:
    using RecordingResolver = std::function<const Recording* (const BuilderGraph::Node&)>;

    void syncLayout (BuilderGraph& graph,
                     RecordingResolver recordingFor,
                     std::function<void (int nodeId)> onParamsChanged);

    void paint (juce::Graphics& g) override { juce::ignoreUnused (g); }

private:
    std::map<int, std::unique_ptr<BuilderCardWebEditor>> editors_;
    std::function<void (int nodeId)> onParamsChanged_;
};
