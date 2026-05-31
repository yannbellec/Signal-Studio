#include "BuilderParamUi.h"
#include "BuilderGraphPsd.h"
#include "BuilderStrings.h"

namespace
{
static const int kFftSizes[] { 256, 512, 1024, 2048, 4096 };
static constexpr int kFftSizeCount = 5;

int fftSizeAtIndex (int idx)
{
    return kFftSizes[juce::jlimit (0, kFftSizeCount - 1, idx)];
}

int fftSizeIndex (int size)
{
    int best = 0;
    int bestDiff = std::abs (size - kFftSizes[0]);
    for (int i = 1; i < kFftSizeCount; ++i)
    {
        const int d = std::abs (size - kFftSizes[i]);
        if (d < bestDiff)
        {
            bestDiff = d;
            best = i;
        }
    }
    return best;
}

const juce::StringArray& windowLabels()
{
    static const juce::StringArray labels { "Hann", "Hamming", "Blackman" };
    return labels;
}
} // namespace

bool BuilderGraphPsd::isPsdMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("PSD MONITOR")
        || node.builtinId.equalsIgnoreCase ("PSD_MONITOR")
        || node.builtinId.equalsIgnoreCase ("POWER SPECTRAL DENSITY"))
        return true;
    if (node.toolInstance.name.equalsIgnoreCase ("PSD MONITOR")
        || node.toolInstance.name.equalsIgnoreCase ("PSD_MONITOR")
        || node.toolInstance.name.containsIgnoreCase ("DENSIT")
        || node.toolInstance.name.containsIgnoreCase ("POWER SPECTRAL"))
        return true;
    if (node.sbuilderPath.containsIgnoreCase ("psd-monitor")
        || node.sbuilderPath.containsIgnoreCase ("power-spectral"))
        return true;
    return false;
}

int BuilderGraphPsd::psdParamRowCount() { return psdLastParamIndex + 1; }

int BuilderGraphPsd::psdParamsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < psdParamRowCount(); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

void BuilderGraphPsd::syncPsdMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isPsdMonitorToolNode (node))
        return;

    if (node.builtinId.isEmpty())
        node.builtinId = "PSD MONITOR";
    node.toolInstance.name = "PSD MONITOR";
    if (node.toolInstance.filterType.isEmpty())
        node.toolInstance.filterType = "PsdMonitor";
    if (node.toolInstance.order <= 0)
        node.toolInstance.order = 1;

    if (node.toolInstance.harmonics <= 0)
        node.toolInstance.harmonics = 1024;
    else
        node.toolInstance.harmonics = fftSizeAtIndex (fftSizeIndex (node.toolInstance.harmonics));

    node.toolInstance.freqHigh = juce::jlimit (0.0f, 90.0f,
                                               node.toolInstance.freqHigh >= 0.0f ? node.toolInstance.freqHigh : 50.0f);
    node.toolInstance.value = juce::jlimit (10.0, 250.0,
                                            node.toolInstance.value > 0.0 ? node.toolInstance.value : 80.0);
    node.toolInstance.gain = juce::jlimit (0, 2, (int) std::lround (node.toolInstance.gain));
    node.toolInstance.freqLow = juce::jmax (0.0f, node.toolInstance.freqLow);
}

BuilderPsdRenderer::RenderOptions BuilderGraphPsd::renderOptionsForNode (const BuilderGraph::Node& node)
{
    BuilderPsdRenderer::RenderOptions o;
    o.scaleDb = (node.toolInstance.orderLow == 0);
    o.allChannels = ! node.toolInstance.linked;
    o.channelIndex = juce::jmax (0, (int) std::lround (node.toolInstance.freqLow));
    o.fftSize = node.toolInstance.harmonics > 0 ? node.toolInstance.harmonics : 1024;
    o.overlapPercent = node.toolInstance.freqHigh >= 0.0f ? node.toolInstance.freqHigh : 50.0f;
    o.fMaxHz = (float) (node.toolInstance.value > 0.0 ? node.toolInstance.value : 80.0);
    o.windowType = juce::jlimit (0, 2, (int) std::lround (node.toolInstance.gain));
    o.aggregateMedian = node.toolInstance.zeroPhase;
    o.showLineNoiseMarkers = node.toolInstance.solo;
    return o;
}

std::vector<std::pair<juce::String, juce::String>> BuilderGraphPsd::paramsRows (const BuilderGraph::Node& node)
{
    const auto o = renderOptionsForNode (node);
    return {
        { paramLabel (psdScaleParamIndex),
          o.scaleDb ? "dB" : BuilderStrings::psdPowerUnitLinear() },
        { paramLabel (psdChannelsParamIndex), o.allChannels ? "All" : "Single" },
        { paramLabel (psdChannelIndexParamIndex), juce::String (o.channelIndex + 1) },
        { paramLabel (psdFftSizeParamIndex), juce::String (o.fftSize) },
        { paramLabel (psdOverlapParamIndex), juce::String ((int) std::lround (o.overlapPercent)) + " %" },
        { paramLabel (psdFmaxParamIndex), juce::String ((int) std::lround (o.fMaxHz)) + " Hz" },
        { paramLabel (psdWindowParamIndex), windowLabels()[o.windowType] },
        { paramLabel (psdAggregateParamIndex), o.aggregateMedian ? "Median" : "Mean" },
        { paramLabel (psdMarkersParamIndex),
          o.showLineNoiseMarkers ? BuilderStrings::psdOn() : BuilderStrings::psdOff() },
    };
}

juce::String BuilderGraphPsd::paramLabel (int paramIndex)
{
    static const char* labels[] = {
        "Scale", "Channels", "Channel", "FFT N", "Overlap", "F max", "Window", "Aggregate", "50/60 Hz"
    };
    return labels[juce::jlimit (0, psdLastParamIndex, paramIndex)];
}

bool BuilderGraphPsd::paramIsToggle (int paramIndex)
{
    return paramIndex == psdMarkersParamIndex;
}

bool BuilderGraphPsd::paramIsDropdown (int paramIndex)
{
    return paramIndex == psdScaleParamIndex || paramIndex == psdChannelsParamIndex
           || paramIndex == psdWindowParamIndex || paramIndex == psdAggregateParamIndex;
}

juce::Rectangle<int> BuilderGraphPsd::toggleBounds (const BuilderGraph::Node& node, int paramIndex)
{
    const auto control = BuilderGraph::paramControlBounds (node, paramIndex);
    const int w = juce::jmin (BuilderGraph::carToggleTrackWidth, control.getWidth());
    const int h = juce::jmin (BuilderGraph::carToggleTrackHeight, control.getHeight());
    return { control.getX(), control.getCentreY() - h / 2, w, h };
}

BuilderGraph::NotchParamHitResult BuilderGraphPsd::findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (! isPsdMonitorToolNode (node) || node.collapsed)
        return result;

    for (int paramIndex = 0; paramIndex <= psdLastParamIndex; ++paramIndex)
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

void BuilderGraphPsd::stepParam (BuilderGraph::Node& node, int paramIndex, bool next)
{
    switch (paramIndex)
    {
        case psdScaleParamIndex:
            node.toolInstance.orderLow = (node.toolInstance.orderLow == 0) ? 1 : 0;
            break;
        case psdChannelsParamIndex:
            node.toolInstance.linked = ! node.toolInstance.linked;
            break;
        case psdChannelIndexParamIndex:
        {
            const int cur = juce::jmax (0, (int) std::lround (node.toolInstance.freqLow));
            node.toolInstance.freqLow = (float) juce::jmax (0, cur + (next ? 1 : -1));
            break;
        }
        case psdFftSizeParamIndex:
        {
            int idx = fftSizeIndex (node.toolInstance.harmonics > 0 ? node.toolInstance.harmonics : 1024);
            idx = next ? juce::jmin (kFftSizeCount - 1, idx + 1) : juce::jmax (0, idx - 1);
            node.toolInstance.harmonics = fftSizeAtIndex (idx);
            break;
        }
        case psdOverlapParamIndex:
            node.toolInstance.freqHigh = juce::jlimit (0.0f, 90.0f,
                                                       (node.toolInstance.freqHigh >= 0.0f ? node.toolInstance.freqHigh
                                                                                           : 50.0f)
                                                           + (next ? 5.0f : -5.0f));
            break;
        case psdFmaxParamIndex:
            node.toolInstance.value = juce::jlimit (10.0, 250.0,
                                                    (node.toolInstance.value > 0.0 ? node.toolInstance.value : 80.0)
                                                        + (next ? 5.0 : -5.0));
            break;
        case psdWindowParamIndex:
        {
            int w = juce::jlimit (0, 2, (int) std::lround (node.toolInstance.gain));
            w = next ? (w + 1) % 3 : (w + 2) % 3;
            node.toolInstance.gain = (double) w;
            break;
        }
        case psdAggregateParamIndex:
            node.toolInstance.zeroPhase = ! node.toolInstance.zeroPhase;
            break;
        case psdMarkersParamIndex:
            node.toolInstance.solo = ! node.toolInstance.solo;
            break;
        default:
            break;
    }
    syncPsdMonitorNodeState (node);
}
