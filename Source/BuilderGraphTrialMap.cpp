#include "BuilderParamUi.h"
#include "BuilderGraphTrialMap.h"
#include "BuilderStrings.h"

namespace
{
juce::String readTrialMapTag (const BuilderGraph::Node& node)
{
    const auto csv = node.toolInstance.polyBandFreqCsv.trim();
    if (csv.isEmpty())
        return "1";
    const auto parts = juce::StringArray::fromTokens (csv, "|", "");
    return parts.size() > 0 ? parts[0].trim() : juce::String();
}

void writeTrialMapTag (BuilderGraph::Node& node, const juce::String& tag)
{
    node.toolInstance.polyBandFreqCsv = tag.trim();
}

const juce::StringArray& trialMapTagPresets()
{
    static const juce::StringArray presets { "", "1", "2", "A", "B", "stimulus", "target", "response", "cue" };
    return presets;
}

juce::String stepTrialMapTag (const juce::String& tag, bool next)
{
    const auto& presets = trialMapTagPresets();
    int idx = presets.indexOf (tag, true);
    if (idx < 0)
        idx = 0;
    idx = next ? (idx + 1) % presets.size() : (idx + presets.size() - 1) % presets.size();
    return presets[idx];
}
} // namespace

bool BuilderGraphTrialMap::isTrialMapMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("TRIAL MAP")
        || node.builtinId.equalsIgnoreCase ("TRIAL_MAP")
        || node.builtinId.equalsIgnoreCase ("ERP IMAGE")
        || node.builtinId.equalsIgnoreCase ("ERP TRIAL MAP"))
        return true;
    if (node.toolInstance.name.equalsIgnoreCase ("TRIAL MAP")
        || node.toolInstance.name.containsIgnoreCase ("ERP IMAGE")
        || node.toolInstance.name.containsIgnoreCase ("CARTE DES ESSAIS")
        || node.toolInstance.name.containsIgnoreCase ("HEATMAP"))
        return true;
    if (node.sbuilderPath.containsIgnoreCase ("trial-map")
        || node.sbuilderPath.containsIgnoreCase ("erp-image")
        || node.sbuilderPath.containsIgnoreCase ("erp-trial"))
        return true;
    return false;
}

int BuilderGraphTrialMap::trialMapParamRowCount() { return tmLastParamIndex + 1; }

int BuilderGraphTrialMap::trialMapParamsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < trialMapParamRowCount(); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

void BuilderGraphTrialMap::syncTrialMapMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isTrialMapMonitorToolNode (node))
        return;

    if (node.builtinId.isEmpty())
        node.builtinId = "TRIAL MAP";
    node.toolInstance.name = "TRIAL MAP";
    if (node.toolInstance.filterType.isEmpty())
        node.toolInstance.filterType = "TrialMapMonitor";
    if (node.toolInstance.order <= 0)
        node.toolInstance.order = 1;

    if (node.toolInstance.freqLow > 0.0f)
        node.toolInstance.freqLow = -200.0f;
    if (node.toolInstance.freqHigh < 50.0f)
        node.toolInstance.freqHigh = 800.0f;
    if (node.toolInstance.value > 0.0)
        node.toolInstance.value = -200.0;
    if (node.toolInstance.q > 0.0f)
        node.toolInstance.q = 0.0f;
    node.toolInstance.orderLow = juce::jlimit (0, 1, (int) std::lround (node.toolInstance.orderLow));

    writeTrialMapTag (node, readTrialMapTag (node));
}

BuilderTrialMapRenderer::RenderOptions BuilderGraphTrialMap::renderOptionsForNode (const BuilderGraph::Node& node)
{
    BuilderTrialMapRenderer::RenderOptions o;
    o.tPreMs = node.toolInstance.freqLow <= 0.0f ? node.toolInstance.freqLow : -200.0f;
    o.tPostMs = node.toolInstance.freqHigh > 0.0f ? node.toolInstance.freqHigh : 800.0f;
    o.baselineStartMs = (float) (node.toolInstance.value <= 0.0 ? node.toolInstance.value : -200.0);
    o.baselineEndMs = node.toolInstance.q <= 0.0f ? node.toolInstance.q : 0.0f;
    o.eventTag = readTrialMapTag (node);
    o.allChannels = ! node.toolInstance.linked;
    o.channelIndex = juce::jmax (0, (int) std::lround (node.toolInstance.harmonics));
    o.colormapIndex = juce::jlimit (0, 1, (int) std::lround (node.toolInstance.orderLow));
    o.symmetricScale = node.toolInstance.solo;
    o.sortTrialsIndex = juce::jlimit (0, 1, (int) std::lround (node.toolInstance.gain));
    o.showMeanRow = node.toolInstance.zeroPhase;
    o.minTrials = juce::jmax (1, node.toolInstance.order > 0 ? node.toolInstance.order : 1);
    return o;
}

std::vector<std::pair<juce::String, juce::String>> BuilderGraphTrialMap::paramsRows (const BuilderGraph::Node& node)
{
    const auto o = renderOptionsForNode (node);
    const juce::String tag = readTrialMapTag (node);
    static const char* cmap[] = { "Red-Blue", "Jet" };
    static const char* sort[] = { "Order", "By peak" };
    return {
        { paramLabel (tmTPreParamIndex), juce::String ((int) std::lround (o.tPreMs)) + " ms" },
        { paramLabel (tmTPostParamIndex), juce::String ((int) std::lround (o.tPostMs)) + " ms" },
        { paramLabel (tmBaseStartParamIndex), juce::String ((int) std::lround (o.baselineStartMs)) + " ms" },
        { paramLabel (tmBaseEndParamIndex), juce::String ((int) std::lround (o.baselineEndMs)) + " ms" },
        { paramLabel (tmTagParamIndex), tag.isEmpty() ? "(all)" : tag },
        { paramLabel (tmChannelsParamIndex), o.allChannels ? "All" : "Single" },
        { paramLabel (tmChannelIndexParamIndex), juce::String (o.channelIndex + 1) },
        { paramLabel (tmColormapParamIndex), cmap[o.colormapIndex] },
        { paramLabel (tmScaleParamIndex), o.symmetricScale ? "Symmetric" : "Full" },
        { paramLabel (tmSortParamIndex), sort[o.sortTrialsIndex] },
        { paramLabel (tmMeanRowParamIndex), o.showMeanRow ? BuilderStrings::trialMapOn() : BuilderStrings::trialMapOff() },
    };
}

juce::String BuilderGraphTrialMap::paramLabel (int paramIndex)
{
    static const char* labels[] = {
        "T pre", "T post", "Base start", "Base end", "Tag", "Channels", "Channel",
        "Colormap", "Scale", "Sort", "Mean row"
    };
    return labels[juce::jlimit (0, tmLastParamIndex, paramIndex)];
}

bool BuilderGraphTrialMap::paramIsToggle (int paramIndex)
{
    return paramIndex == tmMeanRowParamIndex;
}

bool BuilderGraphTrialMap::paramIsDropdown (int paramIndex)
{
    return paramIndex == tmChannelsParamIndex || paramIndex == tmColormapParamIndex
           || paramIndex == tmScaleParamIndex || paramIndex == tmSortParamIndex;
}

juce::Rectangle<int> BuilderGraphTrialMap::toggleBounds (const BuilderGraph::Node& node, int paramIndex)
{
    const auto control = BuilderGraph::paramControlBounds (node, paramIndex);
    const int w = juce::jmin (BuilderGraph::carToggleTrackWidth, control.getWidth());
    const int h = juce::jmin (BuilderGraph::carToggleTrackHeight, control.getHeight());
    return { control.getX(), control.getCentreY() - h / 2, w, h };
}

BuilderGraph::NotchParamHitResult BuilderGraphTrialMap::findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (! isTrialMapMonitorToolNode (node) || node.collapsed)
        return result;

    for (int paramIndex = 0; paramIndex <= tmLastParamIndex; ++paramIndex)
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

void BuilderGraphTrialMap::stepParam (BuilderGraph::Node& node, int paramIndex, bool next)
{
    juce::String tag = readTrialMapTag (node);

    switch (paramIndex)
    {
        case tmTPreParamIndex:
            node.toolInstance.freqLow = juce::jlimit (-2000.0f, -10.0f,
                                                      (node.toolInstance.freqLow <= 0.0f ? node.toolInstance.freqLow
                                                                                         : -200.0f)
                                                          + (next ? 10.0f : -10.0f));
            break;
        case tmTPostParamIndex:
            node.toolInstance.freqHigh = juce::jlimit (50.0f, 5000.0f,
                                                         (node.toolInstance.freqHigh > 0.0f ? node.toolInstance.freqHigh
                                                                                            : 800.0f)
                                                             + (next ? 50.0f : -50.0f));
            break;
        case tmBaseStartParamIndex:
            node.toolInstance.value = juce::jlimit (-2000.0, 0.0,
                                                    (node.toolInstance.value <= 0.0 ? node.toolInstance.value : -200.0)
                                                        + (next ? 10.0 : -10.0));
            break;
        case tmBaseEndParamIndex:
            node.toolInstance.q = juce::jlimit (-500.0f, 500.0f,
                                                (node.toolInstance.q <= 0.0f ? node.toolInstance.q : 0.0f)
                                                    + (next ? 10.0f : -10.0f));
            break;
        case tmTagParamIndex:
            tag = stepTrialMapTag (tag, next);
            break;
        case tmChannelsParamIndex:
            node.toolInstance.linked = ! node.toolInstance.linked;
            break;
        case tmChannelIndexParamIndex:
        {
            const int cur = juce::jmax (0, (int) std::lround (node.toolInstance.harmonics));
            node.toolInstance.harmonics = juce::jmax (0, cur + (next ? 1 : -1));
            break;
        }
        case tmColormapParamIndex:
        {
            const int c = juce::jlimit (0, 1, (int) std::lround (node.toolInstance.orderLow));
            node.toolInstance.orderLow = (double) (c == 0 ? 1 : 0);
            break;
        }
        case tmScaleParamIndex:
            node.toolInstance.solo = ! node.toolInstance.solo;
            break;
        case tmSortParamIndex:
        {
            const int s = juce::jlimit (0, 1, (int) std::lround (node.toolInstance.gain));
            node.toolInstance.gain = (double) (s == 0 ? 1 : 0);
            break;
        }
        case tmMeanRowParamIndex:
            node.toolInstance.zeroPhase = ! node.toolInstance.zeroPhase;
            break;
        default:
            break;
    }

    writeTrialMapTag (node, tag);
    syncTrialMapMonitorNodeState (node);
}
