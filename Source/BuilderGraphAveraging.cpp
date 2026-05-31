#include "BuilderGraphAveraging.h"
#include "BuilderParamUi.h"
#include "BuilderGraphReject.h"

namespace BuilderGraphAveraging
{
namespace
{
bool pathMatches (const BuilderGraph::Node& node, const char* segment)
{
    return node.sbuilderPath.containsIgnoreCase (segment);
}

const juce::StringArray& eventTagPresets()
{
    static const juce::StringArray presets {
        "", "1", "2", "A", "B", "stimulus", "target", "response", "cue", "Cible"
    };
    return presets;
}

juce::String stepTagInList (const juce::String& tag, const bool next)
{
    const auto& presets = eventTagPresets();
    int idx = presets.indexOf (tag, true);
    if (idx < 0)
        idx = 0;
    idx = next ? (idx + 1) % presets.size() : (idx + presets.size() - 1) % presets.size();
    return presets[idx];
}
} // namespace

bool isAveragingToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("AVERAGING")
        || node.builtinId.equalsIgnoreCase ("ERP AVERAGE")
        || node.builtinId.equalsIgnoreCase ("EVOKED AVERAGE"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Averaging")
        && ! node.toolInstance.name.containsIgnoreCase ("Joint")
        && ! node.toolInstance.name.containsIgnoreCase ("Monitor"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("Averaging"))
        return true;
    return pathMatches (node, "reject/averaging");
}

bool isAveragingJointMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("AVERAGING JOINT")
        || node.builtinId.equalsIgnoreCase ("AVERAGING JOINT MONITOR")
        || node.builtinId.equalsIgnoreCase ("ERP JOINT"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Averaging Joint")
        || node.toolInstance.name.containsIgnoreCase ("Joint Monitor"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("AveragingJointMonitor"))
        return true;
    return pathMatches (node, "averaging-joint-monitor");
}

bool isAveragingPipelineToolNode (const BuilderGraph::Node& node)
{
    return isAveragingToolNode (node);
}

void syncAveragingNodeState (BuilderGraph::Node& node)
{
    if (! isAveragingToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "AVERAGING";
    node.toolInstance.name = "Averaging (Evoked)";
    node.toolInstance.filterType = "Averaging";
    node.toolInstance.order = 13;
    if (node.toolInstance.polyBandFreqCsv.isEmpty())
        node.toolInstance.polyBandFreqCsv = "target";
    if (node.toolInstance.gain < 1.0f)
        node.toolInstance.gain = 1.0f;
    node.toolInstance.linked = true;
    node.toolInstance.solo = true;
}

void syncAveragingJointMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isAveragingJointMonitorToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "AVERAGING JOINT";
    node.toolInstance.name = "AVERAGING JOINT";
    node.toolInstance.filterType = "AveragingJointMonitor";
    if (node.toolInstance.order <= 0)
        node.toolInstance.order = 1;
}

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph* graph)
{
    juce::DynamicObject::Ptr o (new juce::DynamicObject());
    if (! isAveragingToolNode (node))
        return juce::var (o.get());

    juce::ignoreUnused (graph);
    o->setProperty ("eventId", eventTag (node));
    o->setProperty ("minEpochs", minTrials (node));
    o->setProperty ("useCleanedEpochs", useCleanedEpochs (node));
    o->setProperty ("plotJoint", plotJoint (node));

    return juce::var (o.get());
}

int statusBannerHeight (const BuilderGraph::Node& node)
{
    return hasStatusBanner (node) ? 20 : 0;
}

bool hasStatusBanner (const BuilderGraph::Node& node)
{
    return isAveragingToolNode (node)
           && (node.rejectEpochsBefore >= 0 || node.rejectLastError.isNotEmpty());
}

juce::String statusBannerText (const BuilderGraph::Node& node)
{
    if (node.rejectLastError.isNotEmpty())
        return node.rejectLastError;
    if (node.rejectLastMessage.isNotEmpty())
        return node.rejectLastMessage;
    if (node.rejectEpochsAfter >= 0)
        return "Averaged " + juce::String (node.rejectEpochsAfter) + " epochs";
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

void setAveragingMonitorPath (BuilderGraph::Node& node,
                             const juce::File& jsonPath,
                             const juce::File& jointPngPath)
{
    node.rejectAveragingMonitorJsonPath = jsonPath.getFullPathName();
    node.rejectAveragingJointPngPath = jointPngPath.getFullPathName();
}

void clearAveragingMonitorPaths (BuilderGraph::Node& node)
{
    node.rejectAveragingMonitorJsonPath.clear();
    node.rejectAveragingJointPngPath.clear();
}

juce::String eventTag (const BuilderGraph::Node& node)
{
    return node.toolInstance.polyBandFreqCsv.trim();
}

void stepEventTag (BuilderGraph::Node& node, const bool next)
{
    node.toolInstance.polyBandFreqCsv = stepTagInList (eventTag (node), next);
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
    if (isAveragingJointMonitorToolNode (node))
    {
        return {
            { paramLabel (avgMonZoomParamIndex), juce::String (juce::jmax (50, (int) std::lround (node.toolInstance.gain))) + "%" },
            { paramLabel (avgMonShowSemParamIndex), node.toolInstance.zeroPhase ? "On" : "Off" },
        };
    }

    const auto tag = eventTag (node);
    return {
        { paramLabel (avgEventParamIndex), tag.isEmpty() ? juce::String ("(all)") : tag },
        { paramLabel (avgMinTrialsParamIndex), juce::String (minTrials (node)) },
        { paramLabel (avgCleanEpochsParamIndex), useCleanedEpochs (node) ? "On" : "Off" },
        { paramLabel (avgPlotJointParamIndex), plotJoint (node) ? "On" : "Off" },
    };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    if (isAveragingJointMonitorToolNode (node))
        return avgMonLastParamIndex + 1;
    if (isAveragingToolNode (node))
        return avgLastParamIndex + 1;
    return 0;
}

juce::String paramLabel (const int paramIndex)
{
    if (paramIndex == avgEventParamIndex)
        return "event";
    if (paramIndex == avgMinTrialsParamIndex)
        return "min epochs";
    if (paramIndex == avgCleanEpochsParamIndex)
        return "clean epochs";
    if (paramIndex == avgPlotJointParamIndex)
        return "plot joint";
    if (paramIndex == avgMonZoomParamIndex)
        return "zoom";
    if (paramIndex == avgMonShowSemParamIndex)
        return "butterfly";
    return {};
}

bool paramIsToggle (const int paramIndex)
{
    return paramIndex == avgCleanEpochsParamIndex || paramIndex == avgPlotJointParamIndex
           || paramIndex == avgMonShowSemParamIndex;
}

bool paramIsDropdown (int) { return false; }

juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    if (! paramIsToggle (paramIndex))
        return {};
    return BuilderGraph::paramControlBounds (node, paramIndex);
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (node.collapsed)
        return result;
    if (! isAveragingToolNode (node) && ! isAveragingJointMonitorToolNode (node))
        return result;

    for (int i = 0; i <= (isAveragingJointMonitorToolNode (node) ? avgMonLastParamIndex : avgLastParamIndex); ++i)
    {
        if (BuilderParamUi::tryAssignParamControlHit (result, node, i, p, paramIsToggle (i)))
            return result;
    }
    return result;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (isAveragingJointMonitorToolNode (node))
    {
        if (paramIndex == avgMonZoomParamIndex)
        {
            int z = juce::jmax (50, (int) std::lround (node.toolInstance.gain));
            z = juce::jlimit (50, 400, z + (next ? 10 : -10));
            node.toolInstance.gain = (float) z;
        }
        else if (paramIndex == avgMonShowSemParamIndex)
            node.toolInstance.zeroPhase = ! node.toolInstance.zeroPhase;
        syncAveragingJointMonitorNodeState (node);
        return;
    }

    switch (paramIndex)
    {
        case avgEventParamIndex:
            stepEventTag (node, next);
            break;
        case avgMinTrialsParamIndex:
            stepMinTrials (node, next);
            break;
        case avgCleanEpochsParamIndex:
            setUseCleanedEpochs (node, next);
            break;
        case avgPlotJointParamIndex:
            setPlotJoint (node, next);
            break;
        default:
            break;
    }
    syncAveragingNodeState (node);
}

int averagingPlotAreaHeight() { return 200; }

int averagingParamsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < paramRowCount (node); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

int averagingBodyPlotHeight (const BuilderGraph::Node& node)
{
    return averagingParamsPixelHeight (node) + averagingPlotAreaHeight();
}
} // namespace BuilderGraphAveraging
