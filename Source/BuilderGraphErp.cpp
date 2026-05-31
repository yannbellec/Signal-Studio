#include "BuilderParamUi.h"
#include "BuilderGraphErp.h"
#include "BuilderStrings.h"

namespace
{
void readErpTags (const BuilderGraph::Node& node, juce::String& tagA, juce::String& tagB)
{
    const auto csv = node.toolInstance.polyBandFreqCsv.trim();
    if (csv.isEmpty())
    {
        tagA = "1";
        tagB = {};
        return;
    }
    const auto parts = juce::StringArray::fromTokens (csv, "|", "");
    tagA = parts.size() > 0 ? parts[0].trim() : "1";
    tagB = parts.size() > 1 ? parts[1].trim() : juce::String();
}

void writeErpTags (BuilderGraph::Node& node, const juce::String& tagA, const juce::String& tagB)
{
    node.toolInstance.polyBandFreqCsv = tagA.trim() + "|" + tagB.trim();
}

const juce::StringArray& erpTagAPresets()
{
    static const juce::StringArray presets { "", "1", "2", "A", "B", "stimulus", "target", "response", "cue" };
    return presets;
}

const juce::StringArray& erpTagBPresets()
{
    static const juce::StringArray presets { "", "1", "2", "A", "B", "stimulus", "target", "response", "cue" };
    return presets;
}

juce::String stepErpTagInList (const juce::String& tag, bool next, const juce::StringArray& presets)
{
    int idx = presets.indexOf (tag, true);
    if (idx < 0)
        idx = 0;
    idx = next ? (idx + 1) % presets.size() : (idx + presets.size() - 1) % presets.size();
    return presets[idx];
}
} // namespace

bool BuilderGraphErp::isErpMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("ERP MONITOR")
        || node.builtinId.equalsIgnoreCase ("ERP_MONITOR")
        || node.builtinId.equalsIgnoreCase ("ERP VIEWER")
        || node.builtinId.equalsIgnoreCase ("EVOKED POTENTIAL"))
        return true;
    if (node.toolInstance.name.equalsIgnoreCase ("ERP MONITOR")
        || node.toolInstance.name.equalsIgnoreCase ("ERP_MONITOR")
        || node.toolInstance.name.containsIgnoreCase ("EVOKED"))
        return true;
    if (node.sbuilderPath.containsIgnoreCase ("erp-monitor")
        || node.sbuilderPath.containsIgnoreCase ("evoked-potential"))
        return true;
    return false;
}

int BuilderGraphErp::erpParamRowCount() { return erpLastParamIndex + 1; }

int BuilderGraphErp::erpParamsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < erpParamRowCount(); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

void BuilderGraphErp::syncErpMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isErpMonitorToolNode (node))
        return;

    if (node.builtinId.isEmpty())
        node.builtinId = "ERP MONITOR";
    node.toolInstance.name = "ERP MONITOR";
    if (node.toolInstance.filterType.isEmpty())
        node.toolInstance.filterType = "ErpMonitor";
    if (node.toolInstance.order <= 0)
        node.toolInstance.order = 1;

    if (node.toolInstance.freqLow > 0.0f)
        node.toolInstance.freqLow = -200.0f;
    if (node.toolInstance.freqHigh < 50.0f)
        node.toolInstance.freqHigh = 800.0f;
    if (node.toolInstance.value > 0.0f)
        node.toolInstance.value = -200.0;
    if (node.toolInstance.q > 0.0f)
        node.toolInstance.q = 0.0f;
    if (node.toolInstance.gain < 0.0f)
        node.toolInstance.gain = 10.0f;
    if (node.toolInstance.order < 1)
        node.toolInstance.order = 5;

    juce::String a, b;
    readErpTags (node, a, b);
    writeErpTags (node, a, b);
}

BuilderErpRenderer::RenderOptions BuilderGraphErp::renderOptionsForNode (const BuilderGraph::Node& node)
{
    BuilderErpRenderer::RenderOptions o;
    o.tPreMs = node.toolInstance.freqLow <= 0.0f ? node.toolInstance.freqLow : -200.0f;
    o.tPostMs = node.toolInstance.freqHigh > 0.0f ? node.toolInstance.freqHigh : 800.0f;
    o.baselineStartMs = (float) (node.toolInstance.value <= 0.0 ? node.toolInstance.value : -200.0);
    o.baselineEndMs = node.toolInstance.q <= 0.0f ? node.toolInstance.q : 0.0f;
    juce::String tagA, tagB;
    readErpTags (node, tagA, tagB);
    o.eventTagA = tagA;
    o.eventTagB = tagB;
    o.allChannels = ! node.toolInstance.linked;
    o.channelIndex = juce::jmax (0, (int) std::lround (node.toolInstance.harmonics));
    o.smoothMs = node.toolInstance.gain >= 0.0f ? node.toolInstance.gain : 10.0f;
    o.minTrials = juce::jlimit (1, 100, node.toolInstance.order > 0 ? node.toolInstance.order : 5);
    o.showSemBand = node.toolInstance.solo;
    o.normalizeAmplitude = node.toolInstance.zeroPhase;
    o.overlayConditionB = tagB.trim().isNotEmpty();
    return o;
}

std::vector<std::pair<juce::String, juce::String>> BuilderGraphErp::paramsRows (const BuilderGraph::Node& node)
{
    const auto o = renderOptionsForNode (node);
    juce::String tagA, tagB;
    readErpTags (node, tagA, tagB);
    return {
        { paramLabel (erpTPreParamIndex), juce::String ((int) std::lround (o.tPreMs)) + " ms" },
        { paramLabel (erpTPostParamIndex), juce::String ((int) std::lround (o.tPostMs)) + " ms" },
        { paramLabel (erpBaseStartParamIndex), juce::String ((int) std::lround (o.baselineStartMs)) + " ms" },
        { paramLabel (erpBaseEndParamIndex), juce::String ((int) std::lround (o.baselineEndMs)) + " ms" },
        { paramLabel (erpTagAParamIndex), tagA.isEmpty() ? "(all)" : tagA },
        { paramLabel (erpTagBParamIndex), tagB.isEmpty() ? "(off)" : tagB },
        { paramLabel (erpChannelsParamIndex), o.allChannels ? "All" : "Single" },
        { paramLabel (erpChannelIndexParamIndex), juce::String (o.channelIndex + 1) },
        { paramLabel (erpSmoothParamIndex), juce::String ((int) std::lround (o.smoothMs)) + " ms" },
        { paramLabel (erpMinTrialsParamIndex), juce::String (o.minTrials) },
        { paramLabel (erpSemParamIndex), o.showSemBand ? BuilderStrings::erpOn() : BuilderStrings::erpOff() },
        { paramLabel (erpNormParamIndex), o.normalizeAmplitude ? BuilderStrings::erpOn() : BuilderStrings::erpOff() },
    };
}

juce::String BuilderGraphErp::paramLabel (int paramIndex)
{
    static const char* labels[] = {
        "T pre", "T post", "Base start", "Base end", "Tag A", "Tag B",
        "Channels", "Channel", "Smooth", "Min trials", "SEM", "Normalize"
    };
    return labels[juce::jlimit (0, erpLastParamIndex, paramIndex)];
}

bool BuilderGraphErp::paramIsToggle (int paramIndex)
{
    return paramIndex == erpSemParamIndex || paramIndex == erpNormParamIndex;
}

bool BuilderGraphErp::paramIsDropdown (int paramIndex)
{
    return paramIndex == erpChannelsParamIndex;
}

juce::Rectangle<int> BuilderGraphErp::toggleBounds (const BuilderGraph::Node& node, int paramIndex)
{
    const auto control = BuilderGraph::paramControlBounds (node, paramIndex);
    const int w = juce::jmin (BuilderGraph::carToggleTrackWidth, control.getWidth());
    const int h = juce::jmin (BuilderGraph::carToggleTrackHeight, control.getHeight());
    return { control.getX(), control.getCentreY() - h / 2, w, h };
}

BuilderGraph::NotchParamHitResult BuilderGraphErp::findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (! isErpMonitorToolNode (node) || node.collapsed)
        return result;

    for (int paramIndex = 0; paramIndex <= erpLastParamIndex; ++paramIndex)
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

void BuilderGraphErp::stepParam (BuilderGraph::Node& node, int paramIndex, bool next)
{
    juce::String tagA, tagB;
    readErpTags (node, tagA, tagB);

    switch (paramIndex)
    {
        case erpTPreParamIndex:
            node.toolInstance.freqLow = juce::jlimit (-2000.0f, -10.0f,
                                                      (node.toolInstance.freqLow <= 0.0f ? node.toolInstance.freqLow
                                                                                         : -200.0f)
                                                          + (next ? 10.0f : -10.0f));
            break;
        case erpTPostParamIndex:
            node.toolInstance.freqHigh = juce::jlimit (50.0f, 5000.0f,
                                                         (node.toolInstance.freqHigh > 0.0f ? node.toolInstance.freqHigh
                                                                                            : 800.0f)
                                                             + (next ? 50.0f : -50.0f));
            break;
        case erpBaseStartParamIndex:
            node.toolInstance.value = juce::jlimit (-2000.0, 0.0,
                                                    (node.toolInstance.value <= 0.0 ? node.toolInstance.value : -200.0)
                                                        + (next ? 10.0 : -10.0));
            break;
        case erpBaseEndParamIndex:
            node.toolInstance.q = juce::jlimit (-500.0f, 500.0f,
                                                (node.toolInstance.q <= 0.0f ? node.toolInstance.q : 0.0f)
                                                    + (next ? 10.0f : -10.0f));
            break;
        case erpTagAParamIndex:
            tagA = stepErpTagInList (tagA, next, erpTagAPresets());
            break;
        case erpTagBParamIndex:
            tagB = stepErpTagInList (tagB, next, erpTagBPresets());
            break;
        case erpChannelsParamIndex:
            node.toolInstance.linked = ! node.toolInstance.linked;
            break;
        case erpChannelIndexParamIndex:
        {
            const int cur = juce::jmax (0, (int) std::lround (node.toolInstance.harmonics));
            node.toolInstance.harmonics = juce::jmax (0, cur + (next ? 1 : -1));
            break;
        }
        case erpSmoothParamIndex:
            node.toolInstance.gain = juce::jlimit (0.0f, 80.0f,
                                                   (node.toolInstance.gain >= 0.0f ? node.toolInstance.gain : 10.0f)
                                                       + (next ? 5.0f : -5.0f));
            break;
        case erpMinTrialsParamIndex:
            node.toolInstance.order = juce::jlimit (1, 100,
                                                    (node.toolInstance.order > 0 ? node.toolInstance.order : 5)
                                                        + (next ? 1 : -1));
            break;
        case erpSemParamIndex:
            node.toolInstance.solo = ! node.toolInstance.solo;
            break;
        case erpNormParamIndex:
            node.toolInstance.zeroPhase = ! node.toolInstance.zeroPhase;
            break;
        default:
            break;
    }

    writeErpTags (node, tagA, tagB);
    syncErpMonitorNodeState (node);
}
