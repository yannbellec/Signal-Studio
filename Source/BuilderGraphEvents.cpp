#include "BuilderGraphEvents.h"
#include "BuilderStrings.h"
#include "Tools/EventsImporter.h"

namespace BuilderGraphEvents
{
int paramRowCount()
{
    return 3;
}

int importStatusBannerHeight (const BuilderGraph::Node& node)
{
    return hasImportConfirmation (node) ? importStatusBannerHeightPx : 0;
}

bool hasImportConfirmation (const BuilderGraph::Node& node)
{
    return node.eventsImportConfirmCount >= 0;
}

juce::String importConfirmationText (const BuilderGraph::Node& node)
{
    if (node.eventsImportConfirmCount < 0)
        return {};
    if (node.eventsImportConfirmCount == 0)
        return "Imported (no markers found)";
    if (node.eventsImportConfirmCount == 1)
        return "Imported 1 marker";
    return "Imported " + juce::String (node.eventsImportConfirmCount) + " markers";
}

juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node)
{
    if (! hasImportConfirmation (node))
        return {};

    const int left = (int) std::floor (BuilderGraph::bodyContentLeftX (node));
    const int right = (int) std::ceil (BuilderGraph::bodyContentRightX (node));
    const int y = BuilderGraph::bodyContentStartY (node);
    return { left, y, juce::jmax (1, right - left), importStatusBannerHeightPx };
}

void setImportSuccess (BuilderGraph::Node& node, int markerCount)
{
    node.eventsImportConfirmCount = juce::jmax (0, markerCount);
}

void clearImportConfirmation (BuilderGraph::Node& node)
{
    node.eventsImportConfirmCount = -1;
}

juce::String& externalMarkerPath (BuilderGraph::Node& node)
{
    return node.externalMarkerFilePath;
}

juce::String externalMarkerPath (const BuilderGraph::Node& node)
{
    return node.externalMarkerFilePath;
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node,
                                                                 const Recording* recording)
{
    juce::String sourceLabel = "—";
    if (recording != nullptr)
    {
        if (recording->sourceFilePath.isNotEmpty())
            sourceLabel = EventsImporter::sanitizeUiText (juce::File (recording->sourceFilePath).getFileName());
        else if (recording->fileName.isNotEmpty())
            sourceLabel = EventsImporter::sanitizeUiText (recording->fileName);
    }

    juce::String fileLabel = "—";
    const juce::String path = externalMarkerPath (node);
    if (path.isNotEmpty())
        fileLabel = EventsImporter::sanitizeUiText (juce::File (path).getFileName());

    return { { "EEG source", sourceLabel },
             { "Markers file", fileLabel },
             { "Import", "Choose file…" } };
}

bool paramIsImportButton (int paramIndex)
{
    return paramIndex == eventsImportParamIndex;
}

juce::Rectangle<int> importButtonBounds (const BuilderGraph::Node& node)
{
    return BuilderGraph::paramControlBounds (node, eventsImportParamIndex);
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (! BuilderGraph::isEventsReadToolNode (node))
        return result;

    if (importButtonBounds (node).contains (p))
    {
        result.paramIndex = eventsImportParamIndex;
        result.kind = BuilderGraph::NotchParamHitKind::dropdown;
    }
    return result;
}

} // namespace BuilderGraphEvents
