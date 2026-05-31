#include "BuilderGraphDataset.h"
#include "BuilderParamUi.h"

namespace BuilderGraphDataset
{
namespace
{
constexpr const char* kModeLabels[] = { "Per file (Independent)", "Pooled (Merged Dataset)" };

ProcessingMode modeFromIndex (const int idx)
{
    return idx <= 0 ? ProcessingMode::perFile : ProcessingMode::pooled;
}

int indexFromMode (const ProcessingMode mode)
{
    return mode == ProcessingMode::pooled ? 1 : 0;
}
} // namespace

bool isPooledMode (const BuilderGraph::Node& node)
{
    return node.kind == BuilderGraph::NodeKind::dataset && node.datasetProcessingMode == 1;
}

ProcessingMode processingMode (const BuilderGraph::Node& node)
{
    return node.datasetProcessingMode == 1 ? ProcessingMode::pooled : ProcessingMode::perFile;
}

juce::String processingModeLabel (const BuilderGraph::Node& node)
{
    const int idx = juce::jlimit (0, 1, node.datasetProcessingMode);
    return kModeLabels[idx];
}

juce::StringArray processingModeChoices()
{
    return { kModeLabels[0], kModeLabels[1] };
}

void setProcessingMode (BuilderGraph::Node& node, const ProcessingMode mode)
{
    if (node.kind != BuilderGraph::NodeKind::dataset)
        return;
    node.datasetProcessingMode = indexFromMode (mode);
}

void stepProcessingMode (BuilderGraph::Node& node, const bool next)
{
    if (node.kind != BuilderGraph::NodeKind::dataset)
        return;
    int idx = juce::jlimit (0, 1, node.datasetProcessingMode);
    idx = next ? juce::jmin (1, idx + 1) : juce::jmax (0, idx - 1);
    node.datasetProcessingMode = idx;
}

bool paramIsDropdown (const int paramIndex)
{
    return paramIndex == kProcessingModeParamIndex;
}

juce::String paramLabel (const int paramIndex)
{
    switch (paramIndex)
    {
        case 0: return "Processing Mode";
        case 1: return "folder";
        case 2: return "files";
        case 3: return "batch";
        case 4: return "last_run";
        default: return {};
    }
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::dataset)
        return {};

    const juce::String folderLabel = node.title.isNotEmpty() ? node.title : "Dataset";
    const juce::String filesLabel = juce::String ((int) node.datasetRecordingIndices.size()) + " files";
    const juce::String runLabel = node.datasetLastRunSummary.isNotEmpty()
                                      ? node.datasetLastRunSummary
                                      : "Not run yet";
    const juce::String okLabel = (node.datasetBatchSucceeded > 0 || node.datasetBatchFailed > 0)
                                     ? (juce::String (node.datasetBatchSucceeded) + " ok / "
                                        + juce::String (node.datasetBatchFailed) + " fail")
                                     : "-";

    return { { "Processing Mode", processingModeLabel (node) },
             { "folder", folderLabel },
             { "files", filesLabel },
             { "batch", runLabel },
             { "last_run", okLabel } };
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (node.kind != BuilderGraph::NodeKind::dataset)
        return hit;

    for (int i = 0; i < kParamRowCount; ++i)
    {
        if (! BuilderGraph::paramRowBounds (node, i).contains (p))
            continue;

        hit.paramIndex = i;
        if (paramIsDropdown (i))
            hit.kind = BuilderGraph::NotchParamHitKind::dropdown;
        return hit;
    }
    return hit;
}
} // namespace BuilderGraphDataset
