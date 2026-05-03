#pragma once

#include <JuceHeader.h>
#include "Tools/Recording.h"

/** Unified montage/layout resolution: preserves imported coordinates when present,
    otherwise fills from `ElectrodeRegistry` using cleaned channel labels. */
class MontageResolver
{
public:
    /** Strip common modality prefixes (EEG, …) and reference suffixes (-REF, -LE, …) before registry lookup. */
    static juce::String cleanChannelLabelForMontage(const juce::String& raw);

    /** True when the channel already has finite 2D coords (e.g. BIDS electrodes.tsv, legacy JSON, EEGLAB). */
    static bool channelHasValid2DLayout(const Recording::Channel& ch);

    /** For each channel without valid 2D layout, assigns standard projected 2D / 3D from ElectrodeRegistry.
        Does not overwrite channels that already pass channelHasValid2DLayout(). */
    static void resolveRecordingPositions(Recording& rec);

private:
    MontageResolver() = delete;
};
