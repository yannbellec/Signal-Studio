#pragma once

#include "Recording.h"
#include <JuceHeader.h>
#include <vector>

/** Common Spatial Patterns (two-class) for BUILDER / SignalProcessor. */
namespace CspEngine
{
enum class CovarianceMethod
{
    empirical = 0,
    ledoitWolf,
    oas,
    shrinkage
};

enum class CovarianceEpochMode
{
    concat = 0,
    perEpoch
};

enum class LabelMode
{
    markers = 0,
    timeHalfSplit,
    alternatingEpochs
};

enum class ComponentOrder
{
    mutualInfo = 0,
    alternate
};

struct Params
{
    int nComponents = 4;
    CovarianceMethod covMethod = CovarianceMethod::empirical;
    float shrinkage = 0.1f;
    CovarianceEpochMode covEpochMode = CovarianceEpochMode::concat;
    bool logTransform = false;
    bool normTrace = false;
    float epochLengthSec = 1.0f;
    float epochOverlapPercent = 50.0f;
    LabelMode labelMode = LabelMode::markers;
    juce::String classTagA = "1";
    juce::String classTagB = "2";
    ComponentOrder componentOrder = ComponentOrder::mutualInfo;
};

struct Result
{
    bool ok = false;
    juce::String message;
    int fittedComponents = 0;
};

/** Fit CSP on labeled epochs and project channel time series in place. */
Result applyCspInPlace (std::vector<Recording::Channel>& channels,
                        double sampleRate,
                        const Params& params,
                        const std::vector<Recording::Marker>& markers,
                        double totalDurationSec);

/** One epoch in a 2D feature space (e.g. log-power CSP1 vs CSP2). */
struct ScatterPoint
{
    double x = 0.0;
    double y = 0.0;
    int classId = 0;
};

struct ScatterAxisOptions
{
    int channelIndexX = 0;
    int channelIndexY = 1;
    bool log10Power = true;
};

Params paramsFromToolInstance (const Recording::ToolInstance& tool);

/** Labeled scatter features for monitor cards (no spatial filter applied). */
std::vector<ScatterPoint> computeLabeledScatterPoints (
    const std::vector<Recording::Channel>& channels,
    double sampleRate,
    const Params& params,
    const std::vector<Recording::Marker>& markers,
    double totalDurationSec,
    const ScatterAxisOptions& axes);
} // namespace CspEngine
