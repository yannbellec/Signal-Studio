#pragma once

#include "Tools/Recording.h"
#include <JuceHeader.h>

namespace ImportSanityChecks
{
/** Validates Recording after canonical HDF5 import. Returns error message or empty if OK. */
juce::String validate (const Recording& rec, const juce::String& expectedUnit = "uV");
} // namespace ImportSanityChecks
