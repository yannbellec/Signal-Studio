#include "BuilderParamUi.h"
#include "BuilderGraphConcatenate.h"

namespace BuilderGraphConcatenate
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
} // namespace

bool isConcatenateEpochsToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("CONCATENATE")
        || node.builtinId.equalsIgnoreCase ("CONCATENATE EPOCHS")
        || node.builtinId.equalsIgnoreCase ("EPOCH CONCAT"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Concatenate"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("ConcatenateEpochs"))
        return true;
    return pathMatches (node, "reject/concatenate");
}

bool isConcatenateSummaryMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("CONCATENATE MONITOR")
        || node.builtinId.equalsIgnoreCase ("CONCAT MONITOR"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Concatenate")
        && node.toolInstance.name.containsIgnoreCase ("Monitor"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("ConcatenateMonitor"))
        return true;
    return pathMatches (node, "concatenate-monitor");
}

void syncConcatenateNodeState (BuilderGraph::Node& node)
{
    if (! isConcatenateEpochsToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "CONCATENATE";
    node.toolInstance.name = "Concatenate";
    node.toolInstance.filterType = "ConcatenateEpochs";
    node.toolInstance.order = 13;
    node.toolInstance.linked = true;
    node.toolInstance.solo = true;
    node.toolInstance.zeroPhase = true;
    if (node.toolInstance.orderLow < 0)
        node.toolInstance.orderLow = 0;
}

void syncConcatenateSummaryMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isConcatenateSummaryMonitorToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "CONCATENATE MONITOR";
    node.toolInstance.name = "CONCATENATE MONITOR";
    node.toolInstance.filterType = "ConcatenateMonitor";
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
    if (! isConcatenateEpochsToolNode (node))
        return juce::var (o.get());

    o->setProperty ("addKeys", addKeys (node));
    o->setProperty ("copyAnnotations", copyAnnotationsLabel (copyAnnotationsIndex (node)));
    o->setProperty ("requireSameChannels", requireSameChannels (node));
    o->setProperty ("plotSummary", plotSummary (node));
    return juce::var (o.get());
}

int statusBannerHeight (const BuilderGraph::Node& node)
{
    return hasStatusBanner (node) ? 20 : 0;
}

bool hasStatusBanner (const BuilderGraph::Node& node)
{
    return isConcatenateEpochsToolNode (node)
           && (node.rejectEpochsBefore >= 0 || node.rejectLastError.isNotEmpty());
}

juce::String statusBannerText (const BuilderGraph::Node& node)
{
    if (node.rejectLastError.isNotEmpty())
        return node.rejectLastError;
    if (node.rejectLastMessage.isNotEmpty())
        return node.rejectLastMessage;
    return {};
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

void setConcatenateMonitorPath (BuilderGraph::Node& node,
                                const juce::File& jsonPath,
                                const juce::File& summaryPngPath)
{
    node.rejectConcatenateMonitorJsonPath = jsonPath.getFullPathName();
    node.rejectConcatenateSummaryPngPath = summaryPngPath.getFullPathName();
}

void clearConcatenateMonitorPaths (BuilderGraph::Node& node)
{
    node.rejectConcatenateMonitorJsonPath.clear();
    node.rejectConcatenateSummaryPngPath.clear();
}

bool addKeys (const BuilderGraph::Node& node) { return node.toolInstance.linked; }
void setAddKeys (BuilderGraph::Node& node, const bool on) { node.toolInstance.linked = on; }

int copyAnnotationsIndex (const BuilderGraph::Node& node)
{
    return juce::jlimit (0, 1, node.toolInstance.orderLow);
}

void stepCopyAnnotations (BuilderGraph::Node& node, const bool next)
{
    juce::ignoreUnused (next);
    node.toolInstance.orderLow = (copyAnnotationsIndex (node) + 1) % 2;
}

juce::String copyAnnotationsLabel (const int index)
{
    return index == 1 ? "copy" : "drop";
}

bool requireSameChannels (const BuilderGraph::Node& node) { return node.toolInstance.solo; }
void setRequireSameChannels (BuilderGraph::Node& node, const bool on) { node.toolInstance.solo = on; }
bool plotSummary (const BuilderGraph::Node& node) { return node.toolInstance.zeroPhase; }
void setPlotSummary (BuilderGraph::Node& node, const bool on) { node.toolInstance.zeroPhase = on; }

juce::String inputADisplay (const BuilderGraph::Node& node, const BuilderGraph* graph)
{
    return "IN A: " + nodeShortLabel (graph, node.inputFromNodeId);
}

juce::String inputBDisplay (const BuilderGraph::Node& node, const BuilderGraph* graph)
{
    return "IN B: " + nodeShortLabel (graph, node.secondInputFromNodeId);
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node,
                                                                const BuilderGraph* graph)
{
    if (isConcatenateSummaryMonitorToolNode (node))
    {
        return {
            { paramLabel (catMonPreferPngParamIndex), node.toolInstance.zeroPhase ? "On" : "Off" },
            { paramLabel (catMonStatsOverlayParamIndex), node.toolInstance.linked ? "On" : "Off" },
            { paramLabel (catMonZoomParamIndex), juce::String (juce::jmax (50, (int) std::lround (node.toolInstance.gain))) + "%" },
        };
    }

    return {
        { paramLabel (catAddKeysParamIndex), addKeys (node) ? "On" : "Off" },
        { paramLabel (catCopyAnnotParamIndex), copyAnnotationsLabel (copyAnnotationsIndex (node)) },
        { paramLabel (catRequireMatchParamIndex), requireSameChannels (node) ? "On" : "Off" },
        { paramLabel (catPlotSummaryParamIndex), plotSummary (node) ? "On" : "Off" },
        { "IN A", inputADisplay (node, graph) },
        { "IN B", inputBDisplay (node, graph) },
    };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    if (isConcatenateSummaryMonitorToolNode (node))
        return catMonLastParamIndex + 1;
    if (isConcatenateEpochsToolNode (node))
        return 6;
    return 0;
}

juce::String paramLabel (const int paramIndex)
{
    if (paramIndex == catAddKeysParamIndex)
        return "add keys";
    if (paramIndex == catCopyAnnotParamIndex)
        return "copy annot";
    if (paramIndex == catRequireMatchParamIndex)
        return "match ch";
    if (paramIndex == catPlotSummaryParamIndex)
        return "summary plot";
    if (paramIndex == catMonPreferPngParamIndex)
        return "use png";
    if (paramIndex == catMonStatsOverlayParamIndex)
        return "stats";
    if (paramIndex == catMonZoomParamIndex)
        return "zoom";
    return {};
}

bool paramIsToggle (const int paramIndex)
{
    return paramIndex == catAddKeysParamIndex || paramIndex == catRequireMatchParamIndex
           || paramIndex == catPlotSummaryParamIndex || paramIndex == catMonPreferPngParamIndex
           || paramIndex == catMonStatsOverlayParamIndex;
}

bool paramIsDropdown (const int paramIndex)
{
    return paramIndex == catCopyAnnotParamIndex;
}

juce::Rectangle<int> toggleBounds (const BuilderGraph::Node&, int) { return {}; }

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (node.collapsed)
        return result;
    if (! isConcatenateEpochsToolNode (node) && ! isConcatenateSummaryMonitorToolNode (node))
        return result;

    const int last = isConcatenateSummaryMonitorToolNode (node) ? catMonLastParamIndex : 5;
    for (int i = 0; i <= last; ++i)
    {
        if (BuilderParamUi::tryAssignParamControlHit (result, node, i, p, paramIsDropdown (i) || paramIsToggle (i)))

            return result;
    }
    return result;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (isConcatenateSummaryMonitorToolNode (node))
    {
        switch (paramIndex)
        {
            case catMonPreferPngParamIndex:
                node.toolInstance.zeroPhase = ! node.toolInstance.zeroPhase;
                break;
            case catMonStatsOverlayParamIndex:
                node.toolInstance.linked = ! node.toolInstance.linked;
                break;
            case catMonZoomParamIndex:
            {
                int z = juce::jmax (50, (int) std::lround (node.toolInstance.gain));
                z = juce::jlimit (50, 400, z + (next ? 10 : -10));
                node.toolInstance.gain = (float) z;
                break;
            }
            default:
                break;
        }
        syncConcatenateSummaryMonitorNodeState (node);
        return;
    }

    switch (paramIndex)
    {
        case catAddKeysParamIndex:
            setAddKeys (node, ! addKeys (node));
            break;
        case catCopyAnnotParamIndex:
            stepCopyAnnotations (node, next);
            break;
        case catRequireMatchParamIndex:
            setRequireSameChannels (node, ! requireSameChannels (node));
            break;
        case catPlotSummaryParamIndex:
            setPlotSummary (node, ! plotSummary (node));
            break;
        default:
            break;
    }
    syncConcatenateNodeState (node);
}

int concatenatePlotAreaHeight() { return 200; }

int concatenateParamsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < paramRowCount (node); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

int concatenateBodyPlotHeight (const BuilderGraph::Node& node)
{
    return concatenateParamsPixelHeight (node) + concatenatePlotAreaHeight();
}
} // namespace BuilderGraphConcatenate
