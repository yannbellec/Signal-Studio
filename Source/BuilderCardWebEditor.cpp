#include "BuilderCardWebEditor.h"
#include "CardParamStore.h"

class BuilderCardWebEditor::EditorBrowser : public juce::WebBrowserComponent
{
public:
    EditorBrowser (BuilderCardWebEditor& owner, const juce::WebBrowserComponent::Options& options)
        : juce::WebBrowserComponent (options), owner_ (owner)
    {
    }

    void pageFinishedLoading (const juce::String& url) override
    {
        juce::WebBrowserComponent::pageFinishedLoading (url);
        owner_.onPageReady();
    }

private:
    BuilderCardWebEditor& owner_;
};

BuilderCardWebEditor::BuilderCardWebEditor()
{
    setOpaque (true);
}

BuilderCardWebEditor::~BuilderCardWebEditor()
{
    if (browser_ != nullptr)
        browser_->goToURL ("about:blank");
}

void BuilderCardWebEditor::bind (BuilderGraph* graph, const int nodeId, const CardManifest& manifest)
{
    graph_ = graph;
    nodeId_ = nodeId;
    manifest_ = manifest;
    pageReady_ = false;

    if (! manifest_.editorUi.isWebView())
    {
        browser_.reset();
        return;
    }

    juce::Component::SafePointer<BuilderCardWebEditor> safe (this);

    juce::WebBrowserComponent::Options opts;
#if JUCE_WINDOWS && JUCE_USE_WIN_WEBVIEW2
    opts = opts.withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
               .withWinWebView2Options (
                   juce::WebBrowserComponent::Options::WinWebView2{}.withBackgroundColour (juce::Colour (0xff16161a)));
#endif
    opts = opts.withAppleWkWebViewOptions (
                  juce::WebBrowserComponent::Options::AppleWkWebView{}.withAllowAccessToEnclosingDirectory (true))
               .withNativeIntegrationEnabled (true);

    const auto bridgeScript = CardEditorBridge::resolveSharedBridgeScript();
    if (bridgeScript.existsAsFile())
        opts = opts.withUserScript (bridgeScript.loadFileAsString());

    opts = opts.withEventListener (
        juce::Identifier (CardEditorBridge::kEventReady),
        [safe] (const juce::var& payload)
        {
            juce::ignoreUnused (payload);
            juce::MessageManager::callAsync ([safe]
            {
                if (safe != nullptr)
                    safe->onPageReady();
            });
        });

    opts = opts.withEventListener (
        juce::Identifier (CardEditorBridge::kEventSetParam),
        [safe] (const juce::var& payload)
        {
            juce::MessageManager::callAsync ([safe, payload]
            {
                if (safe != nullptr)
                    safe->handleSetParam (payload);
            });
        });

    browser_ = std::make_unique<EditorBrowser> (*this, opts);
    addAndMakeVisible (*browser_);
    resized();
    loadPanel();
}

void BuilderCardWebEditor::clearBinding()
{
    graph_ = nullptr;
    nodeId_ = -1;
    manifest_ = {};
    pageReady_ = false;
    if (browser_ != nullptr)
    {
        removeChildComponent (browser_.get());
        browser_->goToURL ("about:blank");
        browser_.reset();
    }
}

void BuilderCardWebEditor::setRenderState (const CardEditorRenderState& render)
{
    render_ = render;
    if (pageReady_)
        pushStateToWebView();
}

void BuilderCardWebEditor::pushStateToWebView()
{
    if (browser_ == nullptr || graph_ == nullptr || nodeId_ < 0)
        return;
    const auto* node = graph_->findNode (nodeId_);
    if (node == nullptr)
        return;

    const auto state = CardEditorBridge::buildEditorStateMessage (*node, manifest_, render_);
    browser_->evaluateJavascript (CardEditorBridge::buildPushStateJavascript (state), nullptr);
}

void BuilderCardWebEditor::loadPanel()
{
    if (browser_ == nullptr)
        return;

    const auto panel = CardEditorBridge::resolvePanelHtml (manifest_);
    if (! panel.existsAsFile())
        return;

    juce::URL url (panel);
    url = url.withParameter ("_bridge", juce::String (CardEditorUi::kBridgeVersion));
    browser_->goToURL (url.toString (true));
}

void BuilderCardWebEditor::onPageReady()
{
    pageReady_ = true;
    pushStateToWebView();
}

void BuilderCardWebEditor::handleSetParam (const juce::var& payload)
{
    if (graph_ == nullptr || nodeId_ < 0)
        return;
    auto* node = graph_->findNode (nodeId_);
    if (node == nullptr)
        return;

    const juce::Identifier eventId (CardEditorBridge::kEventSetParam);
    const juce::String err = CardEditorBridge::handleWebEvent (*node, manifest_, eventId, payload);
    if (err.isNotEmpty())
    {
        juce::Logger::writeToLog ("CardEditorBridge rejected setParam: " + err);
        return;
    }

    if (onParamsChanged)
        onParamsChanged (nodeId_);

    pushStateToWebView();
}

void BuilderCardWebEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff16161a));
}

void BuilderCardWebEditor::resized()
{
    if (browser_ != nullptr)
        browser_->setBounds (getLocalBounds());
}
