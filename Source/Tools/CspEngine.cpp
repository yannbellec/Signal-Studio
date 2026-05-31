#include "CspEngine.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>

namespace CspEngine
{
namespace
{
using Matrix = std::vector<double>;

Matrix makeMatrix (int n, double fill = 0.0)
{
    return Matrix ((size_t) n * (size_t) n, fill);
}

double& at (Matrix& m, int n, int r, int c) { return m[(size_t) r * (size_t) n + (size_t) c]; }
double at (const Matrix& m, int n, int r, int c) { return m[(size_t) r * (size_t) n + (size_t) c]; }

void matrixMultiply (const Matrix& a, const Matrix& b, Matrix& out, int n)
{
    out.assign ((size_t) n * (size_t) n, 0.0);
    for (int i = 0; i < n; ++i)
        for (int k = 0; k < n; ++k)
        {
            const double aik = at (a, n, i, k);
            if (aik == 0.0)
                continue;
            for (int j = 0; j < n; ++j)
                at (out, n, i, j) += aik * at (b, n, k, j);
        }
}

void symmetrize (Matrix& m, int n)
{
    for (int i = 0; i < n; ++i)
        for (int j = i + 1; j < n; ++j)
            at (m, n, j, i) = at (m, n, i, j);
}

bool jacobiEigen (Matrix& a, std::vector<double>& eigenvalues, Matrix& eigenvectors, int n, int maxSweeps = 80)
{
    eigenvalues.assign ((size_t) n, 0.0);
    eigenvectors = makeMatrix (n, 0.0);
    for (int i = 0; i < n; ++i)
        at (eigenvectors, n, i, i) = 1.0;

    for (int sweep = 0; sweep < maxSweeps; ++sweep)
    {
        double off = 0.0;
        for (int p = 0; p < n - 1; ++p)
            for (int q = p + 1; q < n; ++q)
                off += std::abs (at (a, n, p, q));
        if (off < 1.0e-12)
            break;

        for (int p = 0; p < n - 1; ++p)
        {
            for (int q = p + 1; q < n; ++q)
            {
                const double app = at (a, n, p, p);
                const double aqq = at (a, n, q, q);
                const double apq = at (a, n, p, q);
                if (std::abs (apq) < 1.0e-15)
                    continue;

                const double tau = (aqq - app) / (2.0 * apq);
                const double t = (tau >= 0.0 ? 1.0 : -1.0) / (std::abs (tau) + std::sqrt (1.0 + tau * tau));
                const double c = 1.0 / std::sqrt (1.0 + t * t);
                const double s = t * c;

                for (int k = 0; k < n; ++k)
                {
                    const double akp = at (a, n, k, p);
                    const double akq = at (a, n, k, q);
                    at (a, n, k, p) = c * akp - s * akq;
                    at (a, n, k, q) = s * akp + c * akq;
                }
                at (a, n, p, q) = 0.0;
                at (a, n, q, p) = 0.0;

                const double newApp = c * c * app - 2.0 * s * c * apq + s * s * aqq;
                const double newAqq = s * s * app + 2.0 * s * c * apq + c * c * aqq;
                at (a, n, p, p) = newApp;
                at (a, n, q, q) = newAqq;

                for (int k = 0; k < n; ++k)
                {
                    const double vkp = at (eigenvectors, n, k, p);
                    const double vkq = at (eigenvectors, n, k, q);
                    at (eigenvectors, n, k, p) = c * vkp - s * vkq;
                    at (eigenvectors, n, k, q) = s * vkp + c * vkq;
                }
            }
        }
    }

    for (int i = 0; i < n; ++i)
        eigenvalues[(size_t) i] = at (a, n, i, i);
    return true;
}

Matrix empiricalCovariance (const std::vector<std::vector<double>>& epochs, int nCh)
{
    Matrix cov = makeMatrix (nCh, 0.0);
    int totalSamples = 0;
    for (const auto& ep : epochs)
    {
        const int t = (int) ep.size() / nCh;
        if (t < 2)
            continue;
        for (int ti = 0; ti < t; ++ti)
        {
            for (int i = 0; i < nCh; ++i)
            {
                const double xi = ep[(size_t) ti * (size_t) nCh + (size_t) i];
                for (int j = i; j < nCh; ++j)
                {
                    const double xj = ep[(size_t) ti * (size_t) nCh + (size_t) j];
                    at (cov, nCh, i, j) += xi * xj;
                }
            }
        }
        totalSamples += t;
    }
    if (totalSamples < 2)
        return cov;
    const double scale = 1.0 / (double) (totalSamples - 1);
    for (int i = 0; i < nCh; ++i)
        for (int j = i; j < nCh; ++j)
        {
            at (cov, nCh, i, j) *= scale;
            at (cov, nCh, j, i) = at (cov, nCh, i, j);
        }
    return cov;
}

double matrixTrace (const Matrix& m, int n)
{
    double t = 0.0;
    for (int i = 0; i < n; ++i)
        t += at (m, n, i, i);
    return t;
}

Matrix shrinkToIdentity (const Matrix& sample, int n, double alpha)
{
    const double tr = matrixTrace (sample, n) / (double) n;
    Matrix out = makeMatrix (n, 0.0);
    alpha = juce::jlimit (0.0, 1.0, alpha);
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
        {
            const double target = (i == j) ? tr : 0.0;
            at (out, n, i, j) = (1.0 - alpha) * at (sample, n, i, j) + alpha * target;
        }
    return out;
}

double ledoitWolfAlpha (const Matrix& sample, int n, int nSamples)
{
    if (nSamples < 2)
        return 1.0;
    double num = 0.0;
    double den = 0.0;
    for (int i = 0; i < n; ++i)
    {
        for (int j = 0; j < n; ++j)
        {
            const double sij = at (sample, n, i, j);
            num += sij * sij;
            if (i == j)
                den += sij;
        }
    }
    const double phi = num / (double) (n * n);
    const double gamma = den * den / (double) (n * n);
    const double kappa = phi - gamma;
    if (kappa <= 0.0)
        return 0.0;
    const double alpha = juce::jmin (1.0, kappa / (phi + 1.0e-12));
    return juce::jlimit (0.0, 1.0, alpha);
}

double oasAlpha (const Matrix& sample, int n, int nSamples)
{
    if (nSamples < 2)
        return 1.0;
    const double tr = matrixTrace (sample, n);
    const double tr2 = tr * tr;
    double frob2 = 0.0;
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            frob2 += at (sample, n, i, j) * at (sample, n, i, j);
    const double num = (1.0 - 2.0 / (double) n) * frob2 + tr2;
    const double den = (nSamples + 1.0) * (frob2 - tr2 / (double) n) + 1.0e-12;
    return juce::jlimit (0.0, 1.0, num / den);
}

Matrix regularizedCovariance (const std::vector<std::vector<double>>& epochs,
                              int nCh,
                              CovarianceMethod method,
                              float shrinkage)
{
    const Matrix sample = empiricalCovariance (epochs, nCh);
    int nSamples = 0;
    for (const auto& ep : epochs)
        nSamples += (int) ep.size() / nCh;

    switch (method)
    {
        case CovarianceMethod::ledoitWolf:
            return shrinkToIdentity (sample, nCh, (float) ledoitWolfAlpha (sample, nCh, nSamples));
        case CovarianceMethod::oas:
            return shrinkToIdentity (sample, nCh, (float) oasAlpha (sample, nCh, nSamples));
        case CovarianceMethod::shrinkage:
            return shrinkToIdentity (sample, nCh, shrinkage);
        case CovarianceMethod::empirical:
        default:
            return sample;
    }
}

Matrix averageEpochCovariances (const std::vector<std::vector<double>>& epochs, int nCh)
{
    Matrix sum = makeMatrix (nCh, 0.0);
    int count = 0;
    for (const auto& ep : epochs)
    {
        if (ep.empty())
            continue;
        const auto c = empiricalCovariance ({ ep }, nCh);
        for (size_t i = 0; i < sum.size(); ++i)
            sum[i] += c[i];
        ++count;
    }
    if (count == 0)
        return sum;
    for (double& v : sum)
        v /= (double) count;
    return sum;
}

Matrix classCovariance (const std::vector<std::vector<double>>& epochs,
                        int nCh,
                        const Params& params)
{
    if (params.covEpochMode == CovarianceEpochMode::perEpoch)
        return averageEpochCovariances (epochs, nCh);
    return regularizedCovariance (epochs, nCh, params.covMethod, params.shrinkage);
}

bool markerMatchesTag (const juce::String& markerText, const juce::String& tag)
{
    if (tag.isEmpty())
        return false;
    const auto m = markerText.trim().toLowerCase();
    const auto t = tag.trim().toLowerCase();
    return m == t || m.contains (t);
}

struct LabeledEpoch
{
    std::vector<double> data;
    int classId = 0;
};

std::vector<LabeledEpoch> buildEpochs (const std::vector<std::vector<double>>& channelData,
                                       int nCh,
                                       int nSamples,
                                       double sampleRate,
                                       const Params& params,
                                       const std::vector<Recording::Marker>& markers,
                                       double totalDurationSec)
{
    std::vector<LabeledEpoch> out;
    if (nCh < 1 || nSamples < 2 || sampleRate <= 0.0)
        return out;

    const int epochLen = juce::jmax (8, (int) std::round (params.epochLengthSec * sampleRate));
    const int hop = juce::jmax (1, (int) std::round (epochLen * (1.0 - params.epochOverlapPercent / 100.0)));

    auto pushEpoch = [&] (int start, int classId)
    {
        if (start < 0 || start + epochLen > nSamples)
            return;
        LabeledEpoch ep;
        ep.classId = classId;
        ep.data.resize ((size_t) epochLen * (size_t) nCh);
        for (int t = 0; t < epochLen; ++t)
            for (int c = 0; c < nCh; ++c)
                ep.data[(size_t) t * (size_t) nCh + (size_t) c] =
                    channelData[(size_t) c][(size_t) (start + t)];
        out.push_back (std::move (ep));
    };

    if (params.labelMode == LabelMode::markers && ! markers.empty())
    {
        int classA = 0, classB = 1;
        for (const auto& mk : markers)
        {
            const int start = (int) std::round (mk.time * sampleRate);
            const int cls = markerMatchesTag (mk.text, params.classTagA)
                                ? classA
                                : (markerMatchesTag (mk.text, params.classTagB) ? classB : -1);
            if (cls >= 0)
                pushEpoch (start, cls);
        }
        if (! out.empty())
            return out;
    }

    if (params.labelMode == LabelMode::timeHalfSplit || markers.empty())
    {
        const int half = nSamples / 2;
        for (int start = 0; start + epochLen <= half; start += hop)
            pushEpoch (start, 0);
        for (int start = half; start + epochLen <= nSamples; start += hop)
            pushEpoch (start, 1);
        if (! out.empty())
            return out;
    }

    if (params.labelMode == LabelMode::alternatingEpochs || out.empty())
    {
        int idx = 0;
        for (int start = 0; start + epochLen <= nSamples; start += hop)
        {
            pushEpoch (start, idx % 2);
            ++idx;
        }
    }

    juce::ignoreUnused (totalDurationSec);
    return out;
}

std::vector<int> selectComponentIndices (const std::vector<double>& evals,
                                         int nComponents,
                                         ComponentOrder order)
{
    const int n = (int) evals.size();
    std::vector<int> idx ((size_t) n);
    std::iota (idx.begin(), idx.end(), 0);
    std::sort (idx.begin(), idx.end(), [&] (int a, int b)
    {
        return evals[(size_t) a] < evals[(size_t) b];
    });

    std::vector<int> pick;
    pick.reserve ((size_t) nComponents * 2);
    if (order == ComponentOrder::alternate)
    {
        int lo = 0, hi = n - 1;
        while ((int) pick.size() < nComponents && (lo <= hi))
        {
            if (lo <= hi)
                pick.push_back (idx[(size_t) hi--]);
            if ((int) pick.size() < nComponents && lo <= hi)
                pick.push_back (idx[(size_t) lo++]);
        }
    }
    else
    {
        for (int k = 0; k < nComponents && k < n; ++k)
            pick.push_back (idx[(size_t) (n - 1 - k)]);
        for (int k = 0; k < nComponents && (int) pick.size() < nComponents; ++k)
        {
            const int cand = idx[(size_t) k];
            if (std::find (pick.begin(), pick.end(), cand) == pick.end())
                pick.push_back (cand);
        }
    }
    if ((int) pick.size() > nComponents)
        pick.resize ((size_t) nComponents);
    return pick;
}

} // namespace

Result applyCspInPlace (std::vector<Recording::Channel>& channels,
                        double sampleRate,
                        const Params& params,
                        const std::vector<Recording::Marker>& markers,
                        double totalDurationSec)
{
    Result result;
    if (channels.empty() || sampleRate <= 0.0)
    {
        result.message = "No channels or invalid sample rate";
        return result;
    }

    std::vector<int> useIdx;
    useIdx.reserve (channels.size());
    for (int i = 0; i < (int) channels.size(); ++i)
        if (! channels[(size_t) i].excluded)
            useIdx.push_back (i);

    const int nCh = (int) useIdx.size();
    if (nCh < 2)
    {
        result.message = "CSP needs at least 2 non-excluded channels";
        return result;
    }

    int nSamples = std::numeric_limits<int>::max();
    for (int ci : useIdx)
    {
        const auto& s = channels[(size_t) ci].samples;
        if (! s.empty())
            nSamples = juce::jmin (nSamples, (int) s.size());
    }
    if (nSamples == std::numeric_limits<int>::max() || nSamples < 16)
    {
        result.message = "Insufficient samples for CSP";
        return result;
    }

    std::vector<std::vector<double>> channelData ((size_t) nCh);
    for (int i = 0; i < nCh; ++i)
    {
        channelData[(size_t) i].resize ((size_t) nSamples);
        const auto& src = channels[(size_t) useIdx[(size_t) i]].samples;
        for (int t = 0; t < nSamples; ++t)
            channelData[(size_t) i][(size_t) t] = (double) src[(size_t) t];
    }

    const auto labeled = buildEpochs (channelData, nCh, nSamples, sampleRate, params, markers, totalDurationSec);
    std::vector<std::vector<double>> class0, class1;
    for (const auto& ep : labeled)
    {
        if (ep.classId == 0)
            class0.push_back (ep.data);
        else
            class1.push_back (ep.data);
    }

    if (class0.size() < 1 || class1.size() < 1)
    {
        result.message = "Need labeled epochs in both classes (check markers / label mode)";
        return result;
    }

    Matrix c0 = classCovariance (class0, nCh, params);
    Matrix c1 = classCovariance (class1, nCh, params);

    if (params.normTrace)
    {
        const double t0 = matrixTrace (c0, nCh);
        const double t1 = matrixTrace (c1, nCh);
        if (t0 > 1.0e-15)
            for (double& v : c0)
                v /= t0;
        if (t1 > 1.0e-15)
            for (double& v : c1)
                v /= t1;
    }

    Matrix composite = makeMatrix (nCh, 0.0);
    for (size_t i = 0; i < composite.size(); ++i)
        composite[i] = c0[i] + c1[i];

    Matrix compCopy = composite;
    std::vector<double> evalsC;
    Matrix evecsC;
    if (! jacobiEigen (compCopy, evalsC, evecsC, nCh))
    {
        result.message = "CSP composite eigendecomposition failed";
        return result;
    }

    for (int i = 0; i < nCh; ++i)
        evalsC[(size_t) i] = juce::jmax (evalsC[(size_t) i], 1.0e-12);

    Matrix whitening = makeMatrix (nCh, 0.0);
    for (int i = 0; i < nCh; ++i)
    {
        const double invSqrt = 1.0 / std::sqrt (evalsC[(size_t) i]);
        for (int j = 0; j < nCh; ++j)
            at (whitening, nCh, i, j) = at (evecsC, nCh, i, j) * invSqrt;
    }

    Matrix wT = makeMatrix (nCh, 0.0);
    for (int i = 0; i < nCh; ++i)
        for (int j = 0; j < nCh; ++j)
            at (wT, nCh, i, j) = at (whitening, nCh, j, i);

    Matrix wc0w = makeMatrix (nCh, 0.0);
    Matrix temp = makeMatrix (nCh, 0.0);
    matrixMultiply (wT, c0, temp, nCh);
    matrixMultiply (temp, whitening, wc0w, nCh);
    symmetrize (wc0w, nCh);

    Matrix sCopy = wc0w;
    std::vector<double> evalsS;
    Matrix evecsS;
    if (! jacobiEigen (sCopy, evalsS, evecsS, nCh))
    {
        result.message = "CSP generalized eigendecomposition failed";
        return result;
    }

    const int nComp = juce::jlimit (1, nCh, params.nComponents);
    const auto pick = selectComponentIndices (evalsS, nComp, params.componentOrder);

    Matrix filters = makeMatrix (nCh, 0.0);
    for (int k = 0; k < (int) pick.size(); ++k)
    {
        const int col = pick[(size_t) k];
        for (int i = 0; i < nCh; ++i)
        {
            double sum = 0.0;
            for (int j = 0; j < nCh; ++j)
                sum += at (whitening, nCh, i, j) * at (evecsS, nCh, j, col);
            at (filters, nCh, i, k) = sum;
        }
    }

    const int outCh = (int) pick.size();
    std::vector<std::vector<float>> projected ((size_t) outCh);
    for (int k = 0; k < outCh; ++k)
        projected[(size_t) k].assign ((size_t) nSamples, 0.0f);

    for (int t = 0; t < nSamples; ++t)
    {
        for (int k = 0; k < outCh; ++k)
        {
            double v = 0.0;
            for (int i = 0; i < nCh; ++i)
            {
                double x = channelData[(size_t) i][(size_t) t];
                v += at (filters, nCh, i, k) * x;
            }
            if (params.logTransform)
                v = std::log (juce::jmax (v * v, 1.0e-12));
            projected[(size_t) k][(size_t) t] = (float) v;
        }
    }

    for (int k = 0; k < outCh && k < (int) channels.size(); ++k)
    {
        auto& ch = channels[(size_t) useIdx[(size_t) k]];
        ch.samples = projected[(size_t) k];
        ch.name = "CSP " + juce::String (k + 1);
    }

    for (int k = outCh; k < (int) useIdx.size(); ++k)
    {
        auto& ch = channels[(size_t) useIdx[(size_t) k]];
        std::fill (ch.samples.begin(), ch.samples.end(), 0.0f);
    }

    result.ok = true;
    result.fittedComponents = outCh;
    result.message = "CSP OK (" + juce::String (outCh) + " components, "
                     + juce::String (class0.size()) + "+" + juce::String (class1.size()) + " epochs)";
    return result;
}

Params paramsFromToolInstance (const Recording::ToolInstance& tool)
{
    Params params;
    params.nComponents = juce::jmax (2, tool.harmonics > 0 ? tool.harmonics : 4);
    params.covMethod = static_cast<CovarianceMethod> (
        juce::jlimit (0, 3, (int) std::lround (tool.value)));
    params.shrinkage = tool.q > 0.0f ? tool.q : 0.1f;
    params.covEpochMode = tool.linked ? CovarianceEpochMode::perEpoch : CovarianceEpochMode::concat;
    params.logTransform = tool.zeroPhase;
    params.normTrace = tool.solo;
    params.epochLengthSec = tool.freqLow > 0.0f ? tool.freqLow : 1.0f;
    params.epochOverlapPercent = tool.freqHigh >= 0.0f ? tool.freqHigh : 50.0f;
    params.labelMode = static_cast<LabelMode> (juce::jlimit (0, 2, (int) std::lround (tool.gain)));
    params.componentOrder = tool.orderLow != 0 ? ComponentOrder::alternate : ComponentOrder::mutualInfo;

    const auto csv = tool.polyBandFreqCsv.trim();
    if (csv.isNotEmpty())
    {
        const auto parts = juce::StringArray::fromTokens (csv, "|", "");
        if (parts.size() > 0)
            params.classTagA = parts[0].trim();
        if (parts.size() > 1)
            params.classTagB = parts[1].trim();
    }
    return params;
}

std::vector<ScatterPoint> computeLabeledScatterPoints (
    const std::vector<Recording::Channel>& channels,
    double sampleRate,
    const Params& params,
    const std::vector<Recording::Marker>& markers,
    double totalDurationSec,
    const ScatterAxisOptions& axes)
{
    std::vector<ScatterPoint> points;
    if (channels.empty() || sampleRate <= 0.0)
        return points;

    std::vector<int> useIdx;
    for (int i = 0; i < (int) channels.size(); ++i)
    {
        if (channels[(size_t) i].excluded)
            continue;
        const auto& s = channels[(size_t) i].samples;
        if (s.size() < 8)
            continue;
        useIdx.push_back (i);
    }

    if ((int) useIdx.size() < 2)
        return points;

    const int ix = juce::jlimit (0, (int) useIdx.size() - 1, axes.channelIndexX);
    const int iy = juce::jlimit (0, (int) useIdx.size() - 1, axes.channelIndexY);
    if (ix == iy)
        return points;

    int nSamples = std::numeric_limits<int>::max();
    for (int ci : useIdx)
        nSamples = juce::jmin (nSamples, (int) channels[(size_t) ci].samples.size());
    if (nSamples < 8)
        return points;

    const int nCh = (int) useIdx.size();
    std::vector<std::vector<double>> channelData ((size_t) nCh);
    for (int i = 0; i < nCh; ++i)
    {
        channelData[(size_t) i].resize ((size_t) nSamples);
        const auto& src = channels[(size_t) useIdx[(size_t) i]].samples;
        for (int t = 0; t < nSamples; ++t)
            channelData[(size_t) i][(size_t) t] = (double) src[(size_t) t];
    }

    const auto labeled = buildEpochs (channelData, nCh, nSamples, sampleRate, params, markers, totalDurationSec);
    if (labeled.empty())
        return points;

    auto epochLogVar = [&] (const LabeledEpoch& ep, int chLocal) -> double
    {
        const int epochLen = (int) ep.data.size() / nCh;
        if (epochLen < 2)
            return 0.0;
        double mean = 0.0;
        for (int t = 0; t < epochLen; ++t)
            mean += ep.data[(size_t) t * (size_t) nCh + (size_t) chLocal];
        mean /= (double) epochLen;
        double var = 0.0;
        for (int t = 0; t < epochLen; ++t)
        {
            const double d = ep.data[(size_t) t * (size_t) nCh + (size_t) chLocal] - mean;
            var += d * d;
        }
        var /= (double) juce::jmax (1, epochLen - 1);
        if (axes.log10Power)
            return 10.0 * std::log10 (juce::jmax (var, 1.0e-20));
        return var;
    };

    points.reserve (labeled.size());
    for (const auto& ep : labeled)
    {
        ScatterPoint pt;
        pt.x = epochLogVar (ep, ix);
        pt.y = epochLogVar (ep, iy);
        pt.classId = ep.classId;
        if (std::isfinite (pt.x) && std::isfinite (pt.y))
            points.push_back (pt);
    }
    return points;
}
} // namespace CspEngine
