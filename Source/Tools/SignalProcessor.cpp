#include "SignalProcessor.h"
#include <complex>
#include <cmath>
#include <algorithm>
#include <limits>

void SignalProcessor::prepareFilters(double sampleRate, const std::vector<Recording::ToolInstance>& tools, std::vector<juce::IIRFilter>& filters)
{
    filters.clear();
    for (const auto& tool : tools)
    {
        juce::IIRFilter filter;
        juce::String t = tool.filterType.toLowerCase();
        
        if (t == "low-pass" || t == "low pass")
            filter.setCoefficients(juce::IIRCoefficients::makeLowPass(sampleRate, tool.value));
        else if (t == "high-pass" || t == "high pass")
            filter.setCoefficients(juce::IIRCoefficients::makeHighPass(sampleRate, tool.value));
        else if (t == "notch")
            filter.setCoefficients(juce::IIRCoefficients::makeNotchFilter(sampleRate, tool.value, (double)tool.q));
        else if (t == "band-pass" || t == "band pass")
            filter.setCoefficients(juce::IIRCoefficients::makeBandPass(sampleRate, tool.value, (double)tool.q));
        else if (t == "bell")
            filter.setCoefficients(juce::IIRCoefficients::makePeakFilter(sampleRate, tool.value, (double)tool.q, std::pow(10.0, (double)tool.gain / 20.0)));
        else if (t == "low-shelf")
            filter.setCoefficients(juce::IIRCoefficients::makeLowShelf(sampleRate, tool.value, (double)tool.q, std::pow(10.0, (double)tool.gain / 20.0)));
        else if (t == "high-shelf")
            filter.setCoefficients(juce::IIRCoefficients::makeHighShelf(sampleRate, tool.value, (double)tool.q, std::pow(10.0, (double)tool.gain / 20.0)));
        else
            continue;
            
        filters.push_back(filter);
    }
}

float SignalProcessor::processSample(float sample, double sampleRate, const std::vector<Recording::ToolInstance>& tools, std::vector<juce::IIRFilter>& filters)
{
    float val = sample;
    for (auto& filter : filters)
    {
        val = filter.processSingleSampleRaw(val);
    }
    return val;
}

std::vector<float> SignalProcessor::processChannel(const std::vector<float>& inputSamples, double sampleRate, const std::vector<Recording::ToolInstance>& tools)
{
    std::vector<float> outputSamples = inputSamples;

    // Solo : pour BAND B1 et BAND B2, si au moins une bande a solo, n'appliquer que les bandes en solo
    bool hasB1Solo = false, hasB2Solo = false;
    for (const auto& t : tools)
    {
        juce::String n = t.name.toUpperCase();
        if (n == "BAND B1" && t.solo) hasB1Solo = true;
        if (n == "BAND B2" && t.solo) hasB2Solo = true;
    }

    // Traiter chaque tool dans l'ordre
    for (const auto& tool : tools)
        applyToolInPlace(outputSamples, sampleRate, tool, hasB1Solo, hasB2Solo);

    return outputSamples;
}

void SignalProcessor::processChannelsInPlace(std::vector<Recording::Channel>& channels, double sampleRate, const std::vector<Recording::ToolInstance>& tools)
{
    if (channels.empty())
        return;

    // Solo : pour BAND B1 et BAND B2, si au moins une bande a solo, n'appliquer que les bandes en solo
    bool hasB1Solo = false, hasB2Solo = false;
    for (const auto& t : tools)
    {
        juce::String n = t.name.toUpperCase();
        if (n == "BAND B1" && t.solo) hasB1Solo = true;
        if (n == "BAND B2" && t.solo) hasB2Solo = true;
    }

    for (const auto& tool : tools)
    {
        const juce::String toolName = tool.name.toUpperCase();
        if (toolName == "RE-REF" || toolName == "REREF" || toolName == "RE-REFERENCE" || toolName == "RE-REF.")
        {
            if (tool.order == 0)
                continue;

            const int v = (int)std::llround(tool.value);
            if (v == -2)
            {
                // LINK : moyenne M1/M2 si disponibles.
                // Les indices M1/M2 sont fournis via tool.value pour M1/M2 individuels ; pour LINK,
                // on déduit à la volée en cherchant originalName "M1"/"M2" dans channels.
                int idx1 = -1, idx2 = -1;
                for (int i = 0; i < (int)channels.size(); ++i)
                {
                    const juce::String on = channels[(size_t)i].originalName.toUpperCase().trim();
                    if (on == "M1") idx1 = i;
                    else if (on == "M2") idx2 = i;
                }
                if (idx1 >= 0 && idx2 >= 0)
                {
                    // V_LINK[t] = (M1[t] + M2[t]) / 2 ; tous les canaux, y compris M1/M2, deviennent original[i][t] - V_LINK[t].
                    applyReRefLinkedMastoidsInPlace(channels, idx1, idx2);
                }
                else if (idx1 >= 0)
                {
                    // M1 seul comme point de référence.
                    applyReRefInPlace(channels, idx1);
                }
                else if (idx2 >= 0)
                {
                    // M2 seul comme point de référence.
                    applyReRefInPlace(channels, idx2);
                }
                else
                {
                    // Ni M1 ni M2 présents : log et ne rien modifier.
                    juce::Logger::writeToLog("RE-REF LINK: M1/M2 introuvables, aucun re-referencing applique.");
                }
            }
            else if (v == -3)
            {
                // REST : approximation de la référence à l'infini via lead fields sphériques.
                applyReRefRESTInPlace(channels);
            }
            else if (v == -4)
            {
                // Laplacien de surface : dérivée spatiale de second ordre locale.
                applyLaplacianInPlace(channels);
            }
            else
            {
                const int refIdx = (v >= 0) ? v : -1; // -1 = CAR
                applyReRefInPlace(channels, refIdx);
            }
            continue;
        }

        for (auto& ch : channels)
            applyToolInPlace(ch.samples, sampleRate, tool, hasB1Solo, hasB2Solo);
    }
}

void SignalProcessor::applyToolInPlace(std::vector<float>& samples,
                                      double sampleRate,
                                      const Recording::ToolInstance& tool,
                                      bool hasB1Solo,
                                      bool hasB2Solo)
{
    juce::String toolName = tool.name.toUpperCase();

    // RE-REF est multi‑channel : ignoré ici (géré par processChannelsInPlace).
    if (toolName == "RE-REF" || toolName == "REREF" || toolName == "RE-REFERENCE" || toolName == "RE-REF.")
        return;

    // BAND B1 / BAND B2 : bande EEG (freqLow, freqHigh), bypass = order == 0, solo, mix, orderLow/orderHigh, zeroPhase
    if (toolName == "BAND B1" || toolName == "BAND B2")
    {
        if ((toolName == "BAND B1" && hasB1Solo && !tool.solo) || (toolName == "BAND B2" && hasB2Solo && !tool.solo))
            return;
        if (tool.order == 0 || tool.freqLow <= 0.0f || tool.freqHigh <= tool.freqLow)
            return;

        const int orderLow = std::max(1, juce::jlimit(1, 8, tool.orderLow));
        const int orderHigh = std::max(1, juce::jlimit(1, 8, tool.orderHigh));
        const double freqLow = (double)tool.freqLow;
        const double freqHigh = (double)tool.freqHigh;
        juce::IIRCoefficients hpCoeffs = juce::IIRCoefficients::makeHighPass(sampleRate, freqLow);
        juce::IIRCoefficients lpCoeffs = juce::IIRCoefficients::makeLowPass(sampleRate, freqHigh);

        const float mixPct = (float)juce::jlimit(0.0, 100.0, (double)tool.mix);
        const float wetGain = mixPct * 0.01f;
        const float dryGain = 1.0f - wetGain;
        const bool zeroPhase = tool.zeroPhase;

        std::vector<float> dry(samples);
        std::vector<float> wet(samples);

        auto runHpCascade = [&](std::vector<float>& buf) {
            for (int s = 0; s < orderLow; ++s)
            {
                juce::IIRFilter f;
                f.setCoefficients(hpCoeffs);
                f.reset();
                for (size_t i = 0; i < buf.size(); ++i)
                    buf[i] = f.processSingleSampleRaw(buf[i]);
            }
        };
        auto runLpCascade = [&](std::vector<float>& buf) {
            for (int s = 0; s < orderHigh; ++s)
            {
                juce::IIRFilter f;
                f.setCoefficients(lpCoeffs);
                f.reset();
                for (size_t i = 0; i < buf.size(); ++i)
                    buf[i] = f.processSingleSampleRaw(buf[i]);
            }
        };

        if (!zeroPhase)
        {
            runHpCascade(wet);
            runLpCascade(wet);
        }
        else
        {
            runHpCascade(wet);
            runLpCascade(wet);
            std::reverse(wet.begin(), wet.end());
            runHpCascade(wet);
            runLpCascade(wet);
            std::reverse(wet.begin(), wet.end());
        }

        for (size_t i = 0; i < samples.size(); ++i)
            samples[i] = dry[i] * dryGain + wet[i] * wetGain;
        return;
    }

    // FILTER PRO et autres filtres
    if (toolName == "FILTER PRO" || toolName == "LOW PASS" || toolName == "HIGH PASS" || toolName == "NOTCH")
    {
        if (toolName == "NOTCH")
        {
            // Input gain = préampli indépendant du filtre : s'applique même en bypass.
            double inputGainDb = (double)juce::jlimit(-12.0f, 12.0f, tool.inputGain);
            if (inputGainDb != 0.0)
            {
                double linearGain = std::pow(10.0, inputGainDb / 20.0);
                for (auto& s : samples)
                    s = (float)((double)s * linearGain);
            }
            // Bypass = seulement la chaîne notch désactivée ; input/output gain restent actifs.
            if (tool.order != 0)
            {
                double freqHz = (tool.value > 0) ? tool.value : 50.0;
                double q = (tool.q > 0.01) ? (double)tool.q : 30.0;
                int numHarmonics = (tool.harmonics >= 1 && tool.harmonics <= 10) ? tool.harmonics : 1;
                double gainDb = (double)juce::jlimit(-24.0f, 0.0f, tool.gain);
                double depth = 1.0 + gainDb / 24.0;
                depth = juce::jlimit(0.0, 1.0, depth);
                std::vector<float> drySamples = samples;
                for (int h = 1; h <= numHarmonics; ++h)
                {
                    double notchFreq = freqHz * (double)h;
                    juce::IIRFilter filter;
                    filter.setCoefficients(juce::IIRCoefficients::makeNotchFilter(sampleRate, notchFreq, q));
                    for (auto& sample : samples)
                        sample = filter.processSingleSampleRaw(sample);
                }
                if (depth < 1.0 && drySamples.size() == samples.size())
                {
                    for (size_t i = 0; i < samples.size(); ++i)
                        samples[i] = (float)((1.0 - depth) * (double)drySamples[i] + depth * (double)samples[i]);
                }
            }
            // Output gain = indépendant du filtre, s'applique toujours (après notch ou après bypass).
            double outputGainDb = (double)juce::jlimit(-12.0f, 12.0f, tool.outputGain);
            if (outputGainDb != 0.0)
            {
                double linearGain = std::pow(10.0, outputGainDb / 20.0);
                for (auto& s : samples)
                    s = (float)((double)s * linearGain);
            }
            return;
        }

        juce::IIRFilter filter;
        juce::String filterType = (toolName == "FILTER PRO") ? tool.filterType.toLowerCase() : toolName.toLowerCase();

        if (filterType == "low-pass" || filterType == "low pass")
            filter.setCoefficients(juce::IIRCoefficients::makeLowPass(sampleRate, tool.value));
        else if (filterType == "high-pass" || filterType == "high pass")
            filter.setCoefficients(juce::IIRCoefficients::makeHighPass(sampleRate, tool.value));
        else if (filterType == "notch")
            filter.setCoefficients(juce::IIRCoefficients::makeNotchFilter(sampleRate, tool.value, (double)tool.q));
        else if (filterType == "band-pass" || filterType == "band pass")
            filter.setCoefficients(juce::IIRCoefficients::makeBandPass(sampleRate, tool.value, (double)tool.q));
        else if (filterType == "bell")
            filter.setCoefficients(juce::IIRCoefficients::makePeakFilter(sampleRate, tool.value, (double)tool.q, std::pow(10.0, (double)tool.gain / 20.0)));
        else if (filterType == "low-shelf")
            filter.setCoefficients(juce::IIRCoefficients::makeLowShelf(sampleRate, tool.value, (double)tool.q, std::pow(10.0, (double)tool.gain / 20.0)));
        else if (filterType == "high-shelf")
            filter.setCoefficients(juce::IIRCoefficients::makeHighShelf(sampleRate, tool.value, (double)tool.q, std::pow(10.0, (double)tool.gain / 20.0)));
        else
            return;

        for (auto& sample : samples)
            sample = filter.processSingleSampleRaw(sample);
        return;
    }

    // SIGNAL PROCESSOR - traitement indépendant
    if (toolName == "SIGNAL PROCESSOR")
    {
        return;
    }

    if (toolName == "EEGNET" || toolName == "KNOB")
        return;
}

void SignalProcessor::applyReRefInPlace(std::vector<Recording::Channel>& channels, int refChannelIndex)
{
    if (channels.empty())
        return;

    // Snapshot "originalSamples" au premier re-référencement (base commune pour tous les modes de référence)
    for (auto& ch : channels)
    {
        if (ch.originalSamples.empty() && !ch.samples.empty())
            ch.originalSamples = ch.samples;
    }

    size_t minLen = std::numeric_limits<size_t>::max();
    for (const auto& ch : channels)
        minLen = std::min(minLen, ch.samples.size());
    if (minLen == 0 || minLen == std::numeric_limits<size_t>::max())
        return;

    const int numChannels = (int)channels.size();
    const bool useSingleRef = (refChannelIndex >= 0 && refChannelIndex < numChannels);
    const bool haveOriginal = std::all_of(channels.begin(), channels.end(),
                                          [](const Recording::Channel& c) { return !c.originalSamples.empty(); });

    if (useSingleRef)
    {
        // Nouvelle définition : toujours repartir d'originalSamples (ou, à défaut, de samples),
        // puis soustraire la référence unique.
        const auto& refBaseChan = channels[(size_t)refChannelIndex];
        const auto& ref = (haveOriginal && !refBaseChan.originalSamples.empty())
                            ? refBaseChan.originalSamples
                            : refBaseChan.samples;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto& dstChan = channels[(size_t)ch];
            const auto& src = (haveOriginal && !dstChan.originalSamples.empty())
                                ? dstChan.originalSamples
                                : dstChan.samples;
            auto& dst = dstChan.samples;

            for (size_t i = 0; i < minLen; ++i)
                dst[i] = src[i] - ref[i];
        }
        return;
    }

    // Common Average Reference (CAR)
    // V_CAR[t] = (1/N) * sum_i originalSamples[i][t] sur les canaux non exclus.
    // channels[i].samples[t] = originalSamples[i][t] - V_CAR[t] pour tous les canaux (y compris exclus).
    for (size_t i = 0; i < minLen; ++i)
    {
        double sum = 0.0;
        int count = 0;
        for (int ch = 0; ch < numChannels; ++ch)
        {
            const auto& c = channels[(size_t)ch];
            if (c.excluded)
                continue;

            const auto& src = (haveOriginal && !c.originalSamples.empty())
                                ? c.originalSamples
                                : c.samples;
            if (i < src.size())
            {
                sum += (double)src[i];
                ++count;
            }
        }

        if (count == 0)
            continue;

        const float mean = (float)(sum / (double)count);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto& dstChan = channels[(size_t)ch];
            const auto& src = (haveOriginal && !dstChan.originalSamples.empty())
                                ? dstChan.originalSamples
                                : dstChan.samples;
            auto& dst = dstChan.samples;

            if (i < src.size() && i < dst.size())
                dst[i] = src[i] - mean;
        }
    }
}

void SignalProcessor::applyReRefLinkedMastoidsInPlace(std::vector<Recording::Channel>& channels, int ref1Index, int ref2Index)
{
    if (channels.empty())
        return;

    const int numChannels = (int)channels.size();
    if (ref1Index < 0 || ref1Index >= numChannels || ref2Index < 0 || ref2Index >= numChannels)
    {
        applyReRefInPlace(channels, -1);
        return;
    }

    size_t minLen = std::numeric_limits<size_t>::max();
    for (const auto& ch : channels)
        minLen = std::min(minLen, ch.samples.size());
    if (minLen == 0 || minLen == std::numeric_limits<size_t>::max())
        return;

    const bool haveOriginal = std::all_of(channels.begin(), channels.end(),
                                          [](const Recording::Channel& c) { return !c.originalSamples.empty(); });

    const auto& r1Chan = channels[(size_t)ref1Index];
    const auto& r2Chan = channels[(size_t)ref2Index];
    const auto& r1 = (haveOriginal && !r1Chan.originalSamples.empty()) ? r1Chan.originalSamples : r1Chan.samples;
    const auto& r2 = (haveOriginal && !r2Chan.originalSamples.empty()) ? r2Chan.originalSamples : r2Chan.samples;

    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto& dstChan = channels[(size_t)ch];
        const auto& src = (haveOriginal && !dstChan.originalSamples.empty())
                            ? dstChan.originalSamples
                            : dstChan.samples;
        auto& dst = dstChan.samples;

        for (size_t i = 0; i < minLen; ++i)
        {
            const float ref = 0.5f * (r1[i] + r2[i]);
            dst[i] = src[i] - ref;
        }
    }
}

void SignalProcessor::applyReRefRESTInPlace(std::vector<Recording::Channel>& channels)
{
    if (channels.empty())
        return;

    // Snapshot "originalSamples" au premier re-référencement REST
    for (auto& ch : channels)
    {
        if (ch.originalSamples.empty() && !ch.samples.empty())
            ch.originalSamples = ch.samples;
    }

    const int numChannels = (int)channels.size();
    if (numChannels <= 0)
        return;

    // Longueur minimale commune des signaux de base (originalSamples si dispo, sinon samples)
    size_t minLen = std::numeric_limits<size_t>::max();
    for (const auto& ch : channels)
    {
        const auto& base = !ch.originalSamples.empty() ? ch.originalSamples : ch.samples;
        minLen = std::min(minLen, base.size());
    }
    if (minLen == 0 || minLen == std::numeric_limits<size_t>::max())
        return;

    // Calcul des lead fields L[i] pour les canaux avec position valide (modèle sphérique).
    std::vector<float> leadFields((size_t)numChannels, 0.0f);
    std::vector<bool> hasLeadField((size_t)numChannels, false);

    for (int i = 0; i < numChannels; ++i)
    {
        const auto& ch = channels[(size_t)i];
        if (!ch.hasPosition || ch.excluded)
            continue;

        const float x = ch.positionX;
        const float y = ch.positionY;
        const float r = std::sqrt(x * x + y * y);
        if (r <= 1.0e-6f)
            continue; // Trop proche du vertex, éviter la singularité.

        float cosTheta = y / r;                // Vertex (Cz) supposé vers +Y.
        cosTheta = juce::jlimit(-1.0f, 1.0f, cosTheta);
        const float theta = std::acos(cosTheta);
        (void)theta; // theta n'est pas directement utilisé mais laissé pour clarté de la formule.

        const float denom = 1.0f - cosTheta;
        if (std::abs(denom) <= 1.0e-6f)
            continue; // Éviter division par zéro.

        const float L = cosTheta / denom;
        leadFields[(size_t)i] = L;
        hasLeadField[(size_t)i] = true;
    }

    // Si aucun canal n'a de lead field valide, ne rien modifier.
    bool anyLeadField = false;
    for (bool h : hasLeadField)
    {
        if (h) { anyLeadField = true; break; }
    }
    if (!anyLeadField)
        return;

    // Pour chaque sample t, calculer V_REST[t] et appliquer la correction.
    for (size_t t = 0; t < minLen; ++t)
    {
        double num = 0.0;
        double den = 0.0;

        // Sommes sur les canaux avec position et non exclus.
        for (int j = 0; j < numChannels; ++j)
        {
            if (!hasLeadField[(size_t)j])
                continue;

            const auto& ch = channels[(size_t)j];
            if (!ch.hasPosition || ch.excluded)
                continue;

            const auto& base = !ch.originalSamples.empty() ? ch.originalSamples : ch.samples;
            if (t >= base.size())
                continue;

            const double Lj = (double)leadFields[(size_t)j];
            const double vj = (double)base[t];
            num += Lj * vj;
            den += Lj * Lj;
        }

        if (den == 0.0)
            continue;

        const float ref = (float)(num / den);

        // Appliquer la correction à tous les canaux :
        // - canaux avec position : original[i][t] - L[i] * ref
        // - canaux sans position : copie directe de original[i][t]
        for (int i = 0; i < numChannels; ++i)
        {
            auto& ch = channels[(size_t)i];
            const auto& base = !ch.originalSamples.empty() ? ch.originalSamples : ch.samples;
            auto& dst = ch.samples;
            if (t >= base.size() || t >= dst.size())
                continue;

            if (ch.hasPosition && hasLeadField[(size_t)i])
            {
                const float Li = leadFields[(size_t)i];
                dst[t] = base[t] - Li * ref;
            }
            else
            {
                // Pas de position ou lead field invalide : aucune modification.
                dst[t] = base[t];
            }
        }
    }
}

void SignalProcessor::applyLaplacianInPlace(std::vector<Recording::Channel>& channels)
{
    if (channels.empty())
        return;

    // Snapshot "originalSamples" au premier calcul de Laplacien
    for (auto& ch : channels)
    {
        if (ch.originalSamples.empty() && !ch.samples.empty())
            ch.originalSamples = ch.samples;
    }

    const int numChannels = (int)channels.size();
    if (numChannels <= 0)
        return;

    // Pré‑calcul des voisins (jusqu'à 4 plus proches) pour chaque canal avec position connue.
    struct Neighbour
    {
        int index;
        float dist;
    };

    std::vector<std::vector<int>> neighbours((size_t)numChannels);

    for (int i = 0; i < numChannels; ++i)
    {
        const auto& ci = channels[(size_t)i];
        if (!ci.hasPosition)
            continue;

        std::vector<Neighbour> cand;
        cand.reserve((size_t)numChannels);

        for (int j = 0; j < numChannels; ++j)
        {
            if (j == i)
                continue;

            const auto& cj = channels[(size_t)j];
            if (!cj.hasPosition)
                continue;

            const float dx = ci.positionX - cj.positionX;
            const float dy = ci.positionY - cj.positionY;
            const float d2 = dx * dx + dy * dy;
            if (d2 <= 0.0f)
                continue;

            const float d = std::sqrt(d2);
            cand.push_back({ j, d });
        }

        if (cand.size() < 2)
            continue; // Moins de 2 voisins : pas de Laplacien, copie simple plus tard.

        std::sort(cand.begin(), cand.end(),
                  [](const Neighbour& a, const Neighbour& b) { return a.dist < b.dist; });

        const size_t maxN = std::min<size_t>(4, cand.size());
        neighbours[(size_t)i].reserve(maxN);
        for (size_t k = 0; k < maxN; ++k)
            neighbours[(size_t)i].push_back(cand[k].index);
    }

    // Longueur minimale commune sur la base (originalSamples si dispo, sinon samples)
    size_t minLen = std::numeric_limits<size_t>::max();
    for (const auto& ch : channels)
    {
        const auto& base = !ch.originalSamples.empty() ? ch.originalSamples : ch.samples;
        minLen = std::min(minLen, base.size());
    }
    if (minLen == 0 || minLen == std::numeric_limits<size_t>::max())
        return;

    // Application du Laplacien canal par canal.
    for (int i = 0; i < numChannels; ++i)
    {
        auto& ci = channels[(size_t)i];
        const auto& base = !ci.originalSamples.empty() ? ci.originalSamples : ci.samples;
        auto& dst = ci.samples;

        if (base.size() < minLen || dst.size() < minLen)
            continue;

        const auto& neigh = neighbours[(size_t)i];
        if (!ci.hasPosition || neigh.size() < 2)
        {
            // Moins de 2 voisins avec position : copie directe sans Laplacien.
            for (size_t t = 0; t < minLen; ++t)
                dst[t] = base[t];
            continue;
        }

        // Calcul des poids 1/distance pour les voisins retenus.
        std::vector<float> weights(neigh.size(), 0.0f);
        float sumW = 0.0f;
        for (size_t k = 0; k < neigh.size(); ++k)
        {
            const int j = neigh[k];
            const auto& cj = channels[(size_t)j];
            const float dx = ci.positionX - cj.positionX;
            const float dy = ci.positionY - cj.positionY;
            const float d = std::sqrt(dx * dx + dy * dy);
            if (d <= 1.0e-6f)
                continue;
            const float w = 1.0f / d;
            weights[k] = w;
            sumW += w;
        }

        if (sumW <= 0.0f)
        {
            for (size_t t = 0; t < minLen; ++t)
                dst[t] = base[t];
            continue;
        }

        // Pour chaque sample t : original[i][t] - sum(w[j]*original[j][t]) / sum(w[j])
        for (size_t t = 0; t < minLen; ++t)
        {
            double num = 0.0;
            for (size_t k = 0; k < neigh.size(); ++k)
            {
                const int j = neigh[k];
                const auto& cj = channels[(size_t)j];
                const auto& baseJ = !cj.originalSamples.empty() ? cj.originalSamples : cj.samples;
                if (t >= baseJ.size())
                    continue;
                num += (double)weights[k] * (double)baseJ[t];
            }

            const float neighMean = (float)(num / (double)sumW);
            dst[t] = base[t] - neighMean;
        }
    }
}

std::vector<float> SignalProcessor::calculateFFT(const std::vector<float>& samples, double sampleRate, int fftSize)
{
    if (samples.empty()) return {};

    int n = 1;
    while (n < fftSize && n < (int)samples.size()) n <<= 1;
    
    std::vector<std::complex<float>> data(n);
    for (int i = 0; i < n; ++i) {
        float window = 0.54f - 0.46f * std::cos(2.0f * juce::MathConstants<float>::pi * i / (n - 1));
        data[i] = std::complex<float>(samples[i] * window, 0.0f);
    }

    performFFT(data);

    int numFreqs = n / 2;
    std::vector<float> spectrum(numFreqs);
    for (int i = 0; i < numFreqs; ++i) {
        float mag = std::abs(data[i]);
        spectrum[i] = 10.0f * std::log10(mag * mag + 1e-10f);
    }

    return spectrum;
}

std::vector< std::complex<float> > SignalProcessor::calculateFFTComplex(const std::vector<float>& samples, int fftSize)
{
    if (samples.empty()) return {};

    int n = 1;
    while (n < fftSize && n < (int)samples.size()) n <<= 1;

    std::vector< std::complex<float> > data(n);
    for (int i = 0; i < n; ++i) {
        float window = 0.54f - 0.46f * std::cos(2.0f * juce::MathConstants<float>::pi * i / (n - 1));
        data[i] = std::complex<float>(samples[i] * window, 0.0f);
    }

    performFFT(data);

    int numFreqs = n / 2;
    std::vector< std::complex<float> > spectrum(numFreqs);
    for (int i = 0; i < numFreqs; ++i)
        spectrum[i] = data[i];

    return spectrum;
}

void SignalProcessor::performFFT(std::vector<std::complex<float>>& data)
{
    int n = (int)data.size();
    if (n <= 1) return;

    for (int i = 1, j = 0; i < n; i++) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap(data[i], data[j]);
    }

    for (int len = 2; len <= n; len <<= 1) {
        float ang = 2.0f * juce::MathConstants<float>::pi / len;
        std::complex<float> wlen(std::cos(ang), -std::sin(ang));
        for (int i = 0; i < n; i += len) {
            std::complex<float> w(1);
            for (int j = 0; j < len / 2; j++) {
                std::complex<float> u = data[i + j];
                std::complex<float> v = data[i + j + len / 2] * w;
                data[i + j] = u + v;
                data[i + j + len / 2] = u - v;
                w *= wlen;
            }
        }
    }
}
