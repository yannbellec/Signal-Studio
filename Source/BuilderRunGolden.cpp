#include "BuilderRunGolden.h"

#include <cstdlib>

namespace BuilderRunGolden
{
void dumpConsoleIfRequested (const juce::String& consoleText)
{
    const char* pathEnv = std::getenv ("SIGNALSTUDIO_RUN_GOLDEN_PATH");
    if (pathEnv == nullptr || pathEnv[0] == '\0')
        return;

    const juce::File outFile (juce::String (pathEnv).trim());
    if (outFile.getParentDirectory().exists())
        outFile.getParentDirectory().createDirectory();
    outFile.replaceWithText (consoleText);
}
} // namespace BuilderRunGolden
