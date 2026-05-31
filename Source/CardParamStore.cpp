#include "CardParamStore.h"

namespace CardParamStore
{
namespace
{
juce::var parseParamsJson (const BuilderGraph::Node& node)
{
    if (node.paramsJson.isEmpty() || node.paramsJson == "{}")
        return juce::var (new juce::DynamicObject());
    const auto parsed = juce::JSON::parse (node.paramsJson);
    return parsed.isObject() ? parsed : juce::var (new juce::DynamicObject());
}

juce::var findParamDefCopy (const CardManifest& manifest, const juce::String& key)
{
    return manifest.paramDefByKey (key);
}

juce::String validateValueForDef (const juce::var& def, const juce::var& value)
{
    const auto widget = def.getProperty ("widget", "text").toString();
    if (widget == "bool")
    {
        if (! value.isBool() && ! value.isInt() && ! value.isDouble())
            return "bool param requires boolean value";
        return {};
    }
    if (widget == "float" || widget == "slider")
    {
        if (! value.isDouble() && ! value.isInt() && ! value.isString())
            return "float param requires numeric value";
        return {};
    }
    if (widget == "enum")
    {
        const juce::String s = value.toString();
        if (const auto* opts = def.getProperty ("options", juce::var()).getArray())
        {
            for (const auto& o : *opts)
                if (o.toString() == s)
                    return {};
            return "value not in enum options";
        }
        return {};
    }
    if (widget == "text_list")
    {
        if (! value.isArray())
            return "text_list param requires JSON array";
        return {};
    }
    if (value.isVoid() || value.isUndefined())
        return "empty value";
    return {};
}
} // namespace

juce::Array<juce::String> declaredParamKeys (const CardManifest& manifest)
{
    juce::Array<juce::String> keys;
    for (const auto& p : manifest.params())
        if (p.isObject())
            keys.add (p.getProperty ("key", juce::String()).toString());
    return keys;
}

bool isDeclaredParamKey (const CardManifest& manifest, const juce::String& key)
{
    for (const auto& k : declaredParamKeys (manifest))
        if (k == key)
            return true;
    return false;
}

juce::var mergedParamsObject (const BuilderGraph::Node& node, const CardManifest& manifest)
{
    juce::DynamicObject::Ptr out (new juce::DynamicObject());
    const auto stored = parseParamsJson (node);

    for (const auto& p : manifest.params())
    {
        if (! p.isObject())
            continue;
        const auto key = p.getProperty ("key", juce::String()).toString();
        if (key.isEmpty())
            continue;
        if (stored.isObject() && stored.hasProperty (key))
            out->setProperty (key, stored.getProperty (key, juce::var()));
        else
            out->setProperty (key, p.getProperty ("default", juce::var()));
    }
    return juce::var (out.get());
}

juce::String paramsJsonString (const BuilderGraph::Node& node, const CardManifest& manifest)
{
    return juce::JSON::toString (mergedParamsObject (node, manifest), false);
}

juce::var getParam (const BuilderGraph::Node& node, const CardManifest& manifest, const juce::String& key)
{
    const auto merged = mergedParamsObject (node, manifest);
    if (merged.isObject())
        return merged.getProperty (key, juce::var());
    return {};
}

juce::String setParam (BuilderGraph::Node& node,
                       const CardManifest& manifest,
                       const juce::String& key,
                       const juce::var& value)
{
    if (key.isEmpty())
        return "param key is empty";
    if (! isDeclaredParamKey (manifest, key))
        return "param key not declared in manifest: " + key;

    const auto def = findParamDefCopy (manifest, key);
    if (def.isObject())
    {
        const auto err = validateValueForDef (def, value);
        if (err.isNotEmpty())
            return err;
    }

    auto stored = parseParamsJson (node);
    if (! stored.isObject())
        stored = juce::var (new juce::DynamicObject());
    if (auto* obj = stored.getDynamicObject())
        obj->setProperty (key, value);
    node.paramsJson = juce::JSON::toString (stored, false);
    return {};
}

} // namespace CardParamStore
