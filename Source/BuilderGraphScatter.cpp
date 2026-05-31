#include "BuilderParamUi.h"
#include "BuilderGraphScatter.h"
#include "BuilderStrings.h"

namespace
{
void readScatterTags (const BuilderGraph::Node& node, juce::String& tagA, juce::String& tagB)
{
    const auto csv = node.toolInstance.polyBandFreqCsv.trim();
    if (csv.isEmpty())
    {
        tagA = "1";
        tagB = "2";
        return;
    }
    const auto parts = juce::StringArray::fromTokens (csv, "|", "");
    tagA = parts.size() > 0 ? parts[0].trim() : "1";
    tagB = parts.size() > 1 ? parts[1].trim() : "2";
}

void writeScatterTags (BuilderGraph::Node& node, const juce::String& tagA, const juce::String& tagB)
{
    node.toolInstance.polyBandFreqCsv = tagA.trim() + "|" + tagB.trim();
}

const juce::StringArray& scatterTagPresets()
{
    static const juce::StringArray presets { "1", "2", "A", "B", "left", "right", "cue1", "cue2" };
    return presets;
}

juce::String stepScatterTag (const juce::String& tag, bool next)
{
    const auto& presets = scatterTagPresets();
    int idx = presets.indexOf (tag, true);
    if (idx < 0)
        idx = 0;
    idx = next ? (idx + 1) % presets.size() : (idx + presets.size() - 1) % presets.size();
    return presets[idx];
}

juce::String channelLabelAtUsableIndex (const std::vector<Recording::Channel>& channels, int usableIndex)
{
    std::vector<int> useIdx;
    for (int i = 0; i < (int) channels.size(); ++i)
    {
        if (channels[(size_t) i].excluded)
            continue;
        if (channels[(size_t) i].samples.size() < 8)
            continue;
        useIdx.push_back (i);
    }
    if (useIdx.empty())
        return "-";
    const int u = juce::jlimit (0, (int) useIdx.size() - 1, usableIndex);
    const auto& name = channels[(size_t) useIdx[(size_t) u]].name;
    return name.isEmpty() ? ("Ch " + juce::String (u + 1)) : name;
}
} // namespace

bool BuilderGraphScatter::isScatterMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("SCATTER MONITOR")
        || node.builtinId.equalsIgnoreCase ("SCATTER_MONITOR")
        || node.builtinId.equalsIgnoreCase ("POINT CLOUD MONITOR")
        || node.builtinId.equalsIgnoreCase ("FEATURE SCATTER"))
        return true;
    if (node.toolInstance.name.equalsIgnoreCase ("SCATTER MONITOR")
        || node.toolInstance.name.equalsIgnoreCase ("SCATTER_MONITOR")
        || node.toolInstance.name.containsIgnoreCase ("POINT CLOUD"))
        return true;
    if (node.sbuilderPath.containsIgnoreCase ("scatter-monitor")
        || node.sbuilderPath.containsIgnoreCase ("feature-scatter"))
        return true;
    return false;
}

int BuilderGraphScatter::scatterParamRowCount() { return scLastParamIndex + 1; }

int BuilderGraphScatter::scatterParamsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < scatterParamRowCount(); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

int BuilderGraphScatter::countUsableChannels (const std::vector<Recording::Channel>& channels)
{
    int n = 0;
    for (const auto& ch : channels)
    {
        if (ch.excluded || ch.samples.size() < 8)
            continue;
        ++n;
    }
    return n;
}

void BuilderGraphScatter::applyAutoAxesFromChannels (BuilderGraph::Node& node,
                                                     const std::vector<Recording::Channel>& channels)
{
    int ax = 0, ay = 1;
    juce::String lx, ly;
    BuilderScatterRenderer::resolveDefaultScatterAxes (channels, ax, ay, lx, ly);
    node.toolInstance.harmonics = ax;
    node.toolInstance.orderLow = ay;
}

void BuilderGraphScatter::syncScatterMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isScatterMonitorToolNode (node))
        return;

    if (node.builtinId.isEmpty())
        node.builtinId = "SCATTER MONITOR";
    node.toolInstance.name = "SCATTER MONITOR";
    if (node.toolInstance.filterType.isEmpty())
        node.toolInstance.filterType = "ScatterMonitor";
    if (node.toolInstance.order <= 0)
        node.toolInstance.order = 1;

    node.toolInstance.harmonics = juce::jmax (0, (int) std::lround (node.toolInstance.harmonics));
    node.toolInstance.orderLow = juce::jmax (0, (int) std::lround (node.toolInstance.orderLow));

    juce::String a, b;
    readScatterTags (node, a, b);
    writeScatterTags (node, a, b);
}

CspEngine::Params BuilderGraphScatter::cspParamsForMonitor (const BuilderGraph::Node& scatterNode,
                                                            const BuilderGraph& graph,
                                                            const std::vector<int>& toolChainFromEeg)
{
    CspEngine::Params params;
    bool foundCsp = false;
    for (const int toolId : toolChainFromEeg)
    {
        if (const auto* toolNode = graph.findNode (toolId))
        {
            if (BuilderGraph::isCspToolNode (*toolNode))
            {
                params = CspEngine::paramsFromToolInstance (toolNode->toolInstance);
                foundCsp = true;
            }
        }
    }

    if (! foundCsp)
    {
        params.nComponents = 4;
        params.epochLengthSec = 1.0f;
        params.epochOverlapPercent = 50.0f;
    }

    juce::String tagA, tagB;
    readScatterTags (scatterNode, tagA, tagB);
    params.classTagA = tagA;
    params.classTagB = tagB;
    return params;
}

BuilderScatterRenderer::RenderOptions BuilderGraphScatter::buildRenderOptions (
    const BuilderGraph::Node& scatterNode,
    const std::vector<Recording::Channel>& channels,
    const CspEngine::Params& cspParams)
{
    BuilderScatterRenderer::RenderOptions o;
    o.cspParams = cspParams;

    const int nUse = juce::jmax (1, countUsableChannels (channels));
    int ax = juce::jlimit (0, nUse - 1, (int) std::lround (scatterNode.toolInstance.harmonics));
    int ay = juce::jlimit (0, nUse - 1, (int) std::lround (scatterNode.toolInstance.orderLow));

    if (scatterNode.toolInstance.order != 0)
    {
        int dax = 0, day = 1;
        juce::String lx, ly;
        BuilderScatterRenderer::resolveDefaultScatterAxes (channels, dax, day, lx, ly);
        ax = dax;
        ay = day;
    }

    if (ax == ay && nUse >= 2)
        ay = (ax + 1) % nUse;

    o.axisChannelIndexX = ax;
    o.axisChannelIndexY = ay;
    o.log10Power = scatterNode.toolInstance.zeroPhase;
    o.showEllipses = scatterNode.toolInstance.solo;
    o.axisLabelX = channelLabelAtUsableIndex (channels, ax)
                     + (o.log10Power ? " log10(var)" : " var");
    o.axisLabelY = channelLabelAtUsableIndex (channels, ay)
                     + (o.log10Power ? " log10(var)" : " var");
    return o;
}

std::vector<std::pair<juce::String, juce::String>> BuilderGraphScatter::paramsRows (
    const BuilderGraph::Node& node,
    const std::vector<Recording::Channel>& channels)
{
    const int nUse = juce::jmax (1, countUsableChannels (channels));
    const int ax = juce::jlimit (0, nUse - 1, (int) std::lround (node.toolInstance.harmonics));
    const int ay = juce::jlimit (0, nUse - 1, (int) std::lround (node.toolInstance.orderLow));
    juce::String tagA, tagB;
    readScatterTags (node, tagA, tagB);

    return {
        { paramLabel (scAxisXParamIndex), channelLabelAtUsableIndex (channels, ax) },
        { paramLabel (scAxisYParamIndex), channelLabelAtUsableIndex (channels, ay) },
        { paramLabel (scFeatureParamIndex), node.toolInstance.zeroPhase ? "log10(var)" : "Variance" },
        { paramLabel (scEllipsesParamIndex),
          node.toolInstance.solo ? BuilderStrings::scatterOn() : BuilderStrings::scatterOff() },
        { paramLabel (scAutoAxesParamIndex),
          node.toolInstance.order != 0 ? BuilderStrings::scatterOn() : BuilderStrings::scatterOff() },
        { paramLabel (scTagAParamIndex), tagA },
        { paramLabel (scTagBParamIndex), tagB },
    };
}

juce::String BuilderGraphScatter::paramLabel (int paramIndex)
{
    static const char* labels[] = {
        "Axis X", "Axis Y", "Feature", "Ellipses", "Auto CSP", "Tag A", "Tag B"
    };
    return labels[juce::jlimit (0, scLastParamIndex, paramIndex)];
}

bool BuilderGraphScatter::paramIsToggle (int paramIndex)
{
    return paramIndex == scEllipsesParamIndex || paramIndex == scAutoAxesParamIndex;
}

bool BuilderGraphScatter::paramIsDropdown (int paramIndex)
{
    return paramIndex == scFeatureParamIndex;
}

juce::Rectangle<int> BuilderGraphScatter::toggleBounds (const BuilderGraph::Node& node, int paramIndex)
{
    const auto control = BuilderGraph::paramControlBounds (node, paramIndex);
    const int w = juce::jmin (BuilderGraph::carToggleTrackWidth, control.getWidth());
    const int h = juce::jmin (BuilderGraph::carToggleTrackHeight, control.getHeight());
    return { control.getX(), control.getCentreY() - h / 2, w, h };
}

BuilderGraph::NotchParamHitResult BuilderGraphScatter::findParamHit (const BuilderGraph::Node& node,
                                                                     juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (! isScatterMonitorToolNode (node) || node.collapsed)
        return result;

    for (int paramIndex = 0; paramIndex <= scLastParamIndex; ++paramIndex)
    {
        if (paramIsToggle (paramIndex))
        {
            if (toggleBounds (node, paramIndex).contains (p))
            {
                result.paramIndex = paramIndex;
                result.kind = BuilderGraph::NotchParamHitKind::toggle;
                return result;
            }
            continue;
        }

        if (BuilderParamUi::tryAssignParamControlHit (result, node, paramIndex, p, paramIsDropdown (paramIndex)))


            return result;
    }
    return result;
}

void BuilderGraphScatter::stepParam (BuilderGraph::Node& node,
                                      int paramIndex,
                                      bool next,
                                      const std::vector<Recording::Channel>& channels)
{
    const int nUse = juce::jmax (1, countUsableChannels (channels));
    juce::String tagA, tagB;
    readScatterTags (node, tagA, tagB);

    switch (paramIndex)
    {
        case scAxisXParamIndex:
        {
            int ax = juce::jlimit (0, nUse - 1, (int) std::lround (node.toolInstance.harmonics));
            ax = next ? (ax + 1) % nUse : (ax + nUse - 1) % nUse;
            node.toolInstance.harmonics = ax;
            node.toolInstance.order = 0;
            break;
        }
        case scAxisYParamIndex:
        {
            int ay = juce::jlimit (0, nUse - 1, (int) std::lround (node.toolInstance.orderLow));
            ay = next ? (ay + 1) % nUse : (ay + nUse - 1) % nUse;
            node.toolInstance.orderLow = ay;
            node.toolInstance.order = 0;
            break;
        }
        case scFeatureParamIndex:
            node.toolInstance.zeroPhase = ! node.toolInstance.zeroPhase;
            break;
        case scEllipsesParamIndex:
            node.toolInstance.solo = ! node.toolInstance.solo;
            break;
        case scAutoAxesParamIndex:
            node.toolInstance.order = node.toolInstance.order != 0 ? 0 : 1;
            if (node.toolInstance.order != 0)
                applyAutoAxesFromChannels (node, channels);
            break;
        case scTagAParamIndex:
            tagA = stepScatterTag (tagA, next);
            break;
        case scTagBParamIndex:
            tagB = stepScatterTag (tagB, next);
            break;
        default:
            break;
    }

    writeScatterTags (node, tagA, tagB);
    syncScatterMonitorNodeState (node);
}
