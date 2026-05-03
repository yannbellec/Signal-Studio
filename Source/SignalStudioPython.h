#pragma once

#include <juce_core/juce_core.h>

/** Interpréteur Python pour scripts Signal Studio (CSV, XDF, EEGLAB, compute_ica). */
namespace SignalStudioPython
{
/** Ordre : SIGNALSTUDIO_ICA_PYTHON, SIGNALSTUDIO_PYTHON, marqueur third_party ou bundle,
    puis Homebrew / CLT. Voir scripts/install_signalstudio_python.sh. */
juce::File resolveInterpreter();
}
