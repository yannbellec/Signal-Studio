#pragma once

#include "CardManifest.h"
#include "BuilderGraph.h"
#include <map>
#include <vector>

/** Loads card.json manifests from bundled and user card directories. */
class CardRegistry
{
public:
    static CardRegistry& instance();

    void reload();
    bool isLoaded() const { return loaded_; }

    const std::vector<CardManifest>& all() const { return manifests_; }
    const CardManifest* findById (const juce::String& cardId) const;
    const CardManifest* findByFilterType (const juce::String& filterType) const;
    const CardManifest* findByBuiltinId (const juce::String& builtinId) const;

    /** Resolve manifest for a graph node (cardId, then legacy fields). */
    const CardManifest* resolveForNode (const BuilderGraph::Node& node) const;
    juce::String resolveCardIdForNode (const BuilderGraph::Node& node) const;
    /** True when node resolves to the given declarative card id. */
    bool nodeIsCard (const BuilderGraph::Node& node, const juce::String& cardId) const;

    juce::File bundledCardsRoot() const;
    juce::File userCardsRoot() const;
    juce::Array<juce::File> searchPaths() const;

    bool thirdPartyCardsEnabled() const { return thirdPartyEnabled_; }
    void setThirdPartyCardsEnabled (bool enabled) { thirdPartyEnabled_ = enabled; }

private:
    CardRegistry() = default;
    void loadFromDirectory (const juce::File& dir, bool allowThirdParty);
    void indexManifest (CardManifest manifest);

    std::vector<CardManifest> manifests_;
    std::map<juce::String, size_t> byId_;
    std::map<juce::String, size_t> byFilterType_;
    std::map<juce::String, size_t> byBuiltinId_;
    bool loaded_ = false;
    bool thirdPartyEnabled_ = false;
};
