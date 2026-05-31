#include "BuilderGraphSourceEstimate.h"
#include "BuilderParamUi.h"
#include "BuilderGraphAveraging.h"
#include "BuilderGraphChannelMath.h"
#include "BuilderGraphForwardModel.h"

namespace BuilderGraphSourceEstimate
{
namespace
{
bool pathMatches (const BuilderGraph::Node& node, const char* segment)
{
    return node.sbuilderPath.containsIgnoreCase (segment);
}

juce::String nodeShortLabel (const BuilderGraph* graph, const int nodeId)
{
    if (graph == nullptr || nodeId < 0)
        return "(disconnected)";
    if (const auto* n = graph->findNode (nodeId))
    {
        if (n->kind == BuilderGraph::NodeKind::eeg)
            return n->title.isNotEmpty() ? n->title : "EEG";
        if (n->toolInstance.name.isNotEmpty())
            return n->toolInstance.name;
        if (n->builtinId.isNotEmpty())
            return n->builtinId;
    }
    return "Node #" + juce::String (nodeId);
}

const char* kMethods[] = { "sLORETA", "eLORETA", "dSPM" };
constexpr int kMethodCount = 3;
} // namespace

bool isSourceEstimateToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("SOURCE ESTIMATE")
        || node.builtinId.equalsIgnoreCase ("SOURCE_ESTIMATE")
        || node.builtinId.equalsIgnoreCase ("LORETA"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Source Estimate")
        || (node.toolInstance.name.containsIgnoreCase ("LORETA")
            && ! node.toolInstance.name.containsIgnoreCase ("Monitor")))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("SourceEstimateLoreta"))
        return true;
    return pathMatches (node, "source/source-estimate");
}

bool isSourceEstimateBrainMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("BRAIN 3D MONITOR")
        || node.builtinId.equalsIgnoreCase ("SOURCE ESTIMATE MONITOR")
        || node.builtinId.equalsIgnoreCase ("BRAIN MONITOR"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Brain")
        && node.toolInstance.name.containsIgnoreCase ("Monitor"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("SourceEstimateBrainMonitor"))
        return true;
    return pathMatches (node, "source-estimate-brain-monitor");
}

void syncSourceEstimateNodeState (BuilderGraph::Node& node)
{
    if (! isSourceEstimateToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "SOURCE ESTIMATE";
    node.toolInstance.name = "Source Estimate";
    node.toolInstance.filterType = "SourceEstimateLoreta";
    node.toolInstance.order = 0;
    if (node.toolInstance.gain < 1.0f)
        node.toolInstance.gain = 3.0f;
    node.toolInstance.zeroPhase = true;
}

void syncSourceEstimateBrainMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isSourceEstimateBrainMonitorToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "BRAIN 3D MONITOR";
    node.toolInstance.name = "BRAIN 3D MONITOR";
    node.toolInstance.filterType = "SourceEstimateBrainMonitor";
    if (node.toolInstance.order <= 0)
        node.toolInstance.order = 1;
    if (node.toolInstance.gain < 50.0f)
        node.toolInstance.gain = 100.0f;
    node.toolInstance.zeroPhase = true;
    node.toolInstance.linked = true;
}

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph*)
{
    juce::DynamicObject::Ptr o (new juce::DynamicObject());
    if (! isSourceEstimateToolNode (node))
        return juce::var (o.get());

    o->setProperty ("method", methodLabel (methodIndex (node)));
    o->setProperty ("snr", (double) snrValue (node));
    o->setProperty ("plotBrain", plotBrain (node));
    return juce::var (o.get());
}

int statusBannerHeight (const BuilderGraph::Node& node)
{
    return hasStatusBanner (node) ? 20 : 0;
}

bool hasStatusBanner (const BuilderGraph::Node& node)
{
    return isSourceEstimateToolNode (node)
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

void setRunStatus (BuilderGraph::Node& node, const int channelsBefore, const int verticesAfter, const juce::String& extra)
{
    node.rejectEpochsBefore = channelsBefore;
    node.rejectEpochsAfter = verticesAfter;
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

void setSourceEstimateMonitorPath (BuilderGraph::Node& node,
                                   const juce::File& jsonPath,
                                   const juce::File& brainPngPath,
                                   const juce::File& stcLhPath)
{
    node.rejectSourceEstimateMonitorJsonPath = jsonPath.getFullPathName();
    node.rejectSourceEstimateBrainPngPath = brainPngPath.getFullPathName();
    node.rejectSourceEstimateStcLhPath = stcLhPath.getFullPathName();
}

void clearSourceEstimateMonitorPaths (BuilderGraph::Node& node)
{
    node.rejectSourceEstimateMonitorJsonPath.clear();
    node.rejectSourceEstimateBrainPngPath.clear();
    node.rejectSourceEstimateStcLhPath.clear();
}

int methodIndex (const BuilderGraph::Node& node)
{
    return juce::jlimit (0, kMethodCount - 1, node.toolInstance.order);
}

void stepMethod (BuilderGraph::Node& node, const bool next)
{
    node.toolInstance.order = next ? (methodIndex (node) + 1) % kMethodCount
                                   : (methodIndex (node) + kMethodCount - 1) % kMethodCount;
}

juce::String methodLabel (const int index)
{
    return kMethods[juce::jlimit (0, kMethodCount - 1, index)];
}

float snrValue (const BuilderGraph::Node& node)
{
    const float g = node.toolInstance.gain;
    return g < 0.5f ? 3.0f : g;
}

void stepSnr (BuilderGraph::Node& node, const bool next)
{
    float v = snrValue (node);
    v = next ? v + 0.5f : v - 0.5f;
    node.toolInstance.gain = juce::jlimit (1.0f, 20.0f, v);
}

bool plotBrain (const BuilderGraph::Node& node) { return node.toolInstance.zeroPhase; }
void setPlotBrain (BuilderGraph::Node& node, const bool on) { node.toolInstance.zeroPhase = on; }

juce::String inputEvokedDisplay (const BuilderGraph::Node& node, const BuilderGraph* graph)
{
    return "IN A (Evoked): " + nodeShortLabel (graph, node.inputFromNodeId);
}

juce::String inputForwardDisplay (const BuilderGraph::Node& node, const BuilderGraph* graph)
{
    return "IN B (Forward): " + nodeShortLabel (graph, node.secondInputFromNodeId);
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node,
                                                                const BuilderGraph* graph)
{
    if (isSourceEstimateBrainMonitorToolNode (node))
    {
        return {
            { paramLabel (seMonPreferPngParamIndex), node.toolInstance.zeroPhase ? "On" : "Off" },
            { paramLabel (seMonStatsOverlayParamIndex), node.toolInstance.linked ? "On" : "Off" },
            { paramLabel (seMonZoomParamIndex), juce::String (juce::jmax (50, (int) std::lround (node.toolInstance.gain))) + "%" },
        };
    }

    return {
        { paramLabel (seMethodParamIndex), methodLabel (methodIndex (node)) },
        { paramLabel (seSnrParamIndex), juce::String (snrValue (node), 1) },
        { paramLabel (sePlotBrainParamIndex), plotBrain (node) ? "On" : "Off" },
        { "IN A", inputEvokedDisplay (node, graph) },
        { "IN B", inputForwardDisplay (node, graph) },
    };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    if (isSourceEstimateBrainMonitorToolNode (node))
        return seMonLastParamIndex + 1;
    if (isSourceEstimateToolNode (node))
        return 5;
    return 0;
}

juce::String paramLabel (const int paramIndex)
{
    if (paramIndex == seMethodParamIndex)
        return "method";
    if (paramIndex == seSnrParamIndex)
        return "SNR";
    if (paramIndex == sePlotBrainParamIndex)
        return "brain plot";
    if (paramIndex == seMonPreferPngParamIndex)
        return "use png";
    if (paramIndex == seMonStatsOverlayParamIndex)
        return "stats";
    if (paramIndex == seMonZoomParamIndex)
        return "zoom";
    return {};
}

bool paramIsToggle (const int paramIndex)
{
    return paramIndex == sePlotBrainParamIndex || paramIndex == seMonPreferPngParamIndex
           || paramIndex == seMonStatsOverlayParamIndex;
}

bool paramIsDropdown (const int paramIndex)
{
    return paramIndex == seMethodParamIndex;
}

juce::Rectangle<int> toggleBounds (const BuilderGraph::Node&, int) { return {}; }

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (node.collapsed)
        return result;
    if (! isSourceEstimateToolNode (node) && ! isSourceEstimateBrainMonitorToolNode (node))
        return result;

    const int last = isSourceEstimateBrainMonitorToolNode (node) ? seMonLastParamIndex : 4;
    for (int i = 0; i <= last; ++i)
    {
        if (! BuilderGraph::paramControlBounds (node, i).contains (p))
            continue;
        if (paramIsToggle (i) || paramIsDropdown (i))
        {
            if (BuilderParamUi::tryAssignParamControlHit (result, node, i, p, true))
                return result;
            continue;
        }
        if (BuilderParamUi::tryAssignParamControlHit (result, node, i, p, false))
            return result;
    }
    return result;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (isSourceEstimateBrainMonitorToolNode (node))
    {
        switch (paramIndex)
        {
            case seMonPreferPngParamIndex:
                node.toolInstance.zeroPhase = ! node.toolInstance.zeroPhase;
                break;
            case seMonStatsOverlayParamIndex:
                node.toolInstance.linked = ! node.toolInstance.linked;
                break;
            case seMonZoomParamIndex:
            {
                int z = juce::jmax (50, (int) std::lround (node.toolInstance.gain));
                z = juce::jlimit (50, 400, z + (next ? 10 : -10));
                node.toolInstance.gain = (float) z;
                break;
            }
            default:
                break;
        }
        syncSourceEstimateBrainMonitorNodeState (node);
        return;
    }

    switch (paramIndex)
    {
        case seMethodParamIndex:
            stepMethod (node, next);
            break;
        case seSnrParamIndex:
            stepSnr (node, next);
            break;
        case sePlotBrainParamIndex:
            setPlotBrain (node, ! plotBrain (node));
            break;
        default:
            break;
    }
    syncSourceEstimateNodeState (node);
}

int sourceEstimatePlotAreaHeight() { return 220; }

int sourceEstimateParamsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < paramRowCount (node); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

int sourceEstimateBodyPlotHeight (const BuilderGraph::Node& node)
{
    return sourceEstimateParamsPixelHeight (node) + sourceEstimatePlotAreaHeight();
}

bool acceptsEvokedInput (const BuilderGraph::Node& source)
{
    return BuilderGraphAveraging::isAveragingToolNode (source)
           || BuilderGraphChannelMath::isChannelMathToolNode (source);
}

bool acceptsForwardInput (const BuilderGraph::Node& source)
{
    return BuilderGraphForwardModel::isForwardModelToolNode (source);
}
} // namespace BuilderGraphSourceEstimate
