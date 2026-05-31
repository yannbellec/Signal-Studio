#include "BuilderGraphViewerInspectMonitor.h"
#include "BuilderGraphViewerInspect.h"
#include "BuilderGraphPsd.h"
#include "BuilderParamUi.h"

namespace BuilderGraphViewerInspectMonitor
{
namespace
{
constexpr int kTopoColormap = 0;
constexpr int kTopoContours = 1;
constexpr int kPsdFmax = 0;
constexpr int kPsdScale = 1;
constexpr int kPsdWindow = 2;

const char* colormapLabels[] = { "RdBu", "Viridis", "Hot" };

int topoLastIndex() { return kTopoContours; }
int psdLastIndex() { return kPsdWindow; }
} // namespace

int paramRowCount (const BuilderGraph::Node& node)
{
    if (! BuilderGraphViewerInspect::isDualPortInspectMonitor (node))
        return 0;
    if (BuilderGraphViewerInspect::isTopoInspectMonitor (node))
        return topoLastIndex() + 1;
    return psdLastIndex() + 1;
}

int paramsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < paramRowCount (node); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

void syncInspectMonitorNodeState (BuilderGraph::Node& node)
{
    if (! BuilderGraphViewerInspect::isDualPortInspectMonitor (node))
        return;
    if (node.viewerInspectContourCount < 0)
        node.viewerInspectContourCount = 6;
    node.viewerInspectContourCount = juce::jlimit (0, 12, node.viewerInspectContourCount);
    node.viewerInspectColormapIndex = juce::jlimit (0, 2, node.viewerInspectColormapIndex);
    BuilderGraphPsd::syncPsdMonitorNodeState (node);
}

void invalidatePlotCache (BuilderGraph::Node& node)
{
    node.viewerInspectJsonPath.clear();
    node.viewerInspectPlotPath.clear();
    node.viewerInspectLastError.clear();
}

juce::String colormapName (const BuilderGraph::Node& node)
{
    const int i = juce::jlimit (0, 2, node.viewerInspectColormapIndex);
    static const char* names[] = { "RdBu_r", "viridis", "hot" };
    return names[i];
}

int contourCount (const BuilderGraph::Node& node)
{
    return juce::jlimit (0, 12, node.viewerInspectContourCount);
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (BuilderGraphViewerInspect::isTopoInspectMonitor (node))
    {
        return {
            { paramLabel (node, kTopoColormap), colormapLabels[juce::jlimit (0, 2, node.viewerInspectColormapIndex)] },
            { paramLabel (node, kTopoContours), juce::String (contourCount (node)) },
        };
    }
    const auto o = BuilderGraphPsd::renderOptionsForNode (node);
    static const char* winLabels[] = { "Hann", "Hamming", "Blackman" };
    return {
        { paramLabel (node, kPsdFmax), juce::String ((int) std::lround (o.fMaxHz)) + " Hz" },
        { paramLabel (node, kPsdScale), o.scaleDb ? "dB" : "Linear" },
        { paramLabel (node, kPsdWindow), winLabels[juce::jlimit (0, 2, o.windowType)] },
    };
}

juce::String paramLabel (const BuilderGraph::Node& node, int paramIndex)
{
    if (BuilderGraphViewerInspect::isTopoInspectMonitor (node))
    {
        static const char* labels[] = { "Colormap", "Contours" };
        return labels[juce::jlimit (0, topoLastIndex(), paramIndex)];
    }
    static const char* labels[] = { "F max", "Scale", "Window" };
    return labels[juce::jlimit (0, psdLastIndex(), paramIndex)];
}

bool paramIsToggle (const BuilderGraph::Node&, int) { return false; }

bool paramIsDropdown (const BuilderGraph::Node& node, int paramIndex)
{
    if (BuilderGraphViewerInspect::isTopoInspectMonitor (node))
        return paramIndex == kTopoColormap;
    return paramIndex == kPsdScale || paramIndex == kPsdWindow;
}

juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex)
{
    const auto control = BuilderGraph::paramControlBounds (node, paramIndex);
    const int w = juce::jmin (BuilderGraph::carToggleTrackWidth, control.getWidth());
    const int h = juce::jmin (BuilderGraph::carToggleTrackHeight, control.getHeight());
    return { control.getX(), control.getCentreY() - h / 2, w, h };
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (! BuilderGraphViewerInspect::isDualPortInspectMonitor (node) || node.collapsed)
        return result;

    for (int i = 0; i < paramRowCount (node); ++i)
    {
        if (BuilderParamUi::tryAssignParamControlHit (result, node, i, p, paramIsDropdown (node, i)))
            return result;
    }
    return result;
}

void stepParam (BuilderGraph::Node& node, int paramIndex, bool next)
{
    if (BuilderGraphViewerInspect::isTopoInspectMonitor (node))
    {
        switch (paramIndex)
        {
            case kTopoColormap:
                node.viewerInspectColormapIndex = next ? (node.viewerInspectColormapIndex + 1) % 3
                                                      : (node.viewerInspectColormapIndex + 2) % 3;
                break;
            case kTopoContours:
                node.viewerInspectContourCount = juce::jlimit (
                    0, 12, node.viewerInspectContourCount + (next ? 1 : -1));
                break;
            default:
                break;
        }
    }
    else
    {
        switch (paramIndex)
        {
            case kPsdFmax:
                node.toolInstance.value = juce::jlimit (
                    10.0, 120.0,
                    (node.toolInstance.value > 0.0 ? node.toolInstance.value : 50.0) + (next ? 5.0 : -5.0));
                break;
            case kPsdScale:
                node.toolInstance.orderLow = (node.toolInstance.orderLow == 0) ? 1 : 0;
                break;
            case kPsdWindow:
            {
                int w = juce::jlimit (0, 2, (int) std::lround (node.toolInstance.gain));
                w = next ? (w + 1) % 3 : (w + 2) % 3;
                node.toolInstance.gain = (double) w;
                break;
            }
            default:
                break;
        }
        BuilderGraphPsd::syncPsdMonitorNodeState (node);
    }
    syncInspectMonitorNodeState (node);
    invalidatePlotCache (node);
}
} // namespace BuilderGraphViewerInspectMonitor
