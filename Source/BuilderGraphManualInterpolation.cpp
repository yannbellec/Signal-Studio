#include "BuilderParamUi.h"
#include "BuilderGraphManualInterpolation.h"

namespace BuilderGraphManualInterpolation
{
namespace
{
bool pathMatches (const BuilderGraph::Node& node, const char* segment)
{
    return node.sbuilderPath.containsIgnoreCase (segment);
}

juce::StringArray splitCsv (const juce::String& csv)
{
    juce::StringArray parts;
    parts.addTokens (csv, "|", "");
    parts.trim();
    parts.removeEmptyStrings (true);
    return parts;
}
} // namespace

bool isManualInterpolationToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("MANUAL INTERPOLATION")
        || node.builtinId.equalsIgnoreCase ("MANUAL_INTERPOLATION"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Manual Interpolation"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("ManualInterpolation"))
        return true;
    return pathMatches (node, "manual-interpolation");
}

bool isManualInterpolationTopoMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("MANUAL INTERPOLATION TOPO")
        || node.builtinId.equalsIgnoreCase ("MANUAL INTERPOLATION MONITOR"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Manual Interpolation")
        && node.toolInstance.name.containsIgnoreCase ("Monitor"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("ManualInterpolationTopoMonitor"))
        return true;
    return pathMatches (node, "manual-interpolation-topo");
}

void syncManualInterpolationNodeState (BuilderGraph::Node& node)
{
    if (! isManualInterpolationToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "MANUAL INTERPOLATION";
    node.toolInstance.name = "Manual Interpolation";
    node.toolInstance.filterType = "ManualInterpolation";
    node.toolInstance.order = 12;
    node.toolInstance.linked = true;
    node.toolInstance.solo = true;
    node.toolInstance.zeroPhase = true;
}

void syncManualInterpolationTopoMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isManualInterpolationTopoMonitorToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "MANUAL INTERPOLATION TOPO";
    node.toolInstance.name = "MANUAL INTERPOLATION TOPO";
    node.toolInstance.filterType = "ManualInterpolationTopoMonitor";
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
    if (! isManualInterpolationToolNode (node))
        return juce::var (o.get());

    juce::Array<juce::var> arr;
    for (const auto& ch : badChannelList (node))
        arr.add (ch);

    o->setProperty ("badChannels", arr);
    o->setProperty ("interpolateEpochs", interpolateEpochs (node));
    o->setProperty ("ignoreMissing", ignoreMissing (node));
    o->setProperty ("plotTopo", plotTopo (node));
    return juce::var (o.get());
}

int statusBannerHeight (const BuilderGraph::Node& node)
{
    return hasStatusBanner (node) ? 20 : 0;
}

bool hasStatusBanner (const BuilderGraph::Node& node)
{
    return isManualInterpolationToolNode (node)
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

void setRunStatus (BuilderGraph::Node& node, const int channelsBefore, const int channelsAfter, const juce::String& extra)
{
    node.rejectEpochsBefore = channelsBefore;
    node.rejectEpochsAfter = channelsAfter;
    node.rejectLastError.clear();
    node.rejectLastMessage = extra;
}

void setRunError (BuilderGraph::Node& node, const juce::String& error)
{
    node.rejectLastError = error;
    node.rejectLastMessage.clear();
    node.rejectEpochsBefore = -1;
    node.rejectEpochsAfter = -1;
}

void clearStatusBanner (BuilderGraph::Node& node)
{
    node.rejectLastError.clear();
    node.rejectLastMessage.clear();
    node.rejectEpochsBefore = -1;
    node.rejectEpochsAfter = -1;
}

void setManualInterpolationMonitorPath (BuilderGraph::Node& node,
                                         const juce::File& jsonPath,
                                         const juce::File& topoPngPath)
{
    node.rejectManualInterpolationMonitorJsonPath = jsonPath.getFullPathName();
    node.rejectManualInterpolationTopoPngPath = topoPngPath.getFullPathName();
}

void clearManualInterpolationMonitorPaths (BuilderGraph::Node& node)
{
    node.rejectManualInterpolationMonitorJsonPath.clear();
    node.rejectManualInterpolationTopoPngPath.clear();
}

juce::String badChannelsCsv (const BuilderGraph::Node& node)
{
    return node.toolInstance.polyBandFreqCsv.trim();
}

void setBadChannelsCsv (BuilderGraph::Node& node, const juce::String& csv)
{
    node.toolInstance.polyBandFreqCsv = csv.trim();
}

std::vector<juce::String> badChannelList (const BuilderGraph::Node& node)
{
    std::vector<juce::String> out;
    for (const auto& p : splitCsv (badChannelsCsv (node)))
        out.push_back (p);
    return out;
}

bool isBadChannel (const BuilderGraph::Node& node, const juce::String& name)
{
    return splitCsv (badChannelsCsv (node)).indexOf (name, false, false) >= 0;
}

void toggleBadChannel (BuilderGraph::Node& node, const juce::String& name)
{
    auto parts = splitCsv (badChannelsCsv (node));
    const int idx = parts.indexOf (name, false, false);
    if (idx >= 0)
        parts.remove (idx);
    else
        parts.add (name);
    setBadChannelsCsv (node, parts.joinIntoString ("|"));
}

bool interpolateEpochs (const BuilderGraph::Node& node) { return node.toolInstance.linked; }
void setInterpolateEpochs (BuilderGraph::Node& node, const bool on) { node.toolInstance.linked = on; }

bool ignoreMissing (const BuilderGraph::Node& node) { return node.toolInstance.solo; }
void setIgnoreMissing (BuilderGraph::Node& node, const bool on) { node.toolInstance.solo = on; }

bool plotTopo (const BuilderGraph::Node& node) { return node.toolInstance.zeroPhase; }
void setPlotTopo (BuilderGraph::Node& node, const bool on) { node.toolInstance.zeroPhase = on; }

juce::String badChannelsDisplaySummary (const BuilderGraph::Node& node)
{
    const auto list = badChannelList (node);
    if (list.empty())
        return "(none)";
    if (list.size() <= 2)
    {
        juce::String s;
        for (size_t i = 0; i < list.size(); ++i)
        {
            if (i > 0)
                s << ", ";
            s << list[i];
        }
        return s;
    }
    return juce::String ((int) list.size()) + " channels";
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (isManualInterpolationTopoMonitorToolNode (node))
    {
        return {
            { paramLabel (miMonPreferPngParamIndex), node.toolInstance.zeroPhase ? "On" : "Off" },
            { paramLabel (miMonStatsOverlayParamIndex), node.toolInstance.linked ? "On" : "Off" },
            { paramLabel (miMonZoomParamIndex), juce::String (juce::jmax (50, (int) std::lround (node.toolInstance.gain))) + "%" },
        };
    }

    return {
        { paramLabel (miBadChannelsParamIndex), badChannelsDisplaySummary (node) },
        { paramLabel (miInterpolateEpochsParamIndex), interpolateEpochs (node) ? "On" : "Off" },
        { paramLabel (miIgnoreMissingParamIndex), ignoreMissing (node) ? "On" : "Off" },
        { paramLabel (miPlotTopoParamIndex), plotTopo (node) ? "On" : "Off" },
    };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    if (isManualInterpolationTopoMonitorToolNode (node))
        return miMonLastParamIndex + 1;
    if (isManualInterpolationToolNode (node))
        return miLastParamIndex + 1;
    return 0;
}

juce::String paramLabel (const int paramIndex)
{
    if (paramIndex == miBadChannelsParamIndex)
        return "Bad Channels";
    if (paramIndex == miInterpolateEpochsParamIndex)
        return "interpolate epochs";
    if (paramIndex == miIgnoreMissingParamIndex)
        return "ignore missing";
    if (paramIndex == miPlotTopoParamIndex)
        return "topo plot";
    if (paramIndex == miMonPreferPngParamIndex)
        return "use png";
    if (paramIndex == miMonStatsOverlayParamIndex)
        return "stats";
    if (paramIndex == miMonZoomParamIndex)
        return "zoom";
    return {};
}

bool paramIsToggle (const int paramIndex)
{
    return paramIndex == miInterpolateEpochsParamIndex || paramIndex == miIgnoreMissingParamIndex
           || paramIndex == miPlotTopoParamIndex || paramIndex == miMonPreferPngParamIndex
           || paramIndex == miMonStatsOverlayParamIndex;
}

bool paramIsChannelPicker (const int paramIndex)
{
    return paramIndex == miBadChannelsParamIndex;
}

juce::Rectangle<int> toggleBounds (const BuilderGraph::Node&, int) { return {}; }

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (node.collapsed)
        return result;
    if (! isManualInterpolationToolNode (node) && ! isManualInterpolationTopoMonitorToolNode (node))
        return result;

    const int last = isManualInterpolationTopoMonitorToolNode (node) ? miMonLastParamIndex : miLastParamIndex;
    for (int i = 0; i <= last; ++i)
    {
        if (! BuilderGraph::paramControlBounds (node, i).contains (p))
            continue;
        result.paramIndex = i;
        if (paramIsChannelPicker (i))
            result.kind = BuilderGraph::NotchParamHitKind::dropdown;
        else if (paramIsToggle (i))
            result.kind = BuilderGraph::NotchParamHitKind::dropdown;
        else if (BuilderParamUi::tryAssignParamControlHit (result, node, i, p, false))
            return result;
        return result;
    }
    return result;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (isManualInterpolationTopoMonitorToolNode (node))
    {
        switch (paramIndex)
        {
            case miMonPreferPngParamIndex:
                node.toolInstance.zeroPhase = ! node.toolInstance.zeroPhase;
                break;
            case miMonStatsOverlayParamIndex:
                node.toolInstance.linked = ! node.toolInstance.linked;
                break;
            case miMonZoomParamIndex:
            {
                int z = juce::jmax (50, (int) std::lround (node.toolInstance.gain));
                z = juce::jlimit (50, 400, z + (next ? 10 : -10));
                node.toolInstance.gain = (float) z;
                break;
            }
            default:
                break;
        }
        syncManualInterpolationTopoMonitorNodeState (node);
        return;
    }

    switch (paramIndex)
    {
        case miInterpolateEpochsParamIndex:
            setInterpolateEpochs (node, ! interpolateEpochs (node));
            break;
        case miIgnoreMissingParamIndex:
            setIgnoreMissing (node, ! ignoreMissing (node));
            break;
        case miPlotTopoParamIndex:
            setPlotTopo (node, ! plotTopo (node));
            break;
        default:
            break;
    }
    syncManualInterpolationNodeState (node);
}

int manualInterpolationPlotAreaHeight() { return 200; }

int manualInterpolationParamsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < paramRowCount (node); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

int manualInterpolationBodyPlotHeight (const BuilderGraph::Node& node)
{
    return manualInterpolationParamsPixelHeight (node) + manualInterpolationPlotAreaHeight();
}
} // namespace BuilderGraphManualInterpolation
