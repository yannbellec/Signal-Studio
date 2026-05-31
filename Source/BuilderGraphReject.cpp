#include "BuilderGraphReject.h"
#include "BuilderParamUi.h"
#include "BuilderGraphMneThresholdMonitor.h"
#include "BuilderGraphAveraging.h"
#include "BuilderGraphChannelMath.h"
#include "BuilderGraphPsdWelch.h"
#include "BuilderGraphMorletTfr.h"
#include "BuilderGraphResample.h"
#include "BuilderGraphDropChannels.h"
#include "BuilderGraphBaseline.h"
#include "BuilderGraphForwardModel.h"
#include "BuilderGraphSourceEstimate.h"
#include "BuilderGraphClusterPermutation.h"
#include "BuilderGraphConcatenate.h"
#include "BuilderGraphExportData.h"
#include "BuilderGraphManualInterpolation.h"
#include "BuilderGraphBasicStats.h"
#include "BuilderGraphFunctionalConnectivity.h"

namespace BuilderGraphReject
{
namespace
{
constexpr int kNInterpolatePresetCount = 5;

bool pathMatches (const BuilderGraph::Node& node, const char* segment)
{
    return node.sbuilderPath.containsIgnoreCase (segment);
}

const int* nInterpolatePresetData (const int presetIndex, int& outLen)
{
    static constexpr int kPreset0[] = { 1, 4, 8 };
    static constexpr int kPreset1[] = { 1, 2, 4 };
    static constexpr int kPreset2[] = { 1, 4 };
    static constexpr int kPreset3[] = { 1, 2, 4, 8 };
    static constexpr int kPreset4[] = { 1, 8, 16 };
    switch (juce::jlimit (0, kNInterpolatePresetCount - 1, presetIndex))
    {
        case 0: outLen = 3; return kPreset0;
        case 1: outLen = 3; return kPreset1;
        case 2: outLen = 2; return kPreset2;
        case 3: outLen = 4; return kPreset3;
        case 4: outLen = 3; return kPreset4;
        default: outLen = 3; return kPreset0;
    }
}
} // namespace

bool isEpochingToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("EPOCHING") || node.builtinId.equalsIgnoreCase ("EPOCH"))
        return true;
    if (node.toolInstance.name.equalsIgnoreCase ("Epoching"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("Epoching"))
        return true;
    return pathMatches (node, "reject/epoching");
}

bool isAutoRejectToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("AUTO_REJECT") || node.builtinId.equalsIgnoreCase ("AUTOREJECT"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("AutoReject"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("AutoReject"))
        return true;
    return pathMatches (node, "reject/autoreject");
}

bool isMneThresholdRejectToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (BuilderGraphMneThresholdMonitor::isMneThresholdMonitorToolNode (node))
        return false;
    if (node.builtinId.equalsIgnoreCase ("MNE THRESHOLD REJECT")
        || node.builtinId.equalsIgnoreCase ("MNE_THRESHOLD"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("MNE Threshold")
        && ! node.toolInstance.name.containsIgnoreCase ("View")
        && ! node.toolInstance.name.containsIgnoreCase ("Monitor"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("MneThreshold"))
        return true;
    return pathMatches (node, "reject/mne-threshold");
}

bool isRejectPipelineToolNode (const BuilderGraph::Node& node)
{
    return isEpochingToolNode (node) || isAutoRejectToolNode (node) || isMneThresholdRejectToolNode (node)
           || BuilderGraphAveraging::isAveragingToolNode (node)
           || BuilderGraphChannelMath::isChannelMathToolNode (node)
           || BuilderGraphPsdWelch::isPsdWelchToolNode (node)
           || BuilderGraphMorletTfr::isMorletTfrToolNode (node)
           || BuilderGraphResample::isResampleToolNode (node)
           || BuilderGraphDropChannels::isDropChannelsToolNode (node)
           || BuilderGraphBaseline::isBaselineCorrectionToolNode (node)
           || BuilderGraphConcatenate::isConcatenateEpochsToolNode (node)
           || BuilderGraphForwardModel::isForwardModelToolNode (node)
           || BuilderGraphSourceEstimate::isSourceEstimateToolNode (node)
           || BuilderGraphClusterPermutation::isClusterPermutationToolNode (node)
           || BuilderGraphExportData::isExportDataToolNode (node)
           || BuilderGraphManualInterpolation::isManualInterpolationToolNode (node)
           || BuilderGraphBasicStats::isBasicStatsTtestToolNode (node)
           || BuilderGraphFunctionalConnectivity::isFunctionalConnectivityToolNode (node);
}

void syncEpochingNodeState (BuilderGraph::Node& node)
{
    if (! isEpochingToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "EPOCHING";
    node.toolInstance.name = "Epoching";
    node.toolInstance.filterType = "Epoching";
    node.toolInstance.order = 10;
    if (node.rejectEpochBaselineBmax > 0.0f)
        node.rejectEpochBaselineBmax = 0.0f;
    if (node.rejectEpochBaselineBmin > node.rejectEpochBaselineBmax - 0.01f)
        node.rejectEpochBaselineBmin = node.rejectEpochBaselineBmax - 0.05f;
    node.rejectEpochEventRepeatedIndex = juce::jlimit (0, 2, node.rejectEpochEventRepeatedIndex);
}

void syncAutoRejectNodeState (BuilderGraph::Node& node)
{
    if (! isAutoRejectToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "AUTO_REJECT";
    node.toolInstance.name = "AutoReject (Smart Cleaning)";
    node.toolInstance.filterType = "AutoReject";
    node.toolInstance.order = 11;
    if (node.rejectAutoRejectCv < 3)
        node.rejectAutoRejectCv = 10;
    node.rejectNInterpolatePresetIndex = juce::jlimit (0, kNInterpolatePresetCount - 1,
                                                       node.rejectNInterpolatePresetIndex);
}

void syncMneThresholdNodeState (BuilderGraph::Node& node)
{
    if (! isMneThresholdRejectToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "MNE THRESHOLD REJECT";
    node.toolInstance.name = "MNE Threshold Reject";
    node.toolInstance.filterType = "MneThreshold";
    node.toolInstance.order = 12;
    if (node.rejectPeakEogUv < 200.0f)
        node.rejectPeakEogUv = 250.0f;
}

BuilderRejectRunner::ScriptKind scriptKindForNode (const BuilderGraph::Node& node)
{
    if (isEpochingToolNode (node))
        return BuilderRejectRunner::ScriptKind::epoching;
    if (isAutoRejectToolNode (node))
        return BuilderRejectRunner::ScriptKind::autoReject;
    return BuilderRejectRunner::ScriptKind::mneThreshold;
}

juce::var buildParamsJson (const BuilderGraph::Node& node)
{
    juce::DynamicObject::Ptr o (new juce::DynamicObject());
    if (isEpochingToolNode (node))
    {
        o->setProperty ("tmin", epochTmin (node));
        o->setProperty ("tmax", epochTmax (node));
        o->setProperty ("baselineCorrect", epochBaselineOn (node));
        if (epochBaselineOn (node))
        {
            juce::Array<juce::var> bl;
            bl.add (epochBaselineBmin (node));
            bl.add (epochBaselineBmax (node));
            o->setProperty ("baseline", bl);
        }
        o->setProperty ("rejectByAnnotation", epochRejectByAnnotation (node));
        o->setProperty ("eventRepeated", epochEventRepeatedMneValue (node));
    }
    else if (isAutoRejectToolNode (node))
    {
        juce::Array<juce::var> consensusArr;
        consensusArr.add (consensus (node));
        o->setProperty ("consensus", consensusArr);
        o->setProperty ("interpolate", interpolateBadChannels (node));
        o->setProperty ("cv", autoRejectCv (node));
        o->setProperty ("mode", modeIndex (node) == 1 ? "exhaustive" : "fast");
        o->setProperty ("nJobs", 1);
        o->setProperty ("randomState", 42);
        if (interpolateBadChannels (node))
        {
            const auto vals = nInterpolatePresetValues (nInterpolatePresetIndex (node));
            juce::Array<juce::var> arr;
            for (const int v : vals)
                arr.add (v);
            o->setProperty ("nInterpolate", arr);
        }
        else
        {
            juce::Array<juce::var> arr;
            arr.add (0);
            o->setProperty ("nInterpolate", arr);
        }
    }
    else if (isMneThresholdRejectToolNode (node))
    {
        o->setProperty ("peakEegUv", peakEegUv (node));
        o->setProperty ("peakEogUv", peakEogUv (node));
        o->setProperty ("flatEegUv", flatEegUv (node));
        o->setProperty ("flatEogUv", flatEogUv (node));
        o->setProperty ("peakUv", peakEegUv (node));
        o->setProperty ("flatUv", flatEegUv (node));
        o->setProperty ("target", thresholdTargetIndex (node) == 1 ? "raw" : "epochs");
        o->setProperty ("minDuration", 0.005);
    }
    return juce::var (o.get());
}

int statusBannerHeight (const BuilderGraph::Node& node)
{
    if (BuilderGraphAveraging::isAveragingToolNode (node))
        return BuilderGraphAveraging::statusBannerHeight (node);
    if (BuilderGraphChannelMath::isChannelMathToolNode (node))
        return BuilderGraphChannelMath::statusBannerHeight (node);
    if (BuilderGraphPsdWelch::isPsdWelchToolNode (node))
        return BuilderGraphPsdWelch::statusBannerHeight (node);
    if (BuilderGraphMorletTfr::isMorletTfrToolNode (node))
        return BuilderGraphMorletTfr::statusBannerHeight (node);
    if (BuilderGraphFunctionalConnectivity::isFunctionalConnectivityToolNode (node))
        return BuilderGraphFunctionalConnectivity::statusBannerHeight (node);
    if (BuilderGraphResample::isResampleToolNode (node))
        return BuilderGraphResample::statusBannerHeight (node);
    if (BuilderGraphDropChannels::isDropChannelsToolNode (node))
        return BuilderGraphDropChannels::statusBannerHeight (node);
    if (BuilderGraphBaseline::isBaselineCorrectionToolNode (node))
        return BuilderGraphBaseline::statusBannerHeight (node);
    if (BuilderGraphConcatenate::isConcatenateEpochsToolNode (node))
        return BuilderGraphConcatenate::statusBannerHeight (node);
    if (BuilderGraphForwardModel::isForwardModelToolNode (node))
        return BuilderGraphForwardModel::statusBannerHeight (node);
    if (BuilderGraphSourceEstimate::isSourceEstimateToolNode (node))
        return BuilderGraphSourceEstimate::statusBannerHeight (node);
    if (BuilderGraphClusterPermutation::isClusterPermutationToolNode (node))
        return BuilderGraphClusterPermutation::statusBannerHeight (node);
    if (BuilderGraphExportData::isExportDataToolNode (node))
        return BuilderGraphExportData::statusBannerHeight (node);
    if (BuilderGraphManualInterpolation::isManualInterpolationToolNode (node))
        return BuilderGraphManualInterpolation::statusBannerHeight (node);
    if (BuilderGraphBasicStats::isBasicStatsTtestToolNode (node))
        return BuilderGraphBasicStats::statusBannerHeight (node);
    return hasStatusBanner (node) ? 20 : 0;
}

bool hasStatusBanner (const BuilderGraph::Node& node)
{
    if (BuilderGraphAveraging::isAveragingToolNode (node))
        return BuilderGraphAveraging::hasStatusBanner (node);
    if (BuilderGraphChannelMath::isChannelMathToolNode (node))
        return BuilderGraphChannelMath::hasStatusBanner (node);
    if (BuilderGraphPsdWelch::isPsdWelchToolNode (node))
        return BuilderGraphPsdWelch::hasStatusBanner (node);
    if (BuilderGraphMorletTfr::isMorletTfrToolNode (node))
        return BuilderGraphMorletTfr::hasStatusBanner (node);
    if (BuilderGraphFunctionalConnectivity::isFunctionalConnectivityToolNode (node))
        return BuilderGraphFunctionalConnectivity::hasStatusBanner (node);
    if (BuilderGraphResample::isResampleToolNode (node))
        return BuilderGraphResample::hasStatusBanner (node);
    if (BuilderGraphDropChannels::isDropChannelsToolNode (node))
        return BuilderGraphDropChannels::hasStatusBanner (node);
    if (BuilderGraphBaseline::isBaselineCorrectionToolNode (node))
        return BuilderGraphBaseline::hasStatusBanner (node);
    if (BuilderGraphConcatenate::isConcatenateEpochsToolNode (node))
        return BuilderGraphConcatenate::hasStatusBanner (node);
    if (BuilderGraphForwardModel::isForwardModelToolNode (node))
        return BuilderGraphForwardModel::hasStatusBanner (node);
    if (BuilderGraphSourceEstimate::isSourceEstimateToolNode (node))
        return BuilderGraphSourceEstimate::hasStatusBanner (node);
    if (BuilderGraphClusterPermutation::isClusterPermutationToolNode (node))
        return BuilderGraphClusterPermutation::hasStatusBanner (node);
    if (BuilderGraphExportData::isExportDataToolNode (node))
        return BuilderGraphExportData::hasStatusBanner (node);
    if (BuilderGraphManualInterpolation::isManualInterpolationToolNode (node))
        return BuilderGraphManualInterpolation::hasStatusBanner (node);
    if (BuilderGraphBasicStats::isBasicStatsTtestToolNode (node))
        return BuilderGraphBasicStats::hasStatusBanner (node);
    return node.rejectEpochsBefore >= 0 || node.rejectLastError.isNotEmpty();
}

juce::String statusBannerText (const BuilderGraph::Node& node)
{
    if (BuilderGraphAveraging::isAveragingToolNode (node))
        return BuilderGraphAveraging::statusBannerText (node);
    if (BuilderGraphChannelMath::isChannelMathToolNode (node))
        return BuilderGraphChannelMath::statusBannerText (node);
    if (BuilderGraphPsdWelch::isPsdWelchToolNode (node))
        return BuilderGraphPsdWelch::statusBannerText (node);
    if (BuilderGraphMorletTfr::isMorletTfrToolNode (node))
        return BuilderGraphMorletTfr::statusBannerText (node);
    if (BuilderGraphFunctionalConnectivity::isFunctionalConnectivityToolNode (node))
        return BuilderGraphFunctionalConnectivity::statusBannerText (node);
    if (BuilderGraphResample::isResampleToolNode (node))
        return BuilderGraphResample::statusBannerText (node);
    if (BuilderGraphDropChannels::isDropChannelsToolNode (node))
        return BuilderGraphDropChannels::statusBannerText (node);
    if (BuilderGraphBaseline::isBaselineCorrectionToolNode (node))
        return BuilderGraphBaseline::statusBannerText (node);
    if (BuilderGraphConcatenate::isConcatenateEpochsToolNode (node))
        return BuilderGraphConcatenate::statusBannerText (node);
    if (BuilderGraphForwardModel::isForwardModelToolNode (node))
        return BuilderGraphForwardModel::statusBannerText (node);
    if (BuilderGraphSourceEstimate::isSourceEstimateToolNode (node))
        return BuilderGraphSourceEstimate::statusBannerText (node);
    if (BuilderGraphClusterPermutation::isClusterPermutationToolNode (node))
        return BuilderGraphClusterPermutation::statusBannerText (node);
    if (BuilderGraphExportData::isExportDataToolNode (node))
        return BuilderGraphExportData::statusBannerText (node);
    if (BuilderGraphManualInterpolation::isManualInterpolationToolNode (node))
        return BuilderGraphManualInterpolation::statusBannerText (node);
    if (BuilderGraphBasicStats::isBasicStatsTtestToolNode (node))
        return BuilderGraphBasicStats::statusBannerText (node);
    if (node.rejectLastError.isNotEmpty())
        return node.rejectLastError;
    if (node.rejectEpochsBefore < 0 && node.rejectEpochsAfter < 0)
        return {};
    if (node.rejectEpochsBefore >= 0 && node.rejectEpochsAfter >= 0)
    {
        if (node.rejectEpochsBefore == node.rejectEpochsAfter)
            return "Kept all " + juce::String (node.rejectEpochsAfter) + " epochs";
        return "Epochs " + juce::String (node.rejectEpochsAfter) + " / " + juce::String (node.rejectEpochsBefore);
    }
    if (node.rejectEpochsAfter >= 0)
        return juce::String (node.rejectEpochsAfter) + " epochs";
    return {};
}

juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node)
{
    if (! hasStatusBanner (node))
        return {};
    const int left = (int) std::floor (BuilderGraph::bodyContentLeftX (node));
    const int right = (int) std::ceil (BuilderGraph::bodyContentRightX (node));
    const int y = BuilderGraph::bodyContentStartY (node);
    return { left, y, juce::jmax (1, right - left), 20 };
}

void setRunStatus (BuilderGraph::Node& node, const int epochsBefore, const int epochsAfter, const juce::String& extra)
{
    node.rejectEpochsBefore = epochsBefore;
    node.rejectEpochsAfter = epochsAfter;
    node.rejectLastError.clear();
    if (extra.isNotEmpty() && epochsAfter >= 0)
        node.rejectLastMessage = extra;
}

void setRunError (BuilderGraph::Node& node, const juce::String& error)
{
    node.rejectLastError = error.length() > 120 ? error.substring (0, 117) + "..." : error;
    node.rejectEpochsBefore = -1;
    node.rejectEpochsAfter = -1;
    clearRejectLogPath (node);
    clearThresholdMonitorPath (node);
}

void clearStatusBanner (BuilderGraph::Node& node)
{
    node.rejectEpochsBefore = -1;
    node.rejectEpochsAfter = -1;
    node.rejectLastError.clear();
    node.rejectLastMessage.clear();
}

void setRejectLogPath (BuilderGraph::Node& node, const juce::File& path)
{
    node.rejectLogJsonPath = path.existsAsFile() ? path.getFullPathName() : juce::String();
}

void clearRejectLogPath (BuilderGraph::Node& node)
{
    node.rejectLogJsonPath.clear();
}

void setThresholdMonitorPath (BuilderGraph::Node& node, const juce::File& path)
{
    node.rejectThresholdMonitorJsonPath = path.existsAsFile() ? path.getFullPathName() : juce::String();
}

void clearThresholdMonitorPath (BuilderGraph::Node& node)
{
    node.rejectThresholdMonitorJsonPath.clear();
}

float epochTmin (const BuilderGraph::Node& node) { return node.rejectEpochTmin; }
float epochTmax (const BuilderGraph::Node& node) { return node.rejectEpochTmax; }

void stepEpochTmin (BuilderGraph::Node& node, const bool next)
{
    node.rejectEpochTmin = juce::jlimit (-2.0f, 0.0f, node.rejectEpochTmin + (next ? 0.05f : -0.05f));
    if (node.rejectEpochTmax <= node.rejectEpochTmin + 0.05f)
        node.rejectEpochTmax = node.rejectEpochTmin + 0.2f;
    if (node.rejectEpochBaselineOn)
        node.rejectEpochBaselineBmin = juce::jlimit (
            node.rejectEpochTmin,
            node.rejectEpochBaselineBmax - 0.01f,
            node.rejectEpochBaselineBmin);
}

void stepEpochTmax (BuilderGraph::Node& node, const bool next)
{
    node.rejectEpochTmax = juce::jlimit (0.05f, 5.0f, node.rejectEpochTmax + (next ? 0.05f : -0.05f));
    if (node.rejectEpochTmax <= node.rejectEpochTmin + 0.05f)
        node.rejectEpochTmin = node.rejectEpochTmax - 0.2f;
    if (node.rejectEpochBaselineOn && node.rejectEpochBaselineBmax > node.rejectEpochTmax)
        node.rejectEpochBaselineBmax = juce::jmin (0.0f, node.rejectEpochTmax);
}

bool epochBaselineOn (const BuilderGraph::Node& node) { return node.rejectEpochBaselineOn; }

void setEpochBaselineOn (BuilderGraph::Node& node, const bool on)
{
    node.rejectEpochBaselineOn = on;
    if (on)
    {
        if (node.rejectEpochBaselineBmax > 0.0f)
            node.rejectEpochBaselineBmax = 0.0f;
        node.rejectEpochBaselineBmin = juce::jlimit (node.rejectEpochTmin, 0.0f, node.rejectEpochBaselineBmin);
        if (node.rejectEpochBaselineBmin >= node.rejectEpochBaselineBmax - 0.01f)
            node.rejectEpochBaselineBmin = node.rejectEpochBaselineBmax - 0.05f;
    }
}

float epochBaselineBmin (const BuilderGraph::Node& node) { return node.rejectEpochBaselineBmin; }
float epochBaselineBmax (const BuilderGraph::Node& node) { return node.rejectEpochBaselineBmax; }

void stepEpochBaselineBmin (BuilderGraph::Node& node, const bool next)
{
    if (! node.rejectEpochBaselineOn)
        return;
    const float hi = juce::jmin (0.0f, node.rejectEpochBaselineBmax - 0.01f);
    node.rejectEpochBaselineBmin = juce::jlimit (node.rejectEpochTmin, hi,
                                                 node.rejectEpochBaselineBmin + (next ? 0.05f : -0.05f));
}

void stepEpochBaselineBmax (BuilderGraph::Node& node, const bool next)
{
    if (! node.rejectEpochBaselineOn)
        return;
    const float lo = node.rejectEpochBaselineBmin + 0.01f;
    node.rejectEpochBaselineBmax = juce::jlimit (lo, 0.0f,
                                                 node.rejectEpochBaselineBmax + (next ? 0.01f : -0.01f));
}

juce::String epochBaselineDisplay (const BuilderGraph::Node& node)
{
    if (! epochBaselineOn (node))
        return "Off (Baseline Correction card)";
    return "On (" + juce::String (epochBaselineBmin (node), 2) + "…"
           + juce::String (epochBaselineBmax (node), 2) + " s)";
}

bool epochRejectByAnnotation (const BuilderGraph::Node& node)
{
    return node.rejectEpochRejectByAnnotation;
}

void setEpochRejectByAnnotation (BuilderGraph::Node& node, const bool on)
{
    node.rejectEpochRejectByAnnotation = on;
}

namespace
{
constexpr const char* kEpochEventRepeatedMneValues[] = { "drop", "merge", "error" };
constexpr const char* kEpochEventRepeatedLabels[] = { "Drop", "Merge", "Error" };
} // namespace

int epochEventRepeatedIndex (const BuilderGraph::Node& node)
{
    return juce::jlimit (0, 2, node.rejectEpochEventRepeatedIndex);
}

juce::String epochEventRepeatedDisplay (const BuilderGraph::Node& node)
{
    return kEpochEventRepeatedLabels[epochEventRepeatedIndex (node)];
}

juce::String epochEventRepeatedMneValue (const BuilderGraph::Node& node)
{
    return kEpochEventRepeatedMneValues[epochEventRepeatedIndex (node)];
}

void setEpochEventRepeatedIndex (BuilderGraph::Node& node, const int index)
{
    node.rejectEpochEventRepeatedIndex = juce::jlimit (0, 2, index);
}

void stepEpochEventRepeated (BuilderGraph::Node& node, const bool next)
{
    int idx = epochEventRepeatedIndex (node);
    idx = next ? idx + 1 : idx - 1;
    if (idx < 0)
        idx = 2;
    if (idx > 2)
        idx = 0;
    setEpochEventRepeatedIndex (node, idx);
}

bool epochingParamIsToggle (const BuilderGraph::Node& node, const int paramIndex)
{
    return isEpochingToolNode (node)
           && (paramIndex == epochBaselineToggleParamIndex
               || paramIndex == epochRejectByAnnotationParamIndex);
}

bool epochingParamIsDropdown (const BuilderGraph::Node& node, const int paramIndex)
{
    return isEpochingToolNode (node) && paramIndex == epochEventRepeatedParamIndex;
}

float consensus (const BuilderGraph::Node& node) { return node.rejectConsensus; }
bool interpolateBadChannels (const BuilderGraph::Node& node) { return node.rejectInterpolate; }

void setInterpolateBadChannels (BuilderGraph::Node& node, const bool on)
{
    node.rejectInterpolate = on;
}

int modeIndex (const BuilderGraph::Node& node) { return node.rejectModeIndex; }

juce::String modeDisplay (const BuilderGraph::Node& node)
{
    return modeIndex (node) == 1 ? "Exhaustive (Bayesian)" : "Fast (random search)";
}

void stepConsensus (BuilderGraph::Node& node, const bool next)
{
    node.rejectConsensus = juce::jlimit (0.0f, 1.0f, node.rejectConsensus + (next ? 0.05f : -0.05f));
}

void stepMode (BuilderGraph::Node& node, const bool next)
{
    node.rejectModeIndex = next ? 1 : 0;
}

int autoRejectCv (const BuilderGraph::Node& node)
{
    return juce::jmax (3, node.rejectAutoRejectCv);
}

void stepAutoRejectCv (BuilderGraph::Node& node, const bool next)
{
    node.rejectAutoRejectCv = juce::jlimit (3, 30, node.rejectAutoRejectCv + (next ? 1 : -1));
}

int nInterpolatePresetIndex (const BuilderGraph::Node& node)
{
    return juce::jlimit (0, kNInterpolatePresetCount - 1, node.rejectNInterpolatePresetIndex);
}

juce::String nInterpolatePresetDisplay (const BuilderGraph::Node& node)
{
    if (! interpolateBadChannels (node))
        return "Off ([0])";
    int len = 0;
    const int* data = nInterpolatePresetData (nInterpolatePresetIndex (node), len);
    juce::String s;
    for (int i = 0; i < len; ++i)
    {
        if (i > 0)
            s << ", ";
        s << data[i];
    }
    return "[" + s + "]";
}

void stepNInterpolatePreset (BuilderGraph::Node& node, const bool next)
{
    int idx = nInterpolatePresetIndex (node);
    idx = next ? idx + 1 : idx - 1;
    if (idx < 0)
        idx = kNInterpolatePresetCount - 1;
    if (idx >= kNInterpolatePresetCount)
        idx = 0;
    node.rejectNInterpolatePresetIndex = idx;
}

juce::Array<int> nInterpolatePresetValues (const int presetIndex)
{
    int len = 0;
    const int* data = nInterpolatePresetData (presetIndex, len);
    juce::Array<int> out;
    for (int i = 0; i < len; ++i)
        out.add (data[i]);
    return out;
}

float peakEegUv (const BuilderGraph::Node& node) { return node.rejectPeakEegUv; }
float peakEogUv (const BuilderGraph::Node& node) { return node.rejectPeakEogUv; }
float flatEegUv (const BuilderGraph::Node& node) { return node.rejectFlatEegUv; }
float flatEogUv (const BuilderGraph::Node& node) { return node.rejectFlatEogUv; }
int thresholdTargetIndex (const BuilderGraph::Node& node) { return node.rejectTargetIndex; }

juce::String thresholdTargetDisplay (const BuilderGraph::Node& node)
{
    return thresholdTargetIndex (node) == 1 ? "Continuous (Raw)" : "Epochs";
}

void stepPeakEegUv (BuilderGraph::Node& node, const bool next)
{
    node.rejectPeakEegUv = juce::jlimit (20.0f, 500.0f, node.rejectPeakEegUv + (next ? 10.0f : -10.0f));
}

void stepPeakEogUv (BuilderGraph::Node& node, const bool next)
{
    node.rejectPeakEogUv = juce::jlimit (20.0f, 800.0f, node.rejectPeakEogUv + (next ? 10.0f : -10.0f));
}

void stepFlatEegUv (BuilderGraph::Node& node, const bool next)
{
    node.rejectFlatEegUv = juce::jlimit (0.1f, 50.0f, node.rejectFlatEegUv + (next ? 0.5f : -0.5f));
}

void stepFlatEogUv (BuilderGraph::Node& node, const bool next)
{
    node.rejectFlatEogUv = juce::jlimit (0.1f, 50.0f, node.rejectFlatEogUv + (next ? 0.5f : -0.5f));
}

void stepThresholdTarget (BuilderGraph::Node& node, const bool next)
{
    node.rejectTargetIndex = next ? 1 : 0;
}

void setThresholdTargetByIndex (BuilderGraph::Node& node, const int targetIndex)
{
    node.rejectTargetIndex = juce::jlimit (0, 1, targetIndex);
}

bool autoRejectParamIsInterpolateToggle (const BuilderGraph::Node& node, const int paramIndex)
{
    return isAutoRejectToolNode (node) && paramIndex == autoRejectInterpolateParamIndex;
}

bool autoRejectParamIsDropdown (const BuilderGraph::Node& node, const int paramIndex)
{
    return isAutoRejectToolNode (node)
           && (paramIndex == autoRejectNInterpolateParamIndex
               || paramIndex == autoRejectModeParamIndex);
}

juce::Rectangle<int> rejectToggleBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    const auto row = BuilderGraph::paramRowBounds (node, paramIndex);
    constexpr int trackW = 36;
    constexpr int trackH = 16;
    return { row.getRight() - trackW - 4, row.getCentreY() - trackH / 2, trackW, trackH };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    if (isEpochingToolNode (node))
        return 7;
    if (isAutoRejectToolNode (node))
        return 5;
    if (isMneThresholdRejectToolNode (node))
        return 5;
    if (BuilderGraphAveraging::isAveragingToolNode (node))
        return BuilderGraphAveraging::paramRowCount (node);
    if (BuilderGraphChannelMath::isChannelMathToolNode (node))
        return BuilderGraphChannelMath::paramRowCount (node);
    if (BuilderGraphPsdWelch::isPsdWelchToolNode (node))
        return BuilderGraphPsdWelch::paramRowCount (node);
    if (BuilderGraphMorletTfr::isMorletTfrToolNode (node))
        return BuilderGraphMorletTfr::paramRowCount (node);
    if (BuilderGraphFunctionalConnectivity::isFunctionalConnectivityToolNode (node))
        return BuilderGraphFunctionalConnectivity::paramRowCount (node);
    if (BuilderGraphResample::isResampleToolNode (node))
        return BuilderGraphResample::paramRowCount (node);
    if (BuilderGraphDropChannels::isDropChannelsToolNode (node))
        return BuilderGraphDropChannels::paramRowCount (node);
    if (BuilderGraphBaseline::isBaselineCorrectionToolNode (node))
        return BuilderGraphBaseline::paramRowCount (node);
    if (BuilderGraphForwardModel::isForwardModelToolNode (node))
        return BuilderGraphForwardModel::paramRowCount (node);
    if (BuilderGraphSourceEstimate::isSourceEstimateToolNode (node))
        return BuilderGraphSourceEstimate::paramRowCount (node);
    if (BuilderGraphClusterPermutation::isClusterPermutationToolNode (node))
        return BuilderGraphClusterPermutation::paramRowCount (node);
    if (BuilderGraphConcatenate::isConcatenateEpochsToolNode (node))
        return BuilderGraphConcatenate::paramRowCount (node);
    if (BuilderGraphExportData::isExportDataToolNode (node))
        return BuilderGraphExportData::paramRowCount (node);
    if (BuilderGraphManualInterpolation::isManualInterpolationToolNode (node))
        return BuilderGraphManualInterpolation::paramRowCount (node);
    if (BuilderGraphBasicStats::isBasicStatsTtestToolNode (node))
        return BuilderGraphBasicStats::paramRowCount (node);
    return 0;
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (isEpochingToolNode (node))
    {
        return { { "tmin", juce::String (epochTmin (node), 2) + " s" },
                 { "tmax", juce::String (epochTmax (node), 2) + " s" },
                 { "At create", epochBaselineDisplay (node) },
                 { "bmin", epochBaselineOn (node) ? juce::String (epochBaselineBmin (node), 2) + " s" : "—" },
                 { "bmax", epochBaselineOn (node) ? juce::String (epochBaselineBmax (node), 2) + " s" : "—" },
                 { "Drop BAD", epochRejectByAnnotation (node) ? "On" : "Off" },
                 { "Dup events", epochEventRepeatedDisplay (node) } };
    }
    if (isAutoRejectToolNode (node))
    {
        return { { "Consensus", juce::String ((int) std::lround (consensus (node) * 100.0f)) + " %" },
                 { "Interpolation", interpolateBadChannels (node) ? "On" : "Off" },
                 { "CV folds", juce::String (autoRejectCv (node)) },
                 { "n_interpolate", nInterpolatePresetDisplay (node) },
                 { "Mode", modeDisplay (node) } };
    }
    if (isMneThresholdRejectToolNode (node))
    {
        return { { "Peak EEG", juce::String ((int) std::lround (peakEegUv (node))) + " uV" },
                 { "Peak EOG", juce::String ((int) std::lround (peakEogUv (node))) + " uV" },
                 { "Flat EEG", juce::String (flatEegUv (node), 1) + " uV" },
                 { "Flat EOG", juce::String (flatEogUv (node), 1) + " uV" },
                 { "Target", thresholdTargetDisplay (node) } };
    }
    if (BuilderGraphAveraging::isAveragingToolNode (node))
        return BuilderGraphAveraging::paramsRows (node);
    if (BuilderGraphChannelMath::isChannelMathToolNode (node))
        return BuilderGraphChannelMath::paramsRows (node);
    if (BuilderGraphPsdWelch::isPsdWelchToolNode (node))
        return BuilderGraphPsdWelch::paramsRows (node);
    if (BuilderGraphMorletTfr::isMorletTfrToolNode (node))
        return BuilderGraphMorletTfr::paramsRows (node);
    if (BuilderGraphFunctionalConnectivity::isFunctionalConnectivityToolNode (node))
        return BuilderGraphFunctionalConnectivity::paramsRows (node);
    if (BuilderGraphResample::isResampleToolNode (node))
        return BuilderGraphResample::paramsRows (node);
    if (BuilderGraphDropChannels::isDropChannelsToolNode (node))
        return BuilderGraphDropChannels::paramsRows (node);
    if (BuilderGraphBaseline::isBaselineCorrectionToolNode (node))
        return BuilderGraphBaseline::paramsRows (node);
    if (BuilderGraphForwardModel::isForwardModelToolNode (node))
        return BuilderGraphForwardModel::paramsRows (node);
    if (BuilderGraphSourceEstimate::isSourceEstimateToolNode (node))
        return BuilderGraphSourceEstimate::paramsRows (node, nullptr);
    if (BuilderGraphClusterPermutation::isClusterPermutationToolNode (node))
        return BuilderGraphClusterPermutation::paramsRows (node, nullptr);
    if (BuilderGraphConcatenate::isConcatenateEpochsToolNode (node))
        return BuilderGraphConcatenate::paramsRows (node, nullptr);
    if (BuilderGraphExportData::isExportDataToolNode (node))
        return BuilderGraphExportData::paramsRows (node);
    if (BuilderGraphManualInterpolation::isManualInterpolationToolNode (node))
        return BuilderGraphManualInterpolation::paramsRows (node);
    if (BuilderGraphBasicStats::isBasicStatsTtestToolNode (node))
        return BuilderGraphBasicStats::paramsRows (node, nullptr);
    return {};
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (! isRejectPipelineToolNode (node))
        return hit;

    if (BuilderGraphAveraging::isAveragingToolNode (node))
        return BuilderGraphAveraging::findParamHit (node, p);
    if (BuilderGraphChannelMath::isChannelMathToolNode (node))
        return BuilderGraphChannelMath::findParamHit (node, p);
    if (BuilderGraphPsdWelch::isPsdWelchToolNode (node))
        return BuilderGraphPsdWelch::findParamHit (node, p);
    if (BuilderGraphMorletTfr::isMorletTfrToolNode (node))
        return BuilderGraphMorletTfr::findParamHit (node, p);
    if (BuilderGraphFunctionalConnectivity::isFunctionalConnectivityToolNode (node))
        return BuilderGraphFunctionalConnectivity::findParamHit (node, p);
    if (BuilderGraphResample::isResampleToolNode (node))
        return BuilderGraphResample::findParamHit (node, p);
    if (BuilderGraphDropChannels::isDropChannelsToolNode (node))
        return BuilderGraphDropChannels::findParamHit (node, p);
    if (BuilderGraphBaseline::isBaselineCorrectionToolNode (node))
        return BuilderGraphBaseline::findParamHit (node, p);
    if (BuilderGraphForwardModel::isForwardModelToolNode (node))
        return BuilderGraphForwardModel::findParamHit (node, p);
    if (BuilderGraphSourceEstimate::isSourceEstimateToolNode (node))
        return BuilderGraphSourceEstimate::findParamHit (node, p);
    if (BuilderGraphClusterPermutation::isClusterPermutationToolNode (node))
        return BuilderGraphClusterPermutation::findParamHit (node, p);
    if (BuilderGraphConcatenate::isConcatenateEpochsToolNode (node))
        return BuilderGraphConcatenate::findParamHit (node, p);
    if (BuilderGraphExportData::isExportDataToolNode (node))
        return BuilderGraphExportData::findParamHit (node, p);
    if (BuilderGraphManualInterpolation::isManualInterpolationToolNode (node))
        return BuilderGraphManualInterpolation::findParamHit (node, p);
    if (BuilderGraphBasicStats::isBasicStatsTtestToolNode (node))
        return BuilderGraphBasicStats::findParamHit (node, p);

    const int left = (int) std::floor (BuilderGraph::bodyContentLeftX (node));
    const int right = (int) std::ceil (BuilderGraph::bodyContentRightX (node));
    int y = BuilderGraph::bodyContentStartY (node) + statusBannerHeight (node);

    const int rows = paramRowCount (node);
    for (int i = 0; i < rows; ++i)
    {
        const int rh = BuilderGraph::paramRowHeight;
        juce::Rectangle<int> row (left, y, right - left, rh);
        if (! row.contains (p))
        {
            y += rh;
            continue;
        }

        hit.paramIndex = i;
        const int ctrlW = juce::jmax (48, (int) ((right - left) * 0.42f));
        juce::Rectangle<int> ctrl = row.removeFromRight (ctrlW).reduced (4, 3);
        if (epochingParamIsToggle (node, i) || autoRejectParamIsInterpolateToggle (node, i))
        {
            if (rejectToggleBounds (node, i).contains (p))
            {
                hit.kind = BuilderGraph::NotchParamHitKind::dropdown;
                return hit;
            }
        }
        if (isEpochingToolNode (node) && ! epochBaselineOn (node)
            && (i == epochBaselineBminParamIndex || i == epochBaselineBmaxParamIndex))
        {
            hit.kind = BuilderGraph::NotchParamHitKind::dropdown;
            return hit;
        }
        if (isMneThresholdRejectToolNode (node) && i == mneThresholdTargetParamIndex)
        {
            hit.kind = BuilderGraph::NotchParamHitKind::dropdown;
            return hit;
        }
        if ((autoRejectParamIsDropdown (node, i) || epochingParamIsDropdown (node, i)) && ctrl.contains (p))
        {
            hit.kind = BuilderGraph::NotchParamHitKind::dropdown;
            return hit;
        }
        if (BuilderParamUi::tryAssignParamControlHit (hit, node, i, p, false))
            return hit;
        hit.kind = BuilderGraph::NotchParamHitKind::dropdown;
        return hit;
    }
    return hit;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (BuilderGraphAveraging::isAveragingToolNode (node))
    {
        BuilderGraphAveraging::stepParam (node, paramIndex, next);
        return;
    }
    if (BuilderGraphChannelMath::isChannelMathToolNode (node))
    {
        BuilderGraphChannelMath::stepParam (node, paramIndex, next);
        return;
    }
    if (BuilderGraphPsdWelch::isPsdWelchToolNode (node))
    {
        BuilderGraphPsdWelch::stepParam (node, paramIndex, next);
        return;
    }
    if (BuilderGraphMorletTfr::isMorletTfrToolNode (node))
    {
        BuilderGraphMorletTfr::stepParam (node, paramIndex, next);
        return;
    }
    if (BuilderGraphFunctionalConnectivity::isFunctionalConnectivityToolNode (node))
    {
        BuilderGraphFunctionalConnectivity::stepParam (node, paramIndex, next);
        return;
    }
    if (BuilderGraphResample::isResampleToolNode (node))
    {
        BuilderGraphResample::stepParam (node, paramIndex, next);
        return;
    }
    if (BuilderGraphDropChannels::isDropChannelsToolNode (node))
    {
        BuilderGraphDropChannels::stepParam (node, paramIndex, next);
        return;
    }
    if (BuilderGraphBaseline::isBaselineCorrectionToolNode (node))
    {
        BuilderGraphBaseline::stepParam (node, paramIndex, next, nullptr);
        return;
    }
    if (BuilderGraphForwardModel::isForwardModelToolNode (node))
    {
        BuilderGraphForwardModel::stepParam (node, paramIndex, next);
        return;
    }
    if (BuilderGraphSourceEstimate::isSourceEstimateToolNode (node))
    {
        BuilderGraphSourceEstimate::stepParam (node, paramIndex, next);
        return;
    }
    if (BuilderGraphClusterPermutation::isClusterPermutationToolNode (node))
    {
        BuilderGraphClusterPermutation::stepParam (node, paramIndex, next);
        return;
    }
    if (BuilderGraphConcatenate::isConcatenateEpochsToolNode (node))
    {
        BuilderGraphConcatenate::stepParam (node, paramIndex, next);
        return;
    }
    if (BuilderGraphExportData::isExportDataToolNode (node))
    {
        BuilderGraphExportData::stepParam (node, paramIndex, next);
        return;
    }
    if (BuilderGraphManualInterpolation::isManualInterpolationToolNode (node))
    {
        BuilderGraphManualInterpolation::stepParam (node, paramIndex, next);
        return;
    }
    if (BuilderGraphBasicStats::isBasicStatsTtestToolNode (node))
    {
        BuilderGraphBasicStats::stepParam (node, paramIndex, next);
        return;
    }
    if (isEpochingToolNode (node))
    {
        if (paramIndex == epochTminParamIndex)
            stepEpochTmin (node, next);
        else if (paramIndex == epochTmaxParamIndex)
            stepEpochTmax (node, next);
        else if (paramIndex == epochBaselineToggleParamIndex)
            setEpochBaselineOn (node, next);
        else if (paramIndex == epochBaselineBminParamIndex)
            stepEpochBaselineBmin (node, next);
        else if (paramIndex == epochBaselineBmaxParamIndex)
            stepEpochBaselineBmax (node, next);
        else if (paramIndex == epochRejectByAnnotationParamIndex)
            setEpochRejectByAnnotation (node, next);
        else if (paramIndex == epochEventRepeatedParamIndex)
            stepEpochEventRepeated (node, next);
    }
    else if (isAutoRejectToolNode (node))
    {
        if (paramIndex == autoRejectConsensusParamIndex)
            stepConsensus (node, next);
        else if (paramIndex == autoRejectInterpolateParamIndex)
            setInterpolateBadChannels (node, next);
        else if (paramIndex == autoRejectCvParamIndex)
            stepAutoRejectCv (node, next);
        else if (paramIndex == autoRejectNInterpolateParamIndex)
            stepNInterpolatePreset (node, next);
        else if (paramIndex == autoRejectModeParamIndex)
            stepMode (node, next);
    }
    else if (isMneThresholdRejectToolNode (node))
    {
        if (paramIndex == mnePeakEegParamIndex)
            stepPeakEegUv (node, next);
        else if (paramIndex == mnePeakEogParamIndex)
            stepPeakEogUv (node, next);
        else if (paramIndex == mneFlatEegParamIndex)
            stepFlatEegUv (node, next);
        else if (paramIndex == mneFlatEogParamIndex)
            stepFlatEogUv (node, next);
        else if (paramIndex == mneThresholdTargetParamIndex)
            stepThresholdTarget (node, next);
    }
}
} // namespace BuilderGraphReject
