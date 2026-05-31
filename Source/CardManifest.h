#pragma once

#include <JuceHeader.h>

/** Editor / GUI contract parsed from card.json `ui` block (separate from execution contract). */
struct CardEditorUi
{
    static constexpr int kBridgeVersion = 1;

    juce::String kind = "juce_generic";   // juce_generic | webview
    juce::String entry;                    // panel.html for webview
    int bridgeVersion = kBridgeVersion;
    juce::String paramsBinding = "by_key"; // only "by_key" in v1
    int panelHeightPx = 180;               // webview body height on canvas

    bool isWebView() const { return kind.equalsIgnoreCase ("webview"); }
    bool isJuceGeneric() const { return kind.isEmpty() || kind.equalsIgnoreCase ("juce_generic"); }
    bool isValidBinding() const { return paramsBinding == "by_key"; }
};

/** Commercial license gate parsed from card.json `license` block (enforcement deferred in beta). */
struct CardLicense
{
    bool required = false;
    juce::String productId;

    bool isRequired() const { return required && productId.isNotEmpty(); }
};

/** Card author metadata (marketplace display; parsed in v1, unused by core in beta). */
struct CardAuthor
{
    juce::String name;
    juce::String contact;
    juce::String url;
};

/** Marketplace listing metadata (parsed in v1, unused by core in beta). */
struct CardMarketplace
{
    juce::String listingId;
    juce::String url;
    juce::String tier; // builtin | free | paid

    bool isEmpty() const { return listingId.isEmpty() && url.isEmpty() && tier.isEmpty(); }
};

/** Parsed card.json manifest (schema v1). */
struct CardManifest
{
    juce::var raw;
    juce::String id;
    juce::String displayName;
    juce::String category;
    juce::String executionKind;       // python | native_cpp | monitor
    juce::String executionEntry;        // run.py
    juce::String nativeHandlerId;
    int timeoutSec = 600;
    juce::String runPhase;
    bool runTopological = false;
    bool requiresEpochsBundle = false;
    juce::File packageDir;
    juce::String legacyFilterType;
    juce::String legacyBuiltinId;
    juce::String legacyStep;
    juce::String legacyScript;
    CardEditorUi editorUi;
    CardLicense license;
    CardAuthor author;
    CardMarketplace marketplace;
    /** Parsed once from `raw["params"]` — stable for the manifest lifetime. */
    juce::Array<juce::var> paramsList;

    bool isValid() const { return id.isNotEmpty(); }
    bool isPython() const { return executionKind == "python" || executionKind == "monitor"; }
    bool isNative() const { return executionKind == "native_cpp"; }
    bool isMonitor() const { return executionKind == "monitor"; }

    const juce::Array<juce::var>& params() const;
    /** Lookup param schema by key; returns empty var if missing. */
    juce::var paramDefByKey (const juce::String& key) const;
    juce::var portsObject() const;
    bool portEnabled (const juce::String& portKey) const;
    juce::String artifactKindForPort (const juce::String& portKey) const;
    bool emitsArtifactKind (const juce::String& kind) const;
    int dataOutPortCount() const;
};

CardManifest parseCardManifest (const juce::File& cardJsonFile);
