#include "BuilderGraphBehavioralLinker.h"
#include "BuilderParamUi.h"
#include "Tools/EventMapper.h"
#include "Tools/LatencyShifter.h"

namespace BuilderGraphBehavioralLinker
{
namespace
{
int paramsBlockHeight (const BuilderGraph::Node& node)
{
    int h = statusBannerHeight (node);
    for (int i = 0; i < paramRowCount(); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

juce::StringArray buildLabelChoices (const std::vector<Recording::Marker>& markers)
{
    juce::StringArray choices;
    choices.add ("—");
    choices.addArray (BehavioralLinker::uniqueMarkerLabels (markers));
    return choices;
}

void stepChoice (juce::String& field, const juce::StringArray& choices, const bool next)
{
    if (choices.isEmpty())
        return;

    int idx = 0;
    for (int i = 0; i < choices.size(); ++i)
    {
        if (choices[i].equalsIgnoreCase (field) || (field.isEmpty() && choices[i] == "—"))
        {
            idx = i;
            break;
        }
    }

    idx = (idx + (next ? 1 : choices.size() - 1)) % choices.size();
    field = choices[idx] == "—" ? juce::String() : choices[idx];
}

juce::StringArray buildOutputNameChoices (const BuilderGraph::Node& node,
                                          const std::vector<Recording::Marker>& markers)
{
    juce::StringArray choices;
    const auto cfg = ruleConfig (node);
    choices.add (BehavioralLinker::defaultOutputNameForTrigger (cfg.eventTriggerA, cfg.conditionNot));
    choices.add (cfg.eventTriggerA.trim() + "_Reussite");
    choices.add (cfg.eventTriggerA.trim() + "_Success");
    choices.add (cfg.eventTriggerA.trim() + "_Omission");
    choices.add ("Cible_Reussite");
    choices.add ("Target_Success");
    choices.add ("Response_OK");

    if (node.behavioralLinkerOutputName.trim().isNotEmpty())
        choices.insert (0, node.behavioralLinkerOutputName.trim());

    juce::StringArray deduped;
    for (const auto& c : choices)
    {
        if (c.trim().isEmpty())
            continue;
        bool seen = false;
        for (const auto& d : deduped)
            if (d.equalsIgnoreCase (c))
                seen = true;
        if (! seen)
            deduped.add (c);
    }
    return deduped;
}

juce::String displayLabel (const juce::String& value, const juce::StringArray& known)
{
    if (value.trim().isEmpty())
        return "—";
    for (const auto& k : known)
        if (k.equalsIgnoreCase (value))
            return k;
    return value + " (?)";
}
} // namespace

int paramRowCount()
{
    return 9;
}

int statusBannerHeight (const BuilderGraph::Node& node)
{
    return hasStatusBanner (node) ? statusBannerHeightPx : 0;
}

bool hasStatusBanner (const BuilderGraph::Node& node)
{
    return node.behavioralLinkerLastCreatedCount >= 0;
}

juce::String statusBannerText (const BuilderGraph::Node& node)
{
    if (node.behavioralLinkerLastCreatedCount < 0)
        return {};

    const auto cfg = ruleConfig (node);
    const juce::String win = juce::String ((int) cfg.windowMinMs) + "–" + juce::String ((int) cfg.windowMaxMs) + " ms";

    if (node.behavioralLinkerLastCreatedCount == 0)
        return "0 meta-events (" + win + ")";
    if (node.behavioralLinkerLastCreatedCount == 1)
        return "1 meta-event created (" + win + ")";
    return juce::String (node.behavioralLinkerLastCreatedCount) + " meta-events created (" + win + ")";
}

juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node)
{
    if (! hasStatusBanner (node))
        return {};

    const int left = (int) std::floor (BuilderGraph::bodyContentLeftX (node));
    const int right = (int) std::ceil (BuilderGraph::bodyContentRightX (node));
    const int y = BuilderGraph::bodyContentStartY (node);
    return { left, y, juce::jmax (1, right - left), statusBannerHeightPx };
}

void setLastCreatedCount (BuilderGraph::Node& node, const int count)
{
    node.behavioralLinkerLastCreatedCount = juce::jmax (0, count);
}

void clearStatusBanner (BuilderGraph::Node& node)
{
    node.behavioralLinkerLastCreatedCount = -1;
}

bool visualizeOpen (const BuilderGraph::Node& node)
{
    return node.behavioralLinkerVisualizeOpen;
}

void setVisualizeOpen (BuilderGraph::Node& node, const bool open)
{
    node.behavioralLinkerVisualizeOpen = open;
}

void toggleVisualize (BuilderGraph::Node& node)
{
    node.behavioralLinkerVisualizeOpen = ! node.behavioralLinkerVisualizeOpen;
}

void setSanityBeforeMarkers (BuilderGraph::Node& node, const std::vector<Recording::Marker>& markers)
{
    node.behavioralLinkerSanityBeforeMarkersJson = EventMapper::markersToJson (markers);
}

std::vector<Recording::Marker> sanityBeforeMarkers (const BuilderGraph::Node& node)
{
    return EventMapper::markersFromJson (node.behavioralLinkerSanityBeforeMarkersJson);
}

int previewPlotAreaHeight (const BuilderGraph::Node& node)
{
    return visualizeOpen (node) ? previewPlotAreaHeightPx : 0;
}

juce::Rectangle<int> previewPlotAreaBounds (const BuilderGraph::Node& node)
{
    if (! visualizeOpen (node))
        return {};

    const int left = (int) std::floor (BuilderGraph::bodyContentLeftX (node));
    const int right = (int) std::ceil (BuilderGraph::bodyContentRightX (node));
    const int y = BuilderGraph::bodyContentStartY (node) + paramsBlockHeight (node);
    return { left, y, juce::jmax (1, right - left), previewPlotAreaHeightPx };
}

BehavioralLinker::RuleConfig ruleConfig (const BuilderGraph::Node& node)
{
    BehavioralLinker::RuleConfig cfg;
    cfg.eventTriggerA = node.behavioralLinkerEventA;
    cfg.eventConditionB = node.behavioralLinkerEventB;
    cfg.outputEventName = node.behavioralLinkerOutputName;
    cfg.windowMinMs = node.behavioralLinkerWindowMinMs;
    cfg.windowMaxMs = node.behavioralLinkerWindowMaxMs;
    cfg.placeAtTriggerA = node.behavioralLinkerConditionNot ? true : node.behavioralLinkerPlaceAtA;
    cfg.conditionNot = node.behavioralLinkerConditionNot;
    cfg.brainVisionTrim = node.behavioralLinkerBrainVisionTrim;
    cfg.replacePriorMetaWithSameName = true;
    return cfg;
}

void applyRuleConfig (BuilderGraph::Node& node, const BehavioralLinker::RuleConfig& config)
{
    node.behavioralLinkerEventA = config.eventTriggerA;
    node.behavioralLinkerEventB = config.eventConditionB;
    node.behavioralLinkerOutputName = config.outputEventName;
    node.behavioralLinkerWindowMinMs = config.windowMinMs;
    node.behavioralLinkerWindowMaxMs = config.windowMaxMs;
    node.behavioralLinkerConditionNot = config.conditionNot;
    node.behavioralLinkerBrainVisionTrim = config.brainVisionTrim;
    if (config.conditionNot)
        node.behavioralLinkerPlaceAtA = true;
    else
        node.behavioralLinkerPlaceAtA = config.placeAtTriggerA;
}

juce::String& eventTriggerA (BuilderGraph::Node& node)
{
    return node.behavioralLinkerEventA;
}

juce::String& eventConditionB (BuilderGraph::Node& node)
{
    return node.behavioralLinkerEventB;
}

juce::String& outputEventName (BuilderGraph::Node& node)
{
    return node.behavioralLinkerOutputName;
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node,
                                                                 const Recording* recording)
{
    juce::StringArray labels;
    if (recording != nullptr)
        labels = BehavioralLinker::uniqueMarkerLabels (recording->markers);

    const juce::String aDisp = displayLabel (node.behavioralLinkerEventA, labels);
    const juce::String bDisp = displayLabel (node.behavioralLinkerEventB, labels);
    const juce::String outDisp = node.behavioralLinkerOutputName.trim().isEmpty()
                                    ? "—"
                                    : node.behavioralLinkerOutputName.trim();

    const juce::String placeVal = node.behavioralLinkerConditionNot
                                      ? "Trigger A (NOT)"
                                      : (node.behavioralLinkerPlaceAtA ? "Trigger A" : "Condition B");

    return { { "Trigger A (, |)", aDisp },
             { "Condition B (, |)", bDisp },
             { "T min", juce::String ((int) node.behavioralLinkerWindowMinMs) + " ms" },
             { "T max", juce::String ((int) node.behavioralLinkerWindowMaxMs) + " ms" },
             { "Output", outDisp },
             { "Place at", placeVal },
             { "NOT", node.behavioralLinkerConditionNot ? "On" : "Off" },
             { "BV codes", node.behavioralLinkerBrainVisionTrim ? "On" : "Off" },
             { "Preview", visualizeOpen (node) ? "Hide rule plot" : "Show rule plot" } };
}

bool paramIsDropdown (const BuilderGraph::Node& node, const int paramIndex)
{
    if (paramIndex == placeAtParamIndex && node.behavioralLinkerConditionNot)
        return false;
    return paramIndex == triggerAParamIndex || paramIndex == conditionBParamIndex
           || paramIndex == placeAtParamIndex;
}

bool paramIsToggle (int paramIndex)
{
    return paramIndex == notToggleParamIndex || paramIndex == bvTrimToggleParamIndex;
}

bool paramIsPreviewButton (int paramIndex)
{
    return paramIndex == previewParamIndex;
}

bool paramIsStepper (int paramIndex)
{
    return paramIndex == windowMinParamIndex || paramIndex == windowMaxParamIndex
           || paramIndex == outputNameParamIndex;
}

juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex)
{
    const auto control = BuilderGraph::paramControlBounds (node, paramIndex);
    const int w = juce::jmin (44, control.getWidth());
    return { control.getRight() - w, control.getY(), w, control.getHeight() };
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (! BuilderGraph::isBehavioralLinkerToolNode (node))
        return result;

    for (int paramIndex = 0; paramIndex < paramRowCount(); ++paramIndex)
    {
        if (paramIndex == placeAtParamIndex && node.behavioralLinkerConditionNot)
            continue;

        if (paramIsToggle (paramIndex))
        {
            if (! toggleBounds (node, paramIndex).contains (p))
                continue;
            result.paramIndex = paramIndex;
            result.kind = BuilderGraph::NotchParamHitKind::toggle;
            return result;
        }

        if (paramIsPreviewButton (paramIndex))
        {
            if (! BuilderGraph::paramControlBounds (node, paramIndex).contains (p))
                continue;
            result.paramIndex = paramIndex;
            result.kind = BuilderGraph::NotchParamHitKind::dropdown;
            return result;
        }

        if (! BuilderGraph::paramControlBounds (node, paramIndex).contains (p))
            continue;

        if (BuilderParamUi::tryAssignParamControlHit (result, node, paramIndex, p, paramIsDropdown (node, paramIndex)))
            return result;
    }
    return result;
}

void stepParam (BuilderGraph::Node& node,
                const int paramIndex,
                const bool next,
                const std::vector<Recording::Marker>& markers)
{
    const auto choices = buildLabelChoices (markers);

    if (paramIndex == triggerAParamIndex)
    {
        stepChoice (eventTriggerA (node), choices, next);
        if (outputEventName (node).trim().isEmpty())
            outputEventName (node) = BehavioralLinker::defaultOutputNameForTrigger (
                eventTriggerA (node), node.behavioralLinkerConditionNot);
    }
    else if (paramIndex == conditionBParamIndex)
        stepChoice (eventConditionB (node), choices, next);
    else if (paramIndex == windowMinParamIndex)
    {
        node.behavioralLinkerWindowMinMs = juce::jlimit (0.0, 600000.0,
                                                         node.behavioralLinkerWindowMinMs
                                                             + (next ? 10.0 : -10.0));
        if (node.behavioralLinkerWindowMinMs > node.behavioralLinkerWindowMaxMs)
            node.behavioralLinkerWindowMaxMs = node.behavioralLinkerWindowMinMs;
    }
    else if (paramIndex == windowMaxParamIndex)
    {
        node.behavioralLinkerWindowMaxMs = juce::jlimit (0.0, 600000.0,
                                                         node.behavioralLinkerWindowMaxMs
                                                             + (next ? 10.0 : -10.0));
        if (node.behavioralLinkerWindowMaxMs < node.behavioralLinkerWindowMinMs)
            node.behavioralLinkerWindowMinMs = node.behavioralLinkerWindowMaxMs;
    }
    else if (paramIndex == outputNameParamIndex)
    {
        const auto outChoices = buildOutputNameChoices (node, markers);
        stepChoice (outputEventName (node), outChoices, next);
    }
    else if (paramIndex == placeAtParamIndex)
    {
        if (node.behavioralLinkerConditionNot)
            return;
        node.behavioralLinkerPlaceAtA = ! node.behavioralLinkerPlaceAtA;
    }
    else if (paramIndex == notToggleParamIndex)
    {
        node.behavioralLinkerConditionNot = ! node.behavioralLinkerConditionNot;
        if (node.behavioralLinkerConditionNot)
            node.behavioralLinkerPlaceAtA = true;
        if (outputEventName (node).trim().isEmpty()
            || outputEventName (node).containsIgnoreCase ("Success")
            || outputEventName (node).containsIgnoreCase ("Omission")
            || outputEventName (node).containsIgnoreCase ("Reussite"))
        {
            outputEventName (node) = BehavioralLinker::defaultOutputNameForTrigger (
                eventTriggerA (node), node.behavioralLinkerConditionNot);
        }
    }
    else if (paramIndex == bvTrimToggleParamIndex)
        node.behavioralLinkerBrainVisionTrim = ! node.behavioralLinkerBrainVisionTrim;
}

} // namespace BuilderGraphBehavioralLinker
