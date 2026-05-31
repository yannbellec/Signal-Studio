#include "BuilderParamUi.h"
#include "BuilderGraphFunctionalConnectivity.h"
#include "BuilderGraphReject.h"

namespace BuilderGraphFunctionalConnectivity
{
namespace
{
bool pathMatches (const BuilderGraph::Node& node, const char* segment)
{
    return node.sbuilderPath.containsIgnoreCase (segment);
}

const char* kMetrics[] = { "wPLI", "PLV", "Correlation" };
const char* kMetricKeys[] = { "wpli", "plv", "correlation" };
const char* kBands[] = { "Theta", "Alpha", "Beta" };
const char* kBandKeys[] = { "theta", "alpha", "beta" };
constexpr float kBandFmin[] = { 4.0f, 8.0f, 13.0f };
constexpr float kBandFmax[] = { 8.0f, 13.0f, 30.0f };
constexpr int kMetricCount = 3;
constexpr int kBandCount = 3;
} // namespace

bool isFunctionalConnectivityToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("FUNCTIONAL CONNECTIVITY")
        || node.builtinId.equalsIgnoreCase ("FUNCTIONAL_CONNECTIVITY"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Functional Connectivity"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("FunctionalConnectivity"))
        return true;
    return pathMatches (node, "functional-connectivity");
}

bool isFunctionalConnectivityMatrixMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("FUNCTIONAL CONNECTIVITY MATRIX")
        || node.builtinId.equalsIgnoreCase ("CONNECTIVITY MATRIX")
        || node.builtinId.equalsIgnoreCase ("CONNECTIVITY CHORD"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Connectivity")
        && node.toolInstance.name.containsIgnoreCase ("Monitor"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("FunctionalConnectivityMonitor"))
        return true;
    return pathMatches (node, "functional-connectivity-monitor");
}

void syncFunctionalConnectivityNodeState (BuilderGraph::Node& node)
{
    if (! isFunctionalConnectivityToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "FUNCTIONAL CONNECTIVITY";
    node.toolInstance.name = "Functional Connectivity";
    node.toolInstance.filterType = "FunctionalConnectivity";
    node.toolInstance.order = juce::jlimit (0, kMetricCount - 1, node.toolInstance.order);
    if (node.rejectModeIndex < 0 || node.rejectModeIndex >= kBandCount)
        node.rejectModeIndex = 1;
    node.rejectModeIndex = juce::jlimit (0, kBandCount - 1, node.rejectModeIndex);
    node.toolInstance.linked = true;
    node.toolInstance.solo = true;
    node.toolInstance.zeroPhase = true;
}

void syncFunctionalConnectivityMatrixMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isFunctionalConnectivityMatrixMonitorToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "FUNCTIONAL CONNECTIVITY MATRIX";
    node.toolInstance.name = "FC MATRIX / CHORD";
    node.toolInstance.filterType = "FunctionalConnectivityMonitor";
    if (node.toolInstance.order <= 0)
        node.toolInstance.order = 1;
    if (node.toolInstance.gain < 50.0f)
        node.toolInstance.gain = 100.0f;
    node.toolInstance.linked = true;
    node.toolInstance.zeroPhase = true;
}

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph* graph)
{
    juce::DynamicObject::Ptr o (new juce::DynamicObject());
    if (! isFunctionalConnectivityToolNode (node))
        return juce::var (o.get());

    const int mi = metricIndex (node);
    const int bi = bandIndex (node);
    o->setProperty ("method", kMetricKeys[mi]);
    o->setProperty ("metric", kMetricKeys[mi]);
    o->setProperty ("band", kBandKeys[bi]);
    o->setProperty ("frequencyBand", kBandKeys[bi]);
    o->setProperty ("fmin", (double) bandFminHz (node));
    o->setProperty ("fmax", (double) bandFmaxHz (node));
    o->setProperty ("plotHeatmap", plotHeatmap (node));
    o->setProperty ("plotChord", plotChord (node));
    o->setProperty ("useCleanedEpochs", true);

    if (graph != nullptr)
    {
        int walkId = node.inputFromNodeId;
        for (int hop = 0; hop < 32; ++hop)
        {
            const auto* n = graph->findNode (walkId);
            if (n == nullptr)
                break;
            if (BuilderGraphReject::isEpochingToolNode (*n))
            {
                o->setProperty ("tmin", BuilderGraphReject::epochTmin (*n));
                o->setProperty ("tmax", BuilderGraphReject::epochTmax (*n));
                break;
            }
            if (n->inputFromNodeId < 0)
                break;
            walkId = n->inputFromNodeId;
        }
    }

    return juce::var (o.get());
}

int statusBannerHeight (const BuilderGraph::Node& node)
{
    return hasStatusBanner (node) ? 20 : 0;
}

bool hasStatusBanner (const BuilderGraph::Node& node)
{
    return isFunctionalConnectivityToolNode (node)
           && (node.rejectEpochsBefore >= 0 || node.rejectLastError.isNotEmpty());
}

juce::String statusBannerText (const BuilderGraph::Node& node)
{
    if (node.rejectLastError.isNotEmpty())
        return node.rejectLastError;
    return node.rejectLastMessage;
}

juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node)
{
    const int h = statusBannerHeight (node);
    if (h <= 0)
        return {};
    const int left = (int) std::floor (BuilderGraph::bodyContentLeftX (node));
    const int right = (int) std::ceil (BuilderGraph::bodyContentRightX (node));
    const int y = BuilderGraph::bodyContentStartY (node);
    return { left, y, juce::jmax (1, right - left), h };
}

void setRunStatus (BuilderGraph::Node& node, const int epochsBefore, const int epochsAfter, const juce::String& extra)
{
    node.rejectEpochsBefore = epochsBefore;
    node.rejectEpochsAfter = epochsAfter;
    node.rejectLastError.clear();
    node.rejectLastMessage = extra;
}

void setRunError (BuilderGraph::Node& node, const juce::String& error)
{
    node.rejectEpochsBefore = -1;
    node.rejectEpochsAfter = -1;
    node.rejectLastError = error;
    node.rejectLastMessage.clear();
}

void clearStatusBanner (BuilderGraph::Node& node)
{
    node.rejectEpochsBefore = -1;
    node.rejectEpochsAfter = -1;
    node.rejectLastError.clear();
    node.rejectLastMessage.clear();
}

void setFunctionalConnectivityMonitorPath (BuilderGraph::Node& node,
                                           const juce::File& jsonPath,
                                           const juce::File& heatmapPng,
                                           const juce::File& chordPng)
{
    node.rejectFunctionalConnectivityMonitorJsonPath = jsonPath.getFullPathName();
    node.rejectFunctionalConnectivityHeatmapPngPath = heatmapPng.getFullPathName();
    node.rejectFunctionalConnectivityChordPngPath = chordPng.getFullPathName();
}

void clearFunctionalConnectivityMonitorPaths (BuilderGraph::Node& node)
{
    node.rejectFunctionalConnectivityMonitorJsonPath.clear();
    node.rejectFunctionalConnectivityHeatmapPngPath.clear();
    node.rejectFunctionalConnectivityChordPngPath.clear();
}

int metricIndex (const BuilderGraph::Node& node)
{
    return juce::jlimit (0, kMetricCount - 1, node.toolInstance.order);
}

void stepMetric (BuilderGraph::Node& node, const bool next)
{
    int i = metricIndex (node);
    i = next ? (i + 1) % kMetricCount : (i + kMetricCount - 1) % kMetricCount;
    node.toolInstance.order = i;
}

juce::String metricLabel (const BuilderGraph::Node& node)
{
    return kMetrics[metricIndex (node)];
}

int bandIndex (const BuilderGraph::Node& node)
{
    return juce::jlimit (0, kBandCount - 1, node.rejectModeIndex);
}

void stepBand (BuilderGraph::Node& node, const bool next)
{
    int i = bandIndex (node);
    i = next ? (i + 1) % kBandCount : (i + kBandCount - 1) % kBandCount;
    node.rejectModeIndex = i;
}

juce::String bandLabel (const BuilderGraph::Node& node)
{
    return kBands[bandIndex (node)];
}

float bandFminHz (const BuilderGraph::Node& node)
{
    return kBandFmin[bandIndex (node)];
}

float bandFmaxHz (const BuilderGraph::Node& node)
{
    return kBandFmax[bandIndex (node)];
}

bool plotHeatmap (const BuilderGraph::Node& node) { return node.toolInstance.linked; }
void setPlotHeatmap (BuilderGraph::Node& node, const bool on) { node.toolInstance.linked = on; }

bool plotChord (const BuilderGraph::Node& node) { return node.toolInstance.solo; }
void setPlotChord (BuilderGraph::Node& node, const bool on) { node.toolInstance.solo = on; }

int monitorViewMode (const BuilderGraph::Node& node)
{
    return juce::jlimit (0, 1, node.rejectModeIndex);
}

void stepMonitorViewMode (BuilderGraph::Node& node, const bool next)
{
    node.rejectModeIndex = monitorViewMode (node) == 0 ? 1 : 0;
    juce::ignoreUnused (next);
}

juce::String monitorViewLabel (const BuilderGraph::Node& node)
{
    return monitorViewMode (node) == 0 ? "Heatmap 2D" : "Connectome";
}

bool fcMatrixMonitorUsesModelInput (const BuilderGraph::Node& node)
{
    return isFunctionalConnectivityMatrixMonitorToolNode (node) && node.modelInputFromNodeId >= 0;
}

int fcMatrixMonitorParamRowCount (const BuilderGraph::Node& node)
{
    if (! isFunctionalConnectivityMatrixMonitorToolNode (node))
        return 0;
    return fcMatrixMonitorUsesModelInput (node) ? fcMonLastParamIndex + 1 : 3;
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (isFunctionalConnectivityMatrixMonitorToolNode (node))
    {
        if (fcMatrixMonitorUsesModelInput (node))
        {
            const int layer = node.dlFcAttnLayer < 0 ? node.dlNumLayers : node.dlFcAttnLayer + 1;
            const int head = node.dlFcAttnHead + 1;
            return {
                { paramLabel (fcMonLayerParamIndex), "Layer " + juce::String (juce::jlimit (1, 12, layer)) },
                { paramLabel (fcMonHeadParamIndex), "Head " + juce::String (juce::jlimit (1, 16, head)) },
                { paramLabel (fcMonThresholdParamIndex), juce::String (node.dlFcAttnThresholdPct, 0) + "%" },
                { paramLabel (fcMonViewParamIndex), monitorViewLabel (node) },
                { paramLabel (fcMonColormapParamIndex), juce::String (node.toolInstance.zeroPhase ? "viridis" : "jet") },
                { paramLabel (fcMonZoomParamIndex), juce::String (juce::jmax (50, (int) std::lround (node.toolInstance.gain))) + "%" },
            };
        }
        return {
            { paramLabel (fcMonViewParamIndex), monitorViewLabel (node) },
            { paramLabel (fcMonColormapParamIndex), juce::String (node.toolInstance.zeroPhase ? "viridis" : "jet") },
            { paramLabel (fcMonZoomParamIndex), juce::String (juce::jmax (50, (int) std::lround (node.toolInstance.gain))) + "%" },
        };
    }

    return {
        { paramLabel (fcMetricParamIndex), metricLabel (node) },
        { paramLabel (fcBandParamIndex), bandLabel (node) },
        { paramLabel (fcPlotHeatmapParamIndex), plotHeatmap (node) ? "On" : "Off" },
        { paramLabel (fcPlotChordParamIndex), plotChord (node) ? "On" : "Off" },
    };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    if (isFunctionalConnectivityMatrixMonitorToolNode (node))
        return fcMatrixMonitorParamRowCount (node);
    if (isFunctionalConnectivityToolNode (node))
        return fcLastParamIndex + 1;
    return 0;
}

juce::String paramLabel (const int paramIndex)
{
    if (paramIndex == fcMetricParamIndex)
        return "Metric";
    if (paramIndex == fcBandParamIndex)
        return "Frequency";
    if (paramIndex == fcPlotHeatmapParamIndex)
        return "heatmap";
    if (paramIndex == fcPlotChordParamIndex)
        return "chord";
    if (paramIndex == fcMonLayerParamIndex)
        return "Layer";
    if (paramIndex == fcMonHeadParamIndex)
        return "Head";
    if (paramIndex == fcMonThresholdParamIndex)
        return "Threshold";
    if (paramIndex == fcMonViewParamIndex)
        return "view";
    if (paramIndex == fcMonColormapParamIndex)
        return "colormap";
    if (paramIndex == fcMonZoomParamIndex)
        return "zoom";
    return {};
}

bool paramIsToggle (const int paramIndex)
{
    return paramIndex == fcPlotHeatmapParamIndex || paramIndex == fcPlotChordParamIndex
           || paramIndex == fcMonColormapParamIndex;
}

bool paramIsSlider (const int paramIndex)
{
    return paramIndex == fcMonThresholdParamIndex;
}

float thresholdSliderNormalised (const BuilderGraph::Node& node)
{
    return juce::jlimit (0.0f, 1.0f, node.dlFcAttnThresholdPct / 90.0f);
}

void setThresholdFromSlider (BuilderGraph::Node& node, const float t)
{
    node.dlFcAttnThresholdPct = juce::jlimit (0.0f, 90.0f, t * 90.0f);
}

bool paramIsDropdown (const int paramIndex)
{
    return paramIndex == fcMetricParamIndex || paramIndex == fcBandParamIndex
           || paramIndex == fcMonViewParamIndex || paramIndex == fcMonLayerParamIndex
           || paramIndex == fcMonHeadParamIndex;
}

juce::Rectangle<int> toggleBounds (const BuilderGraph::Node&, int) { return {}; }

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (node.collapsed)
        return result;
    if (! isFunctionalConnectivityToolNode (node) && ! isFunctionalConnectivityMatrixMonitorToolNode (node))
        return result;

    const int rows = paramRowCount (node);
    for (int i = 0; i < rows; ++i)
    {
        if (isFunctionalConnectivityMatrixMonitorToolNode (node) && paramIsSlider (i))
        {
            const auto sliderR = BuilderGraph::paramControlBounds (node, i).reduced (2, 5);
            if (sliderR.contains (p))
            {
                result.paramIndex = i;
                result.kind = BuilderGraph::NotchParamHitKind::slider;
                return result;
            }
        }
        const bool isDropdown = isFunctionalConnectivityMatrixMonitorToolNode (node)
                                    ? (fcMatrixMonitorUsesModelInput (node)
                                           ? (paramIsDropdown (i) || paramIsToggle (i))
                                           : (i == 0 || paramIsToggle (i)))
                                    : (paramIsDropdown (i) || paramIsToggle (i));
        if (BuilderParamUi::tryAssignParamControlHit (result, node, i, p, isDropdown))
            return result;
    }
    return result;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (isFunctionalConnectivityMatrixMonitorToolNode (node))
    {
        if (! fcMatrixMonitorUsesModelInput (node))
        {
            switch (paramIndex)
            {
                case 0:
                    stepMonitorViewMode (node, next);
                    break;
                case 1:
                    node.toolInstance.zeroPhase = ! node.toolInstance.zeroPhase;
                    break;
                case 2:
                {
                    int z = juce::jmax (50, (int) std::lround (node.toolInstance.gain));
                    z = juce::jlimit (50, 400, z + (next ? 10 : -10));
                    node.toolInstance.gain = (float) z;
                    break;
                }
                default:
                    break;
            }
            syncFunctionalConnectivityMatrixMonitorNodeState (node);
            return;
        }

        switch (paramIndex)
        {
            case fcMonLayerParamIndex:
            {
                int l = node.dlFcAttnLayer < 0 ? node.dlNumLayers - 1 : node.dlFcAttnLayer;
                l = juce::jlimit (0, 11, l + (next ? 1 : -1));
                node.dlFcAttnLayer = l;
                break;
            }
            case fcMonHeadParamIndex:
            {
                int h = juce::jlimit (0, 15, node.dlFcAttnHead + (next ? 1 : -1));
                node.dlFcAttnHead = h;
                break;
            }
            case fcMonThresholdParamIndex:
            {
                float t = node.dlFcAttnThresholdPct;
                t = juce::jlimit (0.0f, 90.0f, t + (next ? 5.0f : -5.0f));
                node.dlFcAttnThresholdPct = t;
                break;
            }
            case fcMonViewParamIndex:
                stepMonitorViewMode (node, next);
                break;
            case fcMonColormapParamIndex:
                node.toolInstance.zeroPhase = ! node.toolInstance.zeroPhase;
                break;
            case fcMonZoomParamIndex:
            {
                int z = juce::jmax (50, (int) std::lround (node.toolInstance.gain));
                z = juce::jlimit (50, 400, z + (next ? 10 : -10));
                node.toolInstance.gain = (float) z;
                break;
            }
            default:
                break;
        }
        syncFunctionalConnectivityMatrixMonitorNodeState (node);
        return;
    }

    switch (paramIndex)
    {
        case fcMetricParamIndex:
            stepMetric (node, next);
            break;
        case fcBandParamIndex:
            stepBand (node, next);
            break;
        case fcPlotHeatmapParamIndex:
            setPlotHeatmap (node, ! plotHeatmap (node));
            break;
        case fcPlotChordParamIndex:
            setPlotChord (node, ! plotChord (node));
            break;
        default:
            break;
    }
    syncFunctionalConnectivityNodeState (node);
}

int functionalConnectivityPlotAreaHeight() { return 420; }

int functionalConnectivityParamsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < paramRowCount (node); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

int functionalConnectivityBodyPlotHeight (const BuilderGraph::Node& node)
{
    return functionalConnectivityParamsPixelHeight (node) + functionalConnectivityPlotAreaHeight();
}
} // namespace BuilderGraphFunctionalConnectivity
