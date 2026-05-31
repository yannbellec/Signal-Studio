#include "CardRegistry.h"
#include <cstdlib>
#include <map>

CardRegistry& CardRegistry::instance()
{
    static CardRegistry reg;
    return reg;
}

juce::File CardRegistry::bundledCardsRoot() const
{
#if JUCE_MAC
    const juce::File exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    const juce::File bundled = exe.getParentDirectory().getParentDirectory().getChildFile ("Resources/cards");
    if (bundled.isDirectory())
        return bundled;
#endif
    const juce::File dev = juce::File::getCurrentWorkingDirectory().getChildFile ("Resources/cards");
    if (dev.isDirectory())
        return dev;
    return juce::File();
}

juce::File CardRegistry::userCardsRoot() const
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Signal Studio")
        .getChildFile ("cards")
        .getChildFile ("user");
}

juce::Array<juce::File> CardRegistry::searchPaths() const
{
    juce::Array<juce::File> paths;
    const auto bundled = bundledCardsRoot();
    if (bundled.isDirectory())
        paths.add (bundled);
    if (thirdPartyEnabled_)
    {
        const auto user = userCardsRoot();
        user.createDirectory();
        if (user.isDirectory())
            paths.add (user);
    }
    if (const char* env = std::getenv ("SIGNALSTUDIO_CARDS_PATH"))
    {
        juce::StringArray extra;
        extra.addTokens (env, ";:", "");
        for (const auto& p : extra)
        {
            const juce::File f (p.trim());
            if (f.isDirectory())
                paths.addIfNotAlreadyThere (f);
        }
    }
    return paths;
}

void CardRegistry::indexManifest (CardManifest manifest)
{
    if (! manifest.isValid())
        return;
    const size_t idx = manifests_.size();
    manifests_.push_back (std::move (manifest));
    byId_[manifests_[idx].id] = idx;
    if (manifests_[idx].legacyFilterType.isNotEmpty())
        byFilterType_[manifests_[idx].legacyFilterType.toLowerCase()] = idx;
    if (manifests_[idx].legacyBuiltinId.isNotEmpty())
        byBuiltinId_[manifests_[idx].legacyBuiltinId.toLowerCase()] = idx;
}

void CardRegistry::loadFromDirectory (const juce::File& dir, bool allowThirdParty)
{
    juce::ignoreUnused (allowThirdParty);
    const auto bundled = bundledCardsRoot();
    const juce::File bundledUser = bundled.isDirectory() ? bundled.getChildFile ("user") : juce::File();
    juce::Array<juce::File> jsonFiles;
    dir.findChildFiles (jsonFiles, juce::File::findFiles, true, "card.json");
    for (const auto& f : jsonFiles)
    {
        if (bundledUser.isDirectory() && f.isAChildOf (bundledUser) && ! thirdPartyEnabled_)
            continue;

        auto m = parseCardManifest (f);
        if (! m.isValid())
            continue;
        if (byId_.count (m.id) > 0)
            continue;
        indexManifest (std::move (m));
    }
}

void CardRegistry::reload()
{
    manifests_.clear();
    byId_.clear();
    byFilterType_.clear();
    byBuiltinId_.clear();
    loaded_ = false;

    for (const auto& path : searchPaths())
        loadFromDirectory (path, path == userCardsRoot());

    loaded_ = ! manifests_.empty();
}

const CardManifest* CardRegistry::findById (const juce::String& cardId) const
{
    const auto it = byId_.find (cardId);
    if (it == byId_.end())
        return nullptr;
    return &manifests_[it->second];
}

const CardManifest* CardRegistry::findByFilterType (const juce::String& filterType) const
{
    const auto it = byFilterType_.find (filterType.toLowerCase());
    if (it == byFilterType_.end())
        return nullptr;
    return &manifests_[it->second];
}

const CardManifest* CardRegistry::findByBuiltinId (const juce::String& builtinId) const
{
    const auto it = byBuiltinId_.find (builtinId.toLowerCase());
    if (it == byBuiltinId_.end())
        return nullptr;
    return &manifests_[it->second];
}

const CardManifest* CardRegistry::resolveForNode (const BuilderGraph::Node& node) const
{
    // Legacy graph fields outrank cardId — avoids stale/wrong cardId masking filterType.
    if (node.toolInstance.filterType.isNotEmpty())
        if (const auto* m = findByFilterType (node.toolInstance.filterType))
            return m;

    if (node.builtinId.isNotEmpty())
        if (const auto* m = findByBuiltinId (node.builtinId))
            return m;

    if (node.cardId.isNotEmpty())
        if (const auto* m = findById (node.cardId))
            return m;

    return nullptr;
}

juce::String CardRegistry::resolveCardIdForNode (const BuilderGraph::Node& node) const
{
    if (const auto* m = resolveForNode (node))
        return m->id;
    return node.cardId;
}

bool CardRegistry::nodeIsCard (const BuilderGraph::Node& node, const juce::String& cardId) const
{
    return resolveCardIdForNode (node).equalsIgnoreCase (cardId);
}
