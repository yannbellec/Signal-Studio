#pragma once

#include <JuceHeader.h>

namespace BuilderRunGolden
{
/** When SIGNALSTUDIO_RUN_GOLDEN_PATH is set, writes raw builder console text to that file. */
void dumpConsoleIfRequested (const juce::String& consoleText);
} // namespace BuilderRunGolden
