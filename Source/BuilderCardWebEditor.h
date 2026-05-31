#pragma once

#include "BuilderGraph.h"
#include "CardEditorBridge.h"
#include "CardManifest.h"
#include <functional>

/** WebView param editor for cards with ui.kind == webview. Writes only to node.paramsJson via CardParamStore. */
class BuilderCardWebEditor : public juce::Component
{
public:
    BuilderCardWebEditor();
    ~BuilderCardWebEditor() override;

    void bind (BuilderGraph* graph, int nodeId, const CardManifest& manifest);
    void clearBinding();
    void setRenderState (const CardEditorRenderState& render);
    void pushStateToWebView();

    std::function<void (int nodeId)> onParamsChanged;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    class EditorBrowser;

    void loadPanel();
    void onPageReady();
    void handleSetParam (const juce::var& payload);

    BuilderGraph* graph_ = nullptr;
    int nodeId_ = -1;
    CardManifest manifest_;
    CardEditorRenderState render_;
    std::unique_ptr<EditorBrowser> browser_;
    bool pageReady_ = false;
};
