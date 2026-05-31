#include "BuilderGraphChannelMath.h"
#include "BuilderParamUi.h"
#include "BuilderGraphReject.h"

namespace BuilderGraphChannelMath
{
namespace
{
bool pathMatches (const BuilderGraph::Node& node, const char* segment)
{
    return node.sbuilderPath.containsIgnoreCase (segment);
}

const juce::StringArray& targetTagPresets()
{
    static const juce::StringArray presets {
        "target", "Cible", "cible", "1", "A", "stimulus", "oddball"
    };
    return presets;
}

const juce::StringArray& standardTagPresets()
{
    static const juce::StringArray presets {
        "standard", "Standard", "2", "B", "frequent", "control"
    };
    return presets;
}

juce::String stepTagInList (const juce::String& tag, const bool next, const juce::StringArray& presets)
{
    int idx = presets.indexOf (tag, true);
    if (idx < 0)
        idx = 0;
    idx = next ? (idx + 1) % presets.size() : (idx + presets.size() - 1) % presets.size();
    return presets[idx];
}
} // namespace

void readEventTags (const BuilderGraph::Node& node, juce::String& target, juce::String& standard)
{
    const auto csv = node.toolInstance.polyBandFreqCsv.trim();
    if (csv.isEmpty())
    {
        target = "target";
        standard = "standard";
        return;
    }
    const auto parts = juce::StringArray::fromTokens (csv, "|", "");
    target = parts.size() > 0 ? parts[0].trim() : "target";
    standard = parts.size() > 1 ? parts[1].trim() : "standard";
}

void writeEventTags (BuilderGraph::Node& node, const juce::String& target, const juce::String& standard)
{
    node.toolInstance.polyBandFreqCsv = target.trim() + "|" + standard.trim();
}

bool isChannelMathToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("CHANNEL MATH")
        || node.builtinId.equalsIgnoreCase ("CHANNEL_MATH")
        || node.builtinId.equalsIgnoreCase ("WAVE DIFFERENCE")
        || node.builtinId.equalsIgnoreCase ("DIFFERENCE WAVES"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Channel Math")
        || node.toolInstance.name.containsIgnoreCase ("Difference"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("ChannelMath"))
        return true;
    return pathMatches (node, "reject/channel-math");
}

bool isChannelMathJointMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("CHANNEL MATH JOINT")
        || node.builtinId.equalsIgnoreCase ("CHANNEL MATH MONITOR")
        || node.builtinId.equalsIgnoreCase ("WAVE DIFF MONITOR"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Channel Math Joint")
        || node.toolInstance.name.containsIgnoreCase ("Difference Monitor"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("ChannelMathJointMonitor"))
        return true;
    return pathMatches (node, "channel-math-joint-monitor");
}

void syncChannelMathNodeState (BuilderGraph::Node& node)
{
    if (! isChannelMathToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "CHANNEL MATH";
    node.toolInstance.name = "Channel Math (Wave Diff)";
    node.toolInstance.filterType = "ChannelMath";
    node.toolInstance.order = 14;
    juce::String t, s;
    readEventTags (node, t, s);
    writeEventTags (node, t, s);
    if (node.toolInstance.gain < 1.0f)
        node.toolInstance.gain = 5.0f;
    node.toolInstance.linked = true;
    node.toolInstance.solo = true;
}

void syncChannelMathJointMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isChannelMathJointMonitorToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "CHANNEL MATH JOINT";
    node.toolInstance.name = "CHANNEL MATH JOINT";
    node.toolInstance.filterType = "ChannelMathJointMonitor";
    if (node.toolInstance.order <= 0)
        node.toolInstance.order = 1;
    if (node.toolInstance.gain < 50.0f)
        node.toolInstance.gain = 100.0f;
    node.toolInstance.zeroPhase = true;
}

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph* graph)
{
    juce::DynamicObject::Ptr o (new juce::DynamicObject());
    if (! isChannelMathToolNode (node))
        return juce::var (o.get());

    juce::String target, standard;
    readEventTags (node, target, standard);
    o->setProperty ("eventTarget", target);
    o->setProperty ("eventStandard", standard);
    o->setProperty ("minEpochs", minTrials (node));
    o->setProperty ("useCleanedEpochs", useCleanedEpochs (node));
    juce::ignoreUnused (graph);
    o->setProperty ("plotJoint", plotJoint (node));

    return juce::var (o.get());
}

int statusBannerHeight (const BuilderGraph::Node& node)
{
    return hasStatusBanner (node) ? 20 : 0;
}

bool hasStatusBanner (const BuilderGraph::Node& node)
{
    return isChannelMathToolNode (node)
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

void setRunStatus (BuilderGraph::Node& node,
                   const int epochsBefore,
                   const int epochsAfter,
                   const juce::String& extra)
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

void setChannelMathMonitorPath (BuilderGraph::Node& node,
                               const juce::File& jsonPath,
                               const juce::File& jointPngPath)
{
    node.rejectChannelMathMonitorJsonPath = jsonPath.getFullPathName();
    node.rejectChannelMathJointPngPath = jointPngPath.getFullPathName();
}

void clearChannelMathMonitorPaths (BuilderGraph::Node& node)
{
    node.rejectChannelMathMonitorJsonPath.clear();
    node.rejectChannelMathJointPngPath.clear();
}

void stepEventTarget (BuilderGraph::Node& node, const bool next)
{
    juce::String t, s;
    readEventTags (node, t, s);
    t = stepTagInList (t, next, targetTagPresets());
    writeEventTags (node, t, s);
}

void stepEventStandard (BuilderGraph::Node& node, const bool next)
{
    juce::String t, s;
    readEventTags (node, t, s);
    s = stepTagInList (s, next, standardTagPresets());
    writeEventTags (node, t, s);
}

int minTrials (const BuilderGraph::Node& node)
{
    return juce::jmax (1, (int) std::lround (node.toolInstance.gain));
}

void stepMinTrials (BuilderGraph::Node& node, const bool next)
{
    int v = minTrials (node) + (next ? 1 : -1);
    node.toolInstance.gain = (float) juce::jlimit (1, 500, v);
}

bool useCleanedEpochs (const BuilderGraph::Node& node)
{
    return node.toolInstance.linked;
}

void setUseCleanedEpochs (BuilderGraph::Node& node, const bool on)
{
    node.toolInstance.linked = on;
}

bool plotJoint (const BuilderGraph::Node& node)
{
    return node.toolInstance.solo;
}

void setPlotJoint (BuilderGraph::Node& node, const bool on)
{
    node.toolInstance.solo = on;
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (isChannelMathJointMonitorToolNode (node))
    {
        return {
            { paramLabel (cmMonZoomParamIndex), juce::String (juce::jmax (50, (int) std::lround (node.toolInstance.gain))) + "%" },
            { paramLabel (cmMonButterflyParamIndex), node.toolInstance.zeroPhase ? "On" : "Off" },
        };
    }

    juce::String target, standard;
    readEventTags (node, target, standard);
    return {
        { paramLabel (cmTargetParamIndex), target },
        { paramLabel (cmStandardParamIndex), standard },
        { paramLabel (cmMinTrialsParamIndex), juce::String (minTrials (node)) },
        { paramLabel (cmCleanEpochsParamIndex), useCleanedEpochs (node) ? "On" : "Off" },
        { paramLabel (cmPlotJointParamIndex), plotJoint (node) ? "On" : "Off" },
    };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    if (isChannelMathJointMonitorToolNode (node))
        return cmMonLastParamIndex + 1;
    if (isChannelMathToolNode (node))
        return cmLastParamIndex + 1;
    return 0;
}

juce::String paramLabel (const int paramIndex)
{
    if (paramIndex == cmTargetParamIndex)
        return "target";
    if (paramIndex == cmStandardParamIndex)
        return "standard";
    if (paramIndex == cmMinTrialsParamIndex)
        return "min epochs";
    if (paramIndex == cmCleanEpochsParamIndex)
        return "clean epochs";
    if (paramIndex == cmPlotJointParamIndex)
        return "plot joint";
    if (paramIndex == cmMonZoomParamIndex)
        return "zoom";
    if (paramIndex == cmMonButterflyParamIndex)
        return "butterfly";
    return {};
}

bool paramIsToggle (const int paramIndex)
{
    return paramIndex == cmCleanEpochsParamIndex || paramIndex == cmPlotJointParamIndex
           || paramIndex == cmMonButterflyParamIndex;
}

juce::Rectangle<int> toggleBounds (const BuilderGraph::Node&, int)
{
    return {};
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (node.collapsed)
        return result;
    if (! isChannelMathToolNode (node) && ! isChannelMathJointMonitorToolNode (node))
        return result;

    for (int i = 0; i <= (isChannelMathJointMonitorToolNode (node) ? cmMonLastParamIndex : cmLastParamIndex); ++i)
    {
        if (BuilderParamUi::tryAssignParamControlHit (result, node, i, p, paramIsToggle (i)))
            return result;
    }
    return result;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (isChannelMathJointMonitorToolNode (node))
    {
        if (paramIndex == cmMonZoomParamIndex)
        {
            int z = juce::jmax (50, (int) std::lround (node.toolInstance.gain));
            z = juce::jlimit (50, 400, z + (next ? 10 : -10));
            node.toolInstance.gain = (float) z;
        }
        else if (paramIndex == cmMonButterflyParamIndex)
            node.toolInstance.zeroPhase = ! node.toolInstance.zeroPhase;
        syncChannelMathJointMonitorNodeState (node);
        return;
    }

    switch (paramIndex)
    {
        case cmTargetParamIndex:
            stepEventTarget (node, next);
            break;
        case cmStandardParamIndex:
            stepEventStandard (node, next);
            break;
        case cmMinTrialsParamIndex:
            stepMinTrials (node, next);
            break;
        case cmCleanEpochsParamIndex:
            setUseCleanedEpochs (node, next);
            break;
        case cmPlotJointParamIndex:
            setPlotJoint (node, next);
            break;
        default:
            break;
    }
    syncChannelMathNodeState (node);
}

int channelMathPlotAreaHeight() { return 200; }

int channelMathParamsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < paramRowCount (node); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

int channelMathBodyPlotHeight (const BuilderGraph::Node& node)
{
    return channelMathParamsPixelHeight (node) + channelMathPlotAreaHeight();
}
} // namespace BuilderGraphChannelMath
