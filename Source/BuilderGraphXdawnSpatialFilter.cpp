#include "BuilderGraphXdawnSpatialFilter.h"
#include "BuilderGraphMlPorts.h"
#include "BuilderParamUi.h"

namespace BuilderGraphXdawnSpatialFilter
{
namespace
{
constexpr int kNFilters = 0;
constexpr int kEstimator = 1;
constexpr int kLast = 1;

const char* kEstimators[] = { "Averaging", "LMMSE" };
constexpr int kEstimatorCount = 2;
constexpr juce::uint32 kModelWireArgb = 0xffe8c040;
} // namespace

bool isXdawnSpatialFilterToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("XDAWN SPATIAL FILTER"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("XdawnSpatialFilter"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("xDAWN"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("xdawn-spatial");
}

bool acceptsMlDataInput (const BuilderGraph::Node& node) { return isXdawnSpatialFilterToolNode (node); }
bool acceptsMlTargetInput (const BuilderGraph::Node& node) { return isXdawnSpatialFilterToolNode (node); }
bool acceptsEpochsInput (const BuilderGraph::Node& node) { return isXdawnSpatialFilterToolNode (node); }
bool canEmitMlDataOut (const BuilderGraph::Node& node) { return isXdawnSpatialFilterToolNode (node) && node.xdawnSpatialFilterDone; }
bool canEmitModelOut (const BuilderGraph::Node& node)
{
    return isXdawnSpatialFilterToolNode (node) && node.xdawnModelManifestPath.isNotEmpty();
}

void syncNodeState (BuilderGraph::Node& node)
{
    if (! isXdawnSpatialFilterToolNode (node))
        return;
    node.builtinId = "XDAWN SPATIAL FILTER";
    node.toolInstance.name = "xDAWN Spatial Filter";
    node.toolInstance.filterType = "XdawnSpatialFilter";
    node.xdawnNFilters = juce::jlimit (2, 6, node.xdawnNFilters > 0 ? node.xdawnNFilters : 4);
    node.xdawnSignalEstimator = juce::jlimit (0, kEstimatorCount - 1, node.xdawnSignalEstimator);
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isXdawnSpatialFilterToolNode (node))
        return {};
    return {
        { paramLabel (kNFilters), juce::String (node.xdawnNFilters) },
        { paramLabel (kEstimator), kEstimators[juce::jlimit (0, kEstimatorCount - 1, node.xdawnSignalEstimator)] },
    };
}

int paramRowCount (const BuilderGraph::Node& node) { return isXdawnSpatialFilterToolNode (node) ? kLast + 1 : 0; }

juce::String paramLabel (const int i)
{
    if (i == kNFilters) return "Number of Filters (m)";
    if (i == kEstimator) return "Signal Estimator";
    return {};
}

bool paramIsCycle (const int i) { return i == kEstimator; }
bool paramSliderEnabled (const int i) { return i == kNFilters; }

float sliderNormalised (const BuilderGraph::Node& node, const int i)
{
    if (i == kNFilters)
        return (float) (node.xdawnNFilters - 2) / 4.0f;
    return 0.5f;
}

void setSliderFromNormalised (BuilderGraph::Node& node, const int i, const float t)
{
    if (i == kNFilters)
        node.xdawnNFilters = 2 + (int) std::lround (juce::jlimit (0.0f, 1.0f, t) * 4.0f);
    node.mlArtifactPath.clear();
    node.xdawnModelManifestPath.clear();
    node.xdawnSpatialFilterDone = false;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (paramIndex == kEstimator)
        node.xdawnSignalEstimator = next ? (node.xdawnSignalEstimator + 1) % kEstimatorCount
                                         : (node.xdawnSignalEstimator + kEstimatorCount - 1) % kEstimatorCount;
    node.mlArtifactPath.clear();
    node.xdawnModelManifestPath.clear();
    node.xdawnSpatialFilterDone = false;
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (! isXdawnSpatialFilterToolNode (node) || node.collapsed)
        return hit;
    for (int i = 0; i <= kLast; ++i)
    {
        if (paramSliderEnabled (i) && BuilderGraph::paramControlBounds (node, i).contains (p))
        {
            hit.paramIndex = i;
            hit.kind = BuilderGraph::NotchParamHitKind::slider;
            return hit;
        }
        if (paramIsCycle (i) && BuilderParamUi::tryAssignParamControlHit (hit, node, i, p, true))
            return hit;
    }
    return hit;
}

void setRunStatus (BuilderGraph::Node& node, const juce::String& message)
{
    node.rejectLastError.clear();
    node.rejectLastMessage = message;
    node.xdawnSpatialFilterDone = true;
}
void setRunError (BuilderGraph::Node& node, const juce::String& error)
{
    node.rejectLastMessage.clear();
    node.rejectLastError = error;
    node.xdawnSpatialFilterDone = false;
}
void setModelManifestPath (BuilderGraph::Node& node, const juce::File& path)
{
    node.xdawnModelManifestPath = path.getFullPathName();
}
juce::File modelManifestFile (const BuilderGraph::Node& node)
{
    if (node.xdawnModelManifestPath.isNotEmpty())
        return juce::File (node.xdawnModelManifestPath);
    return {};
}

juce::Point<int> dataInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    const auto band = BuilderGraphMlPorts::computeBand (node, 2, 2, recording);
    return BuilderGraphMlPorts::leftPortAtRow (node, 0, band);
}
juce::Point<int> targetInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    const auto band = BuilderGraphMlPorts::computeBand (node, 2, 2, recording);
    return BuilderGraphMlPorts::leftPortAtRow (node, 1, band);
}
juce::Point<int> dataOutPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    const auto band = BuilderGraphMlPorts::computeBand (node, 2, 2, recording);
    return BuilderGraphMlPorts::rightPortAtRow (node, 0, band);
}
juce::Point<int> modelOutPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    const auto band = BuilderGraphMlPorts::computeBand (node, 2, 2, recording);
    return BuilderGraphMlPorts::rightPortAtRow (node, 1, band);
}
} // namespace BuilderGraphXdawnSpatialFilter
