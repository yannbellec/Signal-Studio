#pragma once

#include <juce_core/juce_core.h>

/** Interpréteur Python unifié pour Signal Studio (import, ICA, events, ICLabel, NB-QDA). */
namespace SignalStudioPython
{
/** Ordre : venv bundle Resources/, venv third_party/, SIGNALSTUDIO_PYTHON, SIGNALSTUDIO_ICA_PYTHON, marqueurs. */
juce::File resolveInterpreter();

/** Vide si aucun interpréteur configuré (pas de repli Homebrew / système). */
bool hasConfiguredInterpreter();

/** Message utilisateur si resolveInterpreter() est vide. */
juce::String missingInterpreterHelpText();

/** PYTHONHASHSEED=0 + VIRTUAL_ENV/PATH/PYTHONPATH for bundled venv (call before ChildProcess). */
void ensureDeterministicPythonHashSeed();

/** Directory containing signalstudio_sdk and legacy *_run.py scripts (bundle Resources/scripts or ./scripts). */
juce::File resolveScriptsDirectory();
}
