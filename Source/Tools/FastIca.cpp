#include "FastIca.h"
#include <cmath>
#include <algorithm>
#include <random>
#include <vector>

namespace
{
    /** Au-delà, covariance + FastICA deviennent prohibitifs (O(C²·T) et pire) ; on sous-échantillonne le temps de façon régulière. */
    constexpr int kMaxTimeSamplesEmbeddedFastIca = 100000;

    /**
     * Centrage, covariance, PCA (puissances + déflation), blanchiment Z = Λ^(-1/2) Eᵀ X.
     * Remplit pMean, pV, pEvals, remplit pXcCentré (copie après centrage) si pointeurs non nuls.
     * Z écrit en place dans \a X.
     */
    bool whitenData (int T, int C, std::vector<double>& X, juce::String& err,
                    std::vector<double>* pMean, std::vector<double>* pV, std::vector<double>* pEvals,
                    std::vector<double>* pXcCentred)
    {
        if (C < 2) { err = "Need at least 2 channels for ICA"; return false; }
        if (T < 8) { err = "Not enough time samples for ICA"; return false; }

        std::vector<double> mean ((size_t) C, 0.0);
        for (int c = 0; c < C; ++c)
        {
            double s = 0.0;
            for (int t = 0; t < T; ++t) s += X[(size_t) (c * T + t)];
            mean[(size_t) c] = s / (double) T;
        }
        for (int c = 0; c < C; ++c)
            for (int t = 0; t < T; ++t) X[(size_t) (c * T + t)] -= mean[(size_t) c];
        if (pMean != nullptr) *pMean = std::move (mean);
        if (pXcCentred != nullptr)
        {
            pXcCentred->resize ((size_t) (C * T));
            std::copy (X.begin(), X.end(), pXcCentred->begin());
        }

        const double fact = 1.0 / (double) juce::jmax (1, T - 1);
        std::vector<double> B ((size_t) (C * C), 0.0);
        for (int i = 0; i < C; ++i)
            for (int j = 0; j < C; ++j)
            {
                double s = 0.0;
                for (int t = 0; t < T; ++t) s += X[(size_t) (i * T + t)] * X[(size_t) (j * T + t)];
                B[(size_t) (i * C + j)] = s * fact;
            }
        for (int i = 0; i < C; ++i) B[(size_t) (i * C + i)] += 1e-5;

        std::vector<double> V ((size_t) (C * C), 0.0);
        std::vector<double> evals ((size_t) C, 0.0);
        std::mt19937 g (4242u);
        std::normal_distribution<double> nd (0.0, 1.0);
        for (int k = 0; k < C; ++k)
        {
            std::vector<double> v ((size_t) C), wv ((size_t) C);
            for (int i = 0; i < C; ++i) v[(size_t) i] = nd (g);
            double vn = 0.0;
            for (int i = 0; i < C; ++i) vn += v[(size_t) i] * v[(size_t) i];
            vn = std::sqrt (vn) + 1e-20;
            for (int i = 0; i < C; ++i) v[(size_t) i] /= vn;
            for (int it = 0; it < 400; ++it)
            {
                for (int i = 0; i < C; ++i) wv[(size_t) i] = 0.0;
                for (int i = 0; i < C; ++i)
                    for (int j = 0; j < C; ++j) wv[(size_t) i] += B[(size_t) (i * C + j)] * v[(size_t) j];
                double nrm = 0.0;
                for (int i = 0; i < C; ++i) nrm += wv[(size_t) i] * wv[(size_t) i];
                nrm = std::sqrt (nrm) + 1e-20;
                for (int i = 0; i < C; ++i) v[(size_t) i] = wv[(size_t) i] / nrm;
            }
            double mu = 0.0;
            for (int i = 0; i < C; ++i)
                for (int j = 0; j < C; ++j) mu += v[(size_t) i] * B[(size_t) (i * C + j)] * v[(size_t) j];
            if (mu < 1e-12) mu = 1e-12;
            evals[(size_t) k] = mu;
            for (int i = 0; i < C; ++i) V[(size_t) (i * C + k)] = v[(size_t) i];
            for (int i = 0; i < C; ++i)
                for (int j = 0; j < C; ++j) B[(size_t) (i * C + j)] -= mu * v[(size_t) i] * v[(size_t) j];
        }

        std::vector<double> Y ((size_t) (C * T), 0.0);
        for (int k = 0; k < C; ++k)
        {
            const double s = 1.0 / std::sqrt (evals[(size_t) k] + 1e-8);
            for (int t = 0; t < T; ++t)
            {
                double sum = 0.0;
                for (int i = 0; i < C; ++i) sum += V[(size_t) (i * C + k)] * X[(size_t) (i * T + t)];
                Y[(size_t) (k * T + t)] = sum * s;
            }
        }
        X = std::move (Y);
        if (pV != nullptr) *pV = V;
        if (pEvals != nullptr) *pEvals = std::move (evals);
        return true;
    }

    void deflationIca (int T, int C, const std::vector<double>& Z, std::vector<double>& S,
                      std::mt19937& rng, std::vector<double>& WwOut)
    {
        std::normal_distribution<double> nd (0.0, 1.0);
        std::vector<double> Ww ((size_t) (C * C), 0.0);
        std::vector<double> w ((size_t) C, 0.0);
        std::vector<double> wtx ((size_t) T, 0.0);
        std::vector<double> Zrow ((size_t) C, 0.0);
        S.assign ((size_t) (C * T), 0.0);
        for (int comp = 0; comp < C; ++comp)
        {
            for (int c = 0; c < C; ++c) w[(size_t) c] = nd (rng);
            double wnorm = 0.0;
            for (int c = 0; c < C; ++c) wnorm += w[(size_t) c] * w[(size_t) c];
            wnorm = std::sqrt (wnorm) + 1e-12;
            for (int c = 0; c < C; ++c) w[(size_t) c] /= wnorm;
            for (int it = 0; it < 200; ++it)
            {
                for (int t = 0; t < T; ++t)
                {
                    double s = 0.0;
                    for (int c = 0; c < C; ++c) s += w[(size_t) c] * Z[(size_t) (c * T + t)];
                    wtx[(size_t) t] = s;
                }
                for (int c = 0; c < C; ++c) Zrow[(size_t) c] = 0.0;
                double mGp = 0.0;
                for (int t = 0; t < T; ++t)
                {
                    const double wx = wtx[(size_t) t];
                    const double th = std::tanh (wx);
                    const double g = th;
                    const double gp = 1.0 - th * th;
                    mGp += gp;
                    for (int c = 0; c < C; ++c) Zrow[(size_t) c] += Z[(size_t) (c * T + t)] * g;
                }
                const double invT = 1.0 / (double) T;
                mGp *= invT;
                for (int c = 0; c < C; ++c) w[(size_t) c] = Zrow[(size_t) c] * invT - w[(size_t) c] * mGp;
                for (int p = 0; p < comp; ++p)
                {
                    double d = 0.0;
                    for (int c = 0; c < C; ++c) d += w[(size_t) c] * Ww[(size_t) (p * C + c)];
                    for (int c = 0; c < C; ++c) w[(size_t) c] -= d * Ww[(size_t) (p * C + c)];
                }
                wnorm = 0.0;
                for (int c = 0; c < C; ++c) wnorm += w[(size_t) c] * w[(size_t) c];
                wnorm = std::sqrt (wnorm) + 1e-12;
                for (int c = 0; c < C; ++c) w[(size_t) c] /= wnorm;
            }
            for (int c = 0; c < C; ++c) Ww[(size_t) (comp * C + c)] = w[(size_t) c];
            for (int t = 0; t < T; ++t)
            {
                double s = 0.0;
                for (int c = 0; c < C; ++c) s += w[(size_t) c] * Z[(size_t) (c * T + t)];
                S[(size_t) (comp * T + t)] = s;
            }
        }
        WwOut = std::move (Ww);
    }

    /**
     * Colonne de mélange (pattern capteur) : régression a = X s / (sᵀs) avec X, s centrés
     * (Monge–Kolmogorov / dual en ICA linéaire classique).
     */
    void computeMixingTopography (int C, int T, const std::vector<double>& Xc, const std::vector<double>& S,
                                   std::vector<std::vector<double>>& outTopo)
    {
        outTopo.assign ((size_t) C, std::vector<double> ((size_t) C, 0.0));
        for (int k = 0; k < C; ++k)
        {
            double s2 = 0.0;
            for (int t = 0; t < T; ++t) s2 += S[(size_t) (k * T + t)] * S[(size_t) (k * T + t)];
            s2 += 1e-20;
            for (int c = 0; c < C; ++c)
            {
                double a = 0.0;
                for (int t = 0; t < T; ++t) a += Xc[(size_t) (c * T + t)] * S[(size_t) (k * T + t)];
                outTopo[(size_t) k][(size_t) c] = a / s2;
            }
            double n = 0.0;
            for (int c = 0; c < C; ++c) n += outTopo[(size_t) k][(size_t) c] * outTopo[(size_t) k][(size_t) c];
            n = std::sqrt (n) + 1e-20;
            for (int c = 0; c < C; ++c) outTopo[(size_t) k][(size_t) c] /= n;
        }
    }

} // namespace

void FastIca::clearIcaInRecording (Recording& rec)
{
    rec.icaDecompositionValid = false;
    rec.icaFittedTimeSamples = 0;
    rec.icaTimeCourses.clear();
    rec.icaTopography.clear();
    rec.icaWOnWhitened.clear();
    rec.icaPcaV.clear();
    rec.icaPcaEigenvalues.clear();
    rec.icaChannelMean.clear();
    rec.icaClassifierLabels.clear();
}

bool FastIca::runOnRecording (Recording& rec, juce::String& errorMessage)
{
    clearIcaInRecording (rec);
    const int C = (int) rec.channels.size();
    if (C < 2)
    {
        errorMessage = "At least 2 channels required for FastICA";
        return false;
    }
    int T = 0;
    for (int c = 0; c < C; ++c)
    {
        const int n = (int) rec.channels[(size_t) c].samples.size();
        if (n == 0) { errorMessage = "A channel is empty"; return false; }
        if (T == 0) T = n;
        else if (T != n) { errorMessage = "All channels must have the same length"; return false; }
    }
    if (T < 16) { errorMessage = "Time series is too short"; return false; }

    std::vector<std::vector<float>> eegAtFit ((size_t) C);
    for (int c = 0; c < C; ++c) eegAtFit[(size_t) c] = rec.channels[(size_t) c].samples;

    const int T_full = T;
    int stride = 1;
    if (T_full > kMaxTimeSamplesEmbeddedFastIca)
        stride = (T_full + kMaxTimeSamplesEmbeddedFastIca - 1) / kMaxTimeSamplesEmbeddedFastIca;
    const int Tfit = (T_full + stride - 1) / stride;

    std::vector<double> X ((size_t) (C * Tfit), 0.0);
    for (int c = 0; c < C; ++c)
        for (int tt = 0; tt < Tfit; ++tt)
        {
            const int tSrc = juce::jmin (T_full - 1, tt * stride);
            X[(size_t) (c * Tfit + tt)] = (double) eegAtFit[(size_t) c][(size_t) tSrc];
        }

    std::vector<double> pcaMean, pcaV, pcaEigs, Xc;
    if (! whitenData (Tfit, C, X, errorMessage, &pcaMean, &pcaV, &pcaEigs, &Xc)) return false;

    std::mt19937 rng (5489u);
    std::vector<double> S, Ww;
    deflationIca (Tfit, C, X, S, rng, Ww);

    std::vector<std::vector<double>> topo;
    computeMixingTopography (C, Tfit, Xc, S, topo);

    rec.icaWOnWhitened = std::move (Ww);
    rec.icaPcaV = std::move (pcaV);
    rec.icaPcaEigenvalues = std::move (pcaEigs);
    rec.icaChannelMean = std::move (pcaMean);
    rec.icaTopography = std::move (topo);
    rec.icaFittedTimeSamples = Tfit;
    rec.icaTimeCourses.resize ((size_t) C);
    for (int k = 0; k < C; ++k)
    {
        rec.icaTimeCourses[(size_t) k].resize ((size_t) Tfit);
        for (int t = 0; t < Tfit; ++t) rec.icaTimeCourses[(size_t) k][(size_t) t] = (float) S[(size_t) (k * Tfit + t)];
    }
    rec.icaDecompositionValid = true;

    for (int c = 0; c < C; ++c) rec.channels[(size_t) c].samples = eegAtFit[(size_t) c];
    /* FFT reste valide pour l’EEG (canaux non remplacés par des IC). */
    errorMessage = {};
    return true;
}
