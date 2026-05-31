#pragma once

#include "Tools/Recording.h"
#include <JuceHeader.h>
#include <functional>
#include <memory>

/** Unified EEG file import: MNE bridge (Python → HDF5) or native Signal Studio HDF5 export. */
class EegImportFacade
{
public:
    struct ImportResult
    {
        bool ok = false;
        juce::String error;
        std::unique_ptr<Recording> recording;
    };

    using ProgressCallback = std::function<void (float percent, const juce::String& stage)>;
    using CompleteCallback = std::function<void (ImportResult result)>;

    /** Async import on a background thread; callbacks invoked on the message thread. */
    void importFileAsync (const juce::File& source,
                          int fdtNbchan,
                          double fdtSrate,
                          ProgressCallback onProgress,
                          CompleteCallback onComplete);

    /** Synchronous import (for tests or blocking paths). */
    ImportResult importFileSync (const juce::File& source, int fdtNbchan = 0, double fdtSrate = 0.0);

    static bool isHdf5Extension (const juce::String& extLower);
    static bool isSupportedSourceExtension (const juce::String& extLower);
};
