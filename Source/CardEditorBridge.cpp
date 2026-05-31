#include "CardEditorBridge.h"
#include "CardParamStore.h"

namespace CardEditorBridge
{
namespace
{
bool bridgeVersionOk (const juce::var& payload)
{
    return (int) payload.getProperty ("bridge_version", 0) == CardEditorUi::kBridgeVersion;
}

juce::var paramSchemaArray (const CardManifest& manifest)
{
    juce::Array<juce::var> arr;
    for (const auto& p : manifest.params())
        if (p.isObject())
            arr.add (p);
    return juce::var (arr);
}
} // namespace

juce::var buildEditorStateMessage (const BuilderGraph::Node& node,
                                   const CardManifest& manifest,
                                   const CardEditorRenderState& render)
{
    juce::DynamicObject::Ptr msg (new juce::DynamicObject());
    msg->setProperty ("bridge_version", CardEditorUi::kBridgeVersion);
    msg->setProperty ("type", "state");
    msg->setProperty ("card_id", manifest.id);
    msg->setProperty ("node_id", node.id);
    msg->setProperty ("params_binding", manifest.editorUi.paramsBinding);
    msg->setProperty ("params", CardParamStore::mergedParamsObject (node, manifest));
    msg->setProperty ("schema", paramSchemaArray (manifest));

    juce::DynamicObject::Ptr r (new juce::DynamicObject());
    r->setProperty ("run_active", render.runActive);
    r->setProperty ("status", render.runStatus);
    r->setProperty ("meters", render.meters.isVoid() ? juce::var (new juce::DynamicObject()) : render.meters);
    msg->setProperty ("render", juce::var (r.get()));
    return juce::var (msg.get());
}

juce::String buildPushStateJavascript (const juce::var& stateMessage)
{
    const auto json = juce::JSON::toString (stateMessage);
    const juce::String escaped = json.replace ("\\", "\\\\").replace ("'", "\\'");
    return "window.__signalStudioCardEditor&&window.__signalStudioCardEditor.receiveMessage(JSON.parse('"
           + escaped + "'));";
}

juce::String buildRenderEventJavascript (const juce::var& renderEvent)
{
    juce::DynamicObject::Ptr msg (new juce::DynamicObject());
    msg->setProperty ("bridge_version", CardEditorUi::kBridgeVersion);
    msg->setProperty ("type", "render");
    msg->setProperty ("render", renderEvent);
    return buildPushStateJavascript (juce::var (msg.get()));
}

juce::String handleWebEvent (BuilderGraph::Node& node,
                             const CardManifest& manifest,
                             const juce::Identifier& eventId,
                             const juce::var& payload)
{
    if (! manifest.editorUi.isWebView())
        return "card does not use webview editor";
    if (! manifest.editorUi.isValidBinding())
        return "unsupported params_binding (only by_key in v1)";
    if (manifest.editorUi.bridgeVersion != CardEditorUi::kBridgeVersion)
        return "unsupported bridge_version";
    if (! bridgeVersionOk (payload))
        return "payload bridge_version mismatch";

    if (eventId.toString() == kEventReady)
        return {};

    if (eventId.toString() == kEventSetParam)
    {
        const juce::String key = payload.getProperty ("key", juce::String()).toString();
        const juce::var value = payload.getProperty ("value", juce::var());
        return CardParamStore::setParam (node, manifest, key, value);
    }

    return "unknown editor bridge event: " + eventId.toString();
}

juce::File resolveSharedBridgeScript()
{
#if JUCE_MAC
    const juce::File exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    const juce::File bundled = exe.getParentDirectory().getParentDirectory()
                                   .getChildFile ("Resources/CardEditor/card_bridge.js");
    if (bundled.existsAsFile())
        return bundled;
#endif
    const juce::File dev = juce::File::getCurrentWorkingDirectory()
                               .getChildFile ("Resources/CardEditor/card_bridge.js");
    if (dev.existsAsFile())
        return dev;
    return {};
}

juce::File resolvePanelHtml (const CardManifest& manifest)
{
    if (! manifest.editorUi.isWebView() || manifest.editorUi.entry.isEmpty())
        return {};
    const juce::File panel = manifest.packageDir.getChildFile (manifest.editorUi.entry);
    if (panel.existsAsFile())
        return panel;
    return {};
}
} // namespace CardEditorBridge
