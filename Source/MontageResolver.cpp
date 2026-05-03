#include "MontageResolver.h"
#include "ElectrodeRegistry.h"
#include "Tools/Recording.h"
#include <cmath>
#include <cstring>

bool MontageResolver::channelHasValid2DLayout(const Recording::Channel& ch)
{
    if (!ch.hasPosition)
        return false;
    return std::isfinite(ch.positionX) && std::isfinite(ch.positionY);
}

juce::String MontageResolver::cleanChannelLabelForMontage(const juce::String& raw)
{
    juce::String s = raw.trim();
    if (s.isEmpty())
        return {};

    for (int guard = 0; guard < 16; ++guard)
    {
        const juce::String t = s.trimEnd();
        bool stripped = false;

        static const char* const kTail[] = {
            "-REF", "_REF", " REF", "-LE", "-RE", "-LB", "-RB", "-M1", "-M2",
        };

        for (auto* suf : kTail)
        {
            const int n = (int)std::strlen(suf);
            if (t.length() > n && t.endsWithIgnoreCase(juce::String(suf)))
            {
                s = t.dropLastCharacters(n).trimEnd();
                stripped = true;
                break;
            }
        }

        if (!stripped)
            break;
    }

    for (int guard = 0; guard < 8; ++guard)
    {
        const juce::String t = s.trimStart();
        bool hit = false;

        static const char* const kPref[] = {"EEG", "ECOG", "SEEG"};
        for (auto* pref : kPref)
        {
            const int n = (int)std::strlen(pref);
            if (t.length() <= n)
                continue;
            if (!t.substring(0, n).equalsIgnoreCase(juce::String(pref)))
                continue;

            juce::String rest = t.substring(n).trimStart();
            if (rest.startsWithChar('-') || rest.startsWithChar('_'))
                rest = rest.substring(1).trimStart();

            s = rest;
            hit = true;
            break;
        }

        if (!hit)
            break;
    }

    return s.trim();
}

void MontageResolver::resolveRecordingPositions(Recording& rec)
{
    auto& reg = ElectrodeRegistry::getInstance();

    for (auto& ch : rec.channels)
    {
        if (channelHasValid2DLayout(ch))
            continue;

        ElectrodeRegistry::ElectrodeCoords ec{};
        bool ok = false;

        const juce::String cleanedName = cleanChannelLabelForMontage(ch.name);
        if (cleanedName.isNotEmpty())
            ok = reg.resolve(cleanedName, ec);

        if (!ok && ch.name.isNotEmpty())
            ok = reg.resolve(ch.name, ec);

        if (!ok && ch.originalName.isNotEmpty() && ch.originalName != ch.name)
        {
            const juce::String cleanedOrig = cleanChannelLabelForMontage(ch.originalName);
            if (cleanedOrig.isNotEmpty())
                ok = reg.resolve(cleanedOrig, ec);
            if (!ok)
                ok = reg.resolve(ch.originalName, ec);
        }

        if (!ok)
            continue;

        ch.positionX = ec.x2d;
        ch.positionY = ec.y2d;
        ch.hasPosition = true;

        const bool finite3 = std::isfinite(ec.x3d) && std::isfinite(ec.y3d) && std::isfinite(ec.z3d);
        if (finite3)
        {
            ch.position3dX = ec.x3d;
            ch.position3dY = ec.y3d;
            ch.position3dZ = ec.z3d;
            ch.hasPosition3d = true;
        }
    }
}
