#include "CardSettings.h"
#include "CardRegistry.h"
#include <cstdlib>

namespace
{
bool gThirdPartyEnabled = false;

juce::File settingsFile()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Signal Studio")
        .getChildFile ("card_settings.json");
}
} // namespace

namespace CardSettings
{
bool thirdPartyCardsEnabled()
{
    return gThirdPartyEnabled;
}

void setThirdPartyCardsEnabled (bool enabled)
{
    gThirdPartyEnabled = enabled;
    CardRegistry::instance().setThirdPartyCardsEnabled (enabled);
    save();
    CardRegistry::instance().reload();
}

void load()
{
    gThirdPartyEnabled = false;
    const auto f = settingsFile();
    if (f.existsAsFile())
    {
        const auto parsed = juce::JSON::parse (f);
        if (parsed.isObject())
            gThirdPartyEnabled = (bool) parsed.getProperty ("third_party_cards_enabled", false);
    }
    if (const char* env = std::getenv ("SIGNALSTUDIO_THIRD_PARTY_CARDS"))
    {
        const juce::String v (env);
        if (v == "1" || v.equalsIgnoreCase ("true") || v.equalsIgnoreCase ("on"))
            gThirdPartyEnabled = true;
    }
    CardRegistry::instance().setThirdPartyCardsEnabled (gThirdPartyEnabled);
}

void save()
{
    const auto dir = settingsFile().getParentDirectory();
    dir.createDirectory();
    juce::DynamicObject::Ptr o (new juce::DynamicObject());
    o->setProperty ("third_party_cards_enabled", gThirdPartyEnabled);
    settingsFile().replaceWithText (juce::JSON::toString (juce::var (o.get()), true));
}

void ensureUserCardsDirectory()
{
    const auto userRoot = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                              .getChildFile ("Signal Studio")
                              .getChildFile ("cards")
                              .getChildFile ("user");
    userRoot.createDirectory();
}
} // namespace CardSettings
