#include "BuilderParamUi.h"
#include "BuilderGraphForwardModel.h"

namespace BuilderGraphForwardModel
{
namespace
{
bool pathMatches (const BuilderGraph::Node& node, const char* segment)
{
    return node.sbuilderPath.containsIgnoreCase (segment);
}

const char* kTemplates[] = { "fsaverage" };
constexpr int kTemplateCount = 1;

const char* kModelTypes[] = { "bem", "sphere" };
constexpr int kModelTypeCount = 2;

const char* kSpacings[] = { "ico5", "ico6", "oct6" };
constexpr int kSpacingCount = 3;
} // namespace

bool isForwardModelToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("FORWARD MODEL")
        || node.builtinId.equalsIgnoreCase ("FORWARD_MODEL")
        || node.builtinId.equalsIgnoreCase ("HEAD MODEL"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Forward")
        && ! node.toolInstance.name.containsIgnoreCase ("Monitor"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("ForwardModel"))
        return true;
    return pathMatches (node, "source/forward-model") || pathMatches (node, "reject/forward-model");
}

bool isForwardModelSummaryMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("FORWARD MODEL MONITOR")
        || node.builtinId.equalsIgnoreCase ("HEAD MODEL MONITOR"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Forward")
        && node.toolInstance.name.containsIgnoreCase ("Monitor"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("ForwardModelMonitor"))
        return true;
    return pathMatches (node, "forward-model-monitor");
}

void syncForwardModelNodeState (BuilderGraph::Node& node)
{
    if (! isForwardModelToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "FORWARD MODEL";
    node.toolInstance.name = "Forward Model";
    node.toolInstance.filterType = "ForwardModel";
    node.toolInstance.order = 0;
    if (node.toolInstance.orderLow < 0 || node.toolInstance.orderLow > 1)
        node.toolInstance.orderLow = 0;
    if (node.toolInstance.gain < 1.0f)
        node.toolInstance.gain = 1.0f;
    node.toolInstance.zeroPhase = true;
}

void syncForwardModelSummaryMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isForwardModelSummaryMonitorToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "FORWARD MODEL MONITOR";
    node.toolInstance.name = "FORWARD MODEL MONITOR";
    node.toolInstance.filterType = "ForwardModelMonitor";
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
    if (! isForwardModelToolNode (node))
        return juce::var (o.get());

    o->setProperty ("templateAnatomy", templateLabel (templateIndex (node)));
    o->setProperty ("modelType", modelTypeLabel (modelTypeIndex (node)));
    o->setProperty ("sourceSpacing", sourceSpacingLabel (sourceSpacingIndex (node)));
    o->setProperty ("plotSummary", plotSummary (node));
    return juce::var (o.get());
}

int statusBannerHeight (const BuilderGraph::Node& node)
{
    return hasStatusBanner (node) ? 20 : 0;
}

bool hasStatusBanner (const BuilderGraph::Node& node)
{
    return isForwardModelToolNode (node)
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

void setRunStatus (BuilderGraph::Node& node, const int channelsBefore, const int sourcesAfter, const juce::String& extra)
{
    node.rejectEpochsBefore = channelsBefore;
    node.rejectEpochsAfter = sourcesAfter;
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

void setForwardModelMonitorPath (BuilderGraph::Node& node,
                               const juce::File& jsonPath,
                               const juce::File& summaryPngPath,
                               const juce::File& forwardFifPath)
{
    node.rejectForwardModelMonitorJsonPath = jsonPath.getFullPathName();
    node.rejectForwardModelSummaryPngPath = summaryPngPath.getFullPathName();
    node.rejectForwardSolutionFifPath = forwardFifPath.getFullPathName();
}

void clearForwardModelMonitorPaths (BuilderGraph::Node& node)
{
    node.rejectForwardModelMonitorJsonPath.clear();
    node.rejectForwardModelSummaryPngPath.clear();
    node.rejectForwardSolutionFifPath.clear();
}

int templateIndex (const BuilderGraph::Node& node)
{
    return juce::jlimit (0, kTemplateCount - 1, node.toolInstance.order);
}

void stepTemplate (BuilderGraph::Node& node, const bool next)
{
    node.toolInstance.order = next ? (templateIndex (node) + 1) % kTemplateCount
                                   : (templateIndex (node) + kTemplateCount - 1) % kTemplateCount;
}

juce::String templateLabel (const int index)
{
    return kTemplates[juce::jlimit (0, kTemplateCount - 1, index)];
}

int modelTypeIndex (const BuilderGraph::Node& node)
{
    return juce::jlimit (0, kModelTypeCount - 1, node.toolInstance.orderLow);
}

void stepModelType (BuilderGraph::Node& node, const bool next)
{
    node.toolInstance.orderLow = next ? (modelTypeIndex (node) + 1) % kModelTypeCount
                                    : (modelTypeIndex (node) + kModelTypeCount - 1) % kModelTypeCount;
}

juce::String modelTypeLabel (const int index)
{
    const int i = juce::jlimit (0, kModelTypeCount - 1, index);
    return i == 0 ? "bem" : "sphere";
}

int sourceSpacingIndex (const BuilderGraph::Node& node)
{
    const int g = juce::jmax (1, (int) std::lround (node.toolInstance.gain));
    return juce::jlimit (0, kSpacingCount - 1, g - 1);
}

void stepSourceSpacing (BuilderGraph::Node& node, const bool next)
{
    int idx = sourceSpacingIndex (node) + (next ? 1 : -1);
    idx = (idx + kSpacingCount) % kSpacingCount;
    node.toolInstance.gain = (float) (idx + 1);
}

juce::String sourceSpacingLabel (const int index)
{
    return kSpacings[juce::jlimit (0, kSpacingCount - 1, index)];
}

bool plotSummary (const BuilderGraph::Node& node) { return node.toolInstance.zeroPhase; }
void setPlotSummary (BuilderGraph::Node& node, const bool on) { node.toolInstance.zeroPhase = on; }

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (isForwardModelSummaryMonitorToolNode (node))
    {
        return {
            { paramLabel (fmMonPreferPngParamIndex), node.toolInstance.zeroPhase ? "On" : "Off" },
            { paramLabel (fmMonStatsOverlayParamIndex), node.toolInstance.linked ? "On" : "Off" },
            { paramLabel (fmMonZoomParamIndex), juce::String (juce::jmax (50, (int) std::lround (node.toolInstance.gain))) + "%" },
        };
    }

    const int mi = modelTypeIndex (node);
    return {
        { paramLabel (fmTemplateParamIndex), templateLabel (templateIndex (node)) },
        { paramLabel (fmModelTypeParamIndex), mi == 0 ? "BEM" : "Sphere" },
        { paramLabel (fmSpacingParamIndex), sourceSpacingLabel (sourceSpacingIndex (node)) },
        { paramLabel (fmPlotSummaryParamIndex), plotSummary (node) ? "On" : "Off" },
    };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    if (isForwardModelSummaryMonitorToolNode (node))
        return fmMonLastParamIndex + 1;
    if (isForwardModelToolNode (node))
        return fmLastParamIndex + 1;
    return 0;
}

juce::String paramLabel (const int paramIndex)
{
    if (paramIndex == fmTemplateParamIndex)
        return "template";
    if (paramIndex == fmModelTypeParamIndex)
        return "model";
    if (paramIndex == fmSpacingParamIndex)
        return "spacing";
    if (paramIndex == fmPlotSummaryParamIndex)
        return "summary plot";
    if (paramIndex == fmMonPreferPngParamIndex)
        return "use png";
    if (paramIndex == fmMonStatsOverlayParamIndex)
        return "stats";
    if (paramIndex == fmMonZoomParamIndex)
        return "zoom";
    return {};
}

bool paramIsToggle (const int paramIndex)
{
    return paramIndex == fmPlotSummaryParamIndex || paramIndex == fmMonPreferPngParamIndex
           || paramIndex == fmMonStatsOverlayParamIndex;
}

bool paramIsDropdown (const int paramIndex)
{
    return paramIndex == fmTemplateParamIndex || paramIndex == fmModelTypeParamIndex
           || paramIndex == fmSpacingParamIndex;
}

juce::Rectangle<int> toggleBounds (const BuilderGraph::Node&, int) { return {}; }

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (node.collapsed)
        return result;
    if (! isForwardModelToolNode (node) && ! isForwardModelSummaryMonitorToolNode (node))
        return result;

    const int last = isForwardModelSummaryMonitorToolNode (node) ? fmMonLastParamIndex : fmLastParamIndex;
    for (int i = 0; i <= last; ++i)
    {
        if (! BuilderGraph::paramControlBounds (node, i).contains (p))
            continue;
        result.paramIndex = i;
        if (paramIsToggle (i))
            result.kind = BuilderGraph::NotchParamHitKind::dropdown;
        else if (paramIsDropdown (i))
            result.kind = BuilderGraph::NotchParamHitKind::dropdown;
        else if (BuilderParamUi::tryAssignParamControlHit (result, node, i, p, false))
            return result;
        return result;
    }
    return result;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (isForwardModelSummaryMonitorToolNode (node))
    {
        switch (paramIndex)
        {
            case fmMonPreferPngParamIndex:
                node.toolInstance.zeroPhase = ! node.toolInstance.zeroPhase;
                break;
            case fmMonStatsOverlayParamIndex:
                node.toolInstance.linked = ! node.toolInstance.linked;
                break;
            case fmMonZoomParamIndex:
            {
                int z = juce::jmax (50, (int) std::lround (node.toolInstance.gain));
                z = juce::jlimit (50, 400, z + (next ? 10 : -10));
                node.toolInstance.gain = (float) z;
                break;
            }
            default:
                break;
        }
        syncForwardModelSummaryMonitorNodeState (node);
        return;
    }

    switch (paramIndex)
    {
        case fmTemplateParamIndex:
            stepTemplate (node, next);
            break;
        case fmModelTypeParamIndex:
            stepModelType (node, next);
            break;
        case fmSpacingParamIndex:
            stepSourceSpacing (node, next);
            break;
        case fmPlotSummaryParamIndex:
            setPlotSummary (node, ! plotSummary (node));
            break;
        default:
            break;
    }
    syncForwardModelNodeState (node);
}

int forwardModelPlotAreaHeight() { return 200; }

int forwardModelParamsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < paramRowCount (node); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

int forwardModelBodyPlotHeight (const BuilderGraph::Node& node)
{
    return forwardModelParamsPixelHeight (node) + forwardModelPlotAreaHeight();
}
} // namespace BuilderGraphForwardModel
