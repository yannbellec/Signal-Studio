#include "CardManifest.h"

CardManifest parseCardManifest (const juce::File& cardJsonFile)
{
    CardManifest m;
    if (! cardJsonFile.existsAsFile())
        return m;

    const auto parsed = juce::JSON::parse (cardJsonFile);
    if (! parsed.isObject())
        return m;

    m.raw = parsed;
    m.packageDir = cardJsonFile.getParentDirectory();
    m.id = parsed.getProperty ("id", juce::String()).toString();
    m.displayName = parsed.getProperty ("display_name", m.id).toString();
    m.category = parsed.getProperty ("category", juce::String()).toString();

    if (const auto exec = parsed.getProperty ("execution", juce::var()); exec.isObject())
    {
        m.executionKind = exec.getProperty ("kind", "python").toString();
        m.executionEntry = exec.getProperty ("entry", "run.py").toString();
        m.nativeHandlerId = exec.getProperty ("native_handler_id", juce::String()).toString();
        m.timeoutSec = (int) exec.getProperty ("timeout_sec", 600);
    }

    if (const auto run = parsed.getProperty ("run", juce::var()); run.isObject())
    {
        m.runPhase = run.getProperty ("phase", juce::String()).toString();
        m.runTopological = (bool) run.getProperty ("topological", false);
        m.requiresEpochsBundle = (bool) run.getProperty ("requires_epochs_bundle", false);
    }

    if (const auto leg = parsed.getProperty ("legacy", juce::var()); leg.isObject())
    {
        m.legacyFilterType = leg.getProperty ("filter_type", juce::String()).toString();
        m.legacyBuiltinId = leg.getProperty ("builtin_id", juce::String()).toString();
        m.legacyStep = leg.getProperty ("step", juce::String()).toString();
        m.legacyScript = leg.getProperty ("script", juce::String()).toString();
    }

    if (const auto ui = parsed.getProperty ("ui", juce::var()); ui.isObject())
    {
        m.editorUi.kind = ui.getProperty ("kind", "juce_generic").toString();
        m.editorUi.entry = ui.getProperty ("entry", juce::String()).toString();
        m.editorUi.bridgeVersion = (int) ui.getProperty ("bridge_version", CardEditorUi::kBridgeVersion);
        m.editorUi.paramsBinding = ui.getProperty ("params_binding", "by_key").toString();
        m.editorUi.panelHeightPx = juce::jmax (80, (int) ui.getProperty ("panel_height_px", 180));
    }

    if (const auto lic = parsed.getProperty ("license", juce::var()); lic.isObject())
    {
        m.license.required = (bool) lic.getProperty ("required", false);
        m.license.productId = lic.getProperty ("product_id", juce::String()).toString();
    }

    if (const auto author = parsed.getProperty ("author", juce::var()); author.isObject())
    {
        m.author.name = author.getProperty ("name", juce::String()).toString();
        m.author.contact = author.getProperty ("contact", juce::String()).toString();
        m.author.url = author.getProperty ("url", juce::String()).toString();
    }

    if (const auto market = parsed.getProperty ("marketplace", juce::var()); market.isObject())
    {
        m.marketplace.listingId = market.getProperty ("listing_id", juce::String()).toString();
        m.marketplace.url = market.getProperty ("url", juce::String()).toString();
        m.marketplace.tier = market.getProperty ("tier", juce::String()).toString();
    }

    if (const auto params = parsed.getProperty ("params", juce::var()); params.isArray())
        for (int i = 0; i < params.size(); ++i)
            m.paramsList.add (params[i]);

    return m;
}

const juce::Array<juce::var>& CardManifest::params() const
{
    return paramsList;
}

juce::var CardManifest::paramDefByKey (const juce::String& key) const
{
    if (key.isEmpty())
        return {};

    for (const auto& p : paramsList)
    {
        if (! p.isObject())
            continue;
        if (p.getProperty ("key", juce::String()).toString() == key)
            return p;
    }
    return {};
}

juce::var CardManifest::portsObject() const
{
    return raw.getProperty ("ports", juce::var());
}

bool CardManifest::portEnabled (const juce::String& portKey) const
{
    const auto ports = portsObject();
    if (! ports.isObject())
        return false;
    const auto v = ports.getProperty (portKey, juce::var());
    if (v.isBool())
        return (bool) v;
    if (v.isObject())
        return (bool) v.getProperty ("enabled", true);
    return false;
}

juce::String CardManifest::artifactKindForPort (const juce::String& portKey) const
{
    const auto artifacts = raw.getProperty ("artifacts", juce::var());
    if (! artifacts.isObject())
        return {};
    const auto emits = artifacts.getProperty ("emits", juce::var());
    if (! emits.isArray())
        return {};
    for (int i = 0; i < emits.size(); ++i)
    {
        const auto item = emits[i];
        if (! item.isObject())
            continue;
        if (item.getProperty ("port", juce::String()).toString() == portKey)
            return item.getProperty ("kind", juce::String()).toString();
    }
    return {};
}

bool CardManifest::emitsArtifactKind (const juce::String& kind) const
{
    const auto artifacts = raw.getProperty ("artifacts", juce::var());
    if (! artifacts.isObject())
        return false;
    const auto emits = artifacts.getProperty ("emits", juce::var());
    if (! emits.isArray())
        return false;
    for (int i = 0; i < emits.size(); ++i)
    {
        const auto item = emits[i];
        if (item.isObject() && item.getProperty ("kind", juce::String()).toString() == kind)
            return true;
    }
    return false;
}

int CardManifest::dataOutPortCount() const
{
    if (! portEnabled ("data_out"))
        return 0;
    const auto ports = portsObject();
    const auto dataOut = ports.getProperty ("data_out", juce::var());
    if (dataOut.isObject())
    {
        const auto labels = dataOut.getProperty ("labels", juce::var());
        if (labels.isArray() && labels.size() > 0)
            return labels.size();
    }
    return 1;
}
