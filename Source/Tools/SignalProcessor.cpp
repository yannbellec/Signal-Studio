#include "SignalProcessor.h"
#include "CspEngine.h"
#include "Builder/BuilderIcaApply.h"
#include "Builder/BuilderIcaParams.h"
#include <complex>
#include <cmath>
#include <algorithm>
#include <limits>

namespace
{
/** Coefficients notch selon topologie (biquad JUCE ; Q effectif ajusté pour BES/CHE/ELL). */
juce::IIRCoefficients makeNotchCoefficientsForTopology (double sampleRate,
                                                         double freqHz,
                                                         double q,
                                                         const juce::String& filterDesign)
{
    juce::String d = filterDesign.toUpperCase().trim();
    double effectiveQ = q;
    if (d == "BES" || d == "BESSEL")
        effectiveQ = q * 0.62;
    else if (d == "CHE" || d == "CHEBYSHEV")
        effectiveQ = q * 1.35;
    else if (d == "ELL" || d == "ELP" || d == "ELLIPTIC" || d == "ELLIPTIQUE")
        effectiveQ = q * 1.55;
    effectiveQ = juce::jmax (0.5, effectiveQ);
    return juce::IIRCoefficients::makeNotchFilter (sampleRate, freqHz, effectiveQ);
}

bool filterUsesFirArchitecture (const Recording::ToolInstance& tool)
{
    const auto d = tool.filterDesign.toUpperCase().trim();
    return d == "FIR" || d == "FIR-WIN";
}

void applyWindowedSincFirLowPass (std::vector<float>& samples,
                                   double sampleRate,
                                   double fcHz,
                                   float transitionBwHz,
                                   int order)
{
    if (samples.empty() || sampleRate <= 0.0 || fcHz <= 0.0)
        return;

    const double bw = juce::jmax (0.5, (double) transitionBwHz);
    int numTaps = (int) std::ceil (3.3 * sampleRate / bw);
    numTaps = juce::jlimit (31, (int) juce::jmin (8191.0, sampleRate * 30.0), numTaps);
    numTaps *= juce::jlimit (1, 2, (order + 1) / 2);
    if (numTaps % 2 == 0)
        ++numTaps;

    const int M = (numTaps - 1) / 2;
    const double fNorm = fcHz / sampleRate;

    std::vector<float> coeffs ((size_t) numTaps);
    for (int n = 0; n < numTaps; ++n)
    {
        const int k = n - M;
        double ideal = 0.0;
        if (k == 0)
            ideal = 2.0 * fNorm;
        else
            ideal = std::sin (juce::MathConstants<double>::twoPi * fNorm * (double) k)
                    / (juce::MathConstants<double>::pi * (double) k);

        const double win = 0.54 - 0.46 * std::cos (juce::MathConstants<double>::twoPi * (double) n / (double) (numTaps - 1));
        coeffs[(size_t) n] = (float) (ideal * win);
    }

    double sum = 0.0;
    for (float c : coeffs)
        sum += (double) c;
    if (sum > 1.0e-12)
        for (float& c : coeffs)
            c = (float) ((double) c / sum);

    const size_t N = samples.size();
    std::vector<float> filtered (N, 0.0f);
    for (size_t n = 0; n < N; ++n)
    {
        double acc = 0.0;
        for (int t = 0; t < numTaps; ++t)
        {
            if (n >= (size_t) t)
                acc += (double) samples[n - (size_t) t] * (double) coeffs[(size_t) t];
        }
        filtered[n] = (float) acc;
    }
    samples.swap (filtered);
}

void applyWindowedSincFirHighPass (std::vector<float>& samples,
                                   double sampleRate,
                                   double fcHz,
                                   float transitionBwHz,
                                   int order)
{
    if (samples.empty() || sampleRate <= 0.0 || fcHz <= 0.0)
        return;

    const double bw = juce::jmax (0.02, (double) transitionBwHz);
    int numTaps = (int) std::ceil (3.3 * sampleRate / bw);
    numTaps = juce::jlimit (31, (int) juce::jmin (8191.0, sampleRate * 30.0), numTaps);
    numTaps *= juce::jlimit (1, 2, (order + 1) / 2);
    if (numTaps % 2 == 0)
        ++numTaps;

    const int M = (numTaps - 1) / 2;
    const double fNorm = fcHz / sampleRate;

    std::vector<float> coeffs ((size_t) numTaps);
    for (int n = 0; n < numTaps; ++n)
    {
        const int k = n - M;
        double ideal = 0.0;
        if (k == 0)
            ideal = 1.0 - 2.0 * fNorm;
        else
            ideal = -std::sin (juce::MathConstants<double>::twoPi * fNorm * (double) k)
                    / (juce::MathConstants<double>::pi * (double) k);

        const double win = 0.54 - 0.46 * std::cos (juce::MathConstants<double>::twoPi * (double) n / (double) (numTaps - 1));
        coeffs[(size_t) n] = (float) (ideal * win);
    }

    double sumAbs = 0.0;
    for (float c : coeffs)
        sumAbs += std::abs ((double) c);
    if (sumAbs > 1.0e-12)
        for (float& c : coeffs)
            c = (float) ((double) c / sumAbs);

    const size_t N = samples.size();
    std::vector<float> filtered (N, 0.0f);
    for (size_t n = 0; n < N; ++n)
    {
        double acc = 0.0;
        for (int t = 0; t < numTaps; ++t)
        {
            if (n >= (size_t) t)
                acc += (double) samples[n - (size_t) t] * (double) coeffs[(size_t) t];
        }
        filtered[n] = (float) acc;
    }
    samples.swap (filtered);
}

void applyBandPassRangeInPlace (std::vector<float>& samples,
                                 double sampleRate,
                                 const Recording::ToolInstance& tool,
                                 double freqLow,
                                 double freqHigh)
{
    if (samples.empty() || sampleRate <= 0.0 || freqHigh <= freqLow)
        return;

    const int stages = juce::jlimit (1, 8, tool.order > 0 ? tool.order : 2);
    const float span = (float) (freqHigh - freqLow);
    const float hpTransitionBw = juce::jlimit (0.1f, (float) juce::jmax (0.2, freqLow * 0.95),
                                               juce::jmin (span * 0.25f, 2.0f));
    const float lpTransitionBw = juce::jlimit (0.5f, (float) juce::jmax (1.0, freqHigh * 0.95),
                                               juce::jmin (span * 0.25f, 12.0f));
    const bool zeroPhase = tool.zeroPhase;

    if (filterUsesFirArchitecture (tool))
    {
        auto runFirBandPass = [&]
        {
            applyWindowedSincFirHighPass (samples, sampleRate, freqLow, hpTransitionBw, stages);
            applyWindowedSincFirLowPass (samples, sampleRate, freqHigh, lpTransitionBw, stages);
        };
        if (! zeroPhase)
        {
            runFirBandPass();
        }
        else
        {
            runFirBandPass();
            std::reverse (samples.begin(), samples.end());
            runFirBandPass();
            std::reverse (samples.begin(), samples.end());
        }
    }
    else
    {
        juce::IIRCoefficients hpCoeffs = juce::IIRCoefficients::makeHighPass (sampleRate, freqLow);
        juce::IIRCoefficients lpCoeffs = juce::IIRCoefficients::makeLowPass (sampleRate, freqHigh);
        auto runBandPassChain = [&] (std::vector<float>& buf)
        {
            for (int stage = 0; stage < stages; ++stage)
            {
                juce::IIRFilter hp;
                hp.setCoefficients (hpCoeffs);
                hp.reset();
                for (auto& sample : buf)
                    sample = hp.processSingleSampleRaw (sample);
            }
            for (int stage = 0; stage < stages; ++stage)
            {
                juce::IIRFilter lp;
                lp.setCoefficients (lpCoeffs);
                lp.reset();
                for (auto& sample : buf)
                    sample = lp.processSingleSampleRaw (sample);
            }
        };
        if (! zeroPhase)
        {
            runBandPassChain (samples);
        }
        else
        {
            runBandPassChain (samples);
            std::reverse (samples.begin(), samples.end());
            runBandPassChain (samples);
            std::reverse (samples.begin(), samples.end());
        }
    }
}

struct EegBandRangeHz
{
    double fLow;
    double fHigh;
};

constexpr EegBandRangeHz kPolyEegBandRanges[] = {
    { 0.5, 4.0 },
    { 4.0, 8.0 },
    { 8.0, 13.0 },
    { 13.0, 30.0 },
    { 30.0, 100.0 },
};
} // namespace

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

void SignalProcessor::processChannelsInPlace (std::vector<Recording::Channel>& channels,
                                              double sampleRate,
                                              const std::vector<Recording::ToolInstance>& tools,
                                              const MultichannelContext* context)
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
        if (toolName == "CAR" || toolName == "COMMON AVERAGE REFERENCE" || toolName == "COMMON AVERAGE"
            || toolName == "AVERAGE REFERENCE")
        {
            if (tool.order == 0)
                continue;

            const bool includeExcluded = (tool.harmonics & 1) != 0;
            const int minCh = juce::jmax (1, (int) std::lround (tool.freqLow > 0.0f ? tool.freqLow : 1.0f));
            applyCommonAverageReferenceInPlace (channels, includeExcluded, minCh);
            continue;
        }

        if (toolName == "CSD" || toolName == "SPLINE LAPLACIAN" || toolName == "SURFACE LAPLACIAN"
            || toolName == "LAPLACIAN CSD" || toolName == "CURRENT SOURCE DENSITY"
            || (toolName.contains ("LAPLANDIAN") && toolName.contains ("CSD")))
        {
            if (tool.order == 0)
                continue;

            const float lambda = tool.q > 0.0f ? tool.q : 1.0e-5f;
            const int m = (int) std::lround (tool.freqHigh > 0.0f ? tool.freqHigh : 4.0f);
            const float headR = tool.freqLow > 0.0f ? tool.freqLow : 10.0f;
            applySphericalSplineCsdInPlace (channels, lambda, m, headR, tool.harmonics);
            continue;
        }

        if (toolName == "CSP" || toolName == "COMMON SPATIAL PATTERN"
            || toolName.contains ("COMMON SPATIAL"))
        {
            if (tool.order == 0)
                continue;
            applyCspInPlace (channels, sampleRate, tool, context);
            continue;
        }

        if (toolName == "ICA" || toolName.contains ("INDEPENDENT COMPONENT")
            || toolName.contains ("COMPOSANTES"))
        {
            if (tool.order == 0)
                continue;
            applyIcaInPlace (channels, sampleRate, tool);
            continue;
        }

        if (toolName == "MONITOR" || toolName == "VIEWER" || toolName == "VIEWER PLOT" || toolName == "PLOT HOST"
            || toolName == "TOPO MONITOR" || toolName == "TOPO_MONITOR"
            || toolName == "SPECTROGRAM MONITOR" || toolName == "SPECTROGRAM_MONITOR" || toolName == "ERSP MONITOR"
            || toolName == "SCATTER MONITOR" || toolName == "SCATTER_MONITOR" || toolName == "POINT CLOUD MONITOR"
            || toolName == "PSD MONITOR" || toolName == "PSD_MONITOR"
            || toolName.contains ("POWER SPECTRAL")
            || toolName == "ERP MONITOR" || toolName == "ERP_MONITOR"
            || toolName.contains ("EVOKED") || toolName.contains ("POTENTIEL")
            || toolName == "TRIAL MAP" || toolName == "TRIAL_MAP" || toolName == "ERP IMAGE"
            || toolName.contains ("CARTE DES ESSAIS") || toolName.contains ("HEATMAP"))
            continue;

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

    // Multi-channel spatial tools (handled in processChannelsInPlace).
    if (toolName == "CAR" || toolName == "COMMON AVERAGE REFERENCE" || toolName == "COMMON AVERAGE"
        || toolName == "AVERAGE REFERENCE")
        return;

    if (toolName == "CSD" || toolName == "SPLINE LAPLACIAN" || toolName == "SURFACE LAPLACIAN"
        || toolName == "LAPLACIAN CSD" || toolName == "CURRENT SOURCE DENSITY")
        return;

    if (toolName == "CSP" || toolName == "COMMON SPATIAL PATTERN")
        return;

    if (toolName == "MONITOR" || toolName == "VIEWER" || toolName == "VIEWER PLOT" || toolName == "PLOT HOST"
        || toolName == "TOPO MONITOR" || toolName == "TOPO_MONITOR"
        || toolName == "SPECTROGRAM MONITOR" || toolName == "SPECTROGRAM_MONITOR" || toolName == "ERSP MONITOR"
        || toolName == "SCATTER MONITOR" || toolName == "SCATTER_MONITOR" || toolName == "POINT CLOUD MONITOR")
        return;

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
                const int rolloffStages = juce::jlimit (1, 8, tool.order > 0 ? tool.order : 1);
                const bool zeroPhase = tool.zeroPhase;

                auto runNotchChain = [&] (std::vector<float>& buf)
                {
                    for (int h = 1; h <= numHarmonics; ++h)
                    {
                        const double notchFreq = freqHz * (double) h;
                        for (int stage = 0; stage < rolloffStages; ++stage)
                        {
                            juce::IIRFilter filter;
                            filter.setCoefficients (
                                makeNotchCoefficientsForTopology (sampleRate, notchFreq, q, tool.filterDesign));
                            filter.reset();
                            for (auto& sample : buf)
                                sample = filter.processSingleSampleRaw (sample);
                        }
                    }
                };

                if (! zeroPhase)
                {
                    runNotchChain (samples);
                }
                else
                {
                    runNotchChain (samples);
                    std::reverse (samples.begin(), samples.end());
                    runNotchChain (samples);
                    std::reverse (samples.begin(), samples.end());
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

        if (toolName == "HIGH PASS")
        {
            const double fc = (tool.value > 0.0) ? tool.value : 0.5;
            const int stages = juce::jlimit (1, 8, tool.order > 0 ? tool.order : 2);
            float transitionBw = tool.freqHigh > 0.0f ? tool.freqHigh : (float) juce::jmax (0.05, fc * 0.25);
            const float maxBw = (float) juce::jmax (0.02, fc * 0.95);
            transitionBw = juce::jlimit (0.02f, maxBw, transitionBw);

            const bool zeroPhase = tool.zeroPhase;

            if (filterUsesFirArchitecture (tool))
            {
                auto runFirHighPass = [&]
                {
                    applyWindowedSincFirHighPass (samples, sampleRate, fc, transitionBw, stages);
                };
                if (! zeroPhase)
                {
                    runFirHighPass();
                }
                else
                {
                    runFirHighPass();
                    std::reverse (samples.begin(), samples.end());
                    runFirHighPass();
                    std::reverse (samples.begin(), samples.end());
                }
            }
            else
            {
                const double q = juce::jmax (0.5, fc / (double) transitionBw);
                auto runHighPassChain = [&] (std::vector<float>& buf)
                {
                    for (int stage = 0; stage < stages; ++stage)
                    {
                        juce::IIRFilter filter;
                        filter.setCoefficients (juce::IIRCoefficients::makeHighPass (sampleRate, fc, q));
                        filter.reset();
                        for (auto& sample : buf)
                            sample = filter.processSingleSampleRaw (sample);
                    }
                };
                if (! zeroPhase)
                {
                    runHighPassChain (samples);
                }
                else
                {
                    runHighPassChain (samples);
                    std::reverse (samples.begin(), samples.end());
                    runHighPassChain (samples);
                    std::reverse (samples.begin(), samples.end());
                }
            }
            return;
        }

        if (toolName == "LOW PASS")
        {
            const double fc = (tool.value > 0.0) ? tool.value : 40.0;
            const int stages = juce::jlimit (1, 8, tool.order > 0 ? tool.order : 2);
            float transitionBw = tool.freqHigh > 0.0f ? tool.freqHigh : (float) juce::jmax (1.0, fc * 0.15);
            const float maxBw = (float) juce::jmax (0.5, fc * 0.95);
            transitionBw = juce::jlimit (0.5f, maxBw, transitionBw);

            const bool zeroPhase = tool.zeroPhase;

            if (filterUsesFirArchitecture (tool))
            {
                auto runFirLowPass = [&]
                {
                    applyWindowedSincFirLowPass (samples, sampleRate, fc, transitionBw, stages);
                };
                if (! zeroPhase)
                {
                    runFirLowPass();
                }
                else
                {
                    runFirLowPass();
                    std::reverse (samples.begin(), samples.end());
                    runFirLowPass();
                    std::reverse (samples.begin(), samples.end());
                }
            }
            else
            {
                const double q = juce::jmax (0.5, fc / (double) transitionBw);
                auto runLowPassChain = [&] (std::vector<float>& buf)
                {
                    for (int stage = 0; stage < stages; ++stage)
                    {
                        juce::IIRFilter filter;
                        filter.setCoefficients (juce::IIRCoefficients::makeLowPass (sampleRate, fc, q));
                        filter.reset();
                        for (auto& sample : buf)
                            sample = filter.processSingleSampleRaw (sample);
                    }
                };
                if (! zeroPhase)
                {
                    runLowPassChain (samples);
                }
                else
                {
                    runLowPassChain (samples);
                    std::reverse (samples.begin(), samples.end());
                    runLowPassChain (samples);
                    std::reverse (samples.begin(), samples.end());
                }
            }
            return;
        }

        if (toolName == "BAND PASS")
        {
            double freqLow = tool.freqLow > 0.0f ? (double) tool.freqLow : 0.5;
            double freqHigh = tool.freqHigh > tool.freqLow ? (double) tool.freqHigh : freqLow + 3.5;
            if (freqHigh <= freqLow)
                freqHigh = freqLow + 0.5;
            applyBandPassRangeInPlace (samples, sampleRate, tool, freqLow, freqHigh);
            return;
        }

        if (toolName == "POLY BAND PASS")
        {
            int mask = tool.harmonics & 0x1f;
            if (mask == 0)
                mask = (1 << 2);

            float bandLow[5];
            float bandHigh[5];
            for (int b = 0; b < 5; ++b)
            {
                bandLow[b] = (float) kPolyEegBandRanges[b].fLow;
                bandHigh[b] = (float) kPolyEegBandRanges[b].fHigh;
            }
            if (tool.polyBandFreqCsv.trim().isNotEmpty())
            {
                juce::StringArray tokens;
                tokens.addTokens (tool.polyBandFreqCsv, ",", "");
                if (tokens.size() >= 10)
                {
                    for (int b = 0; b < 5; ++b)
                    {
                        bandLow[b] = tokens[b * 2].trim().getFloatValue();
                        bandHigh[b] = tokens[b * 2 + 1].trim().getFloatValue();
                    }
                }
            }

            const bool combineSum = tool.value >= 0.5;
            const size_t n = samples.size();
            std::vector<float> sum (n, 0.0f);
            int activeCount = 0;

            for (int band = 0; band < 5; ++band)
            {
                if ((mask & (1 << band)) == 0)
                    continue;

                double freqLow = bandLow[band];
                double freqHigh = bandHigh[band];
                if (freqHigh <= freqLow)
                    freqHigh = freqLow + 0.5;
                freqHigh = juce::jmin (sampleRate * 0.49, freqHigh);
                if (freqHigh <= freqLow + 0.5)
                    freqHigh = freqLow + 0.5;

                std::vector<float> bandBuf = samples;
                applyBandPassRangeInPlace (bandBuf, sampleRate, tool, freqLow, freqHigh);
                for (size_t i = 0; i < n; ++i)
                    sum[i] += bandBuf[i];
                ++activeCount;
            }

            if (activeCount > 0)
            {
                if (combineSum)
                {
                    for (size_t i = 0; i < n; ++i)
                        samples[i] = sum[i];
                }
                else
                {
                    const float scale = 1.0f / (float) activeCount;
                    for (size_t i = 0; i < n; ++i)
                        samples[i] = sum[i] * scale;
                }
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

void SignalProcessor::applyCommonAverageReferenceInPlace (std::vector<Recording::Channel>& channels,
                                                           bool includeExcludedChannelsInMean,
                                                           int minChannelsForMean)
{
    if (channels.empty())
        return;

    minChannelsForMean = juce::jmax (1, minChannelsForMean);

    for (auto& ch : channels)
    {
        if (ch.originalSamples.empty() && ! ch.samples.empty())
            ch.originalSamples = ch.samples;
    }

    size_t minLen = std::numeric_limits<size_t>::max();
    for (const auto& ch : channels)
        minLen = std::min (minLen, ch.samples.size());
    if (minLen == 0 || minLen == std::numeric_limits<size_t>::max())
        return;

    const int numChannels = (int) channels.size();
    const bool haveOriginal = std::all_of (channels.begin(), channels.end(),
                                           [] (const Recording::Channel& c)
                                           {
                                               return ! c.originalSamples.empty();
                                           });

    for (size_t i = 0; i < minLen; ++i)
    {
        double sum = 0.0;
        int count = 0;
        for (int ch = 0; ch < numChannels; ++ch)
        {
            const auto& c = channels[(size_t) ch];
            if (! includeExcludedChannelsInMean && c.excluded)
                continue;

            const auto& src = (haveOriginal && ! c.originalSamples.empty()) ? c.originalSamples : c.samples;
            if (i < src.size())
            {
                sum += (double) src[i];
                ++count;
            }
        }

        if (count < minChannelsForMean)
            continue;

        const float mean = (float) (sum / (double) count);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto& dstChan = channels[(size_t) ch];
            const auto& src = (haveOriginal && ! dstChan.originalSamples.empty())
                                ? dstChan.originalSamples
                                : dstChan.samples;
            auto& dst = dstChan.samples;

            if (i < src.size() && i < dst.size())
                dst[i] = src[i] - mean;
        }
    }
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

    if (useSingleRef)
    {
        const bool haveOriginal = std::all_of(channels.begin(), channels.end(),
                                              [](const Recording::Channel& c) { return !c.originalSamples.empty(); });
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

    applyCommonAverageReferenceInPlace (channels, false, 1);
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

namespace
{
constexpr double kPi = 3.14159265358979323846;

double legendreP (int n, double x)
{
    if (n == 0)
        return 1.0;
    if (n == 1)
        return x;

    double p0 = 1.0;
    double p1 = x;
    for (int k = 2; k <= n; ++k)
    {
        const double pk = (((2.0 * k - 1.0) * x * p1) - (double) (k - 1) * p0) / (double) k;
        p0 = p1;
        p1 = pk;
    }
    return p1;
}

void sphericalSplineGh (double cosAngle, int splineOrderM, int legendreTerms, double& gOut, double& hOut)
{
    cosAngle = juce::jlimit (-1.0, 1.0, cosAngle);
    const int m = juce::jmax (1, splineOrderM);

    double g = 0.0;
    double h = 0.0;
    for (int k = 1; k <= legendreTerms; ++k)
    {
        const double pk = legendreP (k, cosAngle);
        const double denomPowG = std::pow ((double) k * (double) (k + 1), (double) m);
        const double denomPowH = std::pow ((double) k * (double) (k + 1), (double) (m - 1));
        g += (2.0 * k + 1.0) / denomPowG * pk;
        h += -(2.0 * k + 1.0) / denomPowH * pk;
    }
    gOut = g / (4.0 * kPi);
    hOut = h / (4.0 * kPi);
}

int legendreTermsForElectrodeCount (int nElectrodes, int overrideTerms)
{
    if (overrideTerms > 0)
        return juce::jlimit (4, 64, overrideTerms);

    if (nElectrodes <= 32)
        return 9;
    if (nElectrodes <= 64)
        return 14;
    if (nElectrodes <= 128)
        return 20;
    return 32;
}

bool channelUnitSpherePosition (const Recording::Channel& ch, double& ux, double& uy, double& uz)
{
    double x = 0.0, y = 0.0, z = 0.0;
    if (ch.hasPosition3d
        && std::isfinite (ch.position3dX) && std::isfinite (ch.position3dY) && std::isfinite (ch.position3dZ))
    {
        x = (double) ch.position3dX;
        y = (double) ch.position3dY;
        z = (double) ch.position3dZ;
    }
    else if (ch.hasPosition && std::isfinite (ch.positionX) && std::isfinite (ch.positionY))
    {
        x = (double) ch.positionX;
        y = (double) ch.positionY;
        const double r2 = x * x + y * y;
        z = r2 <= 1.0 ? std::sqrt (juce::jmax (0.0, 1.0 - r2)) : 0.0;
    }
    else
    {
        return false;
    }

    const double len = std::sqrt (x * x + y * y + z * z);
    if (len <= 1.0e-12)
        return false;

    ux = x / len;
    uy = y / len;
    uz = z / len;
    return true;
}

bool solveLinearSystem (std::vector<std::vector<double>>& a, std::vector<double>& b)
{
    const int n = (int) b.size();
    if (n <= 0 || (int) a.size() != n)
        return false;

    for (int col = 0; col < n; ++col)
    {
        int pivot = col;
        double maxVal = std::abs (a[(size_t) col][(size_t) col]);
        for (int row = col + 1; row < n; ++row)
        {
            const double v = std::abs (a[(size_t) row][(size_t) col]);
            if (v > maxVal)
            {
                maxVal = v;
                pivot = row;
            }
        }
        if (maxVal < 1.0e-18)
            return false;

        if (pivot != col)
        {
            std::swap (a[(size_t) pivot], a[(size_t) col]);
            std::swap (b[(size_t) pivot], b[(size_t) col]);
        }

        const double diag = a[(size_t) col][(size_t) col];
        for (int row = col + 1; row < n; ++row)
        {
            const double factor = a[(size_t) row][(size_t) col] / diag;
            a[(size_t) row][(size_t) col] = 0.0;
            for (int k = col + 1; k < n; ++k)
                a[(size_t) row][(size_t) k] -= factor * a[(size_t) col][(size_t) k];
            b[(size_t) row] -= factor * b[(size_t) col];
        }
    }

    for (int row = n - 1; row >= 0; --row)
    {
        double sum = b[(size_t) row];
        for (int col = row + 1; col < n; ++col)
            sum -= a[(size_t) row][(size_t) col] * b[(size_t) col];
        const double diag = a[(size_t) row][(size_t) row];
        if (std::abs (diag) < 1.0e-18)
            return false;
        b[(size_t) row] = sum / diag;
    }
    return true;
}
} // namespace

void SignalProcessor::applySphericalSplineCsdInPlace (std::vector<Recording::Channel>& channels,
                                                      float regularizationLambda,
                                                      int splineOrderM,
                                                      float headRadiusCm,
                                                      int legendreTermsOverride)
{
    if (channels.empty())
        return;

    for (auto& ch : channels)
    {
        if (ch.originalSamples.empty() && ! ch.samples.empty())
            ch.originalSamples = ch.samples;
    }

    std::vector<int> valid;
    valid.reserve (channels.size());
    std::vector<double> unitX, unitY, unitZ;
    unitX.reserve (channels.size());
    unitY.reserve (channels.size());
    unitZ.reserve (channels.size());

    for (int i = 0; i < (int) channels.size(); ++i)
    {
        const auto& ch = channels[(size_t) i];
        if (ch.excluded)
            continue;

        double ux = 0.0, uy = 0.0, uz = 0.0;
        if (! channelUnitSpherePosition (ch, ux, uy, uz))
            continue;

        valid.push_back (i);
        unitX.push_back (ux);
        unitY.push_back (uy);
        unitZ.push_back (uz);
    }

    const int n = (int) valid.size();
    if (n < 3)
    {
        juce::Logger::writeToLog ("CSD: need at least 3 electrodes with positions; skipped.");
        return;
    }

    const int m = juce::jlimit (3, 6, splineOrderM > 0 ? splineOrderM : 4);
    const float lambda = juce::jlimit (1.0e-8f, 1.0e-2f,
                                       regularizationLambda > 0.0f ? regularizationLambda : 1.0e-5f);
    const float headRcm = juce::jlimit (3.0f, 30.0f, headRadiusCm > 0.0f ? headRadiusCm : 10.0f);
    const int legendreTerms = legendreTermsForElectrodeCount (n, legendreTermsOverride);

    std::vector<std::vector<double>> g (n, std::vector<double> ((size_t) n, 0.0));
    std::vector<std::vector<double>> h (n, std::vector<double> ((size_t) n, 0.0));

    for (int i = 0; i < n; ++i)
    {
        for (int j = i; j < n; ++j)
        {
            const double dx = unitX[(size_t) i] - unitX[(size_t) j];
            const double dy = unitY[(size_t) i] - unitY[(size_t) j];
            const double dz = unitZ[(size_t) i] - unitZ[(size_t) j];
            const double cosA = juce::jlimit (-1.0, 1.0, 1.0 - (dx * dx + dy * dy + dz * dz) * 0.5);

            double gv = 0.0, hv = 0.0;
            sphericalSplineGh (cosA, m, legendreTerms, gv, hv);
            g[(size_t) i][(size_t) j] = gv;
            g[(size_t) j][(size_t) i] = gv;
            h[(size_t) i][(size_t) j] = hv;
            h[(size_t) j][(size_t) i] = hv;
        }
        g[(size_t) i][(size_t) i] += (double) lambda;
    }

    const int sysN = n + 1;
    std::vector<std::vector<double>> lapT ((size_t) n, std::vector<double> ((size_t) n, 0.0));

    for (int col = 0; col < n; ++col)
    {
        std::vector<std::vector<double>> hMat ((size_t) sysN, std::vector<double> ((size_t) sysN, 0.0));
        hMat[0][0] = 0.0;
        for (int i = 0; i < n; ++i)
        {
            hMat[0][(size_t) (i + 1)] = 1.0;
            hMat[(size_t) (i + 1)][0] = 1.0;
            for (int j = 0; j < n; ++j)
                hMat[(size_t) (i + 1)][(size_t) (j + 1)] = g[(size_t) i][(size_t) j];
        }

        std::vector<double> rhs ((size_t) sysN, 0.0);
        rhs[(size_t) (col + 1)] = 1.0;

        if (! solveLinearSystem (hMat, rhs))
        {
            juce::Logger::writeToLog ("CSD: spline system singular; skipped.");
            return;
        }

        for (int i = 0; i < n; ++i)
        {
            double sum = 0.0;
            for (int j = 0; j < n; ++j)
                sum += h[(size_t) i][(size_t) j] * rhs[(size_t) (j + 1)];
            lapT[(size_t) i][(size_t) col] = sum;
        }
    }

    const double headM = (double) headRcm * 0.01;
    const double lapScale = 1.0 / (headM * headM);

    size_t minLen = std::numeric_limits<size_t>::max();
    for (const auto& ch : channels)
    {
        const auto& base = ! ch.originalSamples.empty() ? ch.originalSamples : ch.samples;
        minLen = std::min (minLen, base.size());
    }
    if (minLen == 0 || minLen == std::numeric_limits<size_t>::max())
        return;

    std::vector<double> z ((size_t) n, 0.0);
    std::vector<double> l ((size_t) n, 0.0);

    for (size_t t = 0; t < minLen; ++t)
    {
        for (int i = 0; i < n; ++i)
        {
            const auto& ch = channels[(size_t) valid[(size_t) i]];
            const auto& base = ! ch.originalSamples.empty() ? ch.originalSamples : ch.samples;
            z[(size_t) i] = t < base.size() ? (double) base[t] : 0.0;
        }

        for (int i = 0; i < n; ++i)
        {
            double sum = 0.0;
            for (int j = 0; j < n; ++j)
                sum += lapT[(size_t) i][(size_t) j] * z[(size_t) j];
            l[(size_t) i] = sum * lapScale;
        }

        for (int i = 0; i < n; ++i)
        {
            auto& ch = channels[(size_t) valid[(size_t) i]];
            if (t < ch.samples.size())
                ch.samples[t] = (float) l[(size_t) i];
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

void SignalProcessor::applyCspInPlace (std::vector<Recording::Channel>& channels,
                                       double sampleRate,
                                       const Recording::ToolInstance& tool,
                                       const MultichannelContext* context)
{
    const CspEngine::Params params = CspEngine::paramsFromToolInstance (tool);

    std::vector<Recording::Marker> emptyMarkers;
    const auto& markers = (context != nullptr && context->markers != nullptr)
                              ? *context->markers
                              : emptyMarkers;
    double durationSec = context != nullptr ? context->totalDurationSec : 0.0;
    if (durationSec <= 0.0 && ! channels.empty() && sampleRate > 0.0)
    {
        size_t minLen = channels[0].samples.size();
        for (const auto& ch : channels)
            minLen = juce::jmin (minLen, ch.samples.size());
        durationSec = (double) minLen / sampleRate;
    }

    const auto result = CspEngine::applyCspInPlace (channels, sampleRate, params, markers, durationSec);
    if (! result.ok)
        juce::Logger::writeToLog ("CSP: " + result.message);
}

void SignalProcessor::applyIcaInPlace (std::vector<Recording::Channel>& channels,
                                        double sampleRate,
                                        const Recording::ToolInstance& tool)
{
    BuilderIcaParams params = BuilderIcaParams::fromToolFilterType (tool.filterType);
    params.active = tool.order != 0;
    if (! params.active)
        return;

    juce::String err;
    juce::String warn;
    if (! BuilderIcaApply::applyToChannels (channels, sampleRate, params, err, &warn))
        juce::Logger::writeToLog ("ICA: " + err);
    else if (warn.isNotEmpty())
        juce::Logger::writeToLog ("ICA: " + warn);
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
