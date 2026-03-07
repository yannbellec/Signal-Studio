#pragma once
#include <JuceHeader.h>

extern juce::FileOutputStream* debugLogStream;

#define DBG_TO_FILE(message) \
    if (debugLogStream != nullptr && debugLogStream->openedOk()) \
    { \
        juce::String debugMessage; \
        debugMessage << "[" << juce::String(__FILE__).fromLastOccurrenceOf("\\", false, false) << ":" << juce::String(__LINE__) << "] " << message << "\n"; \
        debugLogStream->writeText (debugMessage, false, false, nullptr); \
        debugLogStream->flush(); \
    }
