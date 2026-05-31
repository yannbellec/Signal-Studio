#include "BuilderParamUi.h"
#include "BuilderGraphExportData.h"

namespace BuilderGraphExportData
{
namespace
{
bool pathMatches (const BuilderGraph::Node& node, const char* segment)
{
    return node.sbuilderPath.containsIgnoreCase (segment);
}

const char* kFormats[] = { "csv", "edf", "eeglab", "fif" };
const char* kFormatLabels[] = { ".csv", ".edf", ".set (EEGLAB)", ".fif (MNE)" };
constexpr int kFormatCount = 4;
} // namespace

bool isExportDataToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("EXPORT DATA")
        || node.builtinId.equalsIgnoreCase ("EXPORT_DATA"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Export Data"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("ExportData"))
        return true;
    return pathMatches (node, "export-data");
}

bool isExportSummaryMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("EXPORT MONITOR")
        || node.builtinId.equalsIgnoreCase ("EXPORT DATA MONITOR"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Export")
        && node.toolInstance.name.containsIgnoreCase ("Monitor"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("ExportMonitor"))
        return true;
    return pathMatches (node, "export-monitor");
}

void syncExportDataNodeState (BuilderGraph::Node& node)
{
    if (! isExportDataToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "EXPORT DATA";
    node.toolInstance.name = "Export Data";
    node.toolInstance.filterType = "ExportData";
    node.toolInstance.order = juce::jlimit (0, kFormatCount - 1, node.toolInstance.order);
    node.toolInstance.linked = true;
    node.toolInstance.solo = true;
}

void syncExportSummaryMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isExportSummaryMonitorToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "EXPORT MONITOR";
    node.toolInstance.name = "EXPORT MONITOR";
    node.toolInstance.filterType = "ExportMonitor";
    if (node.toolInstance.order <= 0)
        node.toolInstance.order = 1;
    if (node.toolInstance.gain < 50.0f)
        node.toolInstance.gain = 100.0f;
    node.toolInstance.linked = true;
    node.toolInstance.zeroPhase = true;
}

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph*)
{
    juce::DynamicObject::Ptr o (new juce::DynamicObject());
    if (! isExportDataToolNode (node))
        return juce::var (o.get());

    o->setProperty ("format", kFormats[formatIndex (node)]);
    o->setProperty ("outputPath", outputPath (node));
    return juce::var (o.get());
}

int statusBannerHeight (const BuilderGraph::Node& node)
{
    return hasStatusBanner (node) ? 20 : 0;
}

bool hasStatusBanner (const BuilderGraph::Node& node)
{
    return isExportDataToolNode (node)
           && (node.rejectLastMessage.isNotEmpty() || node.rejectLastError.isNotEmpty());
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

void setRunStatus (BuilderGraph::Node& node, const juce::String& message)
{
    node.rejectLastError.clear();
    node.rejectLastMessage = message;
    node.rejectEpochsBefore = 1;
    node.rejectEpochsAfter = 1;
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

void setExportMonitorPath (BuilderGraph::Node& node, const juce::File& jsonPath)
{
    node.rejectExportMonitorJsonPath = jsonPath.getFullPathName();
}

void clearExportMonitorPaths (BuilderGraph::Node& node)
{
    node.rejectExportMonitorJsonPath.clear();
}

int formatIndex (const BuilderGraph::Node& node)
{
    return juce::jlimit (0, kFormatCount - 1, node.toolInstance.order);
}

void stepFormat (BuilderGraph::Node& node, const bool next)
{
    node.toolInstance.order = next ? (formatIndex (node) + 1) % kFormatCount
                                   : (formatIndex (node) + kFormatCount - 1) % kFormatCount;
}

juce::String formatLabel (const int index)
{
    const int i = juce::jlimit (0, kFormatCount - 1, index);
    return kFormatLabels[i];
}

juce::String formatExtension (const int index)
{
    const int i = juce::jlimit (0, kFormatCount - 1, index);
    switch (i)
    {
        case 0: return ".csv";
        case 1: return ".edf";
        case 2: return ".set";
        case 3: return ".fif";
        default: return ".fif";
    }
}

juce::String& outputPath (BuilderGraph::Node& node)
{
    return node.builderExportOutputPath;
}

juce::String outputPath (const BuilderGraph::Node& node)
{
    return node.builderExportOutputPath;
}

juce::String outputPathDisplay (const BuilderGraph::Node& node)
{
    const auto p = outputPath (node);
    if (p.isEmpty())
        return "Choose file...";
    return juce::File (p).getFileName();
}

void setOutputPath (BuilderGraph::Node& node, const juce::String& path)
{
    node.builderExportOutputPath = path;
    clearStatusBanner (node);
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (isExportSummaryMonitorToolNode (node))
    {
        return {
            { paramLabel (exMonStatsOverlayParamIndex), node.toolInstance.linked ? "On" : "Off" },
            { paramLabel (exMonZoomParamIndex), juce::String (juce::jmax (50, (int) std::lround (node.toolInstance.gain))) + "%" },
        };
    }

    return {
        { paramLabel (exFormatParamIndex), formatLabel (formatIndex (node)) },
        { paramLabel (exPathParamIndex), outputPathDisplay (node) },
    };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    if (isExportSummaryMonitorToolNode (node))
        return exMonLastParamIndex + 1;
    if (isExportDataToolNode (node))
        return exLastParamIndex + 1;
    return 0;
}

juce::String paramLabel (const int paramIndex)
{
    if (paramIndex == exFormatParamIndex)
        return "Format";
    if (paramIndex == exPathParamIndex)
        return "Path";
    if (paramIndex == exMonStatsOverlayParamIndex)
        return "summary";
    if (paramIndex == exMonZoomParamIndex)
        return "zoom";
    return {};
}

bool paramIsToggle (const int paramIndex)
{
    return paramIndex == exMonStatsOverlayParamIndex;
}

bool paramIsDropdown (const int paramIndex)
{
    return paramIndex == exFormatParamIndex;
}

bool paramIsBrowseButton (const int paramIndex)
{
    return paramIndex == exPathParamIndex;
}

juce::Rectangle<int> toggleBounds (const BuilderGraph::Node&, int) { return {}; }

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (node.collapsed)
        return result;
    if (! isExportDataToolNode (node) && ! isExportSummaryMonitorToolNode (node))
        return result;

    const int last = isExportSummaryMonitorToolNode (node) ? exMonLastParamIndex : exLastParamIndex;
    for (int i = 0; i <= last; ++i)
    {
        if (! BuilderGraph::paramControlBounds (node, i).contains (p))
            continue;
        result.paramIndex = i;
        if (paramIsBrowseButton (i) || paramIsDropdown (i))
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
    if (isExportSummaryMonitorToolNode (node))
    {
        switch (paramIndex)
        {
            case exMonStatsOverlayParamIndex:
                node.toolInstance.linked = ! node.toolInstance.linked;
                break;
            case exMonZoomParamIndex:
            {
                int z = juce::jmax (50, (int) std::lround (node.toolInstance.gain));
                z = juce::jlimit (50, 400, z + (next ? 10 : -10));
                node.toolInstance.gain = (float) z;
                break;
            }
            default:
                break;
        }
        syncExportSummaryMonitorNodeState (node);
        return;
    }

    if (paramIndex == exFormatParamIndex)
        stepFormat (node, next);
    syncExportDataNodeState (node);
}

int exportPlotAreaHeight() { return 200; }

int exportParamsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < paramRowCount (node); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

int exportBodyPlotHeight (const BuilderGraph::Node& node)
{
    return exportParamsPixelHeight (node) + exportPlotAreaHeight();
}
} // namespace BuilderGraphExportData
