#include "BuilderGraphDropChannels.h"
#include "BuilderParamUi.h"

namespace BuilderGraphDropChannels
{
namespace
{
bool pathMatches (const BuilderGraph::Node& node, const char* segment)
{
    return node.sbuilderPath.containsIgnoreCase (segment);
}

juce::StringArray splitDropCsv (const juce::String& csv)
{
    juce::StringArray parts;
    parts.addTokens (csv, "|", "");
    parts.trim();
    parts.removeEmptyStrings (true);
    return parts;
}

bool nameMatchesPreset (const juce::String& name, const int preset)
{
    const auto u = name.toUpperCase();
    if (preset == 1)
        return u.contains ("ECG") || u.contains ("EKG");
    if (preset == 2)
        return u.contains ("EMG");
    if (preset == 3)
        return u.contains ("EOG") || u.contains ("VEOG") || u.contains ("HEOG");
    if (preset == 4)
    {
        return u.contains ("ECG") || u.contains ("EKG") || u.contains ("EMG")
               || u.contains ("EOG") || u.contains ("STIM") || u.contains ("MISC");
    }
    return false;
}
} // namespace

bool isDropChannelsToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("DROP CHANNELS")
        || node.builtinId.equalsIgnoreCase ("DROP_CHANNELS")
        || node.builtinId.equalsIgnoreCase ("CHANNEL DROP"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Drop Channel"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("DropChannels"))
        return true;
    return pathMatches (node, "reject/drop-channels");
}

bool isDropChannelsSummaryMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("DROP CHANNELS MONITOR")
        || node.builtinId.equalsIgnoreCase ("CHANNEL DROP MONITOR"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Drop Channel")
        && node.toolInstance.name.containsIgnoreCase ("Monitor"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("DropChannelsMonitor"))
        return true;
    return pathMatches (node, "drop-channels-monitor");
}

void syncDropChannelsNodeState (BuilderGraph::Node& node)
{
    if (! isDropChannelsToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "DROP CHANNELS";
    node.toolInstance.name = "Drop Channels";
    node.toolInstance.filterType = "DropChannels";
    node.toolInstance.order = 11;
    node.toolInstance.linked = true;
    node.toolInstance.solo = true;
    node.toolInstance.zeroPhase = true;
    if (node.toolInstance.gain < 1.0f)
        node.toolInstance.gain = 1.0f;
}

void syncDropChannelsSummaryMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isDropChannelsSummaryMonitorToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "DROP CHANNELS MONITOR";
    node.toolInstance.name = "DROP CHANNELS MONITOR";
    node.toolInstance.filterType = "DropChannelsMonitor";
    if (node.toolInstance.order <= 0)
        node.toolInstance.order = 1;
    if (node.toolInstance.gain < 50.0f)
        node.toolInstance.gain = 100.0f;
    node.toolInstance.zeroPhase = true;
    node.toolInstance.linked = true;
}

juce::String channelDropCsv (const BuilderGraph::Node& node)
{
    return node.toolInstance.polyBandFreqCsv.trim();
}

void setChannelDropCsv (BuilderGraph::Node& node, const juce::String& csv)
{
    node.toolInstance.polyBandFreqCsv = csv.trim();
}

std::vector<juce::String> droppedChannelList (const BuilderGraph::Node& node)
{
    std::vector<juce::String> out;
    for (const auto& p : splitDropCsv (channelDropCsv (node)))
        out.push_back (p);
    return out;
}

bool isChannelDropped (const BuilderGraph::Node& node, const juce::String& name)
{
    return splitDropCsv (channelDropCsv (node)).indexOf (name, false, false) >= 0;
}

void toggleDroppedChannel (BuilderGraph::Node& node, const juce::String& name)
{
    auto parts = splitDropCsv (channelDropCsv (node));
    const int idx = parts.indexOf (name, false, false);
    if (idx >= 0)
        parts.remove (idx);
    else
        parts.add (name);
    setChannelDropCsv (node, parts.joinIntoString ("|"));
}

void applyPreset (BuilderGraph::Node& node, const int preset, const std::vector<juce::String>& availableNames)
{
    if (preset <= 0)
    {
        setChannelDropCsv (node, {});
        return;
    }
    juce::StringArray parts;
    for (const auto& n : availableNames)
        if (nameMatchesPreset (n, preset))
            parts.add (n);
    setChannelDropCsv (node, parts.joinIntoString ("|"));
}

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph*)
{
    juce::DynamicObject::Ptr o (new juce::DynamicObject());
    if (! isDropChannelsToolNode (node))
        return juce::var (o.get());

    juce::Array<juce::var> arr;
    for (const auto& ch : droppedChannelList (node))
        arr.add (ch);

    o->setProperty ("channelsToDrop", arr);
    o->setProperty ("dropEpochs", dropEpochs (node));
    o->setProperty ("ignoreMissing", ignoreMissing (node));
    o->setProperty ("minKeep", minKeep (node));
    o->setProperty ("plotSummary", plotSummary (node));
    return juce::var (o.get());
}

int statusBannerHeight (const BuilderGraph::Node& node)
{
    return hasStatusBanner (node) ? 20 : 0;
}

bool hasStatusBanner (const BuilderGraph::Node& node)
{
    return isDropChannelsToolNode (node)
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

void setDropChannelsMonitorPath (BuilderGraph::Node& node,
                                 const juce::File& jsonPath,
                                 const juce::File& summaryPngPath)
{
    node.rejectDropChannelsMonitorJsonPath = jsonPath.getFullPathName();
    node.rejectDropChannelsSummaryPngPath = summaryPngPath.getFullPathName();
}

void clearDropChannelsMonitorPaths (BuilderGraph::Node& node)
{
    node.rejectDropChannelsMonitorJsonPath.clear();
    node.rejectDropChannelsSummaryPngPath.clear();
}

bool dropEpochs (const BuilderGraph::Node& node) { return node.toolInstance.linked; }
void setDropEpochs (BuilderGraph::Node& node, const bool on) { node.toolInstance.linked = on; }
bool ignoreMissing (const BuilderGraph::Node& node) { return node.toolInstance.solo; }
void setIgnoreMissing (BuilderGraph::Node& node, const bool on) { node.toolInstance.solo = on; }

int minKeep (const BuilderGraph::Node& node)
{
    return juce::jmax (1, (int) std::lround (node.toolInstance.gain));
}

void stepMinKeep (BuilderGraph::Node& node, const bool next)
{
    node.toolInstance.gain = (float) juce::jlimit (1, 64, minKeep (node) + (next ? 1 : -1));
}

int presetIndex (const BuilderGraph::Node& node)
{
    return juce::jlimit (0, 4, node.toolInstance.order);
}

void stepPreset (BuilderGraph::Node& node, const bool next)
{
    node.toolInstance.order = next ? (presetIndex (node) + 1) % 5 : (presetIndex (node) + 4) % 5;
}

bool plotSummary (const BuilderGraph::Node& node) { return node.toolInstance.zeroPhase; }
void setPlotSummary (BuilderGraph::Node& node, const bool on) { node.toolInstance.zeroPhase = on; }

juce::String presetLabel (const int index)
{
    switch (index)
    {
        case 0: return "none";
        case 1: return "ECG/EKG";
        case 2: return "EMG";
        case 3: return "EOG";
        case 4: return "non-EEG";
        default: return {};
    }
}

juce::String channelsDisplaySummary (const BuilderGraph::Node& node)
{
    const auto list = droppedChannelList (node);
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
    if (isDropChannelsSummaryMonitorToolNode (node))
    {
        return {
            { paramLabel (dcMonPreferPngParamIndex), node.toolInstance.zeroPhase ? "On" : "Off" },
            { paramLabel (dcMonStatsOverlayParamIndex), node.toolInstance.linked ? "On" : "Off" },
            { paramLabel (dcMonZoomParamIndex), juce::String (juce::jmax (50, (int) std::lround (node.toolInstance.gain))) + "%" },
        };
    }

    return {
        { paramLabel (dcChannelsParamIndex), channelsDisplaySummary (node) },
        { paramLabel (dcDropEpochsParamIndex), dropEpochs (node) ? "On" : "Off" },
        { paramLabel (dcIgnoreMissingParamIndex), ignoreMissing (node) ? "On" : "Off" },
        { paramLabel (dcMinKeepParamIndex), juce::String (minKeep (node)) },
        { paramLabel (dcPresetParamIndex), presetLabel (presetIndex (node)) },
        { paramLabel (dcPlotSummaryParamIndex), plotSummary (node) ? "On" : "Off" },
    };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    if (isDropChannelsSummaryMonitorToolNode (node))
        return dcMonLastParamIndex + 1;
    if (isDropChannelsToolNode (node))
        return dcLastParamIndex + 1;
    return 0;
}

juce::String paramLabel (const int paramIndex)
{
    if (paramIndex == dcChannelsParamIndex)
        return "channels";
    if (paramIndex == dcDropEpochsParamIndex)
        return "drop epochs";
    if (paramIndex == dcIgnoreMissingParamIndex)
        return "ignore missing";
    if (paramIndex == dcMinKeepParamIndex)
        return "min keep";
    if (paramIndex == dcPresetParamIndex)
        return "preset";
    if (paramIndex == dcPlotSummaryParamIndex)
        return "summary plot";
    if (paramIndex == dcMonPreferPngParamIndex)
        return "use png";
    if (paramIndex == dcMonStatsOverlayParamIndex)
        return "stats";
    if (paramIndex == dcMonZoomParamIndex)
        return "zoom";
    return {};
}

bool paramIsToggle (const int paramIndex)
{
    return paramIndex == dcDropEpochsParamIndex || paramIndex == dcIgnoreMissingParamIndex
           || paramIndex == dcPlotSummaryParamIndex || paramIndex == dcMonPreferPngParamIndex
           || paramIndex == dcMonStatsOverlayParamIndex;
}

bool paramIsDropdown (const int paramIndex)
{
    return paramIndex == dcPresetParamIndex;
}

bool paramIsChannelPicker (const int paramIndex)
{
    return paramIndex == dcChannelsParamIndex;
}

juce::Rectangle<int> toggleBounds (const BuilderGraph::Node&, int) { return {}; }

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (node.collapsed)
        return result;
    if (! isDropChannelsToolNode (node) && ! isDropChannelsSummaryMonitorToolNode (node))
        return result;

    const int last = isDropChannelsSummaryMonitorToolNode (node) ? dcMonLastParamIndex : dcLastParamIndex;
    for (int i = 0; i <= last; ++i)
    {
        if (BuilderParamUi::tryAssignParamControlHit (result, node, i, p,
                                                      paramIsChannelPicker (i) || paramIsDropdown (i)
                                                          || paramIsToggle (i)))
            return result;
    }
    return result;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (isDropChannelsSummaryMonitorToolNode (node))
    {
        switch (paramIndex)
        {
            case dcMonPreferPngParamIndex:
                node.toolInstance.zeroPhase = ! node.toolInstance.zeroPhase;
                break;
            case dcMonStatsOverlayParamIndex:
                node.toolInstance.linked = ! node.toolInstance.linked;
                break;
            case dcMonZoomParamIndex:
            {
                int z = juce::jmax (50, (int) std::lround (node.toolInstance.gain));
                z = juce::jlimit (50, 400, z + (next ? 10 : -10));
                node.toolInstance.gain = (float) z;
                break;
            }
            default:
                break;
        }
        syncDropChannelsSummaryMonitorNodeState (node);
        return;
    }

    switch (paramIndex)
    {
        case dcDropEpochsParamIndex:
            setDropEpochs (node, ! dropEpochs (node));
            break;
        case dcIgnoreMissingParamIndex:
            setIgnoreMissing (node, ! ignoreMissing (node));
            break;
        case dcMinKeepParamIndex:
            stepMinKeep (node, next);
            break;
        case dcPresetParamIndex:
            stepPreset (node, next);
            break;
        case dcPlotSummaryParamIndex:
            setPlotSummary (node, ! plotSummary (node));
            break;
        default:
            break;
    }
    syncDropChannelsNodeState (node);
}

int dropChannelsPlotAreaHeight() { return 200; }

int dropChannelsParamsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < paramRowCount (node); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

int dropChannelsBodyPlotHeight (const BuilderGraph::Node& node)
{
    return dropChannelsParamsPixelHeight (node) + dropChannelsPlotAreaHeight();
}
} // namespace BuilderGraphDropChannels
