#pragma once

#include <juce_core/juce_core.h>

/** Lance scripts/eeglab_loader.py sur un .set (SIGNALSTUDIO_EEGLAB_SCRIPT, bundle Resources/scripts, racine projet, cwd).
    Strips DEBUG:/ERROR:/PYTHON_ERROR_LOG_PATH: lines from stdout before JSON parse.
*/
namespace EeglabImporter
{
bool loadSetFileToJson (const juce::File& setFile, juce::var& outParsedJson, juce::String& outErrorMessage);
}
