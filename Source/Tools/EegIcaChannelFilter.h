#pragma once
#include "Recording.h"
#include <vector>

/**
 * Exclut les canaux non-EEG (annotations EDF, statuts, triggers) du calcul ICA et du
 * empilement capteur envoyé à ICLabel — alignement temporel et géométrie spatiale.
 */
namespace EegIcaChannelFilter
{
inline bool excludeFromIcaSensorStack (const juce::String& channelName)
{
    const juce::String s = channelName.toLowerCase();
    return s.contains ("annotation") || s.contains ("status") || s.contains ("trigger");
}

inline void collectIcaIclabelSensorIndices (const Recording& rec, std::vector<int>& outIndices)
{
    outIndices.clear();
    const int C = (int) rec.channels.size();
    outIndices.reserve ((size_t) juce::jmax (0, C));
    for (int c = 0; c < C; ++c)
        if (! excludeFromIcaSensorStack (rec.channels[(size_t) c].name))
            outIndices.push_back (c);
}

/** Longueur du premier canal EEG (hors annotations), ou 0 si aucun. */
inline int firstIcaSensorNumSamples (const Recording& rec)
{
    std::vector<int> ix;
    collectIcaIclabelSensorIndices (rec, ix);
    if (ix.empty())
        return 0;
    return (int) rec.channels[(size_t) ix[0]].samples.size();
}
} // namespace EegIcaChannelFilter
