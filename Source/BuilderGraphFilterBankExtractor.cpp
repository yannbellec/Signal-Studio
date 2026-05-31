#include "BuilderGraphFilterBankExtractor.h"
#include "BuilderGraphMlPorts.h"
#include "BuilderParamUi.h"

namespace BuilderGraphFilterBankExtractor
{
namespace
{
constexpr int kBandsText = 0;
constexpr int kFilterDesign = 1;
constexpr int kFilterOrder = 2;
constexpr int kLast = 2;

const char* kDesigns[] = { "Butterworth", "Chebyshev", "FIR" };
constexpr int kDesignCount = 3;
} // namespace

bool isFilterBankExtractorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("FILTER BANK EXTRACTOR"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("MlFilterBankExtractor"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Filter Bank"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("filter-bank-extractor");
}

bool acceptsMlDataInput (const BuilderGraph::Node& node) { return isFilterBankExtractorToolNode (node); }
bool acceptsEpochsInput (const BuilderGraph::Node& node) { return isFilterBankExtractorToolNode (node); }
bool canEmitMlDataOut (const BuilderGraph::Node& node) { return isFilterBankExtractorToolNode (node); }

void syncNodeState (BuilderGraph::Node& node)
{
    if (! isFilterBankExtractorToolNode (node))
        return;
    node.builtinId = "FILTER BANK EXTRACTOR";
    node.toolInstance.name = "Filter Bank Extractor";
    node.toolInstance.filterType = "MlFilterBankExtractor";
    if (node.fbBandsText.isEmpty())
        node.fbBandsText = "4-8, 8-12, 12-16, 16-20, 20-24, 24-28, 28-32";
    node.fbFilterDesign = juce::jlimit (0, kDesignCount - 1, node.fbFilterDesign);
    node.fbFilterOrder = juce::jlimit (2, 12, node.fbFilterOrder > 0 ? node.fbFilterOrder : 4);
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isFilterBankExtractorToolNode (node))
        return {};
    juce::String bands = node.fbBandsText;
    if (bands.length() > 42)
        bands = bands.substring (0, 39) + "...";
    return {
        { paramLabel (kBandsText), bands },
        { paramLabel (kFilterDesign), kDesigns[juce::jlimit (0, kDesignCount - 1, node.fbFilterDesign)] },
        { paramLabel (kFilterOrder), juce::String (node.fbFilterOrder) },
    };
}

int paramRowCount (const BuilderGraph::Node& node) { return isFilterBankExtractorToolNode (node) ? kLast + 1 : 0; }

juce::String paramLabel (const int i)
{
    if (i == kBandsText) return "Frequency Bands (Hz)";
    if (i == kFilterDesign) return "Filter Design";
    if (i == kFilterOrder) return "Filter Order";
    return {};
}

bool paramIsCycle (const int i) { return i == kFilterDesign; }
bool paramIsTextField (const int i) { return i == kBandsText; }
bool paramSliderEnabled (const int i) { return i == kFilterOrder; }

float sliderNormalised (const BuilderGraph::Node& node, const int i)
{
    if (i == kFilterOrder)
        return (float) (node.fbFilterOrder - 2) / 10.0f;
    return 0.5f;
}

void setSliderFromNormalised (BuilderGraph::Node& node, const int i, const float t)
{
    if (i == kFilterOrder)
        node.fbFilterOrder = 2 + (int) std::lround (juce::jlimit (0.0f, 1.0f, t) * 10.0f);
    node.mlArtifactPath.clear();
}

void setBandsText (BuilderGraph::Node& node, const juce::String& text)
{
    node.fbBandsText = text;
    node.mlArtifactPath.clear();
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (paramIndex == kFilterDesign)
        node.fbFilterDesign = next ? (node.fbFilterDesign + 1) % kDesignCount
                                   : (node.fbFilterDesign + kDesignCount - 1) % kDesignCount;
    else if (paramIndex == kFilterOrder)
        node.fbFilterOrder = next ? juce::jmin (12, node.fbFilterOrder + 1) : juce::jmax (2, node.fbFilterOrder - 1);
    node.mlArtifactPath.clear();
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (! isFilterBankExtractorToolNode (node) || node.collapsed)
        return hit;
    for (int i = 0; i <= kLast; ++i)
    {
        if (paramSliderEnabled (i) && BuilderGraph::paramControlBounds (node, i).contains (p))
        {
            hit.paramIndex = i;
            hit.kind = BuilderGraph::NotchParamHitKind::slider;
            return hit;
        }
        if (paramIsCycle (i) && BuilderParamUi::tryAssignParamControlHit (hit, node, i, p, true))
            return hit;
        if (paramIsTextField (i) && BuilderGraph::paramControlBounds (node, i).contains (p))
        {
            hit.paramIndex = i;
            hit.kind = BuilderGraph::NotchParamHitKind::textField;
            return hit;
        }
    }
    return hit;
}

juce::Point<int> dataInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    return BuilderGraphMlPorts::leftPortAtRow (node, 0, BuilderGraphMlPorts::computeBand (node, 1, 1, recording));
}
juce::Point<int> dataOutPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    return BuilderGraphMlPorts::rightPortAtRow (node, 0, BuilderGraphMlPorts::computeBand (node, 1, 1, recording));
}
} // namespace BuilderGraphFilterBankExtractor
