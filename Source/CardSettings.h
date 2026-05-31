#pragma once

/** Third-party card installation preferences (beta). */
namespace CardSettings
{
bool thirdPartyCardsEnabled();
void setThirdPartyCardsEnabled (bool enabled);
void load();
void save();
void ensureUserCardsDirectory();
}
