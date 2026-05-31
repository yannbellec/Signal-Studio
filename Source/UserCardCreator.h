#pragma once

#include <JuceHeader.h>

/** Scaffold third-party user cards under Application Support (no in-app editor). */
namespace UserCardCreator
{
struct CreatedCard
{
    juce::File folder;
    juce::String cardId;
    juce::String displayName;
    juce::String folderSlug;
};

juce::File userCardsRootDirectory();
juce::String toSnakeCaseSlug (const juce::String& displayName);
bool isValidSlug (const juce::String& slug);

/** Creates `<userCardsRoot>/<slug>/card.json` + `run.py`. */
bool createUserCard (const juce::String& displayName, CreatedCard& out, juce::String& errorOut);

/** Enable third-party cards if needed and reload CardRegistry. */
void registerCreatedCard();

void revealCardFolder (const juce::File& folder);
} // namespace UserCardCreator
