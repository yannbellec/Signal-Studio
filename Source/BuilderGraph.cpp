// BUILDER UI: English ASCII only - Source/Builder/BUILDER_UI_LOCALE.md
#include "BuilderGraph.h"
#include "BuilderGraphDataset.h"
#include <algorithm>
#include <limits>
#include "BuilderParamUi.h"
#include "BuilderGraphEvents.h"
#include "BuilderGraphEventMapper.h"
#include "BuilderGraphReject.h"
#include "BuilderGraphLatencyShifter.h"
#include "BuilderGraphEventsStem.h"
#include "BuilderGraphBehavioralLinker.h"
#include "BuilderCardRenderer.h"
#include "CardGraphSync.h"
#include "Tools/EventMapper.h"
#include "BuilderGraphIca.h"
#include "BuilderGraphPsd.h"
#include "BuilderGraphErp.h"
#include "BuilderGraphTrialMap.h"
#include "BuilderGraphEpochingMonitor.h"
#include "BuilderGraphAutoRejectMonitor.h"
#include "BuilderGraphMneThresholdMonitor.h"
#include "BuilderGraphAveraging.h"
#include "BuilderGraphAveragingMonitor.h"
#include "BuilderGraphChannelMath.h"
#include "BuilderGraphChannelMathMonitor.h"
#include "BuilderGraphPsdWelch.h"
#include "BuilderGraphPsdWelchMonitor.h"
#include "BuilderGraphMorletTfr.h"
#include "BuilderGraphMorletTfrMonitor.h"
#include "BuilderGraphResample.h"
#include "BuilderGraphResampleMonitor.h"
#include "BuilderGraphDropChannels.h"
#include "BuilderGraphDropChannelsMonitor.h"
#include "BuilderGraphExportData.h"
#include "BuilderGraphExportMonitor.h"
#include "BuilderGraphManualInterpolation.h"
#include "BuilderGraphManualInterpolationMonitor.h"
#include "BuilderGraphBasicStats.h"
#include "BuilderGraphBasicStatsMonitor.h"
#include "BuilderGraphFunctionalConnectivity.h"
#include "BuilderGraphFunctionalConnectivityMonitor.h"
#include "BuilderGraphConfusionMatrixMonitor.h"
#include "BuilderGraphClassificationReportMonitor.h"
#include "BuilderGraphDataset.h"
#include "BuilderGraphRocAucMonitor.h"
#include "BuilderGraphMlPredTruthMonitor.h"
#include "BuilderGraphBaseline.h"
#include "BuilderGraphBaselineMonitor.h"
#include "BuilderGraphForwardModel.h"
#include "BuilderGraphForwardModelMonitor.h"
#include "BuilderGraphSourceEstimate.h"
#include "BuilderGraphSourceEstimateMonitor.h"
#include "BuilderGraphClusterPermutation.h"
#include "BuilderGraphConcatenate.h"
#include "BuilderRejectRunner.h"
#include "BuilderGraphConcatenateMonitor.h"
#include "BuilderGraphScatter.h"
#include "BuilderGraphSvm.h"
#include "BuilderGraphRiemann.h"
#include "BuilderGraphRiemannManifold.h"
#include "BuilderGraphMlModelInspector.h"
#include "BuilderGraphGraphStructureViewer.h"
#include "BuilderGraphAutoencoder.h"
#include "BuilderGraphSpikeEncoder.h"
#include "BuilderGraphSnn.h"
#include "BuilderGraphSpikesPorts.h"
#include "BuilderGraphSnnRasterMonitor.h"
#include "BuilderGraphReconMonitor.h"
#include "BuilderGraphLatentExplorer.h"
#include "BuilderGraphDomainSplitter.h"
#include "BuilderGraphTransferLearning.h"
#include "BuilderGraphDomainPorts.h"
#include "BuilderGraphDomainAlignmentMonitor.h"
#include "BuilderGraphGenerativeArchitecture.h"
#include "BuilderGraphAdversarialFit.h"
#include "BuilderGraphSyntheticInjector.h"
#include "BuilderGraphSyntheticInspector.h"
#include "BuilderGraphSyntheticPorts.h"
#include "BuilderGraphFilterBankExtractor.h"
#include "BuilderGraphFbcspClassifier.h"
#include "BuilderGraphFbcspSelectionViewer.h"
#include "BuilderGraphXdawnSpatialFilter.h"
#include "BuilderGraphXdawnClassifier.h"
#include "BuilderGraphXdawnErpViewer.h"
#include "BuilderGraphMl.h"
#include "BuilderGraphLeakageAuditor.h"
#include "BuilderGraphMlPorts.h"
#include "BuilderGraphDl.h"
#include "BuilderGraphViewerInspect.h"
#include "BuilderGraphViewerInspectMonitor.h"
#include "BuilderGraphEegNet.h"
#include "BuilderGraphDeepConvNet.h"
#include "BuilderGraphShallowConvNet.h"
#include "BuilderGraphEegTcNet.h"
#include "BuilderGraphEegConformer.h"
#include "BuilderGraphTSCeption.h"
#include "BuilderGraphEegTransformer.h"
#include "BuilderGraphGnn.h"
#include "BuilderGraphGnnPorts.h"
#include "BuilderGraphFcInspect.h"
#include "BuilderGraphMlPredTruthMonitor.h"
#include "BuilderStrings.h"
#include "Tools/NaiveBayesQdaWindow.h"
#include <cmath>
#include <functional>
#include <set>

namespace
{
constexpr int kDisconnected = -2;

int viewerMonitorParamsPixelHeight (const BuilderGraph::Node& node)
{
    if (BuilderGraphViewerInspect::isDualPortInspectMonitor (node))
        return BuilderGraphViewerInspectMonitor::paramsPixelHeight (node);
    if (BuilderGraphPsd::isPsdMonitorToolNode (node))
        return BuilderGraphPsd::psdParamsPixelHeight (node);
    if (BuilderGraphErp::isErpMonitorToolNode (node))
        return BuilderGraphErp::erpParamsPixelHeight (node);
    if (BuilderGraphTrialMap::isTrialMapMonitorToolNode (node))
        return BuilderGraphTrialMap::trialMapParamsPixelHeight (node);
    if (BuilderGraphEpochingMonitor::isEpochingMonitorToolNode (node))
        return BuilderGraphEpochingMonitor::epochingMonitorParamsPixelHeight (node);
    if (BuilderGraphAutoRejectMonitor::isAutoRejectLogMonitorToolNode (node))
        return BuilderGraphAutoRejectMonitor::autoRejectLogParamsPixelHeight (node);
    if (BuilderGraphMneThresholdMonitor::isMneThresholdMonitorToolNode (node))
        return BuilderGraphMneThresholdMonitor::mneThresholdMonitorParamsPixelHeight (node);
    if (BuilderGraphAveragingMonitor::isAveragingJointMonitorToolNode (node))
        return BuilderGraphAveragingMonitor::averagingJointMonitorParamsPixelHeight (node);
    if (BuilderGraphChannelMathMonitor::isChannelMathJointMonitorToolNode (node))
        return BuilderGraphChannelMathMonitor::channelMathJointMonitorParamsPixelHeight (node);
    if (BuilderGraphPsdWelchMonitor::isPsdWelchPlotMonitorToolNode (node))
        return BuilderGraphPsdWelchMonitor::psdWelchMonitorParamsPixelHeight (node);
    if (BuilderGraphMorletTfrMonitor::isMorletTfrHeatmapMonitorToolNode (node))
        return BuilderGraphMorletTfrMonitor::morletTfrHeatmapMonitorParamsPixelHeight (node);
    if (BuilderGraphResampleMonitor::isResampleSummaryMonitorToolNode (node))
        return BuilderGraphResampleMonitor::resampleSummaryMonitorParamsPixelHeight (node);
    if (BuilderGraphDropChannelsMonitor::isDropChannelsSummaryMonitorToolNode (node))
        return BuilderGraphDropChannelsMonitor::dropChannelsSummaryMonitorParamsPixelHeight (node);
    if (BuilderGraphExportMonitor::isExportSummaryMonitorToolNode (node))
        return BuilderGraphExportMonitor::exportSummaryMonitorParamsPixelHeight (node);
    if (BuilderGraphManualInterpolationMonitor::isManualInterpolationTopoMonitorToolNode (node))
        return BuilderGraphManualInterpolationMonitor::manualInterpolationTopoMonitorParamsPixelHeight (node);
    if (BuilderGraphBasicStatsMonitor::isBasicStatsReportMonitorToolNode (node))
        return BuilderGraphBasicStatsMonitor::basicStatsReportMonitorParamsPixelHeight (node);
    if (BuilderGraphFunctionalConnectivityMonitor::isFunctionalConnectivityMatrixMonitorToolNode (node))
        return BuilderGraphFunctionalConnectivityMonitor::functionalConnectivityMatrixMonitorParamsPixelHeight (node);
    if (BuilderGraphConfusionMatrixMonitor::isConfusionMatrixMonitorToolNode (node))
        return BuilderGraphConfusionMatrixMonitor::paramsPixelHeight (node);
    if (BuilderGraphClassificationReportMonitor::isClassificationReportMonitorToolNode (node))
        return BuilderGraphClassificationReportMonitor::paramsPixelHeight (node);
    if (BuilderGraphRocAucMonitor::isRocAucMonitorToolNode (node))
        return BuilderGraphRocAucMonitor::paramsPixelHeight (node);
    if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (node))
        return BuilderGraphMlModelInspector::paramsPixelHeight (node);
    if (BuilderGraphGraphStructureViewer::isGraphStructureViewerToolNode (node))
        return BuilderGraphGraphStructureViewer::paramsPixelHeight (node);
    if (BuilderGraphReconMonitor::isSignalReconstructionMonitorToolNode (node))
        return BuilderGraphReconMonitor::paramsPixelHeight (node);
    if (BuilderGraphLatentExplorer::isLatentSpaceExplorerToolNode (node))
        return BuilderGraphLatentExplorer::paramsPixelHeight (node);
    if (BuilderGraphDomainAlignmentMonitor::isDomainAlignmentMonitorToolNode (node))
        return BuilderGraphDomainAlignmentMonitor::paramsPixelHeight (node);
    if (BuilderGraphSyntheticInspector::isSyntheticInspectorToolNode (node))
        return BuilderGraphSyntheticInspector::paramsPixelHeight (node);
    if (BuilderGraphRiemannManifold::isRiemannManifoldMonitorToolNode (node))
    {
        int h = 0;
        for (int i = 0; i < BuilderGraphRiemannManifold::paramRowCount (node); ++i)
            h += BuilderGraph::paramRowHeightAtIndex (node, i);
        return h;
    }
    if (BuilderGraphBaselineMonitor::isBaselineCorrectionSummaryMonitorToolNode (node))
        return BuilderGraphBaselineMonitor::baselineCorrectionSummaryMonitorParamsPixelHeight (node);
    if (BuilderGraphForwardModelMonitor::isForwardModelSummaryMonitorToolNode (node))
        return BuilderGraphForwardModelMonitor::forwardModelSummaryMonitorParamsPixelHeight (node);
    if (BuilderGraphConcatenateMonitor::isConcatenateSummaryMonitorToolNode (node))
        return BuilderGraphConcatenateMonitor::concatenateSummaryMonitorParamsPixelHeight (node);
    if (BuilderGraphSourceEstimateMonitor::isSourceEstimateBrainMonitorToolNode (node))
        return BuilderGraphSourceEstimateMonitor::sourceEstimateBrainMonitorParamsPixelHeight (node);
    if (BuilderGraphGnn::isGnnBrainMonitorToolNode (node))
        return BuilderGraphGnn::gnnBrainMonitorParamsPixelHeight (node);
    if (BuilderGraphScatter::isScatterMonitorToolNode (node))
        return BuilderGraphScatter::scatterParamsPixelHeight (node);
    if (BuilderGraph::isDlHistoryMonitorToolNode (node) || BuilderGraph::isDlEvalMonitorToolNode (node))
        return BuilderGraphDl::monitorParamsPixelHeight (node);
    return 0;
}
} // namespace

bool BuilderGraph::hasEegNode() const
{
    for (const auto& n : nodes_)
        if (n.kind == NodeKind::eeg)
            return true;
    return false;
}

bool BuilderGraph::hasPipelineSourceNode() const
{
    for (const auto& n : nodes_)
        if (isPipelineSourceNode (n))
            return true;
    return false;
}

bool BuilderGraph::isDatasetNode (const Node& node)
{
    return node.kind == NodeKind::dataset;
}

bool BuilderGraph::isPipelineSourceNode (const Node& node)
{
    return node.kind == NodeKind::eeg || node.kind == NodeKind::dataset;
}

const BuilderGraph::Node* BuilderGraph::findNode (int nodeId) const
{
    for (const auto& n : nodes_)
        if (n.id == nodeId)
            return &n;
    return nullptr;
}

BuilderGraph::Node* BuilderGraph::findNode (int nodeId)
{
    for (auto& n : nodes_)
        if (n.id == nodeId)
            return &n;
    return nullptr;
}

int BuilderGraph::cardHeightForParamCount (int paramCount, bool collapsed)
{
    if (collapsed)
        return headerHeight;
    return headerHeight + outPortRowHeight + bodyTopGap
           + juce::jmax (1, paramCount) * paramRowHeight + cardPaddingBottom + viewPortRowHeight
           + footerHeight;
}

int BuilderGraph::headerRowCentreY (const Node& node)
{
    return node.position.y + headerHeight / 2;
}

int BuilderGraph::outPortCentreY (const Node& node)
{
    if (node.collapsed)
        return node.position.y + headerHeight / 2;
    return node.position.y + headerHeight + outPortRowHeight / 2;
}

juce::Point<int> BuilderGraph::outPortPosition (const Node& node)
{
    return { node.position.x + cardWidth - portEdgeInset, outPortCentreY (node) };
}

juce::Point<int> BuilderGraph::inPortPosition (const Node& node)
{
    if (hasDualEpochInputs (node))
        return { node.position.x + portEdgeInset, outPortCentreY (node) - 9 };
    return { node.position.x + portEdgeInset, outPortCentreY (node) };
}

juce::Point<int> BuilderGraph::in2PortPosition (const Node& node)
{
    return { node.position.x + portEdgeInset, outPortCentreY (node) + 9 };
}

bool BuilderGraph::hasDualEpochInputs (const Node& node)
{
    return BuilderGraphConcatenate::isConcatenateEpochsToolNode (node)
           || BuilderGraphSourceEstimate::isSourceEstimateToolNode (node)
           || BuilderGraphClusterPermutation::isClusterPermutationToolNode (node)
           || BuilderGraphBasicStats::isBasicStatsTtestToolNode (node);
}

juce::Point<int> BuilderGraph::viewOutPortPosition (const Node& node, const Recording* recording)
{
    juce::ignoreUnused (recording);
    if (node.collapsed)
        return { node.position.x + cardWidth / 2, node.position.y + headerHeight / 2 };
    const int cardH = cardHeightForNode (node, recording);
    const int y = node.position.y + cardH - footerHeight - viewPortRowHeight / 2;
    return { node.position.x + cardWidth / 2, y };
}

juce::Point<int> BuilderGraph::viewInPortPosition (const Node& node, const Recording* recording)
{
    return viewOutPortPosition (node, recording);
}

float BuilderGraph::bodyContentLeftX (const Node& node)
{
    juce::ignoreUnused (node);
    return (float) node.position.x + (float) bodyContentEdgePad;
}

float BuilderGraph::bodyContentRightX (const Node& node)
{
    juce::ignoreUnused (node);
    return (float) node.position.x + (float) cardWidth - (float) bodyContentEdgePad;
}

float BuilderGraph::bodyContentWidth (float width, const Node& node)
{
    juce::ignoreUnused (width);
    return juce::jmax (48.0f, bodyContentRightX (node) - bodyContentLeftX (node));
}

int BuilderGraph::bodyContentStartY (const Node& node)
{
    if (node.collapsed)
        return node.position.y + headerHeight;
    return node.position.y + headerHeight + outPortRowHeight + bodyTopGap;
}

juce::Rectangle<int> BuilderGraph::paramBodyBounds (const Node& node, const Recording* recording)
{
    const int left = (int) std::floor (bodyContentLeftX (node));
    const int right = (int) std::ceil (bodyContentRightX (node));
    const int y = bodyContentStartY (node);
    const int h = paramBodyHeightForNode (node, recording);
    return { left, y, juce::jmax (1, right - left), juce::jmax (1, h) };
}

juce::Rectangle<int> BuilderGraph::viewerPlotAreaBounds (const Node& node)
{
    const int left = (int) std::floor (bodyContentLeftX (node));
    const int right = (int) std::ceil (bodyContentRightX (node));
    int y = bodyContentStartY (node);
    y += viewerMonitorParamsPixelHeight (node);
    int h = 0;
    if (BuilderGraphViewerInspect::isDualPortInspectMonitor (node))
        h = BuilderGraphViewerInspect::inspectMonitorPlotAreaHeight (node);
    else if (BuilderGraphFcInspect::isDualPortFcMatrixMonitor (node)
             && ! BuilderGraphFcInspect::activeInputMode (node).isEmpty())
        h = BuilderGraphFunctionalConnectivity::functionalConnectivityPlotAreaHeight();
    else if (isViewerToolNode (node))
        h = viewerPlotAreaHeight;
    else if (isConfusionMatrixMonitorToolNode (node))
        h = BuilderGraphConfusionMatrixMonitor::plotAreaHeight();
    else if (isClassificationReportMonitorToolNode (node))
        h = BuilderGraphClassificationReportMonitor::plotAreaHeight();
    else if (isRocAucMonitorToolNode (node))
        h = BuilderGraphRocAucMonitor::plotAreaHeight();
    else if (isDlHistoryMonitorToolNode (node))
        h = BuilderGraphDl::plotAreaHeight (node);
    else if (isDlEvalMonitorToolNode (node))
        h = BuilderGraphDl::plotAreaHeight (node);
    else if (BuilderGraphRiemannManifold::isRiemannManifoldMonitorToolNode (node))
        h = BuilderGraphRiemannManifold::plotAreaHeight();
    else if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (node))
        h = BuilderGraphMlModelInspector::plotAreaHeight();
    else if (BuilderGraphGraphStructureViewer::isGraphStructureViewerToolNode (node))
        h = BuilderGraphGraphStructureViewer::plotAreaHeight();
    else if (BuilderGraphReconMonitor::isSignalReconstructionMonitorToolNode (node))
        h = BuilderGraphReconMonitor::plotAreaHeight();
    else if (BuilderGraphLatentExplorer::isLatentSpaceExplorerToolNode (node))
        h = BuilderGraphLatentExplorer::plotAreaHeight();
    else if (BuilderGraphDomainAlignmentMonitor::isDomainAlignmentMonitorToolNode (node))
        h = BuilderGraphDomainAlignmentMonitor::plotAreaHeight();
    else if (BuilderGraphSyntheticInspector::isSyntheticInspectorToolNode (node))
        h = BuilderGraphSyntheticInspector::plotAreaHeight();
    else if (BuilderGraphFbcspSelectionViewer::isFbcspSelectionViewerToolNode (node))
        h = BuilderGraphFbcspSelectionViewer::plotAreaHeight();
    else if (BuilderGraphXdawnErpViewer::isXdawnErpViewerToolNode (node))
        h = BuilderGraphXdawnErpViewer::plotAreaHeight();
    return { left, y, juce::jmax (1, right - left), juce::jmax (1, h) };
}

juce::Rectangle<int> BuilderGraph::collapseChevronBounds (const Node& node)
{
    const int y = headerRowCentreY (node) - collapseChevronSize / 2;
    return { node.position.x + 8, y, collapseChevronSize, collapseChevronSize };
}

void BuilderGraph::toggleNodeCollapsed (int nodeId)
{
    if (auto* n = findNode (nodeId))
        n->collapsed = ! n->collapsed;
}

namespace
{
juce::Colour categoryAccentColour (const juce::String& cat)
{
    if (cat == "SOURCE")
        return juce::Colour (0xff2a6b50);
    if (cat == "DATASET")
        return juce::Colour (0xff2a5888);
    if (cat == "FILTER")
        return juce::Colour (0xff2f456e);
    if (cat == "PROC")
        return juce::Colour (0xff8a6424);
    if (cat == "CHECK")
        return juce::Colour (0xff6a4888);
    if (cat == "TOOL")
        return juce::Colour (0xff286888);
    if (cat == "UI")
        return juce::Colour (0xff9a7018);
    if (cat == "VIZ")
        return juce::Colour (0xff247890);
    if (cat == "CLEANING")
        return juce::Colour (0xff007888);
    if (cat == "CLASS")
        return juce::Colour (0xff248850);
    if (cat == "SPATIAL")
        return juce::Colour (0xff4a3a6e);
    if (cat == "VIEWER")
        return juce::Colour (0xff2d6a5a);
    if (cat == "EVENTS")
        return juce::Colour (0xff8a5a28);
    if (cat == "REJECT")
        return juce::Colour (0xff8a3848);
    return juce::Colour (0xff454850);
}

constexpr BuilderGraph::NodeColourPreset kNodeColourPresets[] = {
    { "Default (category)", 0, 0 },
    { "Vert", 0xff2a6b50, 0xff2a3430 },
    { "Bleu", 0xff2f456e, 0xff282e3a },
    { "Ambre", 0xff8a6424, 0xff38342a },
    { "Violet", 0xff6a4888, 0xff322a38 },
    { "Cyan", 0xff286888, 0xff283238 },
    { "Rouge", 0xff8a3038, 0xff382a2c },
    { "Orange", 0xff9a7018, 0xff383228 },
    { "Sarcelle", 0xff007888, 0xff283638 },
    { "Rose", 0xffa84878, 0xff382c34 },
    { "Lime", 0xff248850, 0xff283630 },
    { "Indigo", 0xff4048a0, 0xff2c2e3a },
    { "Jaune", 0xffa89020, 0xff38362a },
    { "Corail", 0xffc06048, 0xff3a302c },
    { "Ardoise", 0xff5a6070, 0xff303238 },
    { "Neige", 0xffb0b4c0, 0xff3a3c42 },
};
} // namespace

int BuilderGraph::nodeColourPresetCount()
{
    return (int) (sizeof (kNodeColourPresets) / sizeof (kNodeColourPresets[0]));
}

const BuilderGraph::NodeColourPreset& BuilderGraph::nodeColourPreset (int index)
{
    if (index < 0 || index >= nodeColourPresetCount())
        return kNodeColourPresets[0];
    return kNodeColourPresets[index];
}

juce::Colour BuilderGraph::accentColourForNode (const Node& node)
{
    if (node.customAccentArgb != 0)
        return juce::Colour (node.customAccentArgb);
    const juce::String cat = isPipelineSourceNode (node)
                                  ? (isDatasetNode (node) ? "DATASET" : "SOURCE")
                                  : BuilderGraph::categoryForBuiltinId (node.builtinId.isNotEmpty() ? node.builtinId
                                                                                                   : node.toolInstance.name);
    return categoryAccentColour (cat);
}

juce::Colour BuilderGraph::cardBgColourForNode (const Node& node)
{
    if (node.customCardBgArgb != 0)
        return juce::Colour (node.customCardBgArgb);
    return juce::Colour (0xff35363c);
}

void BuilderGraph::applyNodeColourPreset (Node& node, int presetIndex)
{
    const auto& preset = nodeColourPreset (presetIndex);
    node.customAccentArgb = preset.accentArgb;
    node.customCardBgArgb = preset.cardBgArgb;
}

void BuilderGraph::toggleNodeBypass (int nodeId)
{
    if (auto* n = findNode (nodeId))
        n->bypassed = ! n->bypassed;
}

int BuilderGraph::paramCountForNode (const Node& node, const Recording* recording)
{
    if (BuilderCardRenderer::nodeUsesWebViewEditor (node))
        return 0;
    if (BuilderCardRenderer::nodeUsesManifestParams (node))
        return BuilderCardRenderer::paramRowCount (node);

    if (BuilderGraphPsd::isPsdMonitorToolNode (node))
        return BuilderGraphPsd::psdParamRowCount();
    if (BuilderGraphErp::isErpMonitorToolNode (node))
        return BuilderGraphErp::erpParamRowCount();
    if (BuilderGraphTrialMap::isTrialMapMonitorToolNode (node))
        return BuilderGraphTrialMap::trialMapParamRowCount();
    if (BuilderGraphEpochingMonitor::isEpochingMonitorToolNode (node))
        return BuilderGraphEpochingMonitor::epochingMonitorParamRowCount();
    if (BuilderGraphAutoRejectMonitor::isAutoRejectLogMonitorToolNode (node))
        return BuilderGraphAutoRejectMonitor::autoRejectLogParamRowCount();
    if (BuilderGraphMneThresholdMonitor::isMneThresholdMonitorToolNode (node))
        return BuilderGraphMneThresholdMonitor::mneThresholdMonitorParamRowCount();
    if (BuilderGraphAveragingMonitor::isAveragingJointMonitorToolNode (node))
        return BuilderGraphAveragingMonitor::averagingJointMonitorParamRowCount();
    if (BuilderGraphChannelMathMonitor::isChannelMathJointMonitorToolNode (node))
        return BuilderGraphChannelMathMonitor::channelMathJointMonitorParamRowCount();
    if (BuilderGraphPsdWelchMonitor::isPsdWelchPlotMonitorToolNode (node))
        return BuilderGraphPsdWelchMonitor::psdWelchMonitorParamRowCount();
    if (BuilderGraphMorletTfrMonitor::isMorletTfrHeatmapMonitorToolNode (node))
        return BuilderGraphMorletTfrMonitor::morletTfrHeatmapMonitorParamRowCount();
    if (BuilderGraphResampleMonitor::isResampleSummaryMonitorToolNode (node))
        return BuilderGraphResampleMonitor::resampleSummaryMonitorParamRowCount();
    if (BuilderGraphDropChannelsMonitor::isDropChannelsSummaryMonitorToolNode (node))
        return BuilderGraphDropChannelsMonitor::dropChannelsSummaryMonitorParamRowCount();
    if (BuilderGraphExportMonitor::isExportSummaryMonitorToolNode (node))
        return BuilderGraphExportMonitor::exportSummaryMonitorParamRowCount();
    if (BuilderGraphManualInterpolationMonitor::isManualInterpolationTopoMonitorToolNode (node))
        return BuilderGraphManualInterpolationMonitor::manualInterpolationTopoMonitorParamRowCount();
    if (BuilderGraphBasicStatsMonitor::isBasicStatsReportMonitorToolNode (node))
        return BuilderGraphBasicStatsMonitor::basicStatsReportMonitorParamRowCount();
    if (BuilderGraphFunctionalConnectivityMonitor::isFunctionalConnectivityMatrixMonitorToolNode (node))
        return BuilderGraphFunctionalConnectivityMonitor::functionalConnectivityMatrixMonitorParamRowCount (node);
    if (BuilderGraphConfusionMatrixMonitor::isConfusionMatrixMonitorToolNode (node))
        return BuilderGraphConfusionMatrixMonitor::paramRowCount();
    if (BuilderGraphClassificationReportMonitor::isClassificationReportMonitorToolNode (node))
        return BuilderGraphClassificationReportMonitor::paramRowCount();
    if (BuilderGraphRocAucMonitor::isRocAucMonitorToolNode (node))
        return BuilderGraphRocAucMonitor::paramRowCount();
    if (BuilderGraphBaselineMonitor::isBaselineCorrectionSummaryMonitorToolNode (node))
        return BuilderGraphBaselineMonitor::baselineCorrectionSummaryMonitorParamRowCount();
    if (BuilderGraphConcatenateMonitor::isConcatenateSummaryMonitorToolNode (node))
        return BuilderGraphConcatenateMonitor::concatenateSummaryMonitorParamRowCount();
    if (BuilderGraphScatter::isScatterMonitorToolNode (node))
        return BuilderGraphScatter::scatterParamRowCount();
    if (isEventsStemMonitorToolNode (node))
        return 0;
    if (isEventsReadToolNode (node))
        return BuilderGraphEvents::paramRowCount();
    if (isEventMapperToolNode (node))
        return BuilderGraphEventMapper::paramRowCount();
    if (isLatencyShifterToolNode (node))
        return BuilderGraphLatencyShifter::paramRowCount();
    if (isBehavioralLinkerToolNode (node))
        return BuilderGraphBehavioralLinker::paramRowCount();
    if (BuilderGraphReject::isRejectPipelineToolNode (node))
        return BuilderGraphReject::paramRowCount (node);
    if (BuilderGraphGnn::isGraphAdjacencyBuilderToolNode (node))
        return BuilderGraphGnn::graphAdjacencyParamRowCount (node);
    if (BuilderGraphGnn::isGnnArchitectureToolNode (node))
        return BuilderGraphGnn::gnnArchitectureParamRowCount (node);
    if (BuilderGraphGnn::isGnnBrainMonitorToolNode (node))
        return BuilderGraphGnn::gnnBrainMonitorParamRowCount (node);
    if (BuilderGraphLeakageAuditor::isLeakageAuditorToolNode (node))
        return BuilderGraphLeakageAuditor::paramRowCount (node);
    if (BuilderGraphMl::isMlPipelineNode (node))
        return BuilderGraphMl::paramRowCount (node);
    if (BuilderGraphSvm::isSvmToolNode (node) || BuilderGraphSvm::isSvmTrainToolNode (node))
        return BuilderGraphSvm::paramRowCount (node);
    if (BuilderGraphRiemann::isRiemannClassifierToolNode (node))
        return BuilderGraphRiemann::paramRowCount (node);
    if (BuilderGraphRiemannManifold::isRiemannManifoldMonitorToolNode (node))
        return BuilderGraphRiemannManifold::paramRowCount (node);
    if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (node))
        return BuilderGraphMlModelInspector::paramRowCount (node);
    if (BuilderGraphAutoencoder::isAutoencoderArchitectureToolNode (node))
        return BuilderGraphAutoencoder::paramRowCount (node);
    if (BuilderGraphSpikeEncoder::isSpikeEncoderToolNode (node))
        return BuilderGraphSpikeEncoder::paramRowCount (node);
    if (BuilderGraphDomainSplitter::isDomainSplitterToolNode (node))
        return BuilderGraphDomainSplitter::paramRowCount (node);
    if (BuilderGraphTransferLearning::isTransferLearningArchitectureToolNode (node))
        return BuilderGraphTransferLearning::paramRowCount (node);
    if (BuilderGraphDomainAlignmentMonitor::isDomainAlignmentMonitorToolNode (node))
        return BuilderGraphDomainAlignmentMonitor::paramRowCount();
    if (BuilderGraphGenerativeArchitecture::isGenerativeArchitectureToolNode (node))
        return BuilderGraphGenerativeArchitecture::paramRowCount (node);
    if (BuilderGraphFilterBankExtractor::isFilterBankExtractorToolNode (node))
        return BuilderGraphFilterBankExtractor::paramRowCount (node);
    if (BuilderGraphFbcspClassifier::isFbcspClassifierToolNode (node))
        return BuilderGraphFbcspClassifier::paramRowCount (node);
    if (BuilderGraphFbcspSelectionViewer::isFbcspSelectionViewerToolNode (node))
        return BuilderGraphFbcspSelectionViewer::paramRowCount();
    if (BuilderGraphXdawnSpatialFilter::isXdawnSpatialFilterToolNode (node))
        return BuilderGraphXdawnSpatialFilter::paramRowCount (node);
    if (BuilderGraphXdawnClassifier::isXdawnClassifierToolNode (node))
        return BuilderGraphXdawnClassifier::paramRowCount (node);
    if (BuilderGraphXdawnErpViewer::isXdawnErpViewerToolNode (node))
        return BuilderGraphXdawnErpViewer::paramRowCount();
    if (BuilderGraphAdversarialFit::isAdversarialFitToolNode (node))
        return BuilderGraphAdversarialFit::paramRowCount (node);
    if (BuilderGraphSyntheticInjector::isSyntheticInjectorToolNode (node))
        return BuilderGraphSyntheticInjector::paramRowCount (node);
    if (BuilderGraphSyntheticInspector::isSyntheticInspectorToolNode (node))
        return BuilderGraphSyntheticInspector::paramRowCount();
    if (BuilderGraphSnn::isSnnArchitectureToolNode (node))
        return BuilderGraphSnn::paramRowCount (node);
    if (BuilderGraphGraphStructureViewer::isGraphStructureViewerToolNode (node))
        return BuilderGraphGraphStructureViewer::paramRowCount (node);
    if (BuilderGraphReconMonitor::isSignalReconstructionMonitorToolNode (node))
        return BuilderGraphReconMonitor::paramRowCount();
    if (BuilderGraphLatentExplorer::isLatentSpaceExplorerToolNode (node))
        return BuilderGraphLatentExplorer::paramRowCount();
    if (BuilderGraphEegNet::isEegNetToolNode (node))
        return BuilderGraphEegNet::paramRowCount (node);
    if (BuilderGraphDeepConvNet::isDeepConvNetToolNode (node))
        return BuilderGraphDeepConvNet::paramRowCount (node);
    if (BuilderGraphShallowConvNet::isShallowConvNetToolNode (node))
        return BuilderGraphShallowConvNet::paramRowCount (node);
    if (BuilderGraphEegTcNet::isEegTcNetToolNode (node))
        return BuilderGraphEegTcNet::paramRowCount (node);
    if (BuilderGraphEegConformer::isEegConformerToolNode (node))
        return BuilderGraphEegConformer::paramRowCount (node);
    if (BuilderGraphTSCeption::isTSCeptionToolNode (node))
        return BuilderGraphTSCeption::paramRowCount (node);
    if (BuilderGraphEegTransformer::isEegTransformerToolNode (node))
        return BuilderGraphEegTransformer::paramRowCount (node);
    if (BuilderGraphDl::isDlPipelineNode (node) || BuilderGraphDl::isDlHistoryMonitorToolNode (node)
        || BuilderGraphDl::isDlEvalMonitorToolNode (node))
        return BuilderGraphDl::paramRowCount (node);
    if (BuilderGraphViewerInspect::isDualPortInspectMonitor (node))
        return BuilderGraphViewerInspectMonitor::paramRowCount (node);
    if (isViewerToolNode (node))
        return 0;
    if (node.kind == NodeKind::eeg && recording != nullptr)
        return 3;
    if (node.kind == NodeKind::dataset)
        return BuilderGraphDataset::kParamRowCount;
    return juce::jmax (1, (int) paramsForNode (node).size());
}

int BuilderGraph::paramRowHeightAtIndex (const Node& node, int paramIndex)
{
    if (isPolyBandPassToolNode (node) && polyBandPassIsBandRowParam (paramIndex))
        return polyBandPassBandRowHeight;
    return paramRowHeight;
}

int BuilderGraph::paramRowYOffsetAtIndex (const Node& node, int paramIndex)
{
    int y = 0;
    for (int i = 0; i < paramIndex; ++i)
        y += paramRowHeightAtIndex (node, i);
    return y;
}

int BuilderGraph::paramBodyHeightForNode (const Node& node, const Recording* recording)
{
    if (BuilderGraphViewerInspect::isDualPortInspectMonitor (node))
        return BuilderGraphViewerInspectMonitor::paramsPixelHeight (node)
               + BuilderGraphViewerInspect::inspectMonitorPlotAreaHeight (node);
    if (BuilderGraphFcInspect::isDualPortFcMatrixMonitor (node)
        && ! BuilderGraphFcInspect::activeInputMode (node).isEmpty())
        return BuilderGraphFunctionalConnectivityMonitor::functionalConnectivityMatrixMonitorParamsPixelHeight (node)
               + 300;
    if (BuilderGraphPsd::isPsdMonitorToolNode (node) || BuilderGraphErp::isErpMonitorToolNode (node)
        || BuilderGraphTrialMap::isTrialMapMonitorToolNode (node)
        || BuilderGraphEpochingMonitor::isEpochingMonitorToolNode (node)
        || BuilderGraphAutoRejectMonitor::isAutoRejectLogMonitorToolNode (node)
        || BuilderGraphScatter::isScatterMonitorToolNode (node)
        || isEventsStemMonitorToolNode (node))
        return viewerMonitorParamsPixelHeight (node) + viewerPlotAreaHeight;
    if (BuilderGraphMneThresholdMonitor::isMneThresholdMonitorToolNode (node))
        return BuilderGraphMneThresholdMonitor::mneThresholdMonitorBodyPlotHeight (node);
    if (BuilderGraphAveragingMonitor::isAveragingJointMonitorToolNode (node))
        return BuilderGraphAveragingMonitor::averagingJointMonitorBodyPlotHeight (node);
    if (BuilderGraphChannelMathMonitor::isChannelMathJointMonitorToolNode (node))
        return BuilderGraphChannelMathMonitor::channelMathJointMonitorBodyPlotHeight (node);
    if (BuilderGraphPsdWelchMonitor::isPsdWelchPlotMonitorToolNode (node))
        return BuilderGraphPsdWelchMonitor::psdWelchMonitorBodyPlotHeight (node);
    if (BuilderGraphMorletTfrMonitor::isMorletTfrHeatmapMonitorToolNode (node))
        return BuilderGraphMorletTfrMonitor::morletTfrHeatmapMonitorBodyPlotHeight (node);
    if (BuilderGraphResampleMonitor::isResampleSummaryMonitorToolNode (node))
        return BuilderGraphResampleMonitor::resampleSummaryMonitorBodyPlotHeight (node);
    if (BuilderGraphDropChannelsMonitor::isDropChannelsSummaryMonitorToolNode (node))
        return BuilderGraphDropChannelsMonitor::dropChannelsSummaryMonitorBodyPlotHeight (node);
    if (BuilderGraphExportMonitor::isExportSummaryMonitorToolNode (node))
        return BuilderGraphExportMonitor::exportSummaryMonitorBodyPlotHeight (node);
    if (BuilderGraphManualInterpolationMonitor::isManualInterpolationTopoMonitorToolNode (node))
        return BuilderGraphManualInterpolationMonitor::manualInterpolationTopoMonitorBodyPlotHeight (node);
    if (BuilderGraphBasicStatsMonitor::isBasicStatsReportMonitorToolNode (node))
        return BuilderGraphBasicStatsMonitor::basicStatsReportMonitorBodyPlotHeight (node);
    if (BuilderGraphFunctionalConnectivityMonitor::isFunctionalConnectivityMatrixMonitorToolNode (node))
        return BuilderGraphFunctionalConnectivityMonitor::functionalConnectivityMatrixMonitorBodyPlotHeight (node);
    if (BuilderGraphConfusionMatrixMonitor::isConfusionMatrixMonitorToolNode (node))
        return BuilderGraphConfusionMatrixMonitor::bodyPlotHeight (node);
    if (BuilderGraphClassificationReportMonitor::isClassificationReportMonitorToolNode (node))
        return BuilderGraphClassificationReportMonitor::bodyPlotHeight (node);
    if (BuilderGraphRocAucMonitor::isRocAucMonitorToolNode (node))
        return BuilderGraphRocAucMonitor::bodyPlotHeight (node);
    if (isDlHistoryMonitorToolNode (node))
        return BuilderGraphDl::monitorParamsPixelHeight (node) + BuilderGraphDl::plotAreaHeight (node);
    if (isDlEvalMonitorToolNode (node))
        return BuilderGraphDl::monitorParamsPixelHeight (node) + BuilderGraphDl::plotAreaHeight (node);
    if (BuilderGraphRiemannManifold::isRiemannManifoldMonitorToolNode (node))
        return BuilderGraphRiemannManifold::bodyPlotHeight (node);
    if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (node))
        return BuilderGraphMlModelInspector::bodyPlotHeight (node);
    if (BuilderGraphGraphStructureViewer::isGraphStructureViewerToolNode (node))
        return BuilderGraphGraphStructureViewer::bodyPlotHeight (node);
    if (BuilderGraphReconMonitor::isSignalReconstructionMonitorToolNode (node))
        return BuilderGraphReconMonitor::bodyPlotHeight (node);
    if (BuilderGraphLatentExplorer::isLatentSpaceExplorerToolNode (node))
        return BuilderGraphLatentExplorer::bodyPlotHeight (node);
    if (BuilderGraphDomainAlignmentMonitor::isDomainAlignmentMonitorToolNode (node))
        return BuilderGraphDomainAlignmentMonitor::bodyPlotHeight (node);
    if (BuilderGraphSyntheticInspector::isSyntheticInspectorToolNode (node))
        return BuilderGraphSyntheticInspector::bodyPlotHeight (node);
    if (BuilderGraphFbcspSelectionViewer::isFbcspSelectionViewerToolNode (node))
        return BuilderGraphFbcspSelectionViewer::bodyPlotHeight (node);
    if (BuilderGraphXdawnErpViewer::isXdawnErpViewerToolNode (node))
        return BuilderGraphXdawnErpViewer::bodyPlotHeight (node);
    if (BuilderGraphSnnRasterMonitor::isSnnRasterMonitorToolNode (node))
        return BuilderGraphSnnRasterMonitor::bodyPlotHeight (node);
    if (BuilderGraphBaselineMonitor::isBaselineCorrectionSummaryMonitorToolNode (node))
        return BuilderGraphBaselineMonitor::baselineCorrectionSummaryMonitorBodyPlotHeight (node);
    if (BuilderGraphForwardModelMonitor::isForwardModelSummaryMonitorToolNode (node))
        return BuilderGraphForwardModelMonitor::forwardModelSummaryMonitorBodyPlotHeight (node);
    if (BuilderGraphConcatenateMonitor::isConcatenateSummaryMonitorToolNode (node))
        return BuilderGraphConcatenateMonitor::concatenateSummaryMonitorBodyPlotHeight (node);
    if (BuilderGraphSourceEstimateMonitor::isSourceEstimateBrainMonitorToolNode (node))
        return BuilderGraphSourceEstimateMonitor::sourceEstimateBrainMonitorBodyPlotHeight (node);
    if (BuilderGraphGnn::isGnnBrainMonitorToolNode (node))
        return BuilderGraphGnn::gnnBrainMonitorBodyPlotHeight (node);
    if (BuilderGraphGnn::isGraphAdjacencyBuilderToolNode (node))
    {
        int h = BuilderGraphGnn::graphAdjacencyStatusBannerHeight (node);
        for (int i = 0; i < BuilderGraphGnn::graphAdjacencyParamRowCount (node); ++i)
            h += paramRowHeightAtIndex (node, i);
        return h;
    }
    if (BuilderCardRenderer::nodeUsesWebViewEditor (node))
        return BuilderCardRenderer::webViewPanelHeight (node);
    if (isEventsReadToolNode (node))
    {
        int h = BuilderGraphEvents::importStatusBannerHeight (node);
        for (int i = 0; i < BuilderGraphEvents::paramRowCount(); ++i)
            h += paramRowHeightAtIndex (node, i);
        return h;
    }
    if (isEventMapperToolNode (node))
    {
        int h = BuilderGraphEventMapper::statusBannerHeight (node);
        for (int i = 0; i < BuilderGraphEventMapper::paramRowCount(); ++i)
            h += paramRowHeightAtIndex (node, i);
        h += BuilderGraphEventMapper::sanityPlotAreaHeight (node);
        return h;
    }
    if (isLatencyShifterToolNode (node))
    {
        int h = BuilderGraphLatencyShifter::statusBannerHeight (node);
        for (int i = 0; i < BuilderGraphLatencyShifter::paramRowCount(); ++i)
            h += paramRowHeightAtIndex (node, i);
        h += BuilderGraphLatencyShifter::timelinePlotAreaHeight (node);
        return h;
    }
    if (isBehavioralLinkerToolNode (node))
    {
        int h = BuilderGraphBehavioralLinker::statusBannerHeight (node);
        for (int i = 0; i < BuilderGraphBehavioralLinker::paramRowCount(); ++i)
            h += paramRowHeightAtIndex (node, i);
        h += BuilderGraphBehavioralLinker::previewPlotAreaHeight (node);
        return h;
    }
    if (BuilderGraphReject::isRejectPipelineToolNode (node))
    {
        int h = BuilderGraphReject::statusBannerHeight (node);
        for (int i = 0; i < BuilderGraphReject::paramRowCount (node); ++i)
            h += paramRowHeightAtIndex (node, i);
        return h;
    }
    if (BuilderGraphLeakageAuditor::isLeakageAuditorToolNode (node))
    {
        int h = BuilderGraphLeakageAuditor::statusBannerHeight (node);
        for (int i = 0; i < BuilderGraphLeakageAuditor::paramRowCount (node); ++i)
            h += paramRowHeightAtIndex (node, i);
        return h;
    }
    if (BuilderGraphMl::isMlPipelineNode (node))
    {
        int h = BuilderGraphMl::statusBannerHeight (node);
        for (int i = 0; i < BuilderGraphMl::paramRowCount (node); ++i)
            h += paramRowHeightAtIndex (node, i);
        return h;
    }
    if (BuilderGraphRiemann::isRiemannClassifierToolNode (node))
    {
        int h = BuilderGraphRiemann::statusBannerHeight (node);
        for (int i = 0; i < BuilderGraphRiemann::paramRowCount (node); ++i)
            h += paramRowHeightAtIndex (node, i);
        return h;
    }
    if (BuilderGraphSvm::isSvmToolNode (node) || BuilderGraphSvm::isSvmTrainToolNode (node))
    {
        int h = BuilderGraphSvm::statusBannerHeight (node);
        for (int i = 0; i < BuilderGraphSvm::paramRowCount (node); ++i)
            h += paramRowHeightAtIndex (node, i);
        return h;
    }
    if (BuilderGraphDl::isDlPipelineNode (node) && ! isDlHistoryMonitorToolNode (node)
        && ! isDlEvalMonitorToolNode (node))
    {
        int h = BuilderGraphDl::statusBannerHeight (node);
        for (int i = 0; i < BuilderGraphDl::paramRowCount (node); ++i)
            h += paramRowHeightAtIndex (node, i);
        return h;
    }
    if (isViewerToolNode (node))
        return viewerPlotAreaHeight;
    const int n = paramCountForNode (node, recording);
    if (n <= 0)
        return paramRowHeight;
    int h = 0;
    for (int i = 0; i < n; ++i)
        h += paramRowHeightAtIndex (node, i);
    return h;
}

int BuilderGraph::mlStylePortStripHeight (const Node& node, const Recording* recording)
{
    if (isMlPredTruthMonitorToolNode (node))
        return BuilderGraphMlPredTruthMonitor::mlPortStripHeight (node, recording);
    if (BuilderGraphViewerInspect::isDualPortInspectMonitor (node))
        return BuilderGraphViewerInspect::mlPortStripHeight (node, recording);
    if (BuilderGraphFcInspect::isDualPortFcMatrixMonitor (node))
        return BuilderGraphFcInspect::mlPortStripHeight (node, recording);
    if (BuilderGraphRiemannManifold::isRiemannManifoldMonitorToolNode (node))
        return BuilderGraphRiemannManifold::mlPortStripHeight (node, recording);
    if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (node))
        return BuilderGraphMlModelInspector::mlPortStripHeight (node, recording);
    if (BuilderGraphGraphStructureViewer::isGraphStructureViewerToolNode (node))
        return BuilderGraphGraphStructureViewer::mlPortStripHeight (node, recording);
    if (BuilderGraphReconMonitor::isSignalReconstructionMonitorToolNode (node))
        return BuilderGraphReconMonitor::mlPortStripHeight (node, recording);
    if (BuilderGraphLatentExplorer::isLatentSpaceExplorerToolNode (node))
        return BuilderGraphLatentExplorer::mlPortStripHeight (node, recording);
    if (BuilderGraphSnnRasterMonitor::isSnnRasterMonitorToolNode (node))
        return BuilderGraphSnnRasterMonitor::mlPortStripHeight (node, recording);
    if (BuilderGraphSpikeEncoder::isSpikeEncoderToolNode (node))
        return BuilderGraphSpikesPorts::mlPortStripHeight (node, recording);
    if (BuilderGraphDomainPorts::usesDomainStylePortLayout (node))
        return BuilderGraphDomainPorts::mlPortStripHeight (node, recording);
    if (BuilderGraphLeakageAuditor::isLeakageAuditorToolNode (node))
        return BuilderGraphLeakageAuditor::mlPortStripHeight (node, recording);
    if (BuilderGraphSyntheticPorts::usesSyntheticStylePortLayout (node))
        return BuilderGraphSyntheticPorts::mlPortStripHeight (node, recording);
    if (BuilderGraphXdawnSpatialFilter::isXdawnSpatialFilterToolNode (node))
        return BuilderGraphMlPorts::stripHeightForRowCount (2);
    if (BuilderGraphXdawnErpViewer::isXdawnErpViewerToolNode (node))
        return BuilderGraphMlPorts::stripHeightForRowCount (2);
    if (BuilderGraphSpikesPorts::usesSpikesStylePortLayout (node))
        return BuilderGraphSpikesPorts::mlPortStripHeight (node, recording);
    if (BuilderGraphGnnPorts::usesGnnStylePortLayout (node))
        return BuilderGraphGnnPorts::mlPortStripHeight (node, recording);
    if (BuilderGraphDl::isDlPipelineNode (node) || isDlHistoryMonitorToolNode (node) || isDlEvalMonitorToolNode (node))
        return BuilderGraphDl::mlPortStripHeight (node, recording);
    return BuilderGraphMl::mlPortStripHeight (node, recording);
}

bool BuilderGraph::usesMlPortBand (const Node& node, const Recording* recording)
{
    if (node.collapsed)
        return false;
    return mlStylePortStripHeight (node, recording) > 0;
}

bool BuilderGraph::usesStandardPipelineOutPort (const Node& node)
{
    if (isMlPredTruthMonitorToolNode (node))
        return false;
    return BuilderGraphMl::usesStandardPipelineOutPort (node);
}

int BuilderGraph::cardHeightForNode (const Node& node, const Recording* recording)
{
    if (node.collapsed)
        return headerHeight;
    const int portStrip = mlStylePortStripHeight (node, recording);
    const int viewRow = (portStrip > 0) ? 0 : viewPortRowHeight;
    return headerHeight + outPortRowHeight + bodyTopGap + paramBodyHeightForNode (node, recording)
           + cardPaddingBottom + portStrip + viewRow + footerHeight;
}

juce::Point<int> BuilderGraph::requiredCanvasContentSize (const int minWidth, const int minHeight,
                                                          const Recording* recording) const
{
    constexpr int margin = 480;
    if (nodes_.empty())
        return { minWidth, minHeight };

    int maxRight = margin;
    int maxBottom = margin;
    for (const auto& n : nodes_)
    {
        const int h = cardHeightForNode (n, recording);
        maxRight = juce::jmax (maxRight, n.position.x + cardWidth + margin);
        maxBottom = juce::jmax (maxBottom, n.position.y + h + margin);
    }
    return { maxRight, maxBottom };
}

juce::Rectangle<int> BuilderGraph::nodesContentBounds (const Recording* recording) const
{
    if (nodes_.empty())
    {
        constexpr int defaultW = 1200;
        constexpr int defaultH = 800;
        return { defaultCardPositionForNewNode (-1).x - (defaultW - cardWidth) / 2,
                 defaultCardPositionForNewNode (-1).y - (defaultH - cardHeightForParamCount (3, false)) / 2,
                 defaultW,
                 defaultH };
    }

    int minX = std::numeric_limits<int>::max();
    int minY = std::numeric_limits<int>::max();
    int maxX = std::numeric_limits<int>::min();
    int maxY = std::numeric_limits<int>::min();
    for (const auto& n : nodes_)
    {
        const int h = cardHeightForNode (n, recording);
        minX = juce::jmin (minX, n.position.x);
        minY = juce::jmin (minY, n.position.y);
        maxX = juce::jmax (maxX, n.position.x + cardWidth);
        maxY = juce::jmax (maxY, n.position.y + h);
    }
    return { minX, minY, maxX - minX, maxY - minY };
}

juce::Point<int> BuilderGraph::defaultCardPositionForNewNode (int index)
{
    constexpr int canvasW = 50000;
    constexpr int canvasH = 50000;
    constexpr int gap = 16;
    const int defaultH = cardHeightForParamCount (3, false);
    const int originX = canvasW / 2 - 2000;
    const int originY = canvasH / 2 - 1500;
    if (index < 0)
        return { canvasW / 2 - cardWidth / 2, canvasH / 2 - defaultH / 2 };
    return { originX + 80 + (index + 1) * (cardWidth + gap), originY + 80 };
}

int BuilderGraph::addEegNode (int recordingIndex, juce::Point<int> position, juce::String title)
{
    Node n;
    n.id = nextNodeId_++;
    n.kind = NodeKind::eeg;
    n.position = position;
    n.recordingIndex = recordingIndex;
    n.title = title.isNotEmpty() ? std::move (title) : "EEG";
    nodes_.push_back (std::move (n));
    return nodes_.back().id;
}

int BuilderGraph::addDatasetNode (const int folderId,
                                  const std::vector<int>& recordingIndices,
                                  juce::Point<int> position,
                                  juce::String title)
{
    Node n;
    n.id = nextNodeId_++;
    n.kind = NodeKind::dataset;
    n.position = position;
    n.datasetFolderId = folderId;
    n.datasetRecordingIndices = recordingIndices;
    n.title = title.isNotEmpty() ? std::move (title) : "Dataset";
    nodes_.push_back (std::move (n));
    return nodes_.back().id;
}

void BuilderGraph::setDatasetRecordingIndices (const int datasetNodeId, const std::vector<int>& recordingIndices)
{
    if (auto* n = findNode (datasetNodeId))
        if (n->kind == NodeKind::dataset)
            n->datasetRecordingIndices = recordingIndices;
}

void BuilderGraph::setDatasetBatchRunSummary (const int datasetNodeId,
                                              const int succeeded,
                                              const int failed,
                                              const juce::String& summary)
{
    if (auto* n = findNode (datasetNodeId))
    {
        if (n->kind != NodeKind::dataset)
            return;
        n->datasetBatchSucceeded = succeeded;
        n->datasetBatchFailed = failed;
        n->datasetLastRunSummary = summary;
    }
}

void BuilderGraph::setBatchRunPooledDatasetNode (const int datasetNodeId)
{
    batchRunPooledDatasetNodeId_ = datasetNodeId;
    BuilderRejectRunner::setActivePooledDatasetNode (datasetNodeId);
}

void BuilderGraph::clearBatchRunPooledDatasetNode()
{
    batchRunPooledDatasetNodeId_ = -1;
    BuilderRejectRunner::clearActivePooledDatasetNode();
}

int BuilderGraph::findPooledDatasetNodeId() const
{
    for (const auto& n : nodes_)
    {
        if (BuilderGraphDataset::isPooledMode (n) && ! n.datasetRecordingIndices.empty())
            return n.id;
    }
    return -1;
}

int BuilderGraph::findPooledDatasetNodeIdForRecordings (const std::vector<int>& recordingIndices) const
{
    int bestId = -1;
    int bestOverlap = -1;

    for (const auto& n : nodes_)
    {
        if (! BuilderGraphDataset::isPooledMode (n) || n.datasetRecordingIndices.empty())
            continue;

        if (recordingIndices.empty())
            return n.id;

        int overlap = 0;
        for (const int recIdx : recordingIndices)
        {
            if (recIdx < 0)
                continue;
            for (const int dsRec : n.datasetRecordingIndices)
                if (dsRec == recIdx)
                {
                    ++overlap;
                    break;
                }
        }

        if (overlap > bestOverlap)
        {
            bestOverlap = overlap;
            bestId = n.id;
        }
    }

    if (bestId >= 0 && bestOverlap > 0)
        return bestId;

    return findPooledDatasetNodeId();
}

void BuilderGraph::setBatchRunRecordingOverride (const int recordingIndex)
{
    batchRunRecordingOverride_ = recordingIndex;
}

void BuilderGraph::clearBatchRunRecordingOverride()
{
    batchRunRecordingOverride_ = -1;
}

int BuilderGraph::addToolNode (juce::Point<int> position,
                               juce::String title,
                               juce::String builtinId,
                               juce::String sbuilderPath,
                               Recording::ToolInstance toolDefaults,
                               int inputFromNodeId)
{
    Node n;
    n.id = nextNodeId_++;
    n.kind = NodeKind::tool;
    n.position = position;
    n.title = title.isNotEmpty() ? std::move (title) : builtinId;
    n.builtinId = std::move (builtinId);
    n.sbuilderPath = std::move (sbuilderPath);
    n.toolInstance = std::move (toolDefaults);
    n.inputFromNodeId = inputFromNodeId;
    if (n.toolInstance.name.isEmpty())
        n.toolInstance.name = n.builtinId;
    nodes_.push_back (std::move (n));
    if (isHighPassToolNode (nodes_.back()))
        syncHighPassNodeState (nodes_.back());
    if (isLowPassToolNode (nodes_.back()))
        syncLowPassNodeState (nodes_.back());
    if (isBandPassToolNode (nodes_.back()))
        syncBandPassNodeState (nodes_.back());
    if (isPolyBandPassToolNode (nodes_.back()))
        syncPolyBandPassNodeState (nodes_.back());
    if (isCarToolNode (nodes_.back()))
        syncCarNodeState (nodes_.back());
    if (isCsdToolNode (nodes_.back()))
        syncCsdNodeState (nodes_.back());
    if (isViewerToolNode (nodes_.back()))
        syncViewerNodeState (nodes_.back());
    if (isTopoMonitorToolNode (nodes_.back()))
        syncTopoMonitorNodeState (nodes_.back());
    if (isSpectrogramMonitorToolNode (nodes_.back()))
        syncSpectrogramMonitorNodeState (nodes_.back());
    if (isScatterMonitorToolNode (nodes_.back()))
        BuilderGraphScatter::syncScatterMonitorNodeState (nodes_.back());
    if (BuilderGraphPsd::isPsdMonitorToolNode (nodes_.back()))
        BuilderGraphPsd::syncPsdMonitorNodeState (nodes_.back());
    if (BuilderGraphErp::isErpMonitorToolNode (nodes_.back()))
        BuilderGraphErp::syncErpMonitorNodeState (nodes_.back());
    if (BuilderGraphTrialMap::isTrialMapMonitorToolNode (nodes_.back()))
        BuilderGraphTrialMap::syncTrialMapMonitorNodeState (nodes_.back());
    if (BuilderGraphEpochingMonitor::isEpochingMonitorToolNode (nodes_.back()))
        BuilderGraphEpochingMonitor::syncEpochingMonitorNodeState (nodes_.back());
    if (BuilderGraphAutoRejectMonitor::isAutoRejectLogMonitorToolNode (nodes_.back()))
        BuilderGraphAutoRejectMonitor::syncAutoRejectLogMonitorNodeState (nodes_.back());
    if (BuilderGraphMneThresholdMonitor::isMneThresholdMonitorToolNode (nodes_.back()))
        BuilderGraphMneThresholdMonitor::syncMneThresholdMonitorNodeState (nodes_.back());
    if (BuilderGraphAveragingMonitor::isAveragingJointMonitorToolNode (nodes_.back()))
        BuilderGraphAveragingMonitor::syncAveragingJointMonitorNodeState (nodes_.back());
    if (BuilderGraphChannelMathMonitor::isChannelMathJointMonitorToolNode (nodes_.back()))
        BuilderGraphChannelMathMonitor::syncChannelMathJointMonitorNodeState (nodes_.back());
    if (BuilderGraphAveraging::isAveragingToolNode (nodes_.back()))
        BuilderGraphAveraging::syncAveragingNodeState (nodes_.back());
    if (BuilderGraphChannelMath::isChannelMathToolNode (nodes_.back()))
        BuilderGraphChannelMath::syncChannelMathNodeState (nodes_.back());
    if (BuilderGraphPsdWelchMonitor::isPsdWelchPlotMonitorToolNode (nodes_.back()))
        BuilderGraphPsdWelchMonitor::syncPsdWelchPlotMonitorNodeState (nodes_.back());
    if (BuilderGraphPsdWelch::isPsdWelchToolNode (nodes_.back()))
        BuilderGraphPsdWelch::syncPsdWelchNodeState (nodes_.back());
    if (BuilderGraphMorletTfrMonitor::isMorletTfrHeatmapMonitorToolNode (nodes_.back()))
        BuilderGraphMorletTfrMonitor::syncMorletTfrHeatmapMonitorNodeState (nodes_.back());
    if (BuilderGraphMorletTfr::isMorletTfrToolNode (nodes_.back()))
        BuilderGraphMorletTfr::syncMorletTfrNodeState (nodes_.back());
    if (BuilderGraphResampleMonitor::isResampleSummaryMonitorToolNode (nodes_.back()))
        BuilderGraphResampleMonitor::syncResampleSummaryMonitorNodeState (nodes_.back());
    if (BuilderGraphResample::isResampleToolNode (nodes_.back()))
        BuilderGraphResample::syncResampleNodeState (nodes_.back());
    if (BuilderGraphDropChannelsMonitor::isDropChannelsSummaryMonitorToolNode (nodes_.back()))
        BuilderGraphDropChannelsMonitor::syncDropChannelsSummaryMonitorNodeState (nodes_.back());
    if (BuilderGraphDropChannels::isDropChannelsToolNode (nodes_.back()))
        BuilderGraphDropChannels::syncDropChannelsNodeState (nodes_.back());
    if (BuilderGraphExportMonitor::isExportSummaryMonitorToolNode (nodes_.back()))
        BuilderGraphExportMonitor::syncExportSummaryMonitorNodeState (nodes_.back());
    if (BuilderGraphExportData::isExportDataToolNode (nodes_.back()))
        BuilderGraphExportData::syncExportDataNodeState (nodes_.back());
    if (BuilderGraphManualInterpolationMonitor::isManualInterpolationTopoMonitorToolNode (nodes_.back()))
        BuilderGraphManualInterpolationMonitor::syncManualInterpolationTopoMonitorNodeState (nodes_.back());
    if (BuilderGraphManualInterpolation::isManualInterpolationToolNode (nodes_.back()))
        BuilderGraphManualInterpolation::syncManualInterpolationNodeState (nodes_.back());
    if (BuilderGraphBasicStatsMonitor::isBasicStatsReportMonitorToolNode (nodes_.back()))
        BuilderGraphBasicStatsMonitor::syncBasicStatsReportMonitorNodeState (nodes_.back());
    if (BuilderGraphBasicStats::isBasicStatsTtestToolNode (nodes_.back()))
        BuilderGraphBasicStats::syncBasicStatsTtestNodeState (nodes_.back());
    if (BuilderGraphFunctionalConnectivityMonitor::isFunctionalConnectivityMatrixMonitorToolNode (nodes_.back()))
        BuilderGraphFunctionalConnectivityMonitor::syncFunctionalConnectivityMatrixMonitorNodeState (nodes_.back());
    if (BuilderGraphConfusionMatrixMonitor::isConfusionMatrixMonitorToolNode (nodes_.back()))
        BuilderGraphConfusionMatrixMonitor::syncConfusionMatrixMonitorNodeState (nodes_.back());
    if (BuilderGraphClassificationReportMonitor::isClassificationReportMonitorToolNode (nodes_.back()))
        BuilderGraphClassificationReportMonitor::syncClassificationReportMonitorNodeState (nodes_.back());
    if (BuilderGraphRocAucMonitor::isRocAucMonitorToolNode (nodes_.back()))
        BuilderGraphRocAucMonitor::syncRocAucMonitorNodeState (nodes_.back());
    if (BuilderGraphFunctionalConnectivity::isFunctionalConnectivityToolNode (nodes_.back()))
        BuilderGraphFunctionalConnectivity::syncFunctionalConnectivityNodeState (nodes_.back());
    if (BuilderGraphBaselineMonitor::isBaselineCorrectionSummaryMonitorToolNode (nodes_.back()))
        BuilderGraphBaselineMonitor::syncBaselineCorrectionSummaryMonitorNodeState (nodes_.back());
    if (BuilderGraphBaseline::isBaselineCorrectionToolNode (nodes_.back()))
        BuilderGraphBaseline::syncBaselineCorrectionNodeState (nodes_.back());
    if (BuilderGraphForwardModelMonitor::isForwardModelSummaryMonitorToolNode (nodes_.back()))
        BuilderGraphForwardModelMonitor::syncForwardModelSummaryMonitorNodeState (nodes_.back());
    if (BuilderGraphForwardModel::isForwardModelToolNode (nodes_.back()))
        BuilderGraphForwardModel::syncForwardModelNodeState (nodes_.back());
    if (BuilderGraphConcatenateMonitor::isConcatenateSummaryMonitorToolNode (nodes_.back()))
        BuilderGraphConcatenateMonitor::syncConcatenateSummaryMonitorNodeState (nodes_.back());
    if (BuilderGraphConcatenate::isConcatenateEpochsToolNode (nodes_.back()))
        BuilderGraphConcatenate::syncConcatenateNodeState (nodes_.back());
    if (BuilderGraphSourceEstimateMonitor::isSourceEstimateBrainMonitorToolNode (nodes_.back()))
        BuilderGraphSourceEstimateMonitor::syncSourceEstimateBrainMonitorNodeState (nodes_.back());
    if (BuilderGraphSourceEstimate::isSourceEstimateToolNode (nodes_.back()))
        BuilderGraphSourceEstimate::syncSourceEstimateNodeState (nodes_.back());
    if (BuilderGraphClusterPermutation::isClusterPermutationToolNode (nodes_.back()))
        BuilderGraphClusterPermutation::syncClusterPermutationNodeState (nodes_.back());
    if (isEventsStemMonitorToolNode (nodes_.back()))
        BuilderGraphEventsStem::syncEventsStemMonitorNodeState (nodes_.back());
    if (isCspToolNode (nodes_.back()))
        syncCspNodeState (nodes_.back());
    if (BuilderGraphIca::isIcaToolNode (nodes_.back()))
        BuilderGraphIca::syncIcaNodeState (nodes_.back());
    if (isEventsReadToolNode (nodes_.back()))
        syncEventsReadNodeState (nodes_.back());
    if (isEventMapperToolNode (nodes_.back()))
        syncEventMapperNodeState (nodes_.back());
    if (isLatencyShifterToolNode (nodes_.back()))
        syncLatencyShifterNodeState (nodes_.back());
    if (isBehavioralLinkerToolNode (nodes_.back()))
        syncBehavioralLinkerNodeState (nodes_.back());
    if (BuilderGraphReject::isEpochingToolNode (nodes_.back()))
        BuilderGraphReject::syncEpochingNodeState (nodes_.back());
    if (BuilderGraphReject::isAutoRejectToolNode (nodes_.back()))
        BuilderGraphReject::syncAutoRejectNodeState (nodes_.back());
    if (BuilderGraphReject::isMneThresholdRejectToolNode (nodes_.back()))
        BuilderGraphReject::syncMneThresholdNodeState (nodes_.back());
    if (BuilderGraphSvm::isSvmToolNode (nodes_.back()))
        BuilderGraphSvm::syncSvmNodeState (nodes_.back());
    if (BuilderGraphSvm::isSvmTrainToolNode (nodes_.back()))
        BuilderGraphSvm::syncSvmTrainNodeState (nodes_.back());
    if (BuilderGraphRiemann::isRiemannClassifierToolNode (nodes_.back()))
        BuilderGraphRiemann::syncRiemannNodeState (nodes_.back());
    if (BuilderGraphRiemannManifold::isRiemannManifoldMonitorToolNode (nodes_.back()))
        BuilderGraphRiemannManifold::syncRiemannManifoldNodeState (nodes_.back());
    if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (nodes_.back()))
        BuilderGraphMlModelInspector::syncMlModelInspectorNodeState (nodes_.back());
    if (BuilderGraphGraphStructureViewer::isGraphStructureViewerToolNode (nodes_.back()))
        BuilderGraphGraphStructureViewer::syncNodeState (nodes_.back());
    if (BuilderGraphAutoencoder::isAutoencoderArchitectureToolNode (nodes_.back()))
        BuilderGraphAutoencoder::syncAutoencoderNodeState (nodes_.back());
    if (BuilderGraphSpikeEncoder::isSpikeEncoderToolNode (nodes_.back()))
        BuilderGraphSpikeEncoder::syncSpikeEncoderNodeState (nodes_.back());
    if (BuilderGraphSnn::isSnnArchitectureToolNode (nodes_.back()))
        BuilderGraphSnn::syncSnnNodeState (nodes_.back());
    if (BuilderGraphSnnRasterMonitor::isSnnRasterMonitorToolNode (nodes_.back()))
        BuilderGraphSnnRasterMonitor::syncNodeState (nodes_.back());
    if (BuilderGraphReconMonitor::isSignalReconstructionMonitorToolNode (nodes_.back()))
        BuilderGraphReconMonitor::syncNodeState (nodes_.back());
    if (BuilderGraphLatentExplorer::isLatentSpaceExplorerToolNode (nodes_.back()))
        BuilderGraphLatentExplorer::syncNodeState (nodes_.back());
    if (BuilderGraphDomainSplitter::isDomainSplitterToolNode (nodes_.back()))
        BuilderGraphDomainSplitter::syncDomainSplitterNodeState (nodes_.back());
    if (BuilderGraphTransferLearning::isTransferLearningArchitectureToolNode (nodes_.back()))
        BuilderGraphTransferLearning::syncTransferLearningNodeState (nodes_.back());
    if (BuilderGraphDomainAlignmentMonitor::isDomainAlignmentMonitorToolNode (nodes_.back()))
        BuilderGraphDomainAlignmentMonitor::syncNodeState (nodes_.back());
    if (BuilderGraphGenerativeArchitecture::isGenerativeArchitectureToolNode (nodes_.back()))
        BuilderGraphGenerativeArchitecture::syncGenerativeArchitectureNodeState (nodes_.back());
    if (BuilderGraphAdversarialFit::isAdversarialFitToolNode (nodes_.back()))
        BuilderGraphAdversarialFit::syncAdversarialFitNodeState (nodes_.back());
    if (BuilderGraphSyntheticInjector::isSyntheticInjectorToolNode (nodes_.back()))
        BuilderGraphSyntheticInjector::syncSyntheticInjectorNodeState (nodes_.back());
    if (BuilderGraphSyntheticInspector::isSyntheticInspectorToolNode (nodes_.back()))
        BuilderGraphSyntheticInspector::syncNodeState (nodes_.back());
    if (BuilderGraphFilterBankExtractor::isFilterBankExtractorToolNode (nodes_.back()))
        BuilderGraphFilterBankExtractor::syncNodeState (nodes_.back());
    if (BuilderGraphFbcspClassifier::isFbcspClassifierToolNode (nodes_.back()))
        BuilderGraphFbcspClassifier::syncNodeState (nodes_.back());
    if (BuilderGraphFbcspSelectionViewer::isFbcspSelectionViewerToolNode (nodes_.back()))
        BuilderGraphFbcspSelectionViewer::syncNodeState (nodes_.back());
    if (BuilderGraphXdawnSpatialFilter::isXdawnSpatialFilterToolNode (nodes_.back()))
        BuilderGraphXdawnSpatialFilter::syncNodeState (nodes_.back());
    if (BuilderGraphXdawnClassifier::isXdawnClassifierToolNode (nodes_.back()))
        BuilderGraphXdawnClassifier::syncNodeState (nodes_.back());
    if (BuilderGraphXdawnErpViewer::isXdawnErpViewerToolNode (nodes_.back()))
        BuilderGraphXdawnErpViewer::syncNodeState (nodes_.back());
    if (BuilderGraphGnn::isGraphAdjacencyBuilderToolNode (nodes_.back()))
        BuilderGraphGnn::syncGraphAdjacencyBuilderNodeState (nodes_.back());
    if (BuilderGraphGnn::isGnnArchitectureToolNode (nodes_.back()))
        BuilderGraphGnn::syncGnnArchitectureNodeState (nodes_.back());
    if (BuilderGraphGnn::isGnnBrainMonitorToolNode (nodes_.back()))
        BuilderGraphGnn::syncGnnBrainMonitorNodeState (nodes_.back());
    if (BuilderGraphEegNet::isEegNetToolNode (nodes_.back()))
        BuilderGraphEegNet::syncEegNetNodeState (nodes_.back());
    if (BuilderGraphDeepConvNet::isDeepConvNetToolNode (nodes_.back()))
        BuilderGraphDeepConvNet::syncNodeState (nodes_.back());
    if (BuilderGraphShallowConvNet::isShallowConvNetToolNode (nodes_.back()))
        BuilderGraphShallowConvNet::syncNodeState (nodes_.back());
    if (BuilderGraphEegTcNet::isEegTcNetToolNode (nodes_.back()))
        BuilderGraphEegTcNet::syncNodeState (nodes_.back());
    if (BuilderGraphEegConformer::isEegConformerToolNode (nodes_.back()))
        BuilderGraphEegConformer::syncNodeState (nodes_.back());
    if (BuilderGraphTSCeption::isTSCeptionToolNode (nodes_.back()))
        BuilderGraphTSCeption::syncNodeState (nodes_.back());
    if (BuilderGraphEegTransformer::isEegTransformerToolNode (nodes_.back()))
        BuilderGraphEegTransformer::syncEegTransformerNodeState (nodes_.back());
    if (BuilderGraphDl::isDlPipelineNode (nodes_.back()))
        BuilderGraphDl::syncNodeState (nodes_.back());
    if (BuilderGraphLeakageAuditor::isLeakageAuditorToolNode (nodes_.back()))
        BuilderGraphLeakageAuditor::syncLeakageAuditorNodeState (nodes_.back());
    else if (BuilderGraphMl::isMlPipelineNode (nodes_.back()))
    {
        BuilderGraphMl::applyLabelExtractorCreationDefaults (nodes_.back().toolInstance);
        BuilderGraphMl::syncNodeState (nodes_.back());
    }
    CardGraphSync::ensureNodeCardId (nodes_.back());
    return nodes_.back().id;
}

int BuilderGraph::getPrimaryRecordingIndex() const
{
    if (batchRunRecordingOverride_ >= 0)
        return batchRunRecordingOverride_;

    for (const auto& n : nodes_)
    {
        if (n.kind == NodeKind::eeg && n.recordingIndex >= 0)
            return n.recordingIndex;
        if (n.kind == NodeKind::dataset && ! n.datasetRecordingIndices.empty())
            return n.datasetRecordingIndices.front();
    }
    return -1;
}

std::vector<int> BuilderGraph::getUpstreamToolChainToNode (const int terminalNodeId) const
{
    std::vector<int> rev;
    std::set<int> visited;
    int cur = terminalNodeId;
    while (cur >= 0)
    {
        if (visited.count (cur) != 0)
            break;
        visited.insert (cur);

        if (const auto* n = findNode (cur))
        {
            if (n->kind == NodeKind::tool)
                rev.push_back (cur);
            if (n->kind == NodeKind::eeg || n->kind == NodeKind::dataset)
                break;
            cur = n->inputFromNodeId;
        }
        else
            break;
    }
    std::reverse (rev.begin(), rev.end());
    return rev;
}

std::vector<int> BuilderGraph::getToolChainFromSourceNode (const int sourceNodeId) const
{
    std::vector<int> order;
    if (auto* src = findNode (sourceNodeId))
    {
        if (! isPipelineSourceNode (*src))
            return order;
    }
    else
        return order;

    int startId = -1;
    for (const auto& n : nodes_)
    {
        if (n.kind == NodeKind::tool && n.inputFromNodeId == sourceNodeId)
        {
            startId = n.id;
            break;
        }
    }
    if (startId < 0)
        return order;

    std::set<int> visited;
    int cur = startId;
    while (cur >= 0)
    {
        if (visited.count (cur) != 0)
            break;
        visited.insert (cur);

        order.push_back (cur);
        int next = -1;
        for (const auto& n : nodes_)
        {
            if (n.kind == NodeKind::tool && n.inputFromNodeId == cur)
            {
                if (BuilderGraphMl::isMlPipelineNode (n))
                    continue;
                next = n.id;
                break;
            }
        }
        cur = next;
    }
    return order;
}

std::vector<int> BuilderGraph::getToolChainFromEegNode (int eegNodeId) const
{
    return getToolChainFromSourceNode (eegNodeId);
}

int BuilderGraph::findEegNodeIdForRecording (const int recordingIndex) const
{
    if (recordingIndex < 0)
        return -1;

    for (const auto& n : nodes_)
        if (n.kind == NodeKind::eeg && n.recordingIndex == recordingIndex)
            return n.id;

    return -1;
}

int BuilderGraph::findDatasetNodeIdContainingRecording (const int recordingIndex) const
{
    if (recordingIndex < 0)
        return -1;

    for (const auto& n : nodes_)
    {
        if (n.kind != NodeKind::dataset)
            continue;
        for (const int recIdx : n.datasetRecordingIndices)
            if (recIdx == recordingIndex)
                return n.id;
    }
    return -1;
}

int BuilderGraph::findEpochingNodeIdInEegChain (const int eegNodeId) const
{
    for (const int toolId : getToolChainFromEegNode (eegNodeId))
        if (const auto* n = findNode (toolId))
            if (BuilderGraphReject::isEpochingToolNode (*n))
                return toolId;

    return -1;
}

namespace
{
bool pipelineSourceContainsRecording (const BuilderGraph& graph, const int sourceNodeId, const int recordingIndex)
{
    if (recordingIndex < 0 || sourceNodeId < 0)
        return false;

    const auto* src = graph.findNode (sourceNodeId);
    if (src == nullptr)
        return false;

    if (src->kind == BuilderGraph::NodeKind::eeg)
        return src->recordingIndex == recordingIndex;

    if (src->kind == BuilderGraph::NodeKind::dataset)
    {
        for (const int recIdx : src->datasetRecordingIndices)
            if (recIdx == recordingIndex)
                return true;
    }

    return false;
}

int findPipelineSourceNodeId (const BuilderGraph& graph, const int nodeId)
{
    std::set<int> visited;
    int cur = nodeId;
    while (cur >= 0)
    {
        if (! visited.insert (cur).second)
            break;

        const auto* n = graph.findNode (cur);
        if (n == nullptr)
            break;

        if (n->kind == BuilderGraph::NodeKind::eeg || n->kind == BuilderGraph::NodeKind::dataset)
            return cur;

        if (n->inputFromNodeId >= 0)
        {
            cur = n->inputFromNodeId;
            continue;
        }
        break;
    }
    return -1;
}
} // namespace

int BuilderGraph::findEpochingNodeIdForRecording (const int recordingIndex) const
{
    if (recordingIndex < 0)
        return -1;

    for (const auto& n : nodes_)
    {
        if (n.bypassed || ! BuilderGraphReject::isEpochingToolNode (n))
            continue;

        const int sourceId = findPipelineSourceNodeId (*this, n.id);
        if (pipelineSourceContainsRecording (*this, sourceId, recordingIndex))
            return n.id;
    }

    if (const int datasetId = findDatasetNodeIdContainingRecording (recordingIndex); datasetId >= 0)
        if (const int epId = findEpochingNodeIdInEegChain (datasetId); epId >= 0)
            return epId;

    if (const int eegId = findEegNodeIdForRecording (recordingIndex); eegId >= 0)
        if (const int epId = findEpochingNodeIdInEegChain (eegId); epId >= 0)
            return epId;

    for (const auto& n : nodes_)
    {
        if (n.bypassed)
            continue;
        if (! BuilderGraphMl::acceptsEpochsInput (n) && ! BuilderGraphDl::acceptsEpochsInput (n))
            continue;
        if (BuilderGraphMl::resolveRecordingForEpochsNode (*this, n.id) != recordingIndex)
            continue;
        if (const int eid = BuilderGraphMl::findEpochingNodeIdForMlNode (*this, n.id); eid >= 0)
            return eid;
    }

    return -1;
}

void BuilderGraph::setMlEpochingSource (const int nodeId, const int epochingNodeId)
{
    if (auto* n = findNode (nodeId))
        n->mlEpochingSourceNodeId = epochingNodeId;
}

void BuilderGraph::clearMlEpochingSource (const int nodeId)
{
    if (auto* n = findNode (nodeId))
        n->mlEpochingSourceNodeId = kDisconnected;
}

std::vector<BuilderGraph::ConnectedPipeline> BuilderGraph::getConnectedPipelineRuns() const
{
    std::vector<ConnectedPipeline> runs;
    for (const auto& n : nodes_)
    {
        if (n.kind == NodeKind::eeg && n.recordingIndex >= 0)
        {
            auto chain = getToolChainFromSourceNode (n.id);
            if (chain.empty())
                continue;
            ConnectedPipeline run;
            run.eegNodeId = n.id;
            run.recordingIndex = n.recordingIndex;
            run.toolNodeIds = std::move (chain);
            runs.push_back (std::move (run));
            continue;
        }

        if (n.kind == NodeKind::dataset && n.datasetFolderId >= 0)
        {
            auto chain = getToolChainFromSourceNode (n.id);
            if (chain.empty() || n.datasetRecordingIndices.empty())
                continue;

            for (size_t mi = 0; mi < n.datasetRecordingIndices.size(); ++mi)
            {
                const int recIdx = n.datasetRecordingIndices[mi];
                if (recIdx < 0)
                    continue;
                ConnectedPipeline run;
                run.eegNodeId = n.id;
                run.recordingIndex = recIdx;
                run.toolNodeIds = chain;
                run.fromDatasetBatch = true;
                run.datasetMemberIndex = (int) mi;
                runs.push_back (std::move (run));
            }
        }
    }
    return runs;
}

std::vector<int> BuilderGraph::getEffectiveToolNodeOrder() const
{
    for (const auto& n : nodes_)
    {
        if (isPipelineSourceNode (n))
        {
            auto order = getToolChainFromSourceNode (n.id);
            if (! order.empty())
                return order;
        }
    }
    return {};
}

void BuilderGraph::remapRecordingIndexAfterDelete (int deletedIndex)
{
    for (auto& n : nodes_)
    {
        if (n.recordingIndex == deletedIndex)
            n.recordingIndex = -1;
        else if (n.recordingIndex > deletedIndex)
            --n.recordingIndex;

        for (int& ri : n.datasetRecordingIndices)
        {
            if (ri == deletedIndex)
                ri = -1;
            else if (ri > deletedIndex)
                --ri;
        }
        n.datasetRecordingIndices.erase (
            std::remove_if (n.datasetRecordingIndices.begin(), n.datasetRecordingIndices.end(),
                            [] (const int x) { return x < 0; }),
            n.datasetRecordingIndices.end());
    }
}

void BuilderGraph::permuteRecordingIndices (const std::vector<int>& oldToNew)
{
    for (auto& n : nodes_)
    {
        if (n.recordingIndex >= 0 && n.recordingIndex < (int) oldToNew.size())
            n.recordingIndex = oldToNew[(size_t) n.recordingIndex];

        for (int& ri : n.datasetRecordingIndices)
            if (ri >= 0 && ri < (int) oldToNew.size())
                ri = oldToNew[(size_t) ri];
        n.datasetRecordingIndices.erase (
            std::remove_if (n.datasetRecordingIndices.begin(), n.datasetRecordingIndices.end(),
                            [] (const int x) { return x < 0; }),
            n.datasetRecordingIndices.end());
    }
}

bool BuilderGraph::isNodeConnected (int nodeId) const
{
    if (auto* n = findNode (nodeId))
    {
        if (hasDualEpochInputs (*n))
            return n->inputFromNodeId >= 0 && n->secondInputFromNodeId >= 0;
        return n->kind == NodeKind::eeg || n->kind == NodeKind::dataset || n->inputFromNodeId >= 0;
    }
    return false;
}

bool BuilderGraph::isContinuousFrequencyFilterToolNode (const Node& node)
{
    return isNotchToolNode (node) || isHighPassToolNode (node) || isLowPassToolNode (node)
           || isBandPassToolNode (node) || isPolyBandPassToolNode (node);
}

bool BuilderGraph::hasRejectNodeUpstream (const int nodeId) const
{
    const Node* cur = findNode (nodeId);
    while (cur != nullptr)
    {
        if (cur->kind == NodeKind::tool && BuilderGraphReject::isRejectPipelineToolNode (*cur))
            return true;
        if (cur->kind == NodeKind::eeg || cur->kind == NodeKind::dataset || cur->inputFromNodeId < 0)
            break;
        cur = findNode (cur->inputFromNodeId);
    }
    return false;
}

bool BuilderGraph::outputAllowsMultipleInLinks (const Node& sourceNode)
{
    if (BuilderGraphReject::isEpochingToolNode (sourceNode))
        return true;
    if (BuilderGraphReject::isAutoRejectToolNode (sourceNode))
        return true;
    if (BuilderGraphReject::isMneThresholdRejectToolNode (sourceNode))
        return true;
    if (BuilderGraphBaseline::isBaselineCorrectionToolNode (sourceNode))
        return true;
    return false;
}

bool BuilderGraph::canConnectToolInput (const int targetNodeId, const int sourceNodeId) const
{
    return toolInputLinkBlockedReason (targetNodeId, sourceNodeId).isEmpty();
}

juce::String BuilderGraph::toolInputLinkBlockedReason (const int targetNodeId,
                                                       const int sourceNodeId) const
{
    const auto* target = findNode (targetNodeId);
    const auto* src = findNode (sourceNodeId);
    if (target == nullptr || src == nullptr || target->kind != NodeKind::tool)
        return {};

    if (isContinuousFrequencyFilterToolNode (*target) && hasRejectNodeUpstream (sourceNodeId))
    {
        return "Notch / Band Pass / High Pass must be upstream of Epoching and Reject "
               "(continuous filters on raw before epoching).";
    }
    if (BuilderGraphSourceEstimate::isSourceEstimateToolNode (*target))
    {
        if (BuilderGraphSourceEstimate::acceptsEvokedInput (*src))
            return {};
        if (BuilderGraphSourceEstimate::acceptsForwardInput (*src))
            return {};
        return "Source Estimate IN A: Averaging or Channel Math. IN B: Forward Model.";
    }
    if (BuilderGraphClusterPermutation::isClusterPermutationToolNode (*target))
    {
        if (BuilderGraphClusterPermutation::acceptsEpochsInput (*src))
            return {};
        return "Cluster Permutation IN A/B: Epoching upstream on each branch.";
    }
    if (BuilderGraphBasicStats::isBasicStatsTtestToolNode (*target))
    {
        if (BuilderGraphBasicStats::acceptsEpochsInput (*src))
            return {};
        return "Basic Stats IN A/B: Epoching upstream on each branch.";
    }
    if (BuilderGraphSvm::isSvmToolNode (*target))
        return "SVM is hyperparameter config only: leave IN empty. Wire MODEL OUT (yellow) to Model Fit MODEL IN.";
    if (BuilderGraphMl::isMlPipelineNode (*target))
    {
        if (BuilderGraphReject::isEpochingToolNode (*src))
        {
            if (BuilderGraphMl::acceptsEpochsInput (*target))
                return {};
            return "Do not link Epoching to this ML card on green IN. Use cyan DATA from Bandpower and magenta TGT from Label into Split.";
        }
        if (isEventsReadToolNode (*src) || isEventMapperToolNode (*src))
            return "ML cards are not on the event chain. Place Epoching on the EEG path, then wire DATA/TARGET ports.";
    }
    return {};
}

bool BuilderGraph::pipelineHasFrequencyFilterAfterReject (const int eegNodeId) const
{
    bool seenReject = false;
    for (const int nodeId : getToolChainFromEegNode (eegNodeId))
    {
        const auto* n = findNode (nodeId);
        if (n == nullptr || n->bypassed)
            continue;
        if (BuilderGraphReject::isRejectPipelineToolNode (*n))
            seenReject = true;
        else if (seenReject && isContinuousFrequencyFilterToolNode (*n))
            return true;
    }
    return false;
}

bool BuilderGraph::isNodeInPipeline (const Node& node) const
{
    if (node.bypassed)
        return false;
    if (node.kind == NodeKind::eeg || node.kind == NodeKind::dataset)
        return true;
    if (node.inputFromNodeId < 0)
        return false;
    if (isEventsReadToolNode (node) || isEventMapperToolNode (node) || isLatencyShifterToolNode (node)
        || isBehavioralLinkerToolNode (node) || BuilderGraphReject::isRejectPipelineToolNode (node))
        return isNodeConnected (node.id);
    if (isViewerToolNode (node))
        return isNodeConnected (node.id);
    const auto& t = node.toolInstance;
    const bool active = (! t.name.equalsIgnoreCase ("NOTCH")
                         && ! t.name.equalsIgnoreCase ("BAND B1")
                         && ! t.name.equalsIgnoreCase ("BAND B2")
                         && ! t.name.equalsIgnoreCase ("RE-REF")
                         && ! isCarToolNode (node)
                         && ! isCsdToolNode (node))
                        || (t.order != 0);
    return isNodeConnected (node.id) && active;
}

juce::String BuilderGraph::categoryForBuiltinId (const juce::String& id)
{
    const auto name = id.toUpperCase();
    if (name == "SIGNAL PROCESSOR")
        return "PROC";
    if (name == "SENSOR HEALTH CHECK")
        return "CHECK";
    if (name == "STATSS" || name == "EXPONENT" || name == "EEGNET")
        return "TOOL";
    if (name == NaiveBayesQdaTool::displayName().toUpperCase())
        return "CLASS";
    if (name == "SVM" || name == "SVM TRAIN" || name.contains ("SUPPORT VECTOR"))
        return "CLASS";
    if (name == "EPOCHS VECTORIZER" || name == "LABEL EXTRACTOR" || name == "STANDARD SCALER"
        || name == "BANDPOWER EXTRACTOR"         || name == "TRAIN TEST SPLIT" || name == "LEAKAGE AUDITOR" || name == "MODEL FIT"
        || name == "MODEL PREDICT")
        return "CLASS";
    if (name == "KNOB")
        return "UI";
    if (name == "R1 REJECT" || name == "NEURICA")
        return "CLEANING";
    if (name == "2D MAP" || name == "TOPOMAP")
        return "VIZ";
    if (name == "CAR" || name == "COMMON AVERAGE REFERENCE" || name.contains ("COMMON AVERAGE"))
        return "SPATIAL";
    if (name == "CSD" || name.contains ("LAPLANDIAN") || name.contains ("CURRENT SOURCE"))
        return "SPATIAL";
    if (name == "CSP" || name.contains ("COMMON SPATIAL PATTERN"))
        return "SPATIAL";
    if (name == "TOPO MONITOR" || name == "TOPO_MONITOR" || name.contains ("TOPO MONITOR"))
        return "VIEWER";
    if (name == "SPECTROGRAM MONITOR" || name == "SPECTROGRAM_MONITOR" || name == "ERSP MONITOR"
        || name.contains ("SPECTROGRAM MONITOR"))
        return "VIEWER";
    if (name == "SCATTER MONITOR" || name == "SCATTER_MONITOR" || name == "POINT CLOUD MONITOR"
        || name.contains ("SCATTER MONITOR"))
        return "VIEWER";
    if (name == "MONITOR" || name == "VIEWER" || name == "VIEWER PLOT" || name == "PLOT HOST"
        || name.contains ("VIEWER"))
        return "VIEWER";
    if (name == "READ EVENTS" || name == "READ_EVENTS" || name.contains ("READ EVENT"))
        return "EVENTS";
    if (name == "EVENT MAPPER" || name == "EVENT_MAPPER" || name.contains ("EVENT MAP"))
        return "EVENTS";
    if (name == "LATENCY SHIFTER" || name == "LATENCY_SHIFTER" || name.contains ("TIME SHIFT")
        || name.contains ("LATENCY"))
        return "EVENTS";
    if (name == "BEHAVIORAL LINKER" || name == "BEHAVIORAL_LINKER" || name.contains ("SEQUENCE")
        || name.contains ("LINKER"))
        return "EVENTS";
    if (name == "EPOCHING" || name == "EPOCH")
        return "REJECT";
    if (name == "AUTO_REJECT" || name == "AUTOREJECT" || name.contains ("AUTOREJECT"))
        return "REJECT";
    if (name == "MNE THRESHOLD REJECT" || name == "MNE_THRESHOLD" || name.contains ("THRESHOLD REJECT"))
        return "REJECT";
    if (name == "AVERAGING" || name == "ERP AVERAGE" || name == "EVOKED AVERAGE"
        || name.contains ("AVERAGING"))
        return "REJECT";
    if (name == "AVERAGING JOINT" || name.contains ("JOINT MONITOR"))
        return "VIEWER";
    return "FILTER";
}

bool BuilderGraph::isEventsReadToolNode (const Node& node)
{
    if (node.kind != NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("READ EVENTS") || node.builtinId.equalsIgnoreCase ("READ_EVENTS"))
        return true;
    if (node.toolInstance.name.equalsIgnoreCase ("READ EVENTS"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("EventRead"))
        return true;
    if (node.sbuilderPath.containsIgnoreCase ("events/read")
        || node.sbuilderPath.containsIgnoreCase ("Events/read"))
        return true;
    return false;
}

void BuilderGraph::syncEventsReadNodeState (Node& node)
{
    if (! isEventsReadToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "READ EVENTS";
    node.toolInstance.name = "READ EVENTS";
    if (node.toolInstance.filterType.isEmpty())
        node.toolInstance.filterType = "EventRead";
    if (node.toolInstance.order <= 0)
        node.toolInstance.order = 1;
}

bool BuilderGraph::isEventMapperToolNode (const Node& node)
{
    if (node.kind != NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("EVENT MAPPER") || node.builtinId.equalsIgnoreCase ("EVENT_MAPPER"))
        return true;
    if (node.toolInstance.name.equalsIgnoreCase ("EVENT MAPPER"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("EventMapper"))
        return true;
    if (node.sbuilderPath.containsIgnoreCase ("events/mapper")
        || node.sbuilderPath.containsIgnoreCase ("Events/mapper"))
        return true;
    return false;
}

void BuilderGraph::syncEventMapperNodeState (Node& node)
{
    if (! isEventMapperToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "EVENT MAPPER";
    node.toolInstance.name = "EVENT MAPPER";
    if (node.toolInstance.filterType.isEmpty())
        node.toolInstance.filterType = "EventMapper";
    if (node.toolInstance.order <= 0)
        node.toolInstance.order = 2;
    if (node.eventMapperRulesJson.isEmpty())
        node.eventMapperRulesJson = EventMapper::defaultRulesJson();
}

bool BuilderGraph::isLatencyShifterToolNode (const Node& node)
{
    if (node.kind != NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("LATENCY SHIFTER")
        || node.builtinId.equalsIgnoreCase ("LATENCY_SHIFTER")
        || node.builtinId.equalsIgnoreCase ("TIME SHIFTER"))
        return true;
    if (node.toolInstance.name.equalsIgnoreCase ("LATENCY SHIFTER"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("LatencyShifter"))
        return true;
    if (node.sbuilderPath.containsIgnoreCase ("events/timeshift")
        || node.sbuilderPath.containsIgnoreCase ("Events/timeshift")
        || node.sbuilderPath.containsIgnoreCase ("events/latency"))
        return true;
    return false;
}

void BuilderGraph::syncLatencyShifterNodeState (Node& node)
{
    if (! isLatencyShifterToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "LATENCY SHIFTER";
    node.toolInstance.name = "LATENCY SHIFTER";
    if (node.toolInstance.filterType.isEmpty())
        node.toolInstance.filterType = "LatencyShifter";
    if (node.toolInstance.order <= 0)
        node.toolInstance.order = 3;
    if (node.latencyShifterTarget.trim().isEmpty())
        node.latencyShifterTarget = "All";
}

bool BuilderGraph::isBehavioralLinkerToolNode (const Node& node)
{
    if (node.kind != NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("BEHAVIORAL LINKER")
        || node.builtinId.equalsIgnoreCase ("BEHAVIORAL_LINKER")
        || node.builtinId.equalsIgnoreCase ("SEQUENCE GENERATOR")
        || node.builtinId.equalsIgnoreCase ("SEQUENCE LINKER"))
        return true;
    if (node.toolInstance.name.equalsIgnoreCase ("BEHAVIORAL LINKER")
        || node.toolInstance.name.containsIgnoreCase ("SEQUENCE")
        || node.toolInstance.name.containsIgnoreCase ("LINKER"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("BehavioralLinker"))
        return true;
    if (node.sbuilderPath.containsIgnoreCase ("sequence-linker")
        || node.sbuilderPath.containsIgnoreCase ("behavioral-linker")
        || node.sbuilderPath.containsIgnoreCase ("Events/sequence"))
        return true;
    return false;
}

void BuilderGraph::syncBehavioralLinkerNodeState (Node& node)
{
    if (! isBehavioralLinkerToolNode (node))
        return;

    if (node.builtinId.isEmpty())
        node.builtinId = "BEHAVIORAL LINKER";
    node.toolInstance.name = "BEHAVIORAL LINKER";
    if (node.toolInstance.filterType.isEmpty())
        node.toolInstance.filterType = "BehavioralLinker";
    if (node.toolInstance.order <= 0)
        node.toolInstance.order = 4;

    if (node.behavioralLinkerEventA.trim().isEmpty())
        node.behavioralLinkerEventA = "Target";
    if (node.behavioralLinkerEventB.trim().isEmpty())
        node.behavioralLinkerEventB = "Response";
    if (node.behavioralLinkerOutputName.trim().isEmpty())
        node.behavioralLinkerOutputName = "Cible_Reussite";
    if (node.behavioralLinkerWindowMinMs <= 0.0 && node.behavioralLinkerWindowMaxMs <= 0.0)
    {
        node.behavioralLinkerWindowMinMs = 200.0;
        node.behavioralLinkerWindowMaxMs = 800.0;
    }

    if (node.behavioralLinkerConditionNot)
        node.behavioralLinkerPlaceAtA = true;
}

bool BuilderGraph::isEventsMarkerProviderNode (const Node& node)
{
    return isEventsReadToolNode (node) || isEventMapperToolNode (node) || isLatencyShifterToolNode (node)
           || isBehavioralLinkerToolNode (node);
}

bool BuilderGraph::isNotchToolNode (const Node& node)
{
    return node.kind == NodeKind::tool && node.toolInstance.name.equalsIgnoreCase ("NOTCH");
}

bool BuilderGraph::isHighPassToolNode (const Node& node)
{
    if (node.kind != NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("HIGH PASS"))
        return true;
    if (node.toolInstance.name.equalsIgnoreCase ("HIGH PASS"))
        return true;
    if (node.sbuilderPath.containsIgnoreCase ("high-pass")
        || node.sbuilderPath.containsIgnoreCase ("passe-haut")
        || node.sbuilderPath.containsIgnoreCase ("highpass"))
        return true;
    if (node.title.containsIgnoreCase ("high pass")
        || node.title.containsIgnoreCase ("passe-haut"))
        return true;
    return false;
}

float BuilderGraph::clampedHighPassFcHz (const Node& node)
{
    const float fc = (float) (node.toolInstance.value > 0.0 ? node.toolInstance.value : 0.5);
    return juce::jlimit (highPassFcMinHz, highPassFcMaxHz, fc);
}

float BuilderGraph::highPassTransitionBwMaxHz (float fcHz)
{
    const float fc = juce::jmax (highPassFcMinHz, fcHz);
    return juce::jmax (highPassTransitionBwMinHz, juce::jmin (highPassTransitionBwMaxCapHz, fc * 0.95f));
}

void BuilderGraph::setHighPassFcHz (Node& node, float hz)
{
    node.toolInstance.value = (double) juce::jlimit (highPassFcMinHz, highPassFcMaxHz, hz);
    node.toolInstance.freqHigh = clampedHighPassTransitionBwHz (node);
}

void BuilderGraph::stepHighPassFc (Node& node, bool next)
{
    const float cur = clampedHighPassFcHz (node);
    const float delta = highPassFcStepHz;
    setHighPassFcHz (node, next ? cur + delta : cur - delta);
}

int BuilderGraph::clampedHighPassFilterOrder (const Node& node)
{
    const int o = node.toolInstance.order;
    return juce::jlimit (highPassFilterOrderMin, highPassFilterOrderMax, o > 0 ? o : 2);
}

void BuilderGraph::setHighPassFilterOrder (Node& node, int order)
{
    node.toolInstance.order = juce::jlimit (highPassFilterOrderMin, highPassFilterOrderMax, order);
}

void BuilderGraph::stepHighPassFilterOrder (Node& node, bool next)
{
    const int cur = clampedHighPassFilterOrder (node);
    const int nextOrder = next ? juce::jmin (highPassFilterOrderMax, cur + 1)
                               : juce::jmax (highPassFilterOrderMin, cur - 1);
    setHighPassFilterOrder (node, nextOrder);
}

float BuilderGraph::clampedHighPassTransitionBwHz (const Node& node)
{
    const float fc = clampedHighPassFcHz (node);
    float bw = node.toolInstance.freqHigh;
    if (bw <= 0.0f)
        bw = juce::jmax (0.05f, fc * 0.25f);
    return juce::jlimit (highPassTransitionBwMinHz, highPassTransitionBwMaxHz (fc), bw);
}

void BuilderGraph::setHighPassTransitionBwHz (Node& node, float hz)
{
    const float fc = clampedHighPassFcHz (node);
    node.toolInstance.freqHigh = juce::jlimit (highPassTransitionBwMinHz, highPassTransitionBwMaxHz (fc), hz);
}

void BuilderGraph::stepHighPassTransitionBw (Node& node, bool next)
{
    const float cur = clampedHighPassTransitionBwHz (node);
    const float delta = highPassTransitionBwStepHz;
    setHighPassTransitionBwHz (node, next ? cur + delta : cur - delta);
}

bool BuilderGraph::highPassParamIsDropdown (int paramIndex)
{
    return paramIndex == highPassArchitectureParamIndex
           || paramIndex == highPassPhaseParamIndex;
}

void BuilderGraph::syncHighPassNodeState (Node& node)
{
    if (! isHighPassToolNode (node))
        return;

    if (node.builtinId.isEmpty())
        node.builtinId = "HIGH PASS";
    node.toolInstance.name = "HIGH PASS";
    if (node.toolInstance.filterType.isEmpty())
        node.toolInstance.filterType = "HighPass";

    node.toolInstance.value = (double) clampedHighPassFcHz (node);
    node.toolInstance.order = clampedHighPassFilterOrder (node);
    node.toolInstance.freqHigh = clampedHighPassTransitionBwHz (node);
    const auto d = node.toolInstance.filterDesign.toUpperCase().trim();
    node.toolInstance.filterDesign = (d == "FIR" || d == "FIR-WIN") ? "FIR" : "IIR";
}

void BuilderGraph::syncAllHighPassNodes (std::vector<Node>& nodes)
{
    for (auto& n : nodes)
        syncHighPassNodeState (n);
}

void BuilderGraph::syncAllHighPassNodesInGraph()
{
    syncAllHighPassNodes (nodes_);
}

bool BuilderGraph::highPassUsesFir (const Node& node)
{
    const auto d = node.toolInstance.filterDesign.toUpperCase().trim();
    return d == "FIR" || d == "FIR-WIN";
}

int BuilderGraph::highPassArchitectureIndex (const Node& node)
{
    return highPassUsesFir (node) ? 1 : 0;
}

juce::String BuilderGraph::highPassArchitectureDisplayName (const Node& node)
{
    return highPassUsesFir (node) ? "FIR" : "IIR";
}

void BuilderGraph::setHighPassArchitectureByIndex (Node& node, int index)
{
    node.toolInstance.filterDesign = (index == 1) ? "FIR" : "IIR";
}

bool BuilderGraph::highPassUsesZeroPhase (const Node& node)
{
    return node.toolInstance.zeroPhase;
}

juce::String BuilderGraph::highPassPhaseDisplayName (const Node& node)
{
    return highPassUsesZeroPhase (node) ? "0-phase" : "Causal";
}

void BuilderGraph::setHighPassZeroPhase (Node& node, bool zeroPhase)
{
    node.toolInstance.zeroPhase = zeroPhase;
}

BuilderGraph::NotchParamHitResult BuilderGraph::findHighPassParamHit (const Node& node, juce::Point<int> p)
{
    NotchParamHitResult result;
    if (! isHighPassToolNode (node) || node.collapsed)
        return result;

    for (const int paramIndex : { highPassFcParamIndex, highPassOrderParamIndex, highPassTransitionBwParamIndex,
                                  highPassArchitectureParamIndex, highPassPhaseParamIndex })
    {
        if (! paramControlBounds (node, paramIndex).contains (p))
            continue;

        if (BuilderParamUi::tryAssignParamControlHit (result, node, paramIndex, p, highPassParamIsDropdown (paramIndex)))
            return result;
    }
    return result;
}

bool BuilderGraph::isLowPassToolNode (const Node& node)
{
    if (node.kind != NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("LOW PASS"))
        return true;
    if (node.toolInstance.name.equalsIgnoreCase ("LOW PASS"))
        return true;
    if (node.sbuilderPath.containsIgnoreCase ("low-pass")
        || node.sbuilderPath.containsIgnoreCase ("passe-bas")
        || node.sbuilderPath.containsIgnoreCase ("lowpass"))
        return true;
    if (node.title.containsIgnoreCase ("low pass")
        || node.title.containsIgnoreCase ("passe-bas"))
        return true;
    return false;
}

float BuilderGraph::clampedLowPassFcHz (const Node& node)
{
    const float fc = (float) (node.toolInstance.value > 0.0 ? node.toolInstance.value : 40.0);
    return juce::jlimit (lowPassFcMinHz, lowPassFcMaxHz, fc);
}

float BuilderGraph::lowPassTransitionBwMaxHz (float fcHz)
{
    const float fc = juce::jmax (lowPassFcMinHz, fcHz);
    return juce::jmax (lowPassTransitionBwMinHz, juce::jmin (lowPassTransitionBwMaxCapHz, fc * 0.95f));
}

void BuilderGraph::setLowPassFcHz (Node& node, float hz)
{
    node.toolInstance.value = (double) juce::jlimit (lowPassFcMinHz, lowPassFcMaxHz, hz);
    node.toolInstance.freqHigh = clampedLowPassTransitionBwHz (node);
}

void BuilderGraph::stepLowPassFc (Node& node, bool next)
{
    const float cur = clampedLowPassFcHz (node);
    setLowPassFcHz (node, next ? cur + lowPassFcStepHz : cur - lowPassFcStepHz);
}

int BuilderGraph::clampedLowPassFilterOrder (const Node& node)
{
    const int o = node.toolInstance.order;
    return juce::jlimit (lowPassFilterOrderMin, lowPassFilterOrderMax, o > 0 ? o : 2);
}

void BuilderGraph::setLowPassFilterOrder (Node& node, int order)
{
    node.toolInstance.order = juce::jlimit (lowPassFilterOrderMin, lowPassFilterOrderMax, order);
}

void BuilderGraph::stepLowPassFilterOrder (Node& node, bool next)
{
    const int cur = clampedLowPassFilterOrder (node);
    const int nextOrder = next ? juce::jmin (lowPassFilterOrderMax, cur + 1)
                               : juce::jmax (lowPassFilterOrderMin, cur - 1);
    setLowPassFilterOrder (node, nextOrder);
}

float BuilderGraph::clampedLowPassTransitionBwHz (const Node& node)
{
    const float fc = clampedLowPassFcHz (node);
    float bw = node.toolInstance.freqHigh;
    if (bw <= 0.0f)
        bw = juce::jmax (1.0f, fc * 0.15f);
    return juce::jlimit (lowPassTransitionBwMinHz, lowPassTransitionBwMaxHz (fc), bw);
}

void BuilderGraph::setLowPassTransitionBwHz (Node& node, float hz)
{
    const float fc = clampedLowPassFcHz (node);
    node.toolInstance.freqHigh = juce::jlimit (lowPassTransitionBwMinHz, lowPassTransitionBwMaxHz (fc), hz);
}

void BuilderGraph::stepLowPassTransitionBw (Node& node, bool next)
{
    const float cur = clampedLowPassTransitionBwHz (node);
    setLowPassTransitionBwHz (node, next ? cur + lowPassTransitionBwStepHz : cur - lowPassTransitionBwStepHz);
}

bool BuilderGraph::lowPassParamIsDropdown (int paramIndex)
{
    return paramIndex == lowPassArchitectureParamIndex
           || paramIndex == lowPassPhaseParamIndex;
}

void BuilderGraph::syncLowPassNodeState (Node& node)
{
    if (! isLowPassToolNode (node))
        return;

    if (node.builtinId.isEmpty())
        node.builtinId = "LOW PASS";
    node.toolInstance.name = "LOW PASS";
    if (node.toolInstance.filterType.isEmpty())
        node.toolInstance.filterType = "LowPass";

    node.toolInstance.value = (double) clampedLowPassFcHz (node);
    node.toolInstance.order = clampedLowPassFilterOrder (node);
    node.toolInstance.freqHigh = clampedLowPassTransitionBwHz (node);
    const auto d = node.toolInstance.filterDesign.toUpperCase().trim();
    node.toolInstance.filterDesign = (d == "FIR" || d == "FIR-WIN") ? "FIR" : "IIR";
}

void BuilderGraph::syncAllLowPassNodes (std::vector<Node>& nodes)
{
    for (auto& n : nodes)
        syncLowPassNodeState (n);
}

void BuilderGraph::syncAllLowPassNodesInGraph()
{
    syncAllLowPassNodes (nodes_);
}

bool BuilderGraph::lowPassUsesFir (const Node& node)
{
    const auto d = node.toolInstance.filterDesign.toUpperCase().trim();
    return d == "FIR" || d == "FIR-WIN";
}

int BuilderGraph::lowPassArchitectureIndex (const Node& node)
{
    return lowPassUsesFir (node) ? 1 : 0;
}

juce::String BuilderGraph::lowPassArchitectureDisplayName (const Node& node)
{
    return lowPassUsesFir (node) ? "FIR" : "IIR";
}

void BuilderGraph::setLowPassArchitectureByIndex (Node& node, int index)
{
    node.toolInstance.filterDesign = (index == 1) ? "FIR" : "IIR";
}

bool BuilderGraph::lowPassUsesZeroPhase (const Node& node)
{
    return node.toolInstance.zeroPhase;
}

juce::String BuilderGraph::lowPassPhaseDisplayName (const Node& node)
{
    return lowPassUsesZeroPhase (node) ? "0-phase" : "Causal";
}

void BuilderGraph::setLowPassZeroPhase (Node& node, bool zeroPhase)
{
    node.toolInstance.zeroPhase = zeroPhase;
}

BuilderGraph::NotchParamHitResult BuilderGraph::findLowPassParamHit (const Node& node, juce::Point<int> p)
{
    NotchParamHitResult result;
    if (! isLowPassToolNode (node) || node.collapsed)
        return result;

    for (const int paramIndex : { lowPassFcParamIndex, lowPassOrderParamIndex, lowPassTransitionBwParamIndex,
                                  lowPassArchitectureParamIndex, lowPassPhaseParamIndex })
    {
        if (! paramControlBounds (node, paramIndex).contains (p))
            continue;

        if (BuilderParamUi::tryAssignParamControlHit (result, node, paramIndex, p, lowPassParamIsDropdown (paramIndex)))
            return result;
    }
    return result;
}

namespace
{
struct BandPassEegPreset
{
    const char* menuLabel;
    float fLow;
    float fHigh;
};

constexpr BandPassEegPreset kBandPassEegPresets[] = {
    { "Delta (0.5-4 Hz)", 0.5f, 4.0f },
    { "Theta (4-8 Hz)", 4.0f, 8.0f },
    { "Alpha (8-13 Hz)", 8.0f, 13.0f },
    { "Beta (13-30 Hz)", 13.0f, 30.0f },
    { "Gamma (30-100 Hz)", 30.0f, 100.0f },
};

float bandPassAdaptiveStepHz (float hz)
{
    if (hz < 4.0f)
        return 0.1f;
    if (hz < 30.0f)
        return 0.5f;
    return 1.0f;
}

bool bandPassFreqsMatchPreset (float fLow, float fHigh, int presetIndex, float tol = 0.11f)
{
    if (presetIndex < 0 || presetIndex >= BuilderGraph::bandPassPresetCount)
        return false;
    const auto& p = kBandPassEegPresets[presetIndex];
    return std::abs (fLow - p.fLow) <= tol && std::abs (fHigh - p.fHigh) <= tol;
}
} // namespace

bool BuilderGraph::isPolyBandPassToolNode (const Node& node)
{
    if (node.kind != NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("POLY BAND PASS"))
        return true;
    if (node.toolInstance.name.equalsIgnoreCase ("POLY BAND PASS"))
        return true;
    if (node.sbuilderPath.containsIgnoreCase ("poly-band-pass")
        || node.sbuilderPath.containsIgnoreCase ("poly-passe-bande")
        || node.sbuilderPath.containsIgnoreCase ("polybandpass"))
        return true;
    if (node.title.containsIgnoreCase ("poly band pass")
        || node.title.containsIgnoreCase ("poly bande"))
        return true;
    return false;
}

bool BuilderGraph::isBandPassToolNode (const Node& node)
{
    if (isPolyBandPassToolNode (node))
        return false;
    if (node.kind != NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("BAND PASS"))
        return true;
    if (node.toolInstance.name.equalsIgnoreCase ("BAND PASS"))
        return true;
    if (node.sbuilderPath.containsIgnoreCase ("band-pass")
        || node.sbuilderPath.containsIgnoreCase ("passe-bande")
        || node.sbuilderPath.containsIgnoreCase ("bandpass"))
        return true;
    if (node.title.containsIgnoreCase ("band pass")
        || node.title.containsIgnoreCase ("passe-bande"))
        return true;
    return false;
}

float BuilderGraph::clampedBandPassLowHz (const Node& node)
{
    float fLow = node.toolInstance.freqLow;
    if (fLow <= 0.0f)
        fLow = kBandPassEegPresets[0].fLow;
    float fHigh = node.toolInstance.freqHigh > fLow ? node.toolInstance.freqHigh : fLow + bandPassMinBandwidthHz;
    fHigh = juce::jlimit (bandPassFreqMinHz + bandPassMinBandwidthHz, bandPassFreqMaxHz, fHigh);
    fLow = juce::jlimit (bandPassFreqMinHz, fHigh - bandPassMinBandwidthHz, fLow);
    return fLow;
}

float BuilderGraph::clampedBandPassHighHz (const Node& node)
{
    const float fLow = clampedBandPassLowHz (node);
    float fHigh = node.toolInstance.freqHigh;
    if (fHigh <= fLow)
        fHigh = fLow + bandPassMinBandwidthHz;
    return juce::jlimit (fLow + bandPassMinBandwidthHz, bandPassFreqMaxHz, fHigh);
}

int BuilderGraph::bandPassPresetIndexFromNode (const Node& node)
{
    const float fLow = clampedBandPassLowHz (node);
    const float fHigh = clampedBandPassHighHz (node);
    for (int i = 0; i < bandPassPresetCount; ++i)
        if (bandPassFreqsMatchPreset (fLow, fHigh, i))
            return i;
    return -1;
}

juce::String BuilderGraph::bandPassPresetDisplayName (const Node& node)
{
    const int matched = bandPassPresetIndexFromNode (node);
    if (matched >= 0)
        return kBandPassEegPresets[matched].menuLabel;
    return "Custom";
}

juce::String BuilderGraph::bandPassPresetMenuLabel (int presetIndex)
{
    presetIndex = juce::jlimit (0, bandPassPresetCount - 1, presetIndex);
    return kBandPassEegPresets[presetIndex].menuLabel;
}

void BuilderGraph::setBandPassPresetByIndex (Node& node, int presetIndex)
{
    presetIndex = juce::jlimit (0, bandPassPresetCount - 1, presetIndex);
    node.toolInstance.harmonics = presetIndex;
    node.toolInstance.freqLow = kBandPassEegPresets[presetIndex].fLow;
    node.toolInstance.freqHigh = kBandPassEegPresets[presetIndex].fHigh;
    syncBandPassNodeState (node);
}

void BuilderGraph::setBandPassLowHz (Node& node, float hz)
{
    node.toolInstance.freqLow = hz;
    syncBandPassNodeState (node);
}

void BuilderGraph::setBandPassHighHz (Node& node, float hz)
{
    node.toolInstance.freqHigh = hz;
    syncBandPassNodeState (node);
}

void BuilderGraph::stepBandPassLowHz (Node& node, bool next)
{
    const float cur = clampedBandPassLowHz (node);
    const float step = bandPassAdaptiveStepHz (cur);
    setBandPassLowHz (node, next ? cur + step : cur - step);
}

void BuilderGraph::stepBandPassHighHz (Node& node, bool next)
{
    const float cur = clampedBandPassHighHz (node);
    const float step = bandPassAdaptiveStepHz (cur);
    setBandPassHighHz (node, next ? cur + step : cur - step);
}

int BuilderGraph::clampedBandPassFilterOrder (const Node& node)
{
    const int o = node.toolInstance.order;
    return juce::jlimit (bandPassFilterOrderMin, bandPassFilterOrderMax, o > 0 ? o : 2);
}

void BuilderGraph::setBandPassFilterOrder (Node& node, int order)
{
    node.toolInstance.order = juce::jlimit (bandPassFilterOrderMin, bandPassFilterOrderMax, order);
}

void BuilderGraph::stepBandPassFilterOrder (Node& node, bool next)
{
    const int cur = clampedBandPassFilterOrder (node);
    const int nextOrder = next ? juce::jmin (bandPassFilterOrderMax, cur + 1)
                               : juce::jmax (bandPassFilterOrderMin, cur - 1);
    setBandPassFilterOrder (node, nextOrder);
}

bool BuilderGraph::bandPassParamIsDropdown (int paramIndex)
{
    return paramIndex == bandPassPresetParamIndex
           || paramIndex == bandPassArchitectureParamIndex
           || paramIndex == bandPassPhaseParamIndex;
}

void BuilderGraph::syncBandPassNodeState (Node& node)
{
    if (! isBandPassToolNode (node))
        return;

    if (node.builtinId.isEmpty())
        node.builtinId = "BAND PASS";
    node.toolInstance.name = "BAND PASS";
    if (node.toolInstance.filterType.isEmpty())
        node.toolInstance.filterType = "BandPass";

    node.toolInstance.freqLow = clampedBandPassLowHz (node);
    node.toolInstance.freqHigh = clampedBandPassHighHz (node);
    node.toolInstance.order = clampedBandPassFilterOrder (node);

    const int matched = bandPassPresetIndexFromNode (node);
    if (matched >= 0)
        node.toolInstance.harmonics = matched;

    const auto d = node.toolInstance.filterDesign.toUpperCase().trim();
    node.toolInstance.filterDesign = (d == "FIR" || d == "FIR-WIN") ? "FIR" : "IIR";
}

void BuilderGraph::syncAllBandPassNodes (std::vector<Node>& nodes)
{
    for (auto& n : nodes)
        syncBandPassNodeState (n);
}

void BuilderGraph::syncAllBandPassNodesInGraph()
{
    syncAllBandPassNodes (nodes_);
}

bool BuilderGraph::bandPassUsesFir (const Node& node)
{
    const auto d = node.toolInstance.filterDesign.toUpperCase().trim();
    return d == "FIR" || d == "FIR-WIN";
}

int BuilderGraph::bandPassArchitectureIndex (const Node& node)
{
    return bandPassUsesFir (node) ? 1 : 0;
}

juce::String BuilderGraph::bandPassArchitectureDisplayName (const Node& node)
{
    return bandPassUsesFir (node) ? "FIR" : "IIR";
}

void BuilderGraph::setBandPassArchitectureByIndex (Node& node, int index)
{
    node.toolInstance.filterDesign = (index == 1) ? "FIR" : "IIR";
}

bool BuilderGraph::bandPassUsesZeroPhase (const Node& node)
{
    return node.toolInstance.zeroPhase;
}

juce::String BuilderGraph::bandPassPhaseDisplayName (const Node& node)
{
    return bandPassUsesZeroPhase (node) ? "0-phase" : "Causal";
}

void BuilderGraph::setBandPassZeroPhase (Node& node, bool zeroPhase)
{
    node.toolInstance.zeroPhase = zeroPhase;
}

BuilderGraph::NotchParamHitResult BuilderGraph::findBandPassParamHit (const Node& node, juce::Point<int> p)
{
    NotchParamHitResult result;
    if (! isBandPassToolNode (node) || node.collapsed)
        return result;

    for (const int paramIndex : { bandPassPresetParamIndex, bandPassLowParamIndex, bandPassHighParamIndex,
                                  bandPassOrderParamIndex, bandPassArchitectureParamIndex, bandPassPhaseParamIndex })
    {
        if (! paramControlBounds (node, paramIndex).contains (p))
            continue;

        if (BuilderParamUi::tryAssignParamControlHit (result, node, paramIndex, p, bandPassParamIsDropdown (paramIndex)))
            return result;
    }
    return result;
}

int BuilderGraph::polyBandPassBandMask (const Node& node)
{
    return node.toolInstance.harmonics & ((1 << polyBandPassEegBandCount) - 1);
}

bool BuilderGraph::polyBandPassIsBandEnabled (const Node& node, int bandIndex)
{
    if (bandIndex < 0 || bandIndex >= polyBandPassEegBandCount)
        return false;
    return (polyBandPassBandMask (node) & (1 << bandIndex)) != 0;
}

void BuilderGraph::setPolyBandPassBandEnabled (Node& node, int bandIndex, bool enabled)
{
    if (bandIndex < 0 || bandIndex >= polyBandPassEegBandCount)
        return;
    int mask = polyBandPassBandMask (node);
    const int bit = (1 << bandIndex);
    if (enabled)
        mask |= bit;
    else
        mask &= ~bit;
    if (mask == 0)
        mask = (1 << 2);
    node.toolInstance.harmonics = mask;
}

void BuilderGraph::stepPolyBandPassBandEnabled (Node& node, int bandIndex)
{
    setPolyBandPassBandEnabled (node, bandIndex, ! polyBandPassIsBandEnabled (node, bandIndex));
}

juce::String BuilderGraph::polyBandPassBandRowLabel (int bandIndex)
{
    switch (bandIndex)
    {
        case 0: return BuilderStrings::polyBandPassLabelDelta();
        case 1: return BuilderStrings::polyBandPassLabelTheta();
        case 2: return BuilderStrings::polyBandPassLabelAlpha();
        case 3: return BuilderStrings::polyBandPassLabelBeta();
        case 4: return BuilderStrings::polyBandPassLabelGamma();
        default: return "?";
    }
}

void BuilderGraph::polyBandPassCanonicalRangeForBand (int bandIndex, float& fLowOut, float& fHighOut)
{
    bandIndex = juce::jlimit (0, bandPassPresetCount - 1, bandIndex);
    fLowOut = kBandPassEegPresets[bandIndex].fLow;
    fHighOut = kBandPassEegPresets[bandIndex].fHigh;
}

bool BuilderGraph::readPolyBandPassFreqCsv (const Node& node, float* fLowOut, float* fHighOut)
{
    for (int i = 0; i < polyBandPassEegBandCount; ++i)
        polyBandPassCanonicalRangeForBand (i, fLowOut[i], fHighOut[i]);

    if (node.toolInstance.polyBandFreqCsv.trim().isEmpty())
        return false;

    juce::StringArray tokens;
    tokens.addTokens (node.toolInstance.polyBandFreqCsv, ",", "");
    if (tokens.size() < polyBandPassEegBandCount * 2)
        return false;

    for (int i = 0; i < polyBandPassEegBandCount; ++i)
    {
        fLowOut[i] = tokens[i * 2].trim().getFloatValue();
        fHighOut[i] = tokens[i * 2 + 1].trim().getFloatValue();
    }
    return true;
}

void BuilderGraph::writePolyBandPassFreqCsv (Node& node)
{
    float lows[polyBandPassEegBandCount];
    float highs[polyBandPassEegBandCount];
    for (int i = 0; i < polyBandPassEegBandCount; ++i)
    {
        lows[i] = clampedPolyBandPassLowHz (node, i);
        highs[i] = clampedPolyBandPassHighHz (node, i);
    }

    juce::StringArray parts;
    for (int i = 0; i < polyBandPassEegBandCount; ++i)
    {
        const int dec = (lows[i] < 10.0f || highs[i] < 10.0f) ? 1 : 0;
        parts.add (juce::String (lows[i], dec));
        parts.add (juce::String (highs[i], dec));
    }
    node.toolInstance.polyBandFreqCsv = parts.joinIntoString (",");
}

float BuilderGraph::clampedPolyBandPassLowHz (const Node& node, int bandIndex)
{
    bandIndex = juce::jlimit (0, polyBandPassEegBandCount - 1, bandIndex);
    float lows[polyBandPassEegBandCount];
    float highs[polyBandPassEegBandCount];
    readPolyBandPassFreqCsv (node, lows, highs);

    float fLow = lows[bandIndex];
    float fHigh = highs[bandIndex];
    if (fHigh <= fLow)
        fHigh = fLow + bandPassMinBandwidthHz;
    fHigh = juce::jlimit (bandPassFreqMinHz + bandPassMinBandwidthHz, bandPassFreqMaxHz, fHigh);
    fLow = juce::jlimit (bandPassFreqMinHz, fHigh - bandPassMinBandwidthHz, fLow);
    return fLow;
}

float BuilderGraph::clampedPolyBandPassHighHz (const Node& node, int bandIndex)
{
    bandIndex = juce::jlimit (0, polyBandPassEegBandCount - 1, bandIndex);
    const float fLow = clampedPolyBandPassLowHz (node, bandIndex);
    float highs[polyBandPassEegBandCount];
    float lows[polyBandPassEegBandCount];
    readPolyBandPassFreqCsv (node, lows, highs);
    float fHigh = highs[bandIndex];
    if (fHigh <= fLow)
        fHigh = fLow + bandPassMinBandwidthHz;
    return juce::jlimit (fLow + bandPassMinBandwidthHz, bandPassFreqMaxHz, fHigh);
}

void BuilderGraph::setPolyBandPassLowHz (Node& node, int bandIndex, float hz)
{
    bandIndex = juce::jlimit (0, polyBandPassEegBandCount - 1, bandIndex);
    float lows[polyBandPassEegBandCount];
    float highs[polyBandPassEegBandCount];
    readPolyBandPassFreqCsv (node, lows, highs);
    lows[bandIndex] = hz;
    if (highs[bandIndex] <= hz + bandPassMinBandwidthHz)
        highs[bandIndex] = hz + bandPassMinBandwidthHz;

    juce::StringArray parts;
    for (int i = 0; i < polyBandPassEegBandCount; ++i)
    {
        parts.add (juce::String (lows[i], lows[i] < 10.0f ? 1 : 0));
        parts.add (juce::String (highs[i], highs[i] < 10.0f ? 1 : 0));
    }
    node.toolInstance.polyBandFreqCsv = parts.joinIntoString (",");
}

void BuilderGraph::setPolyBandPassHighHz (Node& node, int bandIndex, float hz)
{
    bandIndex = juce::jlimit (0, polyBandPassEegBandCount - 1, bandIndex);
    float lows[polyBandPassEegBandCount];
    float highs[polyBandPassEegBandCount];
    readPolyBandPassFreqCsv (node, lows, highs);
    highs[bandIndex] = hz;
    juce::StringArray parts;
    for (int i = 0; i < polyBandPassEegBandCount; ++i)
    {
        parts.add (juce::String (lows[i], lows[i] < 10.0f ? 1 : 0));
        parts.add (juce::String (highs[i], highs[i] < 10.0f ? 1 : 0));
    }
    node.toolInstance.polyBandFreqCsv = parts.joinIntoString (",");
}

void BuilderGraph::stepPolyBandPassLowHz (Node& node, int bandIndex, bool next)
{
    const float cur = clampedPolyBandPassLowHz (node, bandIndex);
    setPolyBandPassLowHz (node, bandIndex, next ? cur + bandPassAdaptiveStepHz (cur)
                                                 : cur - bandPassAdaptiveStepHz (cur));
}

void BuilderGraph::stepPolyBandPassHighHz (Node& node, int bandIndex, bool next)
{
    const float cur = clampedPolyBandPassHighHz (node, bandIndex);
    setPolyBandPassHighHz (node, bandIndex, next ? cur + bandPassAdaptiveStepHz (cur)
                                                  : cur - bandPassAdaptiveStepHz (cur));
}

int BuilderGraph::polyBandPassBandIndexFromRowParam (int paramIndex)
{
    if (paramIndex < 0 || paramIndex >= polyBandPassEegBandCount)
        return -1;
    return paramIndex;
}

bool BuilderGraph::polyBandPassIsBandRowParam (int paramIndex)
{
    return polyBandPassBandIndexFromRowParam (paramIndex) >= 0;
}

juce::Rectangle<int> BuilderGraph::polyBandPassRowToggleBounds (const Node& node, int rowParamIndex)
{
    const auto control = paramControlBounds (node, rowParamIndex);
    const int halfW = control.getWidth() / 2;
    return { control.getX(), control.getY(), halfW, control.getHeight() };
}

juce::Rectangle<int> BuilderGraph::polyBandPassRowLowStepperBounds (const Node& node, int rowParamIndex)
{
    const auto control = paramControlBounds (node, rowParamIndex);
    const int halfW = control.getWidth() / 2;
    const int gap = 2;
    const int stepH = (control.getHeight() - gap) / 2;
    return { control.getX() + halfW, control.getY(), halfW, stepH };
}

juce::Rectangle<int> BuilderGraph::polyBandPassRowHighStepperBounds (const Node& node, int rowParamIndex)
{
    const auto lowR = polyBandPassRowLowStepperBounds (node, rowParamIndex);
    const auto control = paramControlBounds (node, rowParamIndex);
    return { lowR.getX(), lowR.getBottom() + 2, lowR.getWidth(), control.getBottom() - lowR.getBottom() - 2 };
}

bool BuilderGraph::polyBandPassStepperClickIsNext (juce::Rectangle<int> stepperBounds, juce::Point<int> p)
{
    return p.x >= stepperBounds.getCentreX();
}

BuilderGraph::PolyBandPassRowHit BuilderGraph::findPolyBandPassBandRowHit (const Node& node,
                                                                           int rowParamIndex,
                                                                           juce::Point<int> p)
{
    PolyBandPassRowHit hit;
    hit.bandIndex = polyBandPassBandIndexFromRowParam (rowParamIndex);
    if (hit.bandIndex < 0 || ! paramControlBounds (node, rowParamIndex).contains (p))
        return hit;

    if (polyBandPassRowToggleBounds (node, rowParamIndex).contains (p))
        hit.kind = PolyBandPassRowHitKind::toggle;
    else if (polyBandPassRowLowStepperBounds (node, rowParamIndex).contains (p))
        hit.kind = PolyBandPassRowHitKind::lowStepper;
    else if (polyBandPassRowHighStepperBounds (node, rowParamIndex).contains (p))
        hit.kind = PolyBandPassRowHitKind::highStepper;
    return hit;
}

int BuilderGraph::polyBandPassCombineIndex (const Node& node)
{
    return node.toolInstance.value >= 0.5 ? 1 : 0;
}

juce::String BuilderGraph::polyBandPassCombineMenuLabel (int combineIndex)
{
    return combineIndex == 1 ? BuilderStrings::polyBandPassCombineSum()
                           : BuilderStrings::polyBandPassCombineAverage();
}

juce::String BuilderGraph::polyBandPassCombineDisplayName (const Node& node)
{
    return polyBandPassCombineMenuLabel (polyBandPassCombineIndex (node));
}

void BuilderGraph::setPolyBandPassCombineByIndex (Node& node, int combineIndex)
{
    combineIndex = juce::jlimit (0, polyBandPassCombineOptionCount - 1, combineIndex);
    node.toolInstance.value = (combineIndex == 1) ? 1.0 : 0.0;
}

juce::String BuilderGraph::polyBandPassBandsSummary (const Node& node)
{
    const int mask = polyBandPassBandMask (node);
    if (mask == 0)
        return "None";
    static const char* kShortNames[] = { "Delta", "Theta", "Alpha", "Beta", "Gamma" };
    juce::String s;
    for (int i = 0; i < polyBandPassEegBandCount; ++i)
    {
        if ((mask & (1 << i)) == 0)
            continue;
        if (s.isNotEmpty())
            s << "+";
        s << kShortNames[i];
    }
    return s;
}

int BuilderGraph::clampedPolyBandPassFilterOrder (const Node& node)
{
    const int o = node.toolInstance.order;
    return juce::jlimit (polyBandPassFilterOrderMin, polyBandPassFilterOrderMax, o > 0 ? o : 2);
}

void BuilderGraph::setPolyBandPassFilterOrder (Node& node, int order)
{
    node.toolInstance.order = juce::jlimit (polyBandPassFilterOrderMin, polyBandPassFilterOrderMax, order);
}

void BuilderGraph::stepPolyBandPassFilterOrder (Node& node, bool next)
{
    const int cur = clampedPolyBandPassFilterOrder (node);
    const int nextOrder = next ? juce::jmin (polyBandPassFilterOrderMax, cur + 1)
                               : juce::jmax (polyBandPassFilterOrderMin, cur - 1);
    setPolyBandPassFilterOrder (node, nextOrder);
}

bool BuilderGraph::polyBandPassParamIsDropdown (int paramIndex)
{
    return paramIndex == polyBandPassCombineParamIndex
           || paramIndex == polyBandPassArchitectureParamIndex
           || paramIndex == polyBandPassPhaseParamIndex;
}

void BuilderGraph::syncPolyBandPassNodeState (Node& node)
{
    if (! isPolyBandPassToolNode (node))
        return;

    if (node.builtinId.isEmpty())
        node.builtinId = "POLY BAND PASS";
    node.toolInstance.name = "POLY BAND PASS";
    if (node.toolInstance.filterType.isEmpty())
        node.toolInstance.filterType = "PolyBandPass";

    if (node.toolInstance.value > 1.5)
        node.toolInstance.value = 0.0;
    setPolyBandPassCombineByIndex (node, polyBandPassCombineIndex (node));

    node.toolInstance.order = clampedPolyBandPassFilterOrder (node);

    int mask = polyBandPassBandMask (node);
    if (mask == 0)
        mask = (1 << 2);
    node.toolInstance.harmonics = mask;

    const auto d = node.toolInstance.filterDesign.toUpperCase().trim();
    node.toolInstance.filterDesign = (d == "FIR" || d == "FIR-WIN") ? "FIR" : "IIR";

    writePolyBandPassFreqCsv (node);
}

void BuilderGraph::syncAllPolyBandPassNodes (std::vector<Node>& nodes)
{
    for (auto& n : nodes)
        syncPolyBandPassNodeState (n);
}

void BuilderGraph::syncAllPolyBandPassNodesInGraph()
{
    syncAllPolyBandPassNodes (nodes_);
}

bool BuilderGraph::polyBandPassUsesFir (const Node& node)
{
    const auto d = node.toolInstance.filterDesign.toUpperCase().trim();
    return d == "FIR" || d == "FIR-WIN";
}

int BuilderGraph::polyBandPassArchitectureIndex (const Node& node)
{
    return polyBandPassUsesFir (node) ? 1 : 0;
}

juce::String BuilderGraph::polyBandPassArchitectureDisplayName (const Node& node)
{
    return polyBandPassUsesFir (node) ? "FIR" : "IIR";
}

void BuilderGraph::setPolyBandPassArchitectureByIndex (Node& node, int index)
{
    node.toolInstance.filterDesign = (index == 1) ? "FIR" : "IIR";
}

bool BuilderGraph::polyBandPassUsesZeroPhase (const Node& node)
{
    return node.toolInstance.zeroPhase;
}

juce::String BuilderGraph::polyBandPassPhaseDisplayName (const Node& node)
{
    return polyBandPassUsesZeroPhase (node) ? "0-phase" : "Causal";
}

void BuilderGraph::setPolyBandPassZeroPhase (Node& node, bool zeroPhase)
{
    node.toolInstance.zeroPhase = zeroPhase;
}

BuilderGraph::NotchParamHitResult BuilderGraph::findPolyBandPassParamHit (const Node& node, juce::Point<int> p)
{
    NotchParamHitResult result;
    if (! isPolyBandPassToolNode (node) || node.collapsed)
        return result;

    for (const int paramIndex : { polyBandPassCombineParamIndex, polyBandPassOrderParamIndex,
                                  polyBandPassArchitectureParamIndex, polyBandPassPhaseParamIndex })
    {
        if (! paramControlBounds (node, paramIndex).contains (p))
            continue;

        if (BuilderParamUi::tryAssignParamControlHit (result, node, paramIndex, p, polyBandPassParamIsDropdown (paramIndex)))
            return result;
    }
    return result;
}

bool BuilderGraph::polyBandPassAnyParamHit (const Node& node, juce::Point<int> p)
{
    if (! isPolyBandPassToolNode (node) || node.collapsed)
        return false;
    for (int row = 0; row < polyBandPassEegBandCount; ++row)
        if (findPolyBandPassBandRowHit (node, row, p).valid())
            return true;
    return findPolyBandPassParamHit (node, p).valid();
}

bool BuilderGraph::isCarToolNode (const Node& node)
{
    if (node.kind != NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("CAR")
        || node.builtinId.equalsIgnoreCase ("COMMON AVERAGE REFERENCE"))
        return true;
    if (node.toolInstance.name.equalsIgnoreCase ("CAR")
        || node.toolInstance.name.equalsIgnoreCase ("COMMON AVERAGE REFERENCE"))
        return true;
    if (node.sbuilderPath.containsIgnoreCase ("common-average-reference")
        || node.sbuilderPath.containsIgnoreCase ("car.sbuilder")
        || node.sbuilderPath.containsIgnoreCase ("reference-moyenne"))
        return true;
    if (node.title.containsIgnoreCase ("common average")
        || node.title.containsIgnoreCase ("car "))
        return true;
    return false;
}

bool BuilderGraph::carIsActive (const Node& node)
{
    return node.toolInstance.order != 0;
}

void BuilderGraph::setCarActive (Node& node, bool active)
{
    node.toolInstance.order = active ? 1 : 0;
}

void BuilderGraph::stepCarActive (Node& node)
{
    setCarActive (node, ! carIsActive (node));
}

int BuilderGraph::clampedCarMinChannels (const Node& node)
{
    const int n = (int) std::lround (node.toolInstance.freqLow > 0.0f ? node.toolInstance.freqLow : 1.0f);
    return juce::jlimit (carMinChannelsMin, carMinChannelsMax, n > 0 ? n : 1);
}

void BuilderGraph::setCarMinChannels (Node& node, int count)
{
    node.toolInstance.freqLow = (float) juce::jlimit (carMinChannelsMin, carMinChannelsMax, count);
}

void BuilderGraph::stepCarMinChannels (Node& node, bool next)
{
    const int cur = clampedCarMinChannels (node);
    setCarMinChannels (node, next ? juce::jmin (carMinChannelsMax, cur + 1) : juce::jmax (carMinChannelsMin, cur - 1));
}

bool BuilderGraph::carIncludesExcludedInMean (const Node& node)
{
    return (node.toolInstance.harmonics & 1) != 0;
}

void BuilderGraph::setCarIncludeExcludedInMean (Node& node, bool includeExcluded)
{
    int mask = node.toolInstance.harmonics;
    if (includeExcluded)
        mask |= 1;
    else
        mask &= ~1;
    node.toolInstance.harmonics = mask;
}

void BuilderGraph::stepCarIncludeExcludedInMean (Node& node)
{
    setCarIncludeExcludedInMean (node, ! carIncludesExcludedInMean (node));
}

bool BuilderGraph::carParamIsToggle (int paramIndex)
{
    return paramIndex == carActiveParamIndex || paramIndex == carIncludeExcludedParamIndex;
}

juce::Rectangle<int> BuilderGraph::carToggleBounds (const Node& node, int paramIndex)
{
    const auto control = paramControlBounds (node, paramIndex);
    const int w = juce::jmin (carToggleTrackWidth, control.getWidth());
    const int h = juce::jmin (carToggleTrackHeight, control.getHeight());
    return { control.getX(), control.getCentreY() - h / 2, w, h };
}

void BuilderGraph::syncCarNodeState (Node& node)
{
    if (! isCarToolNode (node))
        return;

    if (node.builtinId.isEmpty())
        node.builtinId = "CAR";
    node.toolInstance.name = "CAR";
    if (node.toolInstance.filterType.isEmpty())
        node.toolInstance.filterType = "CAR";

    node.toolInstance.order = carIsActive (node) ? 1 : 0;
    node.toolInstance.freqLow = (float) clampedCarMinChannels (node);
    node.toolInstance.value = -1.0;
    setCarIncludeExcludedInMean (node, carIncludesExcludedInMean (node));
}

void BuilderGraph::syncAllCarNodes (std::vector<Node>& nodes)
{
    for (auto& n : nodes)
        syncCarNodeState (n);
}

void BuilderGraph::syncAllCarNodesInGraph()
{
    syncAllCarNodes (nodes_);
}

BuilderGraph::NotchParamHitResult BuilderGraph::findCarParamHit (const Node& node, juce::Point<int> p)
{
    NotchParamHitResult result;
    if (! isCarToolNode (node) || node.collapsed)
        return result;

    for (const int paramIndex : { carActiveParamIndex, carMinChannelsParamIndex, carIncludeExcludedParamIndex })
    {
        if (carParamIsToggle (paramIndex))
        {
            if (carToggleBounds (node, paramIndex).contains (p))
            {
                result.paramIndex = paramIndex;
                result.kind = NotchParamHitKind::toggle;
                return result;
            }
            continue;
        }

        if (BuilderParamUi::tryAssignParamControlHit (result, node, paramIndex, p, false))
            return result;
    }
    return result;
}

bool BuilderGraph::carAnyParamHit (const Node& node, juce::Point<int> p)
{
    return isCarToolNode (node) && ! node.collapsed && findCarParamHit (node, p).valid();
}

bool BuilderGraph::isTopoMonitorToolNode (const Node& node)
{
    if (node.kind != NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("TOPO MONITOR")
        || node.builtinId.equalsIgnoreCase ("TOPO_MONITOR"))
        return true;
    if (node.toolInstance.name.equalsIgnoreCase ("TOPO MONITOR")
        || node.toolInstance.name.equalsIgnoreCase ("TOPO_MONITOR"))
        return true;
    if (node.sbuilderPath.containsIgnoreCase ("topo-monitor"))
        return true;
    return false;
}

bool BuilderGraph::isSpectrogramMonitorToolNode (const Node& node)
{
    if (node.kind != NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("SPECTROGRAM MONITOR")
        || node.builtinId.equalsIgnoreCase ("SPECTROGRAM_MONITOR")
        || node.builtinId.equalsIgnoreCase ("ERSP MONITOR"))
        return true;
    if (node.toolInstance.name.equalsIgnoreCase ("SPECTROGRAM MONITOR")
        || node.toolInstance.name.equalsIgnoreCase ("SPECTROGRAM_MONITOR")
        || node.toolInstance.name.equalsIgnoreCase ("ERSP MONITOR"))
        return true;
    if (node.sbuilderPath.containsIgnoreCase ("spectrogram-monitor")
        || node.sbuilderPath.containsIgnoreCase ("ersp-monitor"))
        return true;
    return false;
}

bool BuilderGraph::isScatterMonitorToolNode (const Node& node)
{
    return BuilderGraphScatter::isScatterMonitorToolNode (node);
}

bool BuilderGraph::isPsdMonitorToolNode (const Node& node)
{
    return BuilderGraphPsd::isPsdMonitorToolNode (node);
}

bool BuilderGraph::isErpMonitorToolNode (const Node& node)
{
    return BuilderGraphErp::isErpMonitorToolNode (node);
}

bool BuilderGraph::isTrialMapMonitorToolNode (const Node& node)
{
    return BuilderGraphTrialMap::isTrialMapMonitorToolNode (node);
}

bool BuilderGraph::isEpochingMonitorToolNode (const Node& node)
{
    return BuilderGraphEpochingMonitor::isEpochingMonitorToolNode (node);
}

bool BuilderGraph::isAutoRejectLogMonitorToolNode (const Node& node)
{
    return BuilderGraphAutoRejectMonitor::isAutoRejectLogMonitorToolNode (node);
}

bool BuilderGraph::isMneThresholdMonitorToolNode (const Node& node)
{
    return BuilderGraphMneThresholdMonitor::isMneThresholdMonitorToolNode (node);
}

bool BuilderGraph::isAveragingJointMonitorToolNode (const Node& node)
{
    return BuilderGraphAveragingMonitor::isAveragingJointMonitorToolNode (node);
}

bool BuilderGraph::isChannelMathJointMonitorToolNode (const Node& node)
{
    return BuilderGraphChannelMathMonitor::isChannelMathJointMonitorToolNode (node);
}

bool BuilderGraph::isPsdWelchPlotMonitorToolNode (const Node& node)
{
    return BuilderGraphPsdWelchMonitor::isPsdWelchPlotMonitorToolNode (node);
}

bool BuilderGraph::isMorletTfrHeatmapMonitorToolNode (const Node& node)
{
    return BuilderGraphMorletTfrMonitor::isMorletTfrHeatmapMonitorToolNode (node);
}

bool BuilderGraph::isResampleSummaryMonitorToolNode (const Node& node)
{
    return BuilderGraphResampleMonitor::isResampleSummaryMonitorToolNode (node);
}

bool BuilderGraph::isDropChannelsSummaryMonitorToolNode (const Node& node)
{
    return BuilderGraphDropChannelsMonitor::isDropChannelsSummaryMonitorToolNode (node);
}

bool BuilderGraph::isExportSummaryMonitorToolNode (const Node& node)
{
    return BuilderGraphExportMonitor::isExportSummaryMonitorToolNode (node);
}

bool BuilderGraph::isManualInterpolationTopoMonitorToolNode (const Node& node)
{
    return BuilderGraphManualInterpolationMonitor::isManualInterpolationTopoMonitorToolNode (node);
}

bool BuilderGraph::isBasicStatsTtestToolNode (const Node& node)
{
    return BuilderGraphBasicStats::isBasicStatsTtestToolNode (node);
}

bool BuilderGraph::isBasicStatsReportMonitorToolNode (const Node& node)
{
    return BuilderGraphBasicStatsMonitor::isBasicStatsReportMonitorToolNode (node);
}

bool BuilderGraph::isFunctionalConnectivityToolNode (const Node& node)
{
    return BuilderGraphFunctionalConnectivity::isFunctionalConnectivityToolNode (node);
}

bool BuilderGraph::isFunctionalConnectivityMatrixMonitorToolNode (const Node& node)
{
    return BuilderGraphFunctionalConnectivityMonitor::isFunctionalConnectivityMatrixMonitorToolNode (node);
}

bool BuilderGraph::isConfusionMatrixMonitorToolNode (const Node& node)
{
    return BuilderGraphConfusionMatrixMonitor::isConfusionMatrixMonitorToolNode (node);
}

void BuilderGraph::syncConfusionMatrixMonitorNodeState (Node& node)
{
    BuilderGraphConfusionMatrixMonitor::syncConfusionMatrixMonitorNodeState (node);
}

bool BuilderGraph::isClassificationReportMonitorToolNode (const Node& node)
{
    return BuilderGraphClassificationReportMonitor::isClassificationReportMonitorToolNode (node);
}

void BuilderGraph::syncClassificationReportMonitorNodeState (Node& node)
{
    BuilderGraphClassificationReportMonitor::syncClassificationReportMonitorNodeState (node);
}

bool BuilderGraph::isRocAucMonitorToolNode (const Node& node)
{
    return BuilderGraphRocAucMonitor::isRocAucMonitorToolNode (node);
}

void BuilderGraph::syncRocAucMonitorNodeState (Node& node)
{
    BuilderGraphRocAucMonitor::syncRocAucMonitorNodeState (node);
}

bool BuilderGraph::isMlPredTruthMonitorToolNode (const Node& node)
{
    return BuilderGraphMlPredTruthMonitor::isMlPredTruthMonitorToolNode (node);
}

bool BuilderGraph::isUniversalEmbeddedMonitorPlotNode (const Node& node)
{
    return isMlPredTruthMonitorToolNode (node) || isDlHistoryMonitorToolNode (node)
           || isDlEvalMonitorToolNode (node)
           || isConfusionMatrixMonitorToolNode (node)
           || isRocAucMonitorToolNode (node)
           || isClassificationReportMonitorToolNode (node)
           || BuilderGraphMlModelInspector::isMlModelInspectorToolNode (node)
           || BuilderGraphGraphStructureViewer::isGraphStructureViewerToolNode (node)
           || BuilderGraphReconMonitor::isSignalReconstructionMonitorToolNode (node)
           || BuilderGraphLatentExplorer::isLatentSpaceExplorerToolNode (node)
           || BuilderGraphSnnRasterMonitor::isSnnRasterMonitorToolNode (node)
           || BuilderGraphRiemannManifold::isRiemannManifoldMonitorToolNode (node);
}

int BuilderGraph::universalEmbeddedMonitorPlotParamsPixelHeight (const Node& node)
{
    return viewerMonitorParamsPixelHeight (node);
}

bool BuilderGraph::isDlHistoryMonitorToolNode (const Node& node)
{
    return BuilderGraphDl::isDlHistoryMonitorToolNode (node);
}

void BuilderGraph::syncDlHistoryMonitorNodeState (Node& node)
{
    BuilderGraphDl::syncDlHistoryMonitorNodeState (node);
}

bool BuilderGraph::isDlEvalMonitorToolNode (const Node& node)
{
    return BuilderGraphDl::isDlEvalMonitorToolNode (node);
}

void BuilderGraph::syncDlEvalMonitorNodeState (Node& node)
{
    BuilderGraphDl::syncDlEvalMonitorNodeState (node);
}

bool BuilderGraph::isBaselineCorrectionSummaryMonitorToolNode (const Node& node)
{
    return BuilderGraphBaselineMonitor::isBaselineCorrectionSummaryMonitorToolNode (node);
}

bool BuilderGraph::isForwardModelSummaryMonitorToolNode (const Node& node)
{
    return BuilderGraphForwardModelMonitor::isForwardModelSummaryMonitorToolNode (node);
}

bool BuilderGraph::isConcatenateSummaryMonitorToolNode (const Node& node)
{
    return BuilderGraphConcatenateMonitor::isConcatenateSummaryMonitorToolNode (node);
}

bool BuilderGraph::isSourceEstimateBrainMonitorToolNode (const Node& node)
{
    return BuilderGraphSourceEstimateMonitor::isSourceEstimateBrainMonitorToolNode (node);
}

bool BuilderGraph::isEventsStemMonitorToolNode (const Node& node)
{
    return BuilderGraphEventsStem::isEventsStemMonitorToolNode (node);
}

bool BuilderGraph::acceptsViewInput (const Node& node)
{
    if (BuilderGraphViewerInspect::isDualPortInspectMonitor (node))
        return false;
    if (BuilderGraphFcInspect::isDualPortFcMatrixMonitor (node))
        return false;
    if (BuilderGraphRiemannManifold::isRiemannManifoldMonitorToolNode (node))
        return false;
    if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (node))
        return false;
    return isTopoMonitorToolNode (node) || isSpectrogramMonitorToolNode (node)
           || isScatterMonitorToolNode (node) || isPsdMonitorToolNode (node)
           || isErpMonitorToolNode (node) || isTrialMapMonitorToolNode (node)
           || isEpochingMonitorToolNode (node) || isAutoRejectLogMonitorToolNode (node)
           || isMneThresholdMonitorToolNode (node) || isAveragingJointMonitorToolNode (node)
           || isChannelMathJointMonitorToolNode (node)
           || isPsdWelchPlotMonitorToolNode (node)
           || isMorletTfrHeatmapMonitorToolNode (node)
           || isResampleSummaryMonitorToolNode (node)
           || isDropChannelsSummaryMonitorToolNode (node)
           || isBaselineCorrectionSummaryMonitorToolNode (node)
           || isForwardModelSummaryMonitorToolNode (node)
           || isConcatenateSummaryMonitorToolNode (node)
           || isSourceEstimateBrainMonitorToolNode (node)
           || isExportSummaryMonitorToolNode (node)
           || isManualInterpolationTopoMonitorToolNode (node)
           || isBasicStatsReportMonitorToolNode (node)
           || isFunctionalConnectivityMatrixMonitorToolNode (node)
           || isEventsStemMonitorToolNode (node);
}

int BuilderGraph::viewSourceNodeIdForMonitor (const Node& node) const
{
    if (node.viewInputFromNodeId >= 0)
        return node.viewInputFromNodeId;

    if (! acceptsViewInput (node) || node.inputFromNodeId < 0)
        return kDisconnected;

    const auto* src = findNode (node.inputFromNodeId);
    if (src == nullptr)
        return kDisconnected;

    if (isAutoRejectLogMonitorToolNode (node))
        return BuilderGraphReject::isAutoRejectToolNode (*src) ? node.inputFromNodeId : kDisconnected;
    if (isMneThresholdMonitorToolNode (node))
        return BuilderGraphReject::isMneThresholdRejectToolNode (*src) ? node.inputFromNodeId : kDisconnected;
    if (isAveragingJointMonitorToolNode (node))
        return BuilderGraphAveraging::isAveragingToolNode (*src) ? node.inputFromNodeId : kDisconnected;
    if (isChannelMathJointMonitorToolNode (node))
        return BuilderGraphChannelMath::isChannelMathToolNode (*src) ? node.inputFromNodeId : kDisconnected;
    if (isPsdWelchPlotMonitorToolNode (node))
        return BuilderGraphPsdWelch::isPsdWelchToolNode (*src) ? node.inputFromNodeId : kDisconnected;
    if (isMorletTfrHeatmapMonitorToolNode (node))
        return BuilderGraphMorletTfr::isMorletTfrToolNode (*src) ? node.inputFromNodeId : kDisconnected;
    if (isResampleSummaryMonitorToolNode (node))
        return BuilderGraphResample::isResampleToolNode (*src) ? node.inputFromNodeId : kDisconnected;
    if (isDropChannelsSummaryMonitorToolNode (node))
        return BuilderGraphDropChannels::isDropChannelsToolNode (*src) ? node.inputFromNodeId : kDisconnected;
    if (isBaselineCorrectionSummaryMonitorToolNode (node))
        return BuilderGraphBaseline::isBaselineCorrectionToolNode (*src) ? node.inputFromNodeId : kDisconnected;
    if (isForwardModelSummaryMonitorToolNode (node))
        return BuilderGraphForwardModel::isForwardModelToolNode (*src) ? node.inputFromNodeId : kDisconnected;
    if (isConcatenateSummaryMonitorToolNode (node))
        return BuilderGraphConcatenate::isConcatenateEpochsToolNode (*src) ? node.inputFromNodeId : kDisconnected;
    if (isSourceEstimateBrainMonitorToolNode (node))
        return BuilderGraphSourceEstimate::isSourceEstimateToolNode (*src) ? node.inputFromNodeId : kDisconnected;
    if (isExportSummaryMonitorToolNode (node))
        return BuilderGraphExportData::isExportDataToolNode (*src) ? node.inputFromNodeId : kDisconnected;
    if (isManualInterpolationTopoMonitorToolNode (node))
        return BuilderGraphManualInterpolation::isManualInterpolationToolNode (*src) ? node.inputFromNodeId : kDisconnected;
    if (isBasicStatsReportMonitorToolNode (node))
        return BuilderGraphBasicStats::isBasicStatsTtestToolNode (*src) ? node.inputFromNodeId : kDisconnected;
    if (isFunctionalConnectivityMatrixMonitorToolNode (node))
        return BuilderGraphFunctionalConnectivity::isFunctionalConnectivityToolNode (*src) ? node.inputFromNodeId : kDisconnected;
    if (isErpMonitorToolNode (node))
    {
        if (BuilderGraphClusterPermutation::isClusterPermutationToolNode (*src))
            return node.viewInputFromNodeId >= 0 ? node.viewInputFromNodeId : node.inputFromNodeId;
    }
    if (isEventsStemMonitorToolNode (node))
        return isEventsMarkerProviderNode (*src) ? node.inputFromNodeId : kDisconnected;

    if (canProvideSpectrogramView (*src))
        return node.inputFromNodeId;

    return kDisconnected;
}

bool BuilderGraph::isViewerToolNode (const Node& node)
{
    if (isTopoMonitorToolNode (node) || isSpectrogramMonitorToolNode (node)
           || isScatterMonitorToolNode (node) || isPsdMonitorToolNode (node)
           || isErpMonitorToolNode (node) || isTrialMapMonitorToolNode (node)
           || isEpochingMonitorToolNode (node) || isAutoRejectLogMonitorToolNode (node)
           || isMneThresholdMonitorToolNode (node) || isAveragingJointMonitorToolNode (node)
           || isChannelMathJointMonitorToolNode (node)
           || isPsdWelchPlotMonitorToolNode (node)
           || isMorletTfrHeatmapMonitorToolNode (node)
           || isResampleSummaryMonitorToolNode (node)
           || isDropChannelsSummaryMonitorToolNode (node)
           || isBaselineCorrectionSummaryMonitorToolNode (node)
           || isForwardModelSummaryMonitorToolNode (node)
           || isConcatenateSummaryMonitorToolNode (node)
           || isSourceEstimateBrainMonitorToolNode (node)
           || isExportSummaryMonitorToolNode (node)
           || isManualInterpolationTopoMonitorToolNode (node)
           || isBasicStatsReportMonitorToolNode (node)
           || isFunctionalConnectivityMatrixMonitorToolNode (node)
           || isEventsStemMonitorToolNode (node))
        return true;
    if (node.kind != NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("MONITOR")
        || node.builtinId.equalsIgnoreCase ("VIEWER")
        || node.builtinId.equalsIgnoreCase ("VIEWER PLOT")
        || node.builtinId.equalsIgnoreCase ("PLOT HOST"))
        return true;
    if (node.toolInstance.name.equalsIgnoreCase ("MONITOR")
        || node.toolInstance.name.equalsIgnoreCase ("VIEWER")
        || node.toolInstance.name.equalsIgnoreCase ("VIEWER PLOT")
        || node.toolInstance.name.equalsIgnoreCase ("PLOT HOST"))
        return true;
    if (node.sbuilderPath.containsIgnoreCase ("monitor.sbuilder")
        || node.sbuilderPath.containsIgnoreCase ("plot-host")
        || node.sbuilderPath.containsIgnoreCase ("/viewers/")
        || node.sbuilderPath.containsIgnoreCase ("\\viewers\\"))
        return true;
    return false;
}

void BuilderGraph::syncViewerNodeState (Node& node)
{
    if (! isViewerToolNode (node) || acceptsViewInput (node))
        return;

    if (node.builtinId.isEmpty())
        node.builtinId = "MONITOR";
    node.toolInstance.name = "MONITOR";
    if (node.toolInstance.filterType.isEmpty())
        node.toolInstance.filterType = "Monitor";
    if (node.toolInstance.order <= 0)
        node.toolInstance.order = 1;
}

void BuilderGraph::syncTopoMonitorNodeState (Node& node)
{
    if (! isTopoMonitorToolNode (node))
        return;

    if (node.builtinId.isEmpty())
        node.builtinId = "TOPO MONITOR";
    node.toolInstance.name = "TOPO MONITOR";
    if (node.toolInstance.filterType.isEmpty())
        node.toolInstance.filterType = "TopoMonitor";
    if (node.toolInstance.order <= 0)
        node.toolInstance.order = 1;
}

void BuilderGraph::syncSpectrogramMonitorNodeState (Node& node)
{
    if (! isSpectrogramMonitorToolNode (node))
        return;

    if (node.builtinId.isEmpty())
        node.builtinId = "SPECTROGRAM MONITOR";
    node.toolInstance.name = "SPECTROGRAM MONITOR";
    if (node.toolInstance.filterType.isEmpty())
        node.toolInstance.filterType = "SpectrogramMonitor";
    if (node.toolInstance.order <= 0)
        node.toolInstance.order = 1;
}

void BuilderGraph::syncScatterMonitorNodeState (Node& node)
{
    BuilderGraphScatter::syncScatterMonitorNodeState (node);
}

void BuilderGraph::syncPsdMonitorNodeState (Node& node)
{
    BuilderGraphPsd::syncPsdMonitorNodeState (node);
}

void BuilderGraph::syncErpMonitorNodeState (Node& node)
{
    BuilderGraphErp::syncErpMonitorNodeState (node);
}

void BuilderGraph::syncTrialMapMonitorNodeState (Node& node)
{
    BuilderGraphTrialMap::syncTrialMapMonitorNodeState (node);
}

void BuilderGraph::syncEpochingMonitorNodeState (Node& node)
{
    BuilderGraphEpochingMonitor::syncEpochingMonitorNodeState (node);
}

void BuilderGraph::syncAutoRejectLogMonitorNodeState (Node& node)
{
    BuilderGraphAutoRejectMonitor::syncAutoRejectLogMonitorNodeState (node);
}

void BuilderGraph::syncMneThresholdMonitorNodeState (Node& node)
{
    BuilderGraphMneThresholdMonitor::syncMneThresholdMonitorNodeState (node);
}

void BuilderGraph::syncAveragingJointMonitorNodeState (Node& node)
{
    BuilderGraphAveragingMonitor::syncAveragingJointMonitorNodeState (node);
}

void BuilderGraph::syncChannelMathJointMonitorNodeState (Node& node)
{
    BuilderGraphChannelMathMonitor::syncChannelMathJointMonitorNodeState (node);
}

void BuilderGraph::syncPsdWelchPlotMonitorNodeState (Node& node)
{
    BuilderGraphPsdWelchMonitor::syncPsdWelchPlotMonitorNodeState (node);
}

void BuilderGraph::syncMorletTfrHeatmapMonitorNodeState (Node& node)
{
    BuilderGraphMorletTfrMonitor::syncMorletTfrHeatmapMonitorNodeState (node);
}

void BuilderGraph::syncResampleSummaryMonitorNodeState (Node& node)
{
    BuilderGraphResampleMonitor::syncResampleSummaryMonitorNodeState (node);
}

void BuilderGraph::syncDropChannelsSummaryMonitorNodeState (Node& node)
{
    BuilderGraphDropChannelsMonitor::syncDropChannelsSummaryMonitorNodeState (node);
}

void BuilderGraph::syncExportSummaryMonitorNodeState (Node& node)
{
    BuilderGraphExportMonitor::syncExportSummaryMonitorNodeState (node);
}

void BuilderGraph::syncManualInterpolationTopoMonitorNodeState (Node& node)
{
    BuilderGraphManualInterpolationMonitor::syncManualInterpolationTopoMonitorNodeState (node);
}

void BuilderGraph::syncBasicStatsTtestNodeState (Node& node)
{
    BuilderGraphBasicStats::syncBasicStatsTtestNodeState (node);
}

void BuilderGraph::syncBasicStatsReportMonitorNodeState (Node& node)
{
    BuilderGraphBasicStatsMonitor::syncBasicStatsReportMonitorNodeState (node);
}

void BuilderGraph::syncFunctionalConnectivityNodeState (Node& node)
{
    BuilderGraphFunctionalConnectivity::syncFunctionalConnectivityNodeState (node);
}

void BuilderGraph::syncFunctionalConnectivityMatrixMonitorNodeState (Node& node)
{
    BuilderGraphFunctionalConnectivityMonitor::syncFunctionalConnectivityMatrixMonitorNodeState (node);
}

void BuilderGraph::syncBaselineCorrectionSummaryMonitorNodeState (Node& node)
{
    BuilderGraphBaselineMonitor::syncBaselineCorrectionSummaryMonitorNodeState (node);
}

void BuilderGraph::syncForwardModelSummaryMonitorNodeState (Node& node)
{
    BuilderGraphForwardModelMonitor::syncForwardModelSummaryMonitorNodeState (node);
}

void BuilderGraph::syncConcatenateSummaryMonitorNodeState (Node& node)
{
    BuilderGraphConcatenateMonitor::syncConcatenateSummaryMonitorNodeState (node);
}

void BuilderGraph::syncEventsStemMonitorNodeState (Node& node)
{
    BuilderGraphEventsStem::syncEventsStemMonitorNodeState (node);
}

void BuilderGraph::syncAllViewerNodes (std::vector<Node>& nodes)
{
    for (auto& n : nodes)
        syncViewerNodeState (n);
}

void BuilderGraph::syncAllViewerNodesInGraph()
{
    syncAllViewerNodes (nodes_);
    for (auto& n : nodes_)
    {
        syncTopoMonitorNodeState (n);
        syncSpectrogramMonitorNodeState (n);
        syncScatterMonitorNodeState (n);
        syncPsdMonitorNodeState (n);
        syncErpMonitorNodeState (n);
        syncTrialMapMonitorNodeState (n);
        syncEpochingMonitorNodeState (n);
        syncAutoRejectLogMonitorNodeState (n);
        syncMneThresholdMonitorNodeState (n);
        syncAveragingJointMonitorNodeState (n);
        syncChannelMathJointMonitorNodeState (n);
        BuilderGraphAveraging::syncAveragingNodeState (n);
        BuilderGraphChannelMath::syncChannelMathNodeState (n);
        syncPsdWelchPlotMonitorNodeState (n);
        BuilderGraphPsdWelch::syncPsdWelchNodeState (n);
        syncMorletTfrHeatmapMonitorNodeState (n);
        BuilderGraphMorletTfr::syncMorletTfrNodeState (n);
        syncResampleSummaryMonitorNodeState (n);
        BuilderGraphResample::syncResampleNodeState (n);
        syncDropChannelsSummaryMonitorNodeState (n);
        BuilderGraphDropChannels::syncDropChannelsNodeState (n);
        syncExportSummaryMonitorNodeState (n);
        BuilderGraphExportData::syncExportDataNodeState (n);
        syncManualInterpolationTopoMonitorNodeState (n);
        BuilderGraphManualInterpolation::syncManualInterpolationNodeState (n);
        syncBasicStatsReportMonitorNodeState (n);
        BuilderGraphBasicStats::syncBasicStatsTtestNodeState (n);
        syncFunctionalConnectivityMatrixMonitorNodeState (n);
        BuilderGraphFunctionalConnectivity::syncFunctionalConnectivityNodeState (n);
        syncConfusionMatrixMonitorNodeState (n);
        syncClassificationReportMonitorNodeState (n);
        syncRocAucMonitorNodeState (n);
        syncBaselineCorrectionSummaryMonitorNodeState (n);
        BuilderGraphBaseline::syncBaselineCorrectionNodeState (n);
        syncForwardModelSummaryMonitorNodeState (n);
        BuilderGraphForwardModel::syncForwardModelNodeState (n);
        syncConcatenateSummaryMonitorNodeState (n);
        BuilderGraphConcatenate::syncConcatenateNodeState (n);
        syncSourceEstimateBrainMonitorNodeState (n);
        BuilderGraphSourceEstimate::syncSourceEstimateNodeState (n);
        BuilderGraphClusterPermutation::syncClusterPermutationNodeState (n);
        syncEventsStemMonitorNodeState (n);
    }
}

void BuilderGraph::syncSourceEstimateBrainMonitorNodeState (Node& node)
{
    BuilderGraphSourceEstimateMonitor::syncSourceEstimateBrainMonitorNodeState (node);
}

bool BuilderGraph::isCspToolNode (const Node& node)
{
    if (node.kind != NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("CSP")
        || node.builtinId.equalsIgnoreCase ("COMMON SPATIAL PATTERN"))
        return true;
    if (node.toolInstance.name.equalsIgnoreCase ("CSP")
        || node.toolInstance.name.equalsIgnoreCase ("COMMON SPATIAL PATTERN"))
        return true;
    if (node.sbuilderPath.containsIgnoreCase ("common-spatial-pattern")
        || node.sbuilderPath.containsIgnoreCase ("csp.sbuilder"))
        return true;
    return false;
}

namespace
{
void readCspClassTags (const BuilderGraph::Node& node, juce::String& tagA, juce::String& tagB)
{
    const auto csv = node.toolInstance.polyBandFreqCsv.trim();
    if (csv.isEmpty())
    {
        tagA = "1";
        tagB = "2";
        return;
    }
    const auto parts = juce::StringArray::fromTokens (csv, "|", "");
    tagA = parts.size() > 0 ? parts[0].trim() : "1";
    tagB = parts.size() > 1 ? parts[1].trim() : "2";
}

void writeCspClassTags (BuilderGraph::Node& node, const juce::String& tagA, const juce::String& tagB)
{
    node.toolInstance.polyBandFreqCsv = tagA.trim() + "|" + tagB.trim();
}

static const juce::StringArray& cspClassTagPresets()
{
    static const juce::StringArray presets { "1", "2", "A", "B", "left", "right", "cue1", "cue2" };
    return presets;
}

int indexOfCspTagPreset (const juce::String& tag)
{
    const auto& presets = cspClassTagPresets();
    const int idx = presets.indexOf (tag, true);
    return idx >= 0 ? idx : 0;
}

juce::String stepCspTagPreset (const juce::String& tag, bool next)
{
    const auto& presets = cspClassTagPresets();
    int idx = indexOfCspTagPreset (tag);
    idx = next ? (idx + 1) % presets.size() : (idx + presets.size() - 1) % presets.size();
    return presets[idx];
}
} // namespace

bool BuilderGraph::cspIsActive (const Node& node) { return node.toolInstance.order != 0; }
void BuilderGraph::setCspActive (Node& node, bool active) { node.toolInstance.order = active ? 1 : 0; }
void BuilderGraph::stepCspActive (Node& node) { setCspActive (node, ! cspIsActive (node)); }

int BuilderGraph::clampedCspNComponents (const Node& node)
{
    const int n = node.toolInstance.harmonics > 0 ? node.toolInstance.harmonics : 4;
    return juce::jlimit (cspNComponentsMin, cspNComponentsMax, n);
}
void BuilderGraph::setCspNComponents (Node& node, int n)
{
    node.toolInstance.harmonics = juce::jlimit (cspNComponentsMin, cspNComponentsMax, n);
}
void BuilderGraph::stepCspNComponents (Node& node, bool next)
{
    setCspNComponents (node, next ? juce::jmin (cspNComponentsMax, clampedCspNComponents (node) + 1)
                                  : juce::jmax (cspNComponentsMin, clampedCspNComponents (node) - 1));
}

int BuilderGraph::cspCovarianceIndex (const Node& node)
{
    return juce::jlimit (0, cspCovarianceOptionCount - 1, (int) std::lround (node.toolInstance.value));
}
juce::String BuilderGraph::cspCovarianceMenuLabel (int index)
{
    static const char* labels[] = { "Empirical", "Ledoit-Wolf", "OAS", "Shrinkage" };
    return labels[juce::jlimit (0, cspCovarianceOptionCount - 1, index)];
}
juce::String BuilderGraph::cspCovarianceDisplayName (const Node& node)
{
    return cspCovarianceMenuLabel (cspCovarianceIndex (node));
}
void BuilderGraph::setCspCovarianceByIndex (Node& node, int index)
{
    node.toolInstance.value = (double) juce::jlimit (0, cspCovarianceOptionCount - 1, index);
}
void BuilderGraph::stepCspCovariance (Node& node, bool next)
{
    int idx = cspCovarianceIndex (node);
    idx = next ? (idx + 1) % cspCovarianceOptionCount
               : (idx + cspCovarianceOptionCount - 1) % cspCovarianceOptionCount;
    setCspCovarianceByIndex (node, idx);
}

float BuilderGraph::clampedCspShrinkage (const Node& node)
{
    const float a = node.toolInstance.q > 0.0f ? node.toolInstance.q : 0.1f;
    return juce::jlimit (0.0f, 1.0f, a);
}
void BuilderGraph::setCspShrinkage (Node& node, float alpha)
{
    node.toolInstance.q = juce::jlimit (0.0f, 1.0f, alpha);
}
void BuilderGraph::stepCspShrinkage (Node& node, bool next)
{
    setCspShrinkage (node, clampedCspShrinkage (node) + (next ? 0.05f : -0.05f));
}

int BuilderGraph::cspCovEstIndex (const Node& node) { return node.toolInstance.linked ? 1 : 0; }
juce::String BuilderGraph::cspCovEstMenuLabel (int index)
{
    return index == 1 ? "Per-epoch" : "Concat";
}
juce::String BuilderGraph::cspCovEstDisplayName (const Node& node)
{
    return cspCovEstMenuLabel (cspCovEstIndex (node));
}
void BuilderGraph::setCspCovEstByIndex (Node& node, int index)
{
    node.toolInstance.linked = (index != 0);
}
void BuilderGraph::stepCspCovEst (Node& node, bool next)
{
    const int idx = cspCovEstIndex (node);
    setCspCovEstByIndex (node, next ? juce::jmin (1, idx + 1) : juce::jmax (0, idx - 1));
}

bool BuilderGraph::cspLogTransform (const Node& node) { return node.toolInstance.zeroPhase; }
void BuilderGraph::setCspLogTransform (Node& node, bool on) { node.toolInstance.zeroPhase = on; }
void BuilderGraph::stepCspLogTransform (Node& node) { setCspLogTransform (node, ! cspLogTransform (node)); }

bool BuilderGraph::cspNormTrace (const Node& node) { return node.toolInstance.solo; }
void BuilderGraph::setCspNormTrace (Node& node, bool on) { node.toolInstance.solo = on; }
void BuilderGraph::stepCspNormTrace (Node& node) { setCspNormTrace (node, ! cspNormTrace (node)); }

float BuilderGraph::clampedCspEpochLenSec (const Node& node)
{
    const float s = node.toolInstance.freqLow > 0.0f ? node.toolInstance.freqLow : 1.0f;
    return juce::jlimit (cspEpochLenMinSec, cspEpochLenMaxSec, s);
}
void BuilderGraph::setCspEpochLenSec (Node& node, float sec)
{
    node.toolInstance.freqLow = juce::jlimit (cspEpochLenMinSec, cspEpochLenMaxSec, sec);
}
void BuilderGraph::stepCspEpochLenSec (Node& node, bool next)
{
    setCspEpochLenSec (node, clampedCspEpochLenSec (node) + (next ? 0.25f : -0.25f));
}

float BuilderGraph::clampedCspOverlapPercent (const Node& node)
{
    const float p = node.toolInstance.freqHigh >= 0.0f ? node.toolInstance.freqHigh : 50.0f;
    return juce::jlimit (cspOverlapMinPercent, cspOverlapMaxPercent, p);
}
void BuilderGraph::setCspOverlapPercent (Node& node, float pct)
{
    node.toolInstance.freqHigh = juce::jlimit (cspOverlapMinPercent, cspOverlapMaxPercent, pct);
}
void BuilderGraph::stepCspOverlapPercent (Node& node, bool next)
{
    setCspOverlapPercent (node, clampedCspOverlapPercent (node) + (next ? 5.0f : -5.0f));
}

int BuilderGraph::cspLabelModeIndex (const Node& node)
{
    return juce::jlimit (0, cspLabelModeOptionCount - 1, (int) std::lround (node.toolInstance.gain));
}
juce::String BuilderGraph::cspLabelModeMenuLabel (int index)
{
    static const char* labels[] = { "Markers", "Time 50/50", "Alt epochs" };
    return labels[juce::jlimit (0, cspLabelModeOptionCount - 1, index)];
}
juce::String BuilderGraph::cspLabelModeDisplayName (const Node& node)
{
    return cspLabelModeMenuLabel (cspLabelModeIndex (node));
}
void BuilderGraph::setCspLabelModeByIndex (Node& node, int index)
{
    node.toolInstance.gain = (double) juce::jlimit (0, cspLabelModeOptionCount - 1, index);
}
void BuilderGraph::stepCspLabelMode (Node& node, bool next)
{
    int idx = cspLabelModeIndex (node);
    idx = next ? (idx + 1) % cspLabelModeOptionCount
               : (idx + cspLabelModeOptionCount - 1) % cspLabelModeOptionCount;
    setCspLabelModeByIndex (node, idx);
}

juce::String BuilderGraph::cspClassTagsDisplay (const Node& node)
{
    juce::String a, b;
    readCspClassTags (node, a, b);
    return a + " | " + b;
}
void BuilderGraph::stepCspClassTagA (Node& node, bool next)
{
    juce::String a, b;
    readCspClassTags (node, a, b);
    writeCspClassTags (node, stepCspTagPreset (a, next), b);
}
void BuilderGraph::stepCspClassTagB (Node& node, bool next)
{
    juce::String a, b;
    readCspClassTags (node, a, b);
    writeCspClassTags (node, a, stepCspTagPreset (b, next));
}

int BuilderGraph::cspCompOrderIndex (const Node& node)
{
    return node.toolInstance.orderLow != 0 ? 1 : 0;
}
juce::String BuilderGraph::cspCompOrderMenuLabel (int index)
{
    return index == 1 ? "Alternate" : "Mutual info";
}
juce::String BuilderGraph::cspCompOrderDisplayName (const Node& node)
{
    return cspCompOrderMenuLabel (cspCompOrderIndex (node));
}
void BuilderGraph::setCspCompOrderByIndex (Node& node, int index)
{
    node.toolInstance.orderLow = (index != 0) ? 1 : 0;
}
void BuilderGraph::stepCspCompOrder (Node& node, bool next)
{
    const int idx = cspCompOrderIndex (node);
    setCspCompOrderByIndex (node, next ? juce::jmin (1, idx + 1) : juce::jmax (0, idx - 1));
}

bool BuilderGraph::cspParamIsToggle (int paramIndex)
{
    return paramIndex == cspActiveParamIndex || paramIndex == cspLogParamIndex
           || paramIndex == cspNormTraceParamIndex;
}

bool BuilderGraph::cspParamIsDropdown (int paramIndex)
{
    return paramIndex == cspCovarianceParamIndex || paramIndex == cspCovEstParamIndex
           || paramIndex == cspLabelModeParamIndex || paramIndex == cspCompOrderParamIndex;
}

juce::Rectangle<int> BuilderGraph::cspToggleBounds (const Node& node, int paramIndex)
{
    const auto control = paramControlBounds (node, paramIndex);
    const int w = juce::jmin (carToggleTrackWidth, control.getWidth());
    const int h = juce::jmin (carToggleTrackHeight, control.getHeight());
    return { control.getX(), control.getCentreY() - h / 2, w, h };
}

void BuilderGraph::syncCspNodeState (Node& node)
{
    if (! isCspToolNode (node))
        return;

    if (node.builtinId.isEmpty())
        node.builtinId = "CSP";
    node.toolInstance.name = "CSP";
    if (node.toolInstance.filterType.isEmpty())
        node.toolInstance.filterType = "CSP";

    node.toolInstance.order = cspIsActive (node) ? 1 : 0;
    node.toolInstance.harmonics = clampedCspNComponents (node);
    node.toolInstance.value = (double) cspCovarianceIndex (node);
    node.toolInstance.q = clampedCspShrinkage (node);
    node.toolInstance.linked = (cspCovEstIndex (node) != 0);
    node.toolInstance.zeroPhase = cspLogTransform (node);
    node.toolInstance.solo = cspNormTrace (node);
    node.toolInstance.freqLow = clampedCspEpochLenSec (node);
    node.toolInstance.freqHigh = clampedCspOverlapPercent (node);
    node.toolInstance.gain = (double) cspLabelModeIndex (node);
    node.toolInstance.orderLow = cspCompOrderIndex (node);

    juce::String a, b;
    readCspClassTags (node, a, b);
    writeCspClassTags (node, a, b);
}

void BuilderGraph::syncAllCspNodes (std::vector<Node>& nodes)
{
    for (auto& n : nodes)
        syncCspNodeState (n);
}

void BuilderGraph::syncAllCspNodesInGraph()
{
    syncAllCspNodes (nodes_);
}

void BuilderGraph::syncAllIcaNodesInGraph()
{
    BuilderGraphIca::syncAllIcaNodes (nodes_);
}

BuilderGraph::NotchParamHitResult BuilderGraph::findCspParamHit (const Node& node, juce::Point<int> p)
{
    NotchParamHitResult result;
    if (! isCspToolNode (node) || node.collapsed)
        return result;

    for (int paramIndex = 0; paramIndex <= cspCompOrderParamIndex; ++paramIndex)
    {
        if (cspParamIsToggle (paramIndex))
        {
            if (cspToggleBounds (node, paramIndex).contains (p))
            {
                result.paramIndex = paramIndex;
                result.kind = NotchParamHitKind::toggle;
                return result;
            }
            continue;
        }

        if (! paramControlBounds (node, paramIndex).contains (p))
            continue;

        const auto control = paramControlBounds (node, paramIndex);
        if (BuilderParamUi::tryAssignParamControlHit (result, node, paramIndex, p, cspParamIsDropdown (paramIndex)))
            return result;
    }
    return result;
}

bool BuilderGraph::cspAnyParamHit (const Node& node, juce::Point<int> p)
{
    return isCspToolNode (node) && ! node.collapsed && findCspParamHit (node, p).valid();
}

bool BuilderGraph::isCsdToolNode (const Node& node)
{
    if (node.kind != NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("CSD")
        || node.builtinId.equalsIgnoreCase ("SPLINE LAPLACIAN")
        || node.builtinId.equalsIgnoreCase ("SURFACE LAPLACIAN"))
        return true;
    if (node.toolInstance.name.equalsIgnoreCase ("CSD")
        || node.toolInstance.name.equalsIgnoreCase ("SPLINE LAPLACIAN")
        || node.toolInstance.name.equalsIgnoreCase ("SURFACE LAPLACIAN"))
        return true;
    if (node.sbuilderPath.containsIgnoreCase ("laplacian-csd")
        || node.sbuilderPath.containsIgnoreCase ("surface-laplacian")
        || node.sbuilderPath.containsIgnoreCase ("csd.sbuilder"))
        return true;
    if (node.title.containsIgnoreCase ("laplacian")
        || node.title.containsIgnoreCase ("csd")
        || node.title.containsIgnoreCase ("current source"))
        return true;
    return false;
}

bool BuilderGraph::csdIsActive (const Node& node)
{
    return node.toolInstance.order != 0;
}

void BuilderGraph::setCsdActive (Node& node, bool active)
{
    node.toolInstance.order = active ? 1 : 0;
}

void BuilderGraph::stepCsdActive (Node& node)
{
    setCsdActive (node, ! csdIsActive (node));
}

float BuilderGraph::clampedCsdLambda (const Node& node)
{
    const float v = node.toolInstance.q > 0.0f ? node.toolInstance.q : 1.0e-5f;
    return juce::jlimit (1.0e-8f, 1.0e-2f, v);
}

void BuilderGraph::setCsdLambda (Node& node, float lambda)
{
    node.toolInstance.q = juce::jlimit (1.0e-8f, 1.0e-2f, lambda);
}

void BuilderGraph::stepCsdLambda (Node& node, bool next)
{
    const float cur = clampedCsdLambda (node);
    const float logL = std::log10 (cur);
    const float nextLog = juce::jlimit (-8.0f, -2.0f, logL + (next ? 0.25f : -0.25f));
    setCsdLambda (node, std::pow (10.0f, nextLog));
}

juce::String BuilderGraph::csdLambdaDisplayValue (const Node& node)
{
    return juce::String (clampedCsdLambda (node), 2, true);
}

int BuilderGraph::clampedCsdSplineOrder (const Node& node)
{
    const int m = (int) std::lround (node.toolInstance.freqHigh > 0.0f ? node.toolInstance.freqHigh : 4.0f);
    return juce::jlimit (csdSplineOrderMin, csdSplineOrderMax, m);
}

void BuilderGraph::setCsdSplineOrder (Node& node, int order)
{
    node.toolInstance.freqHigh = (float) juce::jlimit (csdSplineOrderMin, csdSplineOrderMax, order);
}

void BuilderGraph::stepCsdSplineOrder (Node& node, bool next)
{
    const int cur = clampedCsdSplineOrder (node);
    setCsdSplineOrder (node, next ? juce::jmin (csdSplineOrderMax, cur + 1)
                                   : juce::jmax (csdSplineOrderMin, cur - 1));
}

float BuilderGraph::clampedCsdHeadRadiusCm (const Node& node)
{
    const float r = node.toolInstance.freqLow > 0.0f ? node.toolInstance.freqLow : 10.0f;
    return juce::jlimit (csdHeadRadiusMinCm, csdHeadRadiusMaxCm, r);
}

void BuilderGraph::setCsdHeadRadiusCm (Node& node, float radiusCm)
{
    node.toolInstance.freqLow = juce::jlimit (csdHeadRadiusMinCm, csdHeadRadiusMaxCm, radiusCm);
}

void BuilderGraph::stepCsdHeadRadiusCm (Node& node, bool next)
{
    const float cur = clampedCsdHeadRadiusCm (node);
    const float nextR = next ? cur + csdHeadRadiusStepCm : cur - csdHeadRadiusStepCm;
    setCsdHeadRadiusCm (node, nextR);
}

bool BuilderGraph::csdParamIsToggle (int paramIndex)
{
    return paramIndex == csdActiveParamIndex;
}

juce::Rectangle<int> BuilderGraph::csdToggleBounds (const Node& node, int paramIndex)
{
    const auto control = paramControlBounds (node, paramIndex);
    const int w = juce::jmin (carToggleTrackWidth, control.getWidth());
    const int h = juce::jmin (carToggleTrackHeight, control.getHeight());
    return { control.getX(), control.getCentreY() - h / 2, w, h };
}

void BuilderGraph::syncCsdNodeState (Node& node)
{
    if (! isCsdToolNode (node))
        return;

    if (node.builtinId.isEmpty())
        node.builtinId = "CSD";
    node.toolInstance.name = "CSD";
    if (node.toolInstance.filterType.isEmpty())
        node.toolInstance.filterType = "CSD";

    node.toolInstance.order = csdIsActive (node) ? 1 : 0;
    node.toolInstance.q = clampedCsdLambda (node);
    node.toolInstance.freqHigh = (float) clampedCsdSplineOrder (node);
    node.toolInstance.freqLow = clampedCsdHeadRadiusCm (node);
}

void BuilderGraph::syncAllCsdNodes (std::vector<Node>& nodes)
{
    for (auto& n : nodes)
        syncCsdNodeState (n);
}

void BuilderGraph::syncAllCsdNodesInGraph()
{
    syncAllCsdNodes (nodes_);
}

BuilderGraph::NotchParamHitResult BuilderGraph::findCsdParamHit (const Node& node, juce::Point<int> p)
{
    NotchParamHitResult result;
    if (! isCsdToolNode (node) || node.collapsed)
        return result;

    for (const int paramIndex : { csdActiveParamIndex, csdLambdaParamIndex,
                                  csdSplineOrderParamIndex, csdHeadRadiusParamIndex })
    {
        if (csdParamIsToggle (paramIndex))
        {
            if (csdToggleBounds (node, paramIndex).contains (p))
            {
                result.paramIndex = paramIndex;
                result.kind = NotchParamHitKind::toggle;
                return result;
            }
            continue;
        }

        if (BuilderParamUi::tryAssignParamControlHit (result, node, paramIndex, p, false))
            return result;
    }
    return result;
}

bool BuilderGraph::csdAnyParamHit (const Node& node, juce::Point<int> p)
{
    return isCsdToolNode (node) && ! node.collapsed && findCsdParamHit (node, p).valid();
}

juce::Rectangle<int> BuilderGraph::paramRowBounds (const Node& node, int paramIndex)
{
    const int left = (int) std::floor (bodyContentLeftX (node));
    const int right = (int) std::ceil (bodyContentRightX (node));
    int rowY = bodyContentStartY (node) + paramRowYOffsetAtIndex (node, paramIndex);
    if (isEventsReadToolNode (node))
        rowY += BuilderGraphEvents::importStatusBannerHeight (node);
    if (isEventMapperToolNode (node))
        rowY += BuilderGraphEventMapper::statusBannerHeight (node);
    if (isLatencyShifterToolNode (node))
        rowY += BuilderGraphLatencyShifter::statusBannerHeight (node);
    if (isBehavioralLinkerToolNode (node))
        rowY += BuilderGraphBehavioralLinker::statusBannerHeight (node);
    if (BuilderGraphReject::isRejectPipelineToolNode (node))
        rowY += BuilderGraphReject::statusBannerHeight (node);
    if (BuilderGraphSvm::isSvmToolNode (node) || BuilderGraphSvm::isSvmTrainToolNode (node))
        rowY += BuilderGraphSvm::statusBannerHeight (node);
    if (BuilderGraphRiemann::isRiemannClassifierToolNode (node))
        rowY += BuilderGraphRiemann::statusBannerHeight (node);
    if (BuilderGraphLeakageAuditor::isLeakageAuditorToolNode (node))
        rowY += BuilderGraphLeakageAuditor::statusBannerHeight (node);
    else if (BuilderGraphMl::isMlPipelineNode (node))
        rowY += BuilderGraphMl::statusBannerHeight (node);
    if (BuilderGraphDl::isDlPipelineNode (node) && ! isDlHistoryMonitorToolNode (node)
        && ! isDlEvalMonitorToolNode (node))
        rowY += BuilderGraphDl::statusBannerHeight (node);
    if (isDlHistoryMonitorToolNode (node))
        rowY += BuilderGraphDl::historyMonitorStopStripHeight();
    const int rowH = paramRowHeightAtIndex (node, paramIndex);
    return { left, rowY, juce::jmax (1, right - left), rowH };
}

juce::Rectangle<int> BuilderGraph::paramLabelBounds (const Node& node, int paramIndex)
{
    if (BuilderGraphMl::paramIsLabelExtractorAddClassRow (node, paramIndex))
        return {};

    const auto row = paramRowBounds (node, paramIndex);
    constexpr int vPad = 2;
    constexpr int labelControlGap = 8;
    const int labelW = juce::jmin (paramLabelColumnWidth, juce::jmax (52, row.getWidth() - labelControlGap - 48));
    return { row.getX(), row.getY() + vPad, labelW, row.getHeight() - vPad * 2 };
}

juce::Rectangle<int> BuilderGraph::paramControlBounds (const Node& node, int paramIndex)
{
    if (BuilderGraphMl::paramIsLabelExtractorAddClassRow (node, paramIndex))
        return BuilderGraphMl::labelExtractorAddRowBounds (node);

    if (BuilderGraphMl::paramIsTextField (node, paramIndex))
        return BuilderGraphMl::labelExtractorClassTextBounds (node, paramIndex);

    const auto row = paramRowBounds (node, paramIndex);
    const auto label = paramLabelBounds (node, paramIndex);
    constexpr int labelControlGap = 8;
    const int x = label.getRight() + labelControlGap;
    return { x, label.getY(), juce::jmax (32, row.getRight() - x), label.getHeight() };
}

bool BuilderGraph::notchParamIsDropdown (int paramIndex)
{
    return paramIndex == notchFilterOrderParamIndex || paramIndex == notchTopologyParamIndex;
}

juce::Rectangle<int> BuilderGraph::notchParamStepperPrevBounds (const Node& node, int paramIndex)
{
    auto control = paramControlBounds (node, paramIndex);
    const int arrowW = juce::jmin (18, control.getWidth() / 4);
    return { control.getX(), control.getY(), arrowW, control.getHeight() };
}

juce::Rectangle<int> BuilderGraph::notchParamStepperNextBounds (const Node& node, int paramIndex)
{
    auto control = paramControlBounds (node, paramIndex);
    const int arrowW = juce::jmin (18, control.getWidth() / 4);
    return { control.getRight() - arrowW, control.getY(), arrowW, control.getHeight() };
}

BuilderGraph::NotchParamHitResult BuilderGraph::findNotchParamHit (const Node& node, juce::Point<int> p)
{
    NotchParamHitResult result;
    if (! isNotchToolNode (node) || node.collapsed)
        return result;

    for (const int paramIndex : { notchCutoffParamIndex, notchHarmonicsParamIndex, notchBandwidthParamIndex,
                                  notchQParamIndex, notchFilterOrderParamIndex, notchTopologyParamIndex,
                                  notchPhaseParamIndex })
    {
        if (! paramControlBounds (node, paramIndex).contains (p))
            continue;

        if (BuilderParamUi::tryAssignParamControlHit (result, node, paramIndex, p, notchParamIsDropdown (paramIndex)))
            return result;
    }
    return result;
}

void BuilderGraph::setNotchFrequencyHz (Node& node, double hz)
{
    node.toolInstance.value = hz;
}

int BuilderGraph::clampedNotchHarmonics (const Node& node)
{
    const int h = node.toolInstance.harmonics;
    return juce::jlimit (notchHarmonicsMin, notchHarmonicsMax, h > 0 ? h : 1);
}

void BuilderGraph::setNotchHarmonics (Node& node, int count)
{
    node.toolInstance.harmonics = juce::jlimit (notchHarmonicsMin, notchHarmonicsMax, count);
}

float BuilderGraph::notchCenterFrequencyHz (const Node& node)
{
    return (float) (node.toolInstance.value > 0.0 ? node.toolInstance.value : 50.0);
}

float BuilderGraph::clampedNotchQ (const Node& node)
{
    const float q = node.toolInstance.q;
    return juce::jlimit (notchQMin, notchQMax, q > 0.01f ? q : 30.0f);
}

float BuilderGraph::notchBandwidthHz (const Node& node)
{
    const float center = notchCenterFrequencyHz (node);
    return center / clampedNotchQ (node);
}

void BuilderGraph::setNotchBandwidthHz (Node& node, float bandwidthHz)
{
    const float center = notchCenterFrequencyHz (node);
    const float minBw = center / notchQMax;
    const float maxBw = center / notchQMin;
    bandwidthHz = juce::jlimit (minBw, maxBw, bandwidthHz);
    node.toolInstance.q = juce::jlimit (notchQMin, notchQMax, center / bandwidthHz);
}

void BuilderGraph::setNotchQ (Node& node, float q)
{
    node.toolInstance.q = juce::jlimit (notchQMin, notchQMax, q);
}

int BuilderGraph::clampedNotchFilterOrder (const Node& node)
{
    const int o = node.toolInstance.order;
    return juce::jlimit (notchFilterOrderMin, notchFilterOrderMax, o > 0 ? o : 2);
}

void BuilderGraph::setNotchFilterOrder (Node& node, int order)
{
    node.toolInstance.order = juce::jlimit (notchFilterOrderMin, notchFilterOrderMax, order);
}

namespace
{
constexpr const char* kNotchTopologyCodes[BuilderGraph::notchTopologyOptionCount] = { "BUT", "BES", "CHE", "ELL" };
constexpr const char* kNotchTopologyNames[BuilderGraph::notchTopologyOptionCount] = {
    "Butterworth", "Bessel", "Chebyshev", "Elliptic"
};
} // namespace

int BuilderGraph::notchTopologyIndex (const Node& node)
{
    const auto d = node.toolInstance.filterDesign.toUpperCase().trim();
    if (d == "BES" || d == "BESSEL")
        return 1;
    if (d == "CHE" || d == "CHEBYSHEV")
        return 2;
    if (d == "ELL" || d == "ELP" || d == "ELLIPTIC" || d == "ELLIPTIQUE")
        return 3;
    return 0;
}

juce::String BuilderGraph::notchTopologyCode (const Node& node)
{
    const int i = juce::jlimit (0, notchTopologyOptionCount - 1, notchTopologyIndex (node));
    return kNotchTopologyCodes[i];
}

juce::String BuilderGraph::notchTopologyDisplayName (const Node& node)
{
    const int i = juce::jlimit (0, notchTopologyOptionCount - 1, notchTopologyIndex (node));
    return kNotchTopologyNames[i];
}

void BuilderGraph::stepNotchTopology (Node& node, bool next)
{
    int i = notchTopologyIndex (node);
    if (next)
        i = (i + 1) % notchTopologyOptionCount;
    else
        i = (i + notchTopologyOptionCount - 1) % notchTopologyOptionCount;
    setNotchTopologyByIndex (node, i);
}

void BuilderGraph::setNotchTopologyByIndex (Node& node, int index)
{
    index = juce::jlimit (0, notchTopologyOptionCount - 1, index);
    node.toolInstance.filterDesign = kNotchTopologyCodes[index];
}

bool BuilderGraph::notchUsesZeroPhase (const Node& node)
{
    return node.toolInstance.zeroPhase;
}

juce::String BuilderGraph::notchPhaseDisplayName (const Node& node)
{
    return notchUsesZeroPhase (node) ? "Zero-phase" : "Causal";
}

void BuilderGraph::stepNotchPhase (Node& node, bool next)
{
    juce::ignoreUnused (next);
    node.toolInstance.zeroPhase = ! node.toolInstance.zeroPhase;
}

int BuilderGraph::recordingIndexUpstreamWalkOnly (const int toolNodeId) const
{
    std::set<int> visited;

    std::function<int (int)> walk = [&] (const int nodeId) -> int
    {
        if (nodeId < 0 || visited.count (nodeId) != 0)
            return -1;

        visited.insert (nodeId);
        const Node* cur = findNode (nodeId);
        if (cur == nullptr)
            return -1;

        if (cur->kind == NodeKind::eeg)
            return cur->recordingIndex;

        if (cur->kind == NodeKind::dataset)
        {
            if (batchRunRecordingOverride_ >= 0)
                return batchRunRecordingOverride_;
            if (! cur->datasetRecordingIndices.empty())
                return cur->datasetRecordingIndices.front();
            return -1;
        }

        if (cur->mlEpochingSourceNodeId >= 0)
        {
            const int fromEpoching = walk (cur->mlEpochingSourceNodeId);
            if (fromEpoching >= 0)
                return fromEpoching;
        }

        if (cur->inputFromNodeId >= 0)
        {
            const int fromIn = walk (cur->inputFromNodeId);
            if (fromIn >= 0)
                return fromIn;
        }

        if (cur->mlDataInputFromNodeId >= 0)
        {
            const int fromData = walk (cur->mlDataInputFromNodeId);
            if (fromData >= 0)
                return fromData;
        }

        if (cur->mlTargetInputFromNodeId >= 0)
        {
            const int fromTgt = walk (cur->mlTargetInputFromNodeId);
            if (fromTgt >= 0)
                return fromTgt;
        }

        if (cur->modelInputFromNodeId >= 0)
        {
            const int fromModel = walk (cur->modelInputFromNodeId);
            if (fromModel >= 0)
                return fromModel;
        }

        return -1;
    };

    return walk (toolNodeId);
}

int BuilderGraph::recordingIndexUpstreamOfTool (int toolNodeId) const
{
    const int fromWalk = recordingIndexUpstreamWalkOnly (toolNodeId);
    if (fromWalk >= 0)
        return fromWalk;

    const int epochingId = BuilderGraphMl::findEpochingNodeIdForMlNode (*this, toolNodeId);
    if (epochingId >= 0 && epochingId != toolNodeId)
    {
        const int fromEpoching = recordingIndexUpstreamWalkOnly (epochingId);
        if (fromEpoching >= 0)
            return fromEpoching;
    }

    return -1;
}

void BuilderGraph::invalidateEventMapperSanityForRecording (const int recordingIndex)
{
    if (recordingIndex < 0)
        return;

    for (auto& n : nodes_)
    {
        const int eegId = findEegNodeIdUpstream (n.id);
        if (eegId < 0)
            continue;

        const auto* eeg = findNode (eegId);
        if (eeg == nullptr || eeg->recordingIndex != recordingIndex)
            continue;

        if (isEventMapperToolNode (n))
        {
            n.eventMapperSanityBeforeMarkersJson.clear();
            n.eventMapperLastCount = -1;
        }
        if (isLatencyShifterToolNode (n))
        {
            n.latencyShifterSanityBeforeMarkersJson.clear();
            n.latencyShifterLastCount = -1;
        }
        if (isBehavioralLinkerToolNode (n))
        {
            n.behavioralLinkerSanityBeforeMarkersJson.clear();
            n.behavioralLinkerLastCreatedCount = -1;
        }
    }
}

std::vector<std::pair<juce::String, juce::String>> BuilderGraph::paramsForNode (const Node& node)
{
    if (node.kind == NodeKind::eeg)
        return {};

    if (BuilderCardRenderer::nodeUsesWebViewEditor (node))
        return {};

    if (BuilderCardRenderer::nodeUsesManifestParams (node))
    {
        std::vector<std::pair<juce::String, juce::String>> rows;
        for (const auto& row : BuilderCardRenderer::paramRowsForNode (node))
            rows.push_back ({ row.label, row.value });
        if (! rows.empty())
            return rows;
    }

    const auto& tool = node.toolInstance;
    const auto name = tool.name.toUpperCase();
    if (name == "NOTCH")
    {
        const int h = clampedNotchHarmonics (node);
        const float bw = notchBandwidthHz (node);
        const float q = clampedNotchQ (node);
        const int filterOrder = clampedNotchFilterOrder (node);
        return { { "Type", tool.filterType.isNotEmpty() ? tool.filterType : tool.name },
                 { "Cutoff", juce::String ((int) std::lround (tool.value)) + " Hz" },
                 { "Harmonics", juce::String (h) },
                 { "Bandwidth", juce::String (bw, 2) + " Hz" },
                 { "Q", juce::String (q, 1) },
                 { "Order", juce::String (filterOrder) },
                 { "Topology", notchTopologyDisplayName (node) },
                 { "Phase", notchUsesZeroPhase (node) ? "0-phase" : "Causal" } };
    }
    if (isHighPassToolNode (node))
    {
        const float dF = clampedHighPassTransitionBwHz (node);
        return { { BuilderStrings::highPassLabelFc(),
                   juce::String (clampedHighPassFcHz (node), 2) + " Hz" },
                 { BuilderStrings::highPassLabelOrder(),
                   juce::String (clampedHighPassFilterOrder (node)) },
                 { BuilderStrings::highPassLabelTransitionBw(),
                   juce::String (dF, 2) + " Hz" },
                 { BuilderStrings::highPassLabelArchitecture(),
                   highPassArchitectureDisplayName (node) },
                 { BuilderStrings::highPassLabelPhase(),
                   highPassPhaseDisplayName (node) } };
    }
    if (isLowPassToolNode (node))
    {
        const float dF = clampedLowPassTransitionBwHz (node);
        return { { BuilderStrings::lowPassLabelFc(),
                   juce::String ((int) std::lround (clampedLowPassFcHz (node))) + " Hz" },
                 { BuilderStrings::lowPassLabelOrder(),
                   juce::String (clampedLowPassFilterOrder (node)) },
                 { BuilderStrings::lowPassLabelTransitionBw(),
                   juce::String (dF, 1) + " Hz" },
                 { BuilderStrings::lowPassLabelArchitecture(),
                   lowPassArchitectureDisplayName (node) },
                 { BuilderStrings::lowPassLabelPhase(),
                   lowPassPhaseDisplayName (node) } };
    }
    if (isBandPassToolNode (node))
    {
        const float fLow = clampedBandPassLowHz (node);
        const float fHigh = clampedBandPassHighHz (node);
        const int decimalsLow = fLow < 10.0f ? 1 : 0;
        const int decimalsHigh = fHigh < 10.0f ? 1 : 0;
        return { { BuilderStrings::bandPassLabelPreset(), bandPassPresetDisplayName (node) },
                 { BuilderStrings::bandPassLabelLow(), juce::String (fLow, decimalsLow) + " Hz" },
                 { BuilderStrings::bandPassLabelHigh(), juce::String (fHigh, decimalsHigh) + " Hz" },
                 { BuilderStrings::bandPassLabelOrder(), juce::String (clampedBandPassFilterOrder (node)) },
                 { BuilderStrings::bandPassLabelArchitecture(), bandPassArchitectureDisplayName (node) },
                 { BuilderStrings::bandPassLabelPhase(), bandPassPhaseDisplayName (node) } };
    }
    if (isViewerToolNode (node) && ! isPsdMonitorToolNode (node) && ! isErpMonitorToolNode (node)
        && ! isTrialMapMonitorToolNode (node) && ! isEpochingMonitorToolNode (node)
        && ! isAutoRejectLogMonitorToolNode (node) && ! isMneThresholdMonitorToolNode (node)
        && ! isAveragingJointMonitorToolNode (node) && ! isChannelMathJointMonitorToolNode (node)
        && ! isScatterMonitorToolNode (node)
        && ! isEventsStemMonitorToolNode (node))
        return {};
    if (BuilderGraphViewerInspect::isDualPortInspectMonitor (node))
        return BuilderGraphViewerInspectMonitor::paramsRows (node);
    if (isPsdMonitorToolNode (node))
        return BuilderGraphPsd::paramsRows (node);
    if (isErpMonitorToolNode (node))
        return BuilderGraphErp::paramsRows (node);
    if (isTrialMapMonitorToolNode (node))
        return BuilderGraphTrialMap::paramsRows (node);
    if (isEpochingMonitorToolNode (node))
        return BuilderGraphEpochingMonitor::paramsRows (node, nullptr);
    if (isAutoRejectLogMonitorToolNode (node))
        return BuilderGraphAutoRejectMonitor::paramsRows (node);
    if (isMneThresholdMonitorToolNode (node))
        return BuilderGraphMneThresholdMonitor::paramsRows (node, nullptr);
    if (isAveragingJointMonitorToolNode (node))
        return BuilderGraphAveragingMonitor::paramsRows (node);
    if (isChannelMathJointMonitorToolNode (node))
        return BuilderGraphChannelMathMonitor::paramsRows (node);
    if (isPsdWelchPlotMonitorToolNode (node))
        return BuilderGraphPsdWelchMonitor::paramsRows (node);
    if (isMorletTfrHeatmapMonitorToolNode (node))
        return BuilderGraphMorletTfrMonitor::paramsRows (node);
    if (isResampleSummaryMonitorToolNode (node))
        return BuilderGraphResampleMonitor::paramsRows (node);
    if (isDropChannelsSummaryMonitorToolNode (node))
        return BuilderGraphDropChannelsMonitor::paramsRows (node);
    if (isExportSummaryMonitorToolNode (node))
        return BuilderGraphExportMonitor::paramsRows (node);
    if (isManualInterpolationTopoMonitorToolNode (node))
        return BuilderGraphManualInterpolationMonitor::paramsRows (node);
    if (isBasicStatsReportMonitorToolNode (node))
        return BuilderGraphBasicStatsMonitor::paramsRows (node);
    if (isFunctionalConnectivityMatrixMonitorToolNode (node))
        return BuilderGraphFunctionalConnectivityMonitor::paramsRows (node);
    if (isConfusionMatrixMonitorToolNode (node))
        return BuilderGraphConfusionMatrixMonitor::paramsRows (node);
    if (isClassificationReportMonitorToolNode (node))
        return BuilderGraphClassificationReportMonitor::paramsRows (node);
    if (isRocAucMonitorToolNode (node))
        return BuilderGraphRocAucMonitor::paramsRows (node);
    if (isBaselineCorrectionSummaryMonitorToolNode (node))
        return BuilderGraphBaselineMonitor::paramsRows (node);
    if (isForwardModelSummaryMonitorToolNode (node))
        return BuilderGraphForwardModelMonitor::paramsRows (node);
    if (isConcatenateSummaryMonitorToolNode (node))
        return BuilderGraphConcatenateMonitor::paramsRows (node);
    if (isSourceEstimateBrainMonitorToolNode (node))
        return BuilderGraphSourceEstimateMonitor::paramsRows (node);
    if (isScatterMonitorToolNode (node))
        return BuilderGraphScatter::paramsRows (node, {});
    if (BuilderGraphIca::isIcaToolNode (node))
        return BuilderGraphIca::paramsRows (node);
    if (isCspToolNode (node))
    {
        return { { BuilderStrings::cspLabelActive(),
                   cspIsActive (node) ? BuilderStrings::cspOn() : BuilderStrings::cspOff() },
                 { BuilderStrings::cspLabelNComponents(), juce::String (clampedCspNComponents (node)) },
                 { BuilderStrings::cspLabelCovariance(), cspCovarianceDisplayName (node) },
                 { BuilderStrings::cspLabelShrinkage(),
                   juce::String (clampedCspShrinkage (node), 2) },
                 { BuilderStrings::cspLabelCovEst(), cspCovEstDisplayName (node) },
                 { BuilderStrings::cspLabelLog(),
                   cspLogTransform (node) ? BuilderStrings::cspOn() : BuilderStrings::cspOff() },
                 { BuilderStrings::cspLabelNormTrace(),
                   cspNormTrace (node) ? BuilderStrings::cspOn() : BuilderStrings::cspOff() },
                 { BuilderStrings::cspLabelEpochLen(),
                   juce::String (clampedCspEpochLenSec (node), 2) + " s" },
                 { BuilderStrings::cspLabelOverlap(),
                   juce::String ((int) std::lround (clampedCspOverlapPercent (node))) + " %" },
                 { BuilderStrings::cspLabelLabels(), cspLabelModeDisplayName (node) },
                 { BuilderStrings::cspLabelClassTags(), cspClassTagsDisplay (node) },
                 { BuilderStrings::cspLabelCompOrder(), cspCompOrderDisplayName (node) } };
    }
    if (isCarToolNode (node))
    {
        return { { BuilderStrings::carLabelActive(), carIsActive (node) ? BuilderStrings::carOn() : BuilderStrings::carOff() },
                 { BuilderStrings::carLabelMinChannels(), juce::String (clampedCarMinChannels (node)) },
                 { BuilderStrings::carLabelIncludeExcluded(),
                   carIncludesExcludedInMean (node) ? BuilderStrings::carOn() : BuilderStrings::carOff() } };
    }
    if (isEventsReadToolNode (node))
        return BuilderGraphEvents::paramsRows (node, nullptr);
    if (isEventMapperToolNode (node))
        return BuilderGraphEventMapper::paramsRows (node);
    if (isLatencyShifterToolNode (node))
        return BuilderGraphLatencyShifter::paramsRows (node, nullptr);
    if (isBehavioralLinkerToolNode (node))
        return BuilderGraphBehavioralLinker::paramsRows (node, nullptr);
    if (BuilderGraphGnn::isGraphAdjacencyBuilderToolNode (node))
        return BuilderGraphGnn::graphAdjacencyParamsRows (node);
    if (BuilderGraphGnn::isGnnArchitectureToolNode (node))
        return BuilderGraphGnn::gnnArchitectureParamsRows (node);
    if (BuilderGraphGnn::isGnnBrainMonitorToolNode (node))
        return BuilderGraphGnn::gnnBrainMonitorParamsRows (node);
    if (BuilderGraphLeakageAuditor::isLeakageAuditorToolNode (node))
        return BuilderGraphLeakageAuditor::paramsRows (node);
    if (BuilderGraphMl::isMlPipelineNode (node))
        return BuilderGraphMl::paramsRows (node);
    if (BuilderGraphSvm::isSvmToolNode (node) || BuilderGraphSvm::isSvmTrainToolNode (node))
        return BuilderGraphSvm::paramsRows (node);
    if (BuilderGraphRiemann::isRiemannClassifierToolNode (node))
        return BuilderGraphRiemann::paramsRows (node);
    if (BuilderGraphRiemannManifold::isRiemannManifoldMonitorToolNode (node))
        return BuilderGraphRiemannManifold::paramsRows (node);
    if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (node))
        return BuilderGraphMlModelInspector::paramsRows (node);
    if (BuilderGraphGraphStructureViewer::isGraphStructureViewerToolNode (node))
        return BuilderGraphGraphStructureViewer::paramsRows (node);
    if (BuilderGraphXdawnSpatialFilter::isXdawnSpatialFilterToolNode (node))
        return BuilderGraphXdawnSpatialFilter::paramsRows (node);
    if (BuilderGraphXdawnClassifier::isXdawnClassifierToolNode (node))
        return BuilderGraphXdawnClassifier::paramsRows (node);
    if (BuilderGraphXdawnErpViewer::isXdawnErpViewerToolNode (node))
        return BuilderGraphXdawnErpViewer::paramsRows (node);
    if (BuilderGraphFilterBankExtractor::isFilterBankExtractorToolNode (node))
        return BuilderGraphFilterBankExtractor::paramsRows (node);
    if (BuilderGraphFbcspClassifier::isFbcspClassifierToolNode (node))
        return BuilderGraphFbcspClassifier::paramsRows (node);
    if (BuilderGraphFbcspSelectionViewer::isFbcspSelectionViewerToolNode (node))
        return BuilderGraphFbcspSelectionViewer::paramsRows (node);
    if (BuilderGraphEegNet::isEegNetToolNode (node))
        return BuilderGraphEegNet::paramsRows (node);
    if (BuilderGraphDeepConvNet::isDeepConvNetToolNode (node))
        return BuilderGraphDeepConvNet::paramsRows (node);
    if (BuilderGraphShallowConvNet::isShallowConvNetToolNode (node))
        return BuilderGraphShallowConvNet::paramsRows (node);
    if (BuilderGraphEegTcNet::isEegTcNetToolNode (node))
        return BuilderGraphEegTcNet::paramsRows (node);
    if (BuilderGraphEegConformer::isEegConformerToolNode (node))
        return BuilderGraphEegConformer::paramsRows (node);
    if (BuilderGraphTSCeption::isTSCeptionToolNode (node))
        return BuilderGraphTSCeption::paramsRows (node);
    if (BuilderGraphEegTransformer::isEegTransformerToolNode (node))
        return BuilderGraphEegTransformer::paramsRows (node);
    if (BuilderGraphDl::isDlPipelineNode (node) || BuilderGraphDl::isDlHistoryMonitorToolNode (node)
        || BuilderGraphDl::isDlEvalMonitorToolNode (node))
        return BuilderGraphDl::paramsRows (nullptr, node);
    if (BuilderGraphReject::isRejectPipelineToolNode (node))
        return BuilderGraphReject::paramsRows (node);
    if (isCsdToolNode (node))
    {
        return { { BuilderStrings::csdLabelActive(), csdIsActive (node) ? BuilderStrings::csdOn() : BuilderStrings::csdOff() },
                 { BuilderStrings::csdLabelLambda(), csdLambdaDisplayValue (node) },
                 { BuilderStrings::csdLabelSplineOrder(), juce::String (clampedCsdSplineOrder (node)) },
                 { BuilderStrings::csdLabelHeadRadius(),
                   juce::String (clampedCsdHeadRadiusCm (node), 1) + " cm" } };
    }
    if (isPolyBandPassToolNode (node))
    {
        std::vector<std::pair<juce::String, juce::String>> rows;
        rows.reserve ((size_t) (polyBandPassPhaseParamIndex + 1));
        for (int b = 0; b < polyBandPassEegBandCount; ++b)
        {
            const float fLow = clampedPolyBandPassLowHz (node, b);
            const float fHigh = clampedPolyBandPassHighHz (node, b);
            const int dec = (fLow < 10.0f || fHigh < 10.0f) ? 1 : 0;
            rows.push_back ({ polyBandPassBandRowLabel (b),
                              (polyBandPassIsBandEnabled (node, b) ? "on " : "off ")
                                  + juce::String (fLow, dec) + "-"
                                  + juce::String (fHigh, dec) + " Hz" });
        }
        rows.push_back ({ BuilderStrings::polyBandPassLabelCombine(), polyBandPassCombineDisplayName (node) });
        rows.push_back ({ BuilderStrings::polyBandPassLabelOrder(), juce::String (clampedPolyBandPassFilterOrder (node)) });
        rows.push_back ({ BuilderStrings::polyBandPassLabelArchitecture(), polyBandPassArchitectureDisplayName (node) });
        rows.push_back ({ BuilderStrings::polyBandPassLabelPhase(), polyBandPassPhaseDisplayName (node) });
        return rows;
    }
    if (name.contains ("FILTER"))
        return { { "Type", tool.filterType.isNotEmpty() ? tool.filterType : tool.name },
                 { "Cutoff", juce::String ((int) std::lround (tool.value)) + " Hz" } };
    if (name == "RE-REF")
        return { { "Ref", (tool.value >= 0.0) ? ("CH " + juce::String ((int) std::llround (tool.value)))
                                                : juce::String ("AVG") } };
    return { { "Value", juce::String (tool.value, 2) } };
}

BuilderGraph::Snapshot BuilderGraph::capture() const
{
    Snapshot s;
    s.nodes = nodes_;
    s.nextNodeId = nextNodeId_;
    return s;
}

void BuilderGraph::restore (const Snapshot& snapshot)
{
    nodes_ = snapshot.nodes;
    nextNodeId_ = snapshot.nextNodeId;
    syncAllHighPassNodes (nodes_);
    syncAllLowPassNodes (nodes_);
    syncAllBandPassNodes (nodes_);
    syncAllPolyBandPassNodes (nodes_);
    syncAllCarNodes (nodes_);
    syncAllCsdNodes (nodes_);
    syncAllCspNodes (nodes_);
    BuilderGraphIca::syncAllIcaNodes (nodes_);
    syncAllViewerNodes (nodes_);
    for (auto& n : nodes_)
    {
        syncTopoMonitorNodeState (n);
        syncSpectrogramMonitorNodeState (n);
        syncPsdMonitorNodeState (n);
        syncErpMonitorNodeState (n);
        syncTrialMapMonitorNodeState (n);
        syncEpochingMonitorNodeState (n);
        syncAutoRejectLogMonitorNodeState (n);
        syncMneThresholdMonitorNodeState (n);
        syncAveragingJointMonitorNodeState (n);
        syncChannelMathJointMonitorNodeState (n);
        BuilderGraphAveraging::syncAveragingNodeState (n);
        BuilderGraphChannelMath::syncChannelMathNodeState (n);
        syncPsdWelchPlotMonitorNodeState (n);
        BuilderGraphPsdWelch::syncPsdWelchNodeState (n);
        syncMorletTfrHeatmapMonitorNodeState (n);
        BuilderGraphMorletTfr::syncMorletTfrNodeState (n);
        syncResampleSummaryMonitorNodeState (n);
        BuilderGraphResample::syncResampleNodeState (n);
        syncDropChannelsSummaryMonitorNodeState (n);
        BuilderGraphDropChannels::syncDropChannelsNodeState (n);
        syncExportSummaryMonitorNodeState (n);
        BuilderGraphExportData::syncExportDataNodeState (n);
        syncManualInterpolationTopoMonitorNodeState (n);
        BuilderGraphManualInterpolation::syncManualInterpolationNodeState (n);
        syncBasicStatsReportMonitorNodeState (n);
        BuilderGraphBasicStats::syncBasicStatsTtestNodeState (n);
        syncFunctionalConnectivityMatrixMonitorNodeState (n);
        BuilderGraphFunctionalConnectivity::syncFunctionalConnectivityNodeState (n);
        syncConfusionMatrixMonitorNodeState (n);
        syncClassificationReportMonitorNodeState (n);
        syncRocAucMonitorNodeState (n);
        syncBaselineCorrectionSummaryMonitorNodeState (n);
        BuilderGraphBaseline::syncBaselineCorrectionNodeState (n);
        syncForwardModelSummaryMonitorNodeState (n);
        BuilderGraphForwardModel::syncForwardModelNodeState (n);
        syncConcatenateSummaryMonitorNodeState (n);
        BuilderGraphConcatenate::syncConcatenateNodeState (n);
        syncSourceEstimateBrainMonitorNodeState (n);
        BuilderGraphSourceEstimate::syncSourceEstimateNodeState (n);
        BuilderGraphClusterPermutation::syncClusterPermutationNodeState (n);
        syncEventsStemMonitorNodeState (n);
        syncEventsReadNodeState (n);
        syncEventMapperNodeState (n);
        syncLatencyShifterNodeState (n);
        syncBehavioralLinkerNodeState (n);
        BuilderGraphSvm::syncSvmNodeState (n);
        BuilderGraphSvm::syncSvmTrainNodeState (n);
        BuilderGraphRiemann::syncRiemannNodeState (n);
        BuilderGraphRiemannManifold::syncRiemannManifoldNodeState (n);
        BuilderGraphMlModelInspector::syncMlModelInspectorNodeState (n);
        BuilderGraphGraphStructureViewer::syncNodeState (n);
        BuilderGraphAutoencoder::syncAutoencoderNodeState (n);
        BuilderGraphSpikeEncoder::syncSpikeEncoderNodeState (n);
        BuilderGraphSnn::syncSnnNodeState (n);
        BuilderGraphSnnRasterMonitor::syncNodeState (n);
        BuilderGraphReconMonitor::syncNodeState (n);
        BuilderGraphLatentExplorer::syncNodeState (n);
        BuilderGraphDomainSplitter::syncDomainSplitterNodeState (n);
        BuilderGraphTransferLearning::syncTransferLearningNodeState (n);
        BuilderGraphDomainAlignmentMonitor::syncNodeState (n);
        BuilderGraphGenerativeArchitecture::syncGenerativeArchitectureNodeState (n);
        BuilderGraphAdversarialFit::syncAdversarialFitNodeState (n);
        BuilderGraphSyntheticInjector::syncSyntheticInjectorNodeState (n);
        BuilderGraphSyntheticInspector::syncNodeState (n);
        BuilderGraphFilterBankExtractor::syncNodeState (n);
        BuilderGraphFbcspClassifier::syncNodeState (n);
        BuilderGraphFbcspSelectionViewer::syncNodeState (n);
        BuilderGraphXdawnSpatialFilter::syncNodeState (n);
        BuilderGraphXdawnClassifier::syncNodeState (n);
        BuilderGraphXdawnErpViewer::syncNodeState (n);
        BuilderGraphMl::syncNodeState (n);
        BuilderGraphGnn::syncGraphAdjacencyBuilderNodeState (n);
        BuilderGraphGnn::syncGnnArchitectureNodeState (n);
        BuilderGraphGnn::syncGnnBrainMonitorNodeState (n);
        BuilderGraphEegNet::syncEegNetNodeState (n);
        BuilderGraphDeepConvNet::syncNodeState (n);
        BuilderGraphShallowConvNet::syncNodeState (n);
        BuilderGraphEegTcNet::syncNodeState (n);
        BuilderGraphEegConformer::syncNodeState (n);
        BuilderGraphTSCeption::syncNodeState (n);
        BuilderGraphEegTransformer::syncEegTransformerNodeState (n);
        BuilderGraphDl::syncNodeState (n);
        BuilderGraphDl::syncDlHistoryMonitorNodeState (n);
        BuilderGraphDl::syncDlEvalMonitorNodeState (n);
    }
    BuilderGraphMl::syncScalerSplitUpstreamFromConnections (*this);
}

bool BuilderGraph::canEmitModelOut (const Node& node)
{
    if (BuilderGraphMl::canEmitModelOut (node))
        return true;
    if (BuilderGraphDl::canEmitModelOut (node))
        return true;
    return BuilderGraphSvm::emitsUntrainedModel (node)
           || BuilderGraphRiemann::emitsUntrainedModel (node)
           || BuilderGraphEegNet::emitsUntrainedModel (node)
           || BuilderGraphDeepConvNet::emitsUntrainedModel (node)
           || BuilderGraphShallowConvNet::emitsUntrainedModel (node)
           || BuilderGraphEegTcNet::emitsUntrainedModel (node)
           || BuilderGraphEegConformer::emitsUntrainedModel (node)
           || BuilderGraphTSCeption::emitsUntrainedModel (node)
           || BuilderGraphEegTransformer::emitsUntrainedModel (node)
           || BuilderGraphGnn::emitsUntrainedGnnModel (node)
           || (BuilderGraphGnn::isGnnArchitectureToolNode (node) && node.gnnModelTrained)
           || (BuilderGraphSvm::isSvmToolNode (node) && node.svmModelTrained)
           || (BuilderGraphEegNet::isEegNetToolNode (node) && node.eegNetModelTrained)
           || (BuilderGraphDeepConvNet::isDeepConvNetToolNode (node) && node.deepConvNetModelTrained)
           || (BuilderGraphShallowConvNet::isShallowConvNetToolNode (node) && node.shallowConvNetModelTrained)
           || (BuilderGraphEegTcNet::isEegTcNetToolNode (node) && node.eegTcNetModelTrained)
           || (BuilderGraphEegConformer::isEegConformerToolNode (node) && node.eegConformerModelTrained)
           || (BuilderGraphTSCeption::isTSCeptionToolNode (node) && node.tscModelTrained)
           || (BuilderGraphEegTransformer::isEegTransformerToolNode (node) && node.eegTransformerModelTrained)
           || BuilderGraphSnn::emitsUntrainedModel (node)
           || BuilderGraphTransferLearning::emitsUntrainedModel (node)
           || (BuilderGraphTransferLearning::isTransferLearningArchitectureToolNode (node) && node.daModelTrained)
           || (BuilderGraphAutoencoder::isAutoencoderArchitectureToolNode (node) && node.aeModelTrained)
           || (BuilderGraphSnn::isSnnArchitectureToolNode (node) && node.snnModelTrained)
           || BuilderGraphGenerativeArchitecture::emitsUntrainedGenerator (node)
           || BuilderGraphAdversarialFit::canEmitGeneratorModelOut (node)
           || BuilderGraphFbcspClassifier::emitsUntrainedModel (node)
           || BuilderGraphXdawnClassifier::emitsUntrainedModel (node)
           || BuilderGraphXdawnSpatialFilter::canEmitModelOut (node);
}

bool BuilderGraph::acceptsModelInput (const Node& node)
{
    return BuilderGraphViewerInspect::acceptsModelInput (node)
           || BuilderGraphFcInspect::acceptsModelInput (node)
           || BuilderGraphGnn::acceptsGnnBrainModelInput (node)
           || BuilderGraphMlModelInspector::acceptsModelInput (node)
           || BuilderGraphMl::acceptsModelInput (node) || BuilderGraphSvm::acceptsModelInput (node)
           || BuilderGraphDl::acceptsModelInput (node)
           || BuilderGraphRiemannManifold::acceptsModelInput (node)
           || BuilderGraphLatentExplorer::acceptsModelInput (node)
           || BuilderGraphDomainAlignmentMonitor::acceptsModelInput (node)
           || BuilderGraphAdversarialFit::acceptsGeneratorModelInput (node)
           || BuilderGraphSyntheticInjector::acceptsGeneratorModelInput (node)
           || BuilderGraphFbcspSelectionViewer::acceptsModelInput (node)
           || BuilderGraphXdawnErpViewer::acceptsModelInput (node);
}

bool BuilderGraph::canEmitMlDataOut (const Node& node)
{
    return BuilderGraphDomainSplitter::canEmitMlDataOut (node)
           || BuilderGraphSyntheticInjector::canEmitMlDataOut (node)
           || BuilderGraphFilterBankExtractor::canEmitMlDataOut (node)
           || BuilderGraphXdawnSpatialFilter::canEmitMlDataOut (node)
           || BuilderGraphLeakageAuditor::canEmitMlDataOut (node)
           || BuilderGraphMl::canEmitMlDataOut (node) || BuilderGraphDl::canEmitMlDataOut (node);
}

bool BuilderGraph::canEmitMlTargetOut (const Node& node)
{
    return BuilderGraphLeakageAuditor::canEmitMlTargetOut (node)
           || BuilderGraphMl::canEmitMlTargetOut (node) || BuilderGraphDl::canEmitMlTargetOut (node);
}

bool BuilderGraph::acceptsMlDataInput (const Node& node)
{
    return BuilderGraphViewerInspect::acceptsMlDataInput (node)
           || BuilderGraphFcInspect::acceptsMlDataInput (node)
           || BuilderGraphRiemannManifold::acceptsMlDataInput (node)
           || BuilderGraphLatentExplorer::acceptsMlDataInput (node)
           || BuilderGraphSpikeEncoder::acceptsMlDataInput (node)
           || BuilderGraphMlModelInspector::acceptsMlDataInput (node)
           || BuilderGraphDomainSplitter::acceptsMlDataInput (node)
           || BuilderGraphDomainAlignmentMonitor::acceptsMlDataInput (node)
           || BuilderGraphAdversarialFit::acceptsMlDataInput (node)
           || BuilderGraphSyntheticInjector::acceptsMlDataInput (node)
           || BuilderGraphSyntheticInspector::acceptsMlDataInput (node)
           || BuilderGraphFilterBankExtractor::acceptsMlDataInput (node)
           || BuilderGraphXdawnSpatialFilter::acceptsMlDataInput (node)
           || BuilderGraphXdawnErpViewer::acceptsMlDataInput (node)
           || BuilderGraphLeakageAuditor::acceptsMlDataInput (node)
           || BuilderGraphMl::acceptsMlDataInput (node) || BuilderGraphDl::acceptsMlDataInput (node);
}

bool BuilderGraph::acceptsMlTestDataInput (const Node& node)
{
    return BuilderGraphLeakageAuditor::acceptsMlTestDataInput (node);
}

bool BuilderGraph::acceptsMlSyntheticDataInput (const Node& node)
{
    return BuilderGraphSyntheticInspector::acceptsMlSyntheticDataInput (node);
}

bool BuilderGraph::acceptsMlDomainTargetDataInput (const Node& node)
{
    return BuilderGraphDl::acceptsMlDomainTargetDataInput (node)
           || BuilderGraphDomainAlignmentMonitor::acceptsMlDomainTargetDataInput (node);
}

bool BuilderGraph::acceptsMlTargetInput (const Node& node)
{
    if (isMlPredTruthMonitorToolNode (node) || isDlEvalMonitorToolNode (node))
        return true;
    return BuilderGraphReconMonitor::acceptsMlTargetInput (node)
           || BuilderGraphLatentExplorer::acceptsMlTargetInput (node)
           || BuilderGraphDomainSplitter::isDomainSplitterToolNode (node)
           || BuilderGraphXdawnSpatialFilter::acceptsMlTargetInput (node)
           || BuilderGraphLeakageAuditor::acceptsMlTargetInput (node)
           || BuilderGraphMl::acceptsMlTargetInput (node) || BuilderGraphDl::acceptsMlTargetInput (node);
}

bool BuilderGraph::acceptsMlPredInput (const Node& node)
{
    return isMlPredTruthMonitorToolNode (node) || isDlEvalMonitorToolNode (node)
           || BuilderGraphReconMonitor::acceptsMlPredInput (node);
}

bool BuilderGraph::canEmitMlHistoryOut (const Node& node)
{
    return BuilderGraphDl::canEmitMlHistoryOut (node);
}

bool BuilderGraph::acceptsMlHistoryInput (const Node& node)
{
    return BuilderGraphDl::acceptsMlHistoryInput (node);
}

int BuilderGraph::mlDataOutPortCount (const Node& node)
{
    if (BuilderGraphDomainSplitter::canEmitMlDataOut (node))
        return BuilderGraphDomainSplitter::mlDataOutPortCount (node);
    if (BuilderGraphSyntheticInjector::canEmitMlDataOut (node))
        return BuilderGraphSyntheticInjector::mlDataOutPortCount (node);
    if (BuilderGraphFilterBankExtractor::canEmitMlDataOut (node))
        return 1;
    if (BuilderGraphDl::canEmitMlDataOut (node))
        return BuilderGraphDl::mlDataOutPortCount (node);
    if (BuilderGraphLeakageAuditor::canEmitMlDataOut (node))
        return BuilderGraphLeakageAuditor::mlDataOutPortCount (node);
    return BuilderGraphMl::mlDataOutPortCount (node);
}

int BuilderGraph::mlTargetOutPortCount (const Node& node)
{
    if (BuilderGraphLeakageAuditor::canEmitMlTargetOut (node))
        return BuilderGraphLeakageAuditor::mlTargetOutPortCount (node);
    return BuilderGraphMl::mlTargetOutPortCount (node);
}

juce::String BuilderGraph::mlDataOutPortLabel (const Node& node, const int portIndex)
{
    if (BuilderGraphDomainSplitter::isDomainSplitterToolNode (node))
        return BuilderGraphDomainSplitter::mlDataOutPortLabel (portIndex);
    if (BuilderGraphSyntheticInjector::isSyntheticInjectorToolNode (node))
        return BuilderGraphSyntheticInjector::mlDataOutPortLabel (portIndex);
    if (BuilderGraphLeakageAuditor::isLeakageAuditorToolNode (node))
        return BuilderGraphLeakageAuditor::mlDataOutPortLabel (portIndex);
    return BuilderGraphMl::mlDataOutPortLabel (node, portIndex);
}

juce::String BuilderGraph::mlTargetOutPortLabel (const Node& node, const int portIndex)
{
    if (BuilderGraphLeakageAuditor::isLeakageAuditorToolNode (node))
        return BuilderGraphLeakageAuditor::mlTargetOutPortLabel (portIndex);
    return BuilderGraphMl::mlTargetOutPortLabel (node, portIndex);
}

juce::Point<int> BuilderGraph::modelOutPortPosition (const Node& node, const Recording* recording)
{
    if (BuilderGraphGnn::isGnnArchitectureToolNode (node))
        return BuilderGraphGnn::gnnModelOutPortPosition (node, recording);
    if (BuilderGraphAutoencoder::isAutoencoderArchitectureToolNode (node))
        return BuilderGraphAutoencoder::modelOutPortPosition (node, recording);
    if (BuilderGraphSnn::isSnnArchitectureToolNode (node))
        return BuilderGraphSnn::modelOutPortPosition (node, recording);
    if (BuilderGraphTransferLearning::isTransferLearningArchitectureToolNode (node))
        return BuilderGraphTransferLearning::modelOutPortPosition (node, recording);
    if (BuilderGraphGenerativeArchitecture::isGenerativeArchitectureToolNode (node))
        return BuilderGraphGenerativeArchitecture::generatorOutPortPosition (node, recording);
    if (BuilderGraphFbcspClassifier::isFbcspClassifierToolNode (node))
        return BuilderGraphFbcspClassifier::modelOutPortPosition (node, recording);
    if (BuilderGraphXdawnSpatialFilter::isXdawnSpatialFilterToolNode (node))
        return BuilderGraphXdawnSpatialFilter::modelOutPortPosition (node, recording);
    if (BuilderGraphXdawnClassifier::isXdawnClassifierToolNode (node))
        return BuilderGraphXdawnClassifier::modelOutPortPosition (node, recording);
    if (BuilderGraphAdversarialFit::isAdversarialFitToolNode (node))
        return BuilderGraphAdversarialFit::generatorModelOutPortPosition (node, recording);
    if (BuilderGraphEegNet::isEegNetToolNode (node))
        return BuilderGraphEegNet::modelOutPortPosition (node, recording);
    if (BuilderGraphDeepConvNet::isDeepConvNetToolNode (node))
        return BuilderGraphDeepConvNet::modelOutPortPosition (node, recording);
    if (BuilderGraphShallowConvNet::isShallowConvNetToolNode (node))
        return BuilderGraphShallowConvNet::modelOutPortPosition (node, recording);
    if (BuilderGraphEegTcNet::isEegTcNetToolNode (node))
        return BuilderGraphEegTcNet::modelOutPortPosition (node, recording);
    if (BuilderGraphEegConformer::isEegConformerToolNode (node))
        return BuilderGraphEegConformer::modelOutPortPosition (node, recording);
    if (BuilderGraphTSCeption::isTSCeptionToolNode (node))
        return BuilderGraphTSCeption::modelOutPortPosition (node, recording);
    if (BuilderGraphEegTransformer::isEegTransformerToolNode (node))
        return BuilderGraphEegTransformer::modelOutPortPosition (node, recording);
    if (BuilderGraphDl::isDlPipelineNode (node))
        return BuilderGraphDl::modelOutPortPosition (node, recording);
    if (BuilderGraphRiemann::isRiemannClassifierToolNode (node))
        return BuilderGraphRiemann::modelOutPortPosition (node, recording);
    if (BuilderGraphMl::usesMlStylePortLayout (node) || BuilderGraphSvm::isSvmToolNode (node))
        return BuilderGraphMl::modelOutPortPosition (node, recording);
    return BuilderGraphSvm::modelOutPortPosition (node, recording);
}

juce::Point<int> BuilderGraph::modelInPortPosition (const Node& node, const Recording* recording)
{
    if (BuilderGraphViewerInspect::isDualPortInspectMonitor (node))
        return BuilderGraphViewerInspect::modelInPortPosition (node, recording);
    if (BuilderGraphFcInspect::isDualPortFcMatrixMonitor (node))
        return BuilderGraphFcInspect::modelInPortPosition (node, recording);
    if (BuilderGraphRiemannManifold::isRiemannManifoldMonitorToolNode (node))
        return BuilderGraphRiemannManifold::modelInPortPosition (node, recording);
    if (BuilderGraphLatentExplorer::isLatentSpaceExplorerToolNode (node))
        return BuilderGraphLatentExplorer::modelInPortPosition (node, recording);
    if (BuilderGraphDomainAlignmentMonitor::isDomainAlignmentMonitorToolNode (node))
        return BuilderGraphDomainAlignmentMonitor::modelInPortPosition (node, recording);
    if (BuilderGraphAdversarialFit::isAdversarialFitToolNode (node))
        return BuilderGraphAdversarialFit::generatorModelInPortPosition (node, recording);
    if (BuilderGraphSyntheticInjector::isSyntheticInjectorToolNode (node))
        return BuilderGraphSyntheticInjector::generatorModelInPortPosition (node, recording);
    if (BuilderGraphFbcspSelectionViewer::isFbcspSelectionViewerToolNode (node))
        return BuilderGraphMl::modelInPortPosition (node, recording);
    if (BuilderGraphXdawnErpViewer::isXdawnErpViewerToolNode (node))
        return BuilderGraphXdawnErpViewer::modelInPortPosition (node, recording);
    if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (node))
        return BuilderGraphMlModelInspector::modelInPortPosition (node, recording);
    if (BuilderGraphGnn::isGnnBrainMonitorToolNode (node))
        return BuilderGraphGnn::gnnBrainModelInPortPosition (node, recording);
    if (BuilderGraphDl::isDlPipelineNode (node))
        return BuilderGraphDl::modelInPortPosition (node, recording);
    if (BuilderGraphMl::isMlPipelineNode (node))
        return BuilderGraphMl::modelInPortPosition (node, recording);
    return BuilderGraphSvm::modelInPortPosition (node, recording);
}

juce::Point<int> BuilderGraph::mlDataOutPortPosition (const Node& node, const int portIndex, const Recording* recording)
{
    if (BuilderGraphDomainSplitter::isDomainSplitterToolNode (node))
        return BuilderGraphDomainSplitter::dataOutPortPosition (node, portIndex, recording);
    if (BuilderGraphSyntheticInjector::isSyntheticInjectorToolNode (node))
        return BuilderGraphSyntheticInjector::dataOutPortPosition (node, portIndex, recording);
    if (BuilderGraphFilterBankExtractor::isFilterBankExtractorToolNode (node))
        return BuilderGraphFilterBankExtractor::dataOutPortPosition (node, recording);
    if (BuilderGraphXdawnSpatialFilter::isXdawnSpatialFilterToolNode (node))
        return BuilderGraphXdawnSpatialFilter::dataOutPortPosition (node, recording);
    if (BuilderGraphDl::canEmitMlDataOut (node))
        return BuilderGraphDl::mlDataOutPortPosition (node, portIndex, recording);
    if (BuilderGraphLeakageAuditor::isLeakageAuditorToolNode (node))
        return BuilderGraphLeakageAuditor::dataOutPortPosition (node, portIndex, recording);
    return BuilderGraphMl::mlDataOutPortPosition (node, portIndex, recording);
}

juce::Point<int> BuilderGraph::mlDataInPortPosition (const Node& node, const Recording* recording)
{
    if (BuilderGraphLeakageAuditor::isLeakageAuditorToolNode (node))
        return BuilderGraphLeakageAuditor::trainDataInPortPosition (node, recording);
    if (BuilderGraphViewerInspect::isDualPortInspectMonitor (node))
        return BuilderGraphViewerInspect::dataInPortPosition (node, recording);
    if (BuilderGraphFcInspect::isDualPortFcMatrixMonitor (node))
        return BuilderGraphFcInspect::dataInPortPosition (node, recording);
    if (BuilderGraphRiemannManifold::isRiemannManifoldMonitorToolNode (node))
        return BuilderGraphRiemannManifold::dataInPortPosition (node, recording);
    if (BuilderGraphLatentExplorer::isLatentSpaceExplorerToolNode (node))
        return BuilderGraphLatentExplorer::dataInPortPosition (node, recording);
    if (BuilderGraphDomainSplitter::isDomainSplitterToolNode (node))
        return BuilderGraphDomainSplitter::dataInPortPosition (node, recording);
    if (BuilderGraphDomainAlignmentMonitor::isDomainAlignmentMonitorToolNode (node))
        return BuilderGraphDomainAlignmentMonitor::sourceDataInPortPosition (node, recording);
    if (BuilderGraphAdversarialFit::isAdversarialFitToolNode (node))
        return BuilderGraphAdversarialFit::dataInPortPosition (node, recording);
    if (BuilderGraphSyntheticInjector::isSyntheticInjectorToolNode (node))
        return BuilderGraphSyntheticInjector::realDataInPortPosition (node, recording);
    if (BuilderGraphSyntheticInspector::isSyntheticInspectorToolNode (node))
        return BuilderGraphSyntheticInspector::realDataInPortPosition (node, recording);
    if (BuilderGraphFilterBankExtractor::isFilterBankExtractorToolNode (node))
        return BuilderGraphFilterBankExtractor::dataInPortPosition (node, recording);
    if (BuilderGraphXdawnSpatialFilter::isXdawnSpatialFilterToolNode (node))
        return BuilderGraphXdawnSpatialFilter::dataInPortPosition (node, recording);
    if (BuilderGraphXdawnErpViewer::isXdawnErpViewerToolNode (node))
        return BuilderGraphXdawnErpViewer::dataInPortPosition (node, recording);
    if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (node))
        return BuilderGraphMlModelInspector::dataInPortPosition (node, recording);
    if (BuilderGraphDl::acceptsMlDataInput (node))
        return BuilderGraphDl::mlDataInPortPosition (node, recording);
    return BuilderGraphMl::mlDataInPortPosition (node, recording);
}

juce::Point<int> BuilderGraph::mlTestDataInPortPosition (const Node& node, const Recording* recording)
{
    if (BuilderGraphLeakageAuditor::isLeakageAuditorToolNode (node))
        return BuilderGraphLeakageAuditor::testDataInPortPosition (node, recording);
    return {};
}

juce::Point<int> BuilderGraph::mlTargetOutPortPosition (const Node& node, const int portIndex, const Recording* recording)
{
    if (BuilderGraphDl::canEmitMlTargetOut (node))
        return BuilderGraphDl::mlTargetOutPortPosition (node, portIndex, recording);
    if (BuilderGraphLeakageAuditor::isLeakageAuditorToolNode (node))
        return BuilderGraphLeakageAuditor::targetOutPortPosition (node, portIndex, recording);
    return BuilderGraphMl::mlTargetOutPortPosition (node, portIndex, recording);
}

juce::Point<int> BuilderGraph::mlTargetInPortPosition (const Node& node, const Recording* recording)
{
    if (BuilderGraphLeakageAuditor::isLeakageAuditorToolNode (node))
        return BuilderGraphLeakageAuditor::targetInPortPosition (node, recording);
    if (BuilderGraphReconMonitor::isSignalReconstructionMonitorToolNode (node))
        return BuilderGraphReconMonitor::targetInPortPosition (node, recording);
    if (BuilderGraphLatentExplorer::isLatentSpaceExplorerToolNode (node))
        return BuilderGraphLatentExplorer::labelsInPortPosition (node, recording);
    if (isDlEvalMonitorToolNode (node))
        return BuilderGraphDl::truthInPortPosition (node, recording);
    if (isMlPredTruthMonitorToolNode (node))
        return BuilderGraphMlPredTruthMonitor::truthInPortPosition (node, recording);
    if (BuilderGraphXdawnSpatialFilter::isXdawnSpatialFilterToolNode (node))
        return BuilderGraphXdawnSpatialFilter::targetInPortPosition (node, recording);
    return BuilderGraphMl::mlTargetInPortPosition (node, recording);
}

juce::Point<int> BuilderGraph::mlPredInPortPosition (const Node& node, const Recording* recording)
{
    if (BuilderGraphReconMonitor::isSignalReconstructionMonitorToolNode (node))
        return BuilderGraphReconMonitor::predInPortPosition (node, recording);
    if (isDlEvalMonitorToolNode (node))
        return BuilderGraphDl::predInPortPosition (node, recording);
    if (isMlPredTruthMonitorToolNode (node))
        return BuilderGraphMlPredTruthMonitor::predInPortPosition (node, recording);
    return {};
}

juce::Point<int> BuilderGraph::historyOutPortPosition (const Node& node, const Recording* recording)
{
    return BuilderGraphDl::historyOutPortPosition (node, recording);
}

juce::Point<int> BuilderGraph::historyInPortPosition (const Node& node, const Recording* recording)
{
    return BuilderGraphDl::historyInPortPosition (node, recording);
}

bool BuilderGraph::canEmitMlGraphOut (const Node& node)
{
    return BuilderGraphGnn::canEmitMlGraphOut (node);
}

bool BuilderGraph::acceptsMlGraphInput (const Node& node)
{
    return BuilderGraphDl::acceptsMlGraphInput (node)
           || BuilderGraphGnn::acceptsGnnBrainGraphInput (node)
           || BuilderGraphGraphStructureViewer::acceptsMlGraphInput (node)
           || BuilderGraphMlModelInspector::acceptsMlGraphInput (node);
}

juce::Point<int> BuilderGraph::mlGraphOutPortPosition (const Node& node, const Recording* recording)
{
    return BuilderGraphGnnPorts::graphOutPortPosition (node, recording);
}

juce::Point<int> BuilderGraph::mlGraphInPortPosition (const Node& node, const Recording* recording)
{
    if (BuilderGraphGraphStructureViewer::isGraphStructureViewerToolNode (node))
        return BuilderGraphGraphStructureViewer::graphInPortPosition (node, recording);
    if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (node))
        return BuilderGraphMlModelInspector::graphInPortPosition (node, recording);
    if (BuilderGraphDl::acceptsMlGraphInput (node))
        return BuilderGraphDl::mlGraphInPortPosition (node, recording);
    if (BuilderGraphGnn::acceptsGnnBrainGraphInput (node))
        return BuilderGraphGnnPorts::graphInPortPosition (node, recording);
    return {};
}

bool BuilderGraph::canEmitMlSpikesOut (const Node& node)
{
    return BuilderGraphSpikeEncoder::canEmitMlSpikesOut (node);
}

bool BuilderGraph::acceptsMlSpikesInput (const Node& node)
{
    return BuilderGraphDl::acceptsMlSpikesInput (node)
           || BuilderGraphSnnRasterMonitor::acceptsMlSpikesInput (node);
}

juce::Point<int> BuilderGraph::mlSpikesOutPortPosition (const Node& node, const Recording* recording)
{
    if (BuilderGraphSpikeEncoder::isSpikeEncoderToolNode (node))
        return BuilderGraphSpikeEncoder::spikesOutPortPosition (node, recording);
    return {};
}

juce::Point<int> BuilderGraph::mlSpikesInPortPosition (const Node& node, const Recording* recording)
{
    if (BuilderGraphSnnRasterMonitor::isSnnRasterMonitorToolNode (node))
        return BuilderGraphSnnRasterMonitor::spikesInPortPosition (node, recording);
    if (BuilderGraphDl::acceptsMlSpikesInput (node))
        return BuilderGraphDl::mlSpikesInPortPosition (node, recording);
    return {};
}

juce::String BuilderGraph::toolMlSpikesLinkBlockedReason (const int targetNodeId, const int sourceNodeId,
                                                          const int sourceOutPort) const
{
    if (const auto* target = findNode (targetNodeId))
    {
        if (BuilderGraphDl::acceptsMlSpikesInput (*target))
            return BuilderGraphDl::linkBlockedReasonSpikes (*this, targetNodeId, sourceNodeId, sourceOutPort);
        if (BuilderGraphSnnRasterMonitor::isSnnRasterMonitorToolNode (*target))
        {
            const auto* src = findNode (sourceNodeId);
            if (target == nullptr || src == nullptr)
                return "Invalid nodes.";
            if (! BuilderGraphSpikeEncoder::canEmitMlSpikesOut (*src)
                && src->mlArtifactPath.isEmpty())
                return "SPIKES IN expects Spike Encoder or Predict (snn_trace).";
            return {};
        }
    }
    return "Target has no SPIKES IN.";
}

bool BuilderGraph::isGnnBrainMonitorToolNode (const Node& node)
{
    return BuilderGraphGnn::isGnnBrainMonitorToolNode (node);
}

juce::String BuilderGraph::toolModelLinkBlockedReason (const int targetNodeId, const int sourceNodeId) const
{
    if (const auto* target = findNode (targetNodeId))
    {
        if (BuilderGraphViewerInspect::acceptsModelInput (*target))
            return BuilderGraphViewerInspect::linkBlockedReasonModel (*this, targetNodeId, sourceNodeId);
        if (BuilderGraphFcInspect::acceptsModelInput (*target))
            return BuilderGraphFcInspect::linkBlockedReasonModel (*this, targetNodeId, sourceNodeId);
        if (BuilderGraphRiemannManifold::acceptsModelInput (*target))
            return BuilderGraphRiemannManifold::linkBlockedReasonModel (*this, targetNodeId, sourceNodeId);
        if (BuilderGraphLatentExplorer::acceptsModelInput (*target))
            return {};
        if (BuilderGraphDomainAlignmentMonitor::acceptsModelInput (*target))
            return {};
        if (BuilderGraphFbcspSelectionViewer::acceptsModelInput (*target))
            return {};
        if (BuilderGraphXdawnErpViewer::acceptsModelInput (*target))
            return {};
        if (BuilderGraphAdversarialFit::acceptsGeneratorModelInput (*target)
            || BuilderGraphSyntheticInjector::acceptsGeneratorModelInput (*target))
            return {};
        if (BuilderGraphMlModelInspector::acceptsModelInput (*target))
            return BuilderGraphMlModelInspector::linkBlockedReasonModel (*this, targetNodeId, sourceNodeId);
        if (BuilderGraphDl::acceptsModelInput (*target))
            return BuilderGraphDl::linkBlockedReasonModel (*this, targetNodeId, sourceNodeId);
        if (BuilderGraphMl::isMlPipelineNode (*target))
            return BuilderGraphMl::linkBlockedReasonModel (*this, targetNodeId, sourceNodeId);
    }
    const auto* target = findNode (targetNodeId);
    const auto* src = findNode (sourceNodeId);
    if (target == nullptr || src == nullptr)
        return "Invalid nodes.";
    if (! acceptsModelInput (*target))
        return "Target has no MODEL IN port.";
    if (! canEmitModelOut (*src))
        return "Source does not provide a model output.";
    if (sourceNodeId == targetNodeId)
        return "Cannot link a node to itself.";
    return {};
}

juce::String BuilderGraph::toolMlDataLinkBlockedReason (const int targetNodeId, const int sourceNodeId, const int sourceOutPort) const
{
    if (const auto* target = findNode (targetNodeId))
    {
        if (BuilderGraphViewerInspect::acceptsMlDataInput (*target))
            return BuilderGraphViewerInspect::linkBlockedReasonData (*this, targetNodeId, sourceNodeId, sourceOutPort);
        if (BuilderGraphFcInspect::acceptsMlDataInput (*target))
            return BuilderGraphFcInspect::linkBlockedReasonData (*this, targetNodeId, sourceNodeId, sourceOutPort);
        if (BuilderGraphRiemannManifold::acceptsMlDataInput (*target))
            return BuilderGraphRiemannManifold::linkBlockedReasonData (*this, targetNodeId, sourceNodeId, sourceOutPort);
        if (BuilderGraphMlModelInspector::acceptsMlDataInput (*target))
            return BuilderGraphMlModelInspector::linkBlockedReasonData (*this, targetNodeId, sourceNodeId, sourceOutPort);
        if (BuilderGraphSpikeEncoder::acceptsMlDataInput (*target))
            return BuilderGraphSpikeEncoder::linkBlockedReasonData (*this, targetNodeId, sourceNodeId, sourceOutPort);
        if (BuilderGraphDomainSplitter::acceptsMlDataInput (*target))
            return BuilderGraphDomainSplitter::linkBlockedReasonData (*this, targetNodeId, sourceNodeId, sourceOutPort);
        if (BuilderGraphDomainAlignmentMonitor::acceptsMlDataInput (*target))
        {
            const auto* src = findNode (sourceNodeId);
            if (src == nullptr)
                return "Invalid source.";
            if (BuilderGraphDomainSplitter::isDomainSplitterToolNode (*src) && sourceOutPort != 0)
                return "SOURCE DATA must be Domain Splitter port 0.";
            return {};
        }
        if (BuilderGraphSyntheticInjector::acceptsMlDataInput (*target))
        {
            const auto* src = findNode (sourceNodeId);
            if (src == nullptr)
                return "Invalid source.";
            if (BuilderGraphSyntheticInjector::isSyntheticInjectorToolNode (*src))
                return "Cannot link injector to itself.";
            return {};
        }
        if (BuilderGraphSyntheticInspector::acceptsMlDataInput (*target))
        {
            const auto* src = findNode (sourceNodeId);
            if (src == nullptr)
                return "Invalid source.";
            if (BuilderGraphSyntheticInjector::isSyntheticInjectorToolNode (*src) && sourceOutPort != 0)
                return "REAL DATA should use tensorizer or augmented port 0.";
            return {};
        }
        if (BuilderGraphFilterBankExtractor::acceptsMlDataInput (*target))
        {
            const auto* src = findNode (sourceNodeId);
            if (src == nullptr)
                return "Invalid source.";
            if (! canEmitMlDataOut (*src))
                return "DATA IN expects Epochs Tensorizer, bandpower, or other DATA OUT upstream.";
            if (sourceOutPort != 0)
                return "Use DATA OUT port 0.";
            return {};
        }
        if (BuilderGraphXdawnSpatialFilter::acceptsMlDataInput (*target))
            return {};
        if (BuilderGraphXdawnErpViewer::acceptsMlDataInput (*target))
        {
            const auto* src = findNode (sourceNodeId);
            if (src == nullptr)
                return "Invalid source.";
            if (! canEmitMlDataOut (*src))
                return "DATA IN expects xDAWN Spatial Filter DATA OUT.";
            return {};
        }
        if (BuilderGraphAdversarialFit::acceptsMlDataInput (*target))
            return {};
        if (BuilderGraphLeakageAuditor::acceptsMlDataInput (*target))
            return BuilderGraphLeakageAuditor::linkBlockedReasonTrainData (*this, targetNodeId, sourceNodeId, sourceOutPort);
        if (BuilderGraphDl::acceptsMlDataInput (*target))
            return BuilderGraphDl::linkBlockedReasonData (*this, targetNodeId, sourceNodeId, sourceOutPort);
    }
    return BuilderGraphMl::linkBlockedReasonData (*this, targetNodeId, sourceNodeId, sourceOutPort);
}

juce::String BuilderGraph::toolMlTestDataLinkBlockedReason (const int targetNodeId, const int sourceNodeId, const int sourceOutPort) const
{
    if (const auto* target = findNode (targetNodeId))
    {
        if (BuilderGraphLeakageAuditor::acceptsMlTestDataInput (*target))
            return BuilderGraphLeakageAuditor::linkBlockedReasonTestData (*this, targetNodeId, sourceNodeId, sourceOutPort);
    }
    return "Target has no TEST DATA IN.";
}

juce::String BuilderGraph::toolMlTargetLinkBlockedReason (const int targetNodeId, const int sourceNodeId, const int sourceOutPort) const
{
    if (const auto* target = findNode (targetNodeId))
    {
        if (isDlEvalMonitorToolNode (*target))
            return BuilderGraphDl::linkBlockedReasonTruth (*this, targetNodeId, sourceNodeId, sourceOutPort);
        if (isMlPredTruthMonitorToolNode (*target))
            return BuilderGraphMlPredTruthMonitor::linkBlockedReasonTruth (*this, targetNodeId, sourceNodeId, sourceOutPort);
        if (BuilderGraphDl::acceptsMlTargetInput (*target))
            return BuilderGraphDl::linkBlockedReasonTarget (*this, targetNodeId, sourceNodeId, sourceOutPort);
        if (BuilderGraphXdawnSpatialFilter::acceptsMlTargetInput (*target))
        {
            const auto* src = findNode (sourceNodeId);
            if (src == nullptr)
                return "Invalid source.";
            if (! canEmitMlTargetOut (*src))
                return "TARGET IN expects Label Extractor.";
            return {};
        }
        if (BuilderGraphLeakageAuditor::acceptsMlTargetInput (*target))
            return BuilderGraphLeakageAuditor::linkBlockedReasonTarget (*this, targetNodeId, sourceNodeId, sourceOutPort);
    }
    return BuilderGraphMl::linkBlockedReasonTarget (*this, targetNodeId, sourceNodeId, sourceOutPort);
}

juce::String BuilderGraph::toolMlPredLinkBlockedReason (const int targetNodeId, const int sourceNodeId, const int sourceOutPort) const
{
    if (const auto* target = findNode (targetNodeId))
        if (isDlEvalMonitorToolNode (*target))
            return BuilderGraphDl::linkBlockedReasonPred (*this, targetNodeId, sourceNodeId, sourceOutPort);
    return BuilderGraphMlPredTruthMonitor::linkBlockedReasonPred (*this, targetNodeId, sourceNodeId, sourceOutPort);
}

juce::String BuilderGraph::toolMlGraphLinkBlockedReason (const int targetNodeId, const int sourceNodeId) const
{
    const auto* target = findNode (targetNodeId);
    if (target != nullptr)
    {
        if (BuilderGraphGraphStructureViewer::acceptsMlGraphInput (*target))
            return BuilderGraphGraphStructureViewer::linkBlockedReasonGraph (*this, targetNodeId, sourceNodeId);
        if (BuilderGraphMlModelInspector::acceptsMlGraphInput (*target))
            return BuilderGraphMlModelInspector::linkBlockedReasonGraph (*this, targetNodeId, sourceNodeId);
    }
    const auto* src = findNode (sourceNodeId);
    if (target == nullptr || src == nullptr)
        return "Invalid nodes.";
    if (! acceptsMlGraphInput (*target))
        return "Target has no GRAPH IN port.";
    if (! canEmitMlGraphOut (*src))
        return "Source does not provide a graph output.";
    if (sourceNodeId == targetNodeId)
        return "Cannot link a node to itself.";
    return {};
}

bool BuilderGraph::removeNode (int nodeId)
{
    for (auto it = nodes_.begin(); it != nodes_.end(); ++it)
    {
        if (it->id != nodeId)
            continue;
        for (auto& other : nodes_)
        {
            if (other.inputFromNodeId == nodeId)
            {
                other.inputFromNodeId = kDisconnected;
                other.inputConnectedAtSec = -1.0;
            }
            if (other.viewInputFromNodeId == nodeId)
                other.viewInputFromNodeId = kDisconnected;
            if (other.modelInputFromNodeId == nodeId)
            {
                other.modelInputFromNodeId = kDisconnected;
                other.modelInputSourceOutPort = 0;
                other.modelInputConnectedAtSec = -1.0;
            }
            if (other.mlDataInputFromNodeId == nodeId)
            {
                other.mlDataInputFromNodeId = kDisconnected;
                other.mlDataInputSourceOutPort = 0;
                other.mlDataInputConnectedAtSec = -1.0;
            }
            if (other.mlTargetInputFromNodeId == nodeId)
            {
                other.mlTargetInputFromNodeId = kDisconnected;
                other.mlTargetInputSourceOutPort = 0;
                other.mlTargetInputConnectedAtSec = -1.0;
            }
            if (other.mlPredInputFromNodeId == nodeId)
            {
                other.mlPredInputFromNodeId = kDisconnected;
                other.mlPredInputSourceOutPort = 0;
                other.mlPredInputConnectedAtSec = -1.0;
            }
            if (other.mlHistoryInputFromNodeId == nodeId)
            {
                other.mlHistoryInputFromNodeId = kDisconnected;
                other.mlHistoryInputSourceOutPort = 0;
                other.mlHistoryInputConnectedAtSec = -1.0;
            }
            if (other.mlGraphInputFromNodeId == nodeId)
            {
                other.mlGraphInputFromNodeId = kDisconnected;
                other.mlGraphInputSourceOutPort = 0;
                other.mlGraphInputConnectedAtSec = -1.0;
            }
            if (other.mlSpikesInputFromNodeId == nodeId)
            {
                other.mlSpikesInputFromNodeId = kDisconnected;
                other.mlSpikesInputSourceOutPort = 0;
                other.mlSpikesInputConnectedAtSec = -1.0;
            }
            if (other.mlTestDataInputFromNodeId == nodeId)
            {
                other.mlTestDataInputFromNodeId = kDisconnected;
                other.mlTestDataInputSourceOutPort = 0;
                other.mlTestDataInputConnectedAtSec = -1.0;
            }
            if (other.mlDomainTargetDataInputFromNodeId == nodeId)
            {
                other.mlDomainTargetDataInputFromNodeId = kDisconnected;
                other.mlDomainTargetDataInputSourceOutPort = 0;
                other.mlDomainTargetDataInputConnectedAtSec = -1.0;
            }
            if (other.mlSyntheticDataInputFromNodeId == nodeId)
            {
                other.mlSyntheticDataInputFromNodeId = kDisconnected;
                other.mlSyntheticDataInputSourceOutPort = 0;
                other.mlSyntheticDataInputConnectedAtSec = -1.0;
            }
            if (other.mlEpochingSourceNodeId == nodeId)
                clearMlEpochingSource (other.id);
            if (other.secondInputFromNodeId == nodeId)
            {
                other.secondInputFromNodeId = kDisconnected;
                other.secondInputConnectedAtSec = -1.0;
            }
        }
        nodes_.erase (it);
        return true;
    }
    return false;
}

void BuilderGraph::clearAllNodes()
{
    nodes_.clear();
    nextNodeId_ = 1;
}

void BuilderGraph::setNodePosition (int nodeId, juce::Point<int> position)
{
    if (auto* n = findNode (nodeId))
        n->position = position;
}

void BuilderGraph::setNodeInput (int nodeId, int sourceNodeId)
{
    auto* target = findNode (nodeId);
    if (target == nullptr || target->kind != NodeKind::tool)
        return;
    auto* src = findNode (sourceNodeId);
    if (src == nullptr || sourceNodeId == nodeId)
        return;

    if (! canConnectToolInput (nodeId, sourceNodeId))
        return;

    if (! outputAllowsMultipleInLinks (*src))
    {
        for (auto& other : nodes_)
        {
            if (other.id != nodeId && other.inputFromNodeId == sourceNodeId)
            {
                other.inputFromNodeId = kDisconnected;
                other.inputConnectedAtSec = -1.0;
            }
        }
    }

    if (src->kind == NodeKind::eeg || src->kind == NodeKind::dataset)
    {
        for (auto& other : nodes_)
        {
            if (other.id == nodeId || other.kind != NodeKind::tool)
                continue;
            if (auto* osrc = findNode (other.inputFromNodeId))
                if (isPipelineSourceNode (*osrc) && osrc->id == sourceNodeId)
                {
                    other.inputFromNodeId = kDisconnected;
                    other.inputConnectedAtSec = -1.0;
                }
        }
    }

    if (BuilderGraphSourceEstimate::isSourceEstimateToolNode (*target)
        && ! BuilderGraphSourceEstimate::acceptsEvokedInput (*src))
        return;
    if (BuilderGraphClusterPermutation::isClusterPermutationToolNode (*target)
        && ! BuilderGraphClusterPermutation::acceptsEpochsInput (*src))
        return;
    if (BuilderGraphBasicStats::isBasicStatsTtestToolNode (*target)
        && ! BuilderGraphBasicStats::acceptsEpochsInput (*src))
        return;

    target->inputFromNodeId = sourceNodeId;
    target->inputConnectedAtSec = juce::Time::getMillisecondCounterHiRes() * 0.001;

    if (BuilderGraphReject::isEpochingToolNode (*src)
        && (BuilderGraphMl::acceptsEpochsInput (*target)
            || BuilderGraphFilterBankExtractor::acceptsEpochsInput (*target)
            || BuilderGraphXdawnSpatialFilter::acceptsEpochsInput (*target)))
        setMlEpochingSource (nodeId, sourceNodeId);

    if (acceptsViewInput (*target) && viewSourceNodeIdForMonitor (*target) == sourceNodeId)
        target->viewInputFromNodeId = sourceNodeId;
}

void BuilderGraph::clearInput (int nodeId)
{
    if (auto* n = findNode (nodeId))
    {
        if (n->viewInputFromNodeId == n->inputFromNodeId)
            n->viewInputFromNodeId = kDisconnected;
        n->inputFromNodeId = kDisconnected;
        n->inputConnectedAtSec = -1.0;
    }
}

void BuilderGraph::setNodeSecondInput (const int nodeId, const int sourceNodeId)
{
    auto* target = findNode (nodeId);
    if (target == nullptr || ! hasDualEpochInputs (*target))
        return;
    auto* src = findNode (sourceNodeId);
    if (src == nullptr || sourceNodeId == nodeId)
        return;

    if (BuilderGraphSourceEstimate::isSourceEstimateToolNode (*target)
        && ! BuilderGraphSourceEstimate::acceptsForwardInput (*src))
        return;
    if (BuilderGraphClusterPermutation::isClusterPermutationToolNode (*target)
        && ! BuilderGraphClusterPermutation::acceptsEpochsInput (*src))
        return;
    if (BuilderGraphBasicStats::isBasicStatsTtestToolNode (*target)
        && ! BuilderGraphBasicStats::acceptsEpochsInput (*src))
        return;

    for (auto& other : nodes_)
    {
        if (other.id != nodeId && other.secondInputFromNodeId == sourceNodeId)
        {
            other.secondInputFromNodeId = kDisconnected;
            other.secondInputConnectedAtSec = -1.0;
        }
    }

    target->secondInputFromNodeId = sourceNodeId;
    target->secondInputConnectedAtSec = juce::Time::getMillisecondCounterHiRes() * 0.001;
}

void BuilderGraph::clearSecondInput (const int nodeId)
{
    if (auto* n = findNode (nodeId))
    {
        n->secondInputFromNodeId = kDisconnected;
        n->secondInputConnectedAtSec = -1.0;
    }
}

void BuilderGraph::setNodeViewInput (int nodeId, int sourceNodeId)
{
    auto* target = findNode (nodeId);
    if (target == nullptr || ! acceptsViewInput (*target))
        return;
    auto* src = findNode (sourceNodeId);
    if (src == nullptr || sourceNodeId == nodeId)
        return;

    if (isTopoMonitorToolNode (*target))
    {
        if (! canProvideTopoView (*src))
            return;
    }
    else if (isSpectrogramMonitorToolNode (*target))
    {
        if (! canProvideSpectrogramView (*src))
            return;
    }
    else if (isScatterMonitorToolNode (*target))
    {
        if (! canProvideScatterView (*src))
            return;
    }
    else if (isPsdMonitorToolNode (*target) || isTrialMapMonitorToolNode (*target)
             || isEpochingMonitorToolNode (*target))
    {
        if (! canProvideSpectrogramView (*src))
            return;
    }
    else if (isErpMonitorToolNode (*target))
    {
        if (! BuilderGraphClusterPermutation::isClusterPermutationToolNode (*src)
            && ! canProvideSpectrogramView (*src))
            return;
    }
    else if (isAutoRejectLogMonitorToolNode (*target))
    {
        if (! BuilderGraphReject::isAutoRejectToolNode (*src))
            return;
    }
    else if (isMneThresholdMonitorToolNode (*target))
    {
        if (! BuilderGraphReject::isMneThresholdRejectToolNode (*src))
            return;
    }
    else if (isAveragingJointMonitorToolNode (*target))
    {
        if (! BuilderGraphAveraging::isAveragingToolNode (*src))
            return;
    }
    else if (isChannelMathJointMonitorToolNode (*target))
    {
        if (! BuilderGraphChannelMath::isChannelMathToolNode (*src))
            return;
    }
    else if (isPsdWelchPlotMonitorToolNode (*target))
    {
        if (! BuilderGraphPsdWelch::isPsdWelchToolNode (*src))
            return;
    }
    else if (isMorletTfrHeatmapMonitorToolNode (*target))
    {
        if (! BuilderGraphMorletTfr::isMorletTfrToolNode (*src))
            return;
    }
    else if (isResampleSummaryMonitorToolNode (*target))
    {
        if (! BuilderGraphResample::isResampleToolNode (*src))
            return;
    }
    else if (isDropChannelsSummaryMonitorToolNode (*target))
    {
        if (! BuilderGraphDropChannels::isDropChannelsToolNode (*src))
            return;
    }
    else if (isExportSummaryMonitorToolNode (*target))
    {
        if (! BuilderGraphExportData::isExportDataToolNode (*src))
            return;
    }
    else if (isManualInterpolationTopoMonitorToolNode (*target))
    {
        if (! BuilderGraphManualInterpolation::isManualInterpolationToolNode (*src))
            return;
    }
    else if (isBasicStatsReportMonitorToolNode (*target))
    {
        if (! BuilderGraphBasicStats::isBasicStatsTtestToolNode (*src))
            return;
    }
    else if (isFunctionalConnectivityMatrixMonitorToolNode (*target))
    {
        if (! BuilderGraphFunctionalConnectivity::isFunctionalConnectivityToolNode (*src))
            return;
    }
    else if (isBaselineCorrectionSummaryMonitorToolNode (*target))
    {
        if (! BuilderGraphBaseline::isBaselineCorrectionToolNode (*src))
            return;
    }
    else if (isForwardModelSummaryMonitorToolNode (*target))
    {
        if (! BuilderGraphForwardModel::isForwardModelToolNode (*src))
            return;
    }
    else if (isConcatenateSummaryMonitorToolNode (*target))
    {
        if (! BuilderGraphConcatenate::isConcatenateEpochsToolNode (*src))
            return;
    }
    else if (isSourceEstimateBrainMonitorToolNode (*target))
    {
        if (! BuilderGraphSourceEstimate::isSourceEstimateToolNode (*src))
            return;
    }
    else if (isEventsStemMonitorToolNode (*target))
    {
        if (! isEventsMarkerProviderNode (*src))
            return;
    }
    else
        return;

    for (auto& other : nodes_)
        if (other.id != nodeId && other.viewInputFromNodeId == sourceNodeId)
            other.viewInputFromNodeId = kDisconnected;

    target->viewInputFromNodeId = sourceNodeId;
}

void BuilderGraph::clearViewInput (int nodeId)
{
    if (auto* n = findNode (nodeId))
        n->viewInputFromNodeId = kDisconnected;
}

void BuilderGraph::setNodeModelInput (const int nodeId, const int sourceNodeId, const int sourceOutPort)
{
    auto* target = findNode (nodeId);
    if (target == nullptr || ! acceptsModelInput (*target))
        return;
    if (findNode (sourceNodeId) == nullptr || sourceNodeId == nodeId)
        return;
    if (toolModelLinkBlockedReason (nodeId, sourceNodeId).isNotEmpty())
        return;

    target->modelInputFromNodeId = sourceNodeId;
    target->modelInputSourceOutPort = sourceOutPort;
    target->modelInputConnectedAtSec = juce::Time::getMillisecondCounterHiRes() * 0.001;
    if (BuilderGraphViewerInspect::isDualPortInspectMonitor (*target))
        BuilderGraphViewerInspect::onModelInputConnected (*target);
    if (BuilderGraphFcInspect::isDualPortFcMatrixMonitor (*target))
        BuilderGraphFcInspect::onModelInputConnected (*target);
    if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (*target))
        BuilderGraphMlModelInspector::onModelInputConnected (*target);
}

void BuilderGraph::clearModelInput (const int nodeId)
{
    if (auto* n = findNode (nodeId))
    {
        n->modelInputFromNodeId = kDisconnected;
        n->modelInputSourceOutPort = 0;
        n->modelInputConnectedAtSec = -1.0;
        if (BuilderGraphViewerInspect::isDualPortInspectMonitor (*n)
            || BuilderGraphFcInspect::isDualPortFcMatrixMonitor (*n)
            || BuilderGraphMlModelInspector::isMlModelInspectorToolNode (*n))
        {
            n->viewerInspectJsonPath.clear();
            n->viewerInspectPlotPath.clear();
            n->viewerInspectLastError.clear();
        }
    }
}

void BuilderGraph::setNodeMlDataInput (const int nodeId, const int sourceNodeId, const int sourceOutPort)
{
    auto* target = findNode (nodeId);
    if (target == nullptr || ! acceptsMlDataInput (*target))
        return;
    if (toolMlDataLinkBlockedReason (nodeId, sourceNodeId, sourceOutPort).isNotEmpty())
        return;
    target->mlDataInputFromNodeId = sourceNodeId;
    target->mlDataInputSourceOutPort = sourceOutPort;
    target->mlDataInputConnectedAtSec = juce::Time::getMillisecondCounterHiRes() * 0.001;
    if (BuilderGraphViewerInspect::isDualPortInspectMonitor (*target))
        BuilderGraphViewerInspect::onDataInputConnected (*target);
    if (BuilderGraphFcInspect::isDualPortFcMatrixMonitor (*target))
        BuilderGraphFcInspect::onDataInputConnected (*target);
    if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (*target))
        BuilderGraphMlModelInspector::onMlDataInputConnected (*target);
    if (BuilderGraphMl::cardKind (*target) == BuilderGraphMl::CardKind::standardScaler)
    {
        const auto* src = findNode (sourceNodeId);
        target->mlScalerSplitUpstream = src != nullptr
                                        && BuilderGraphMl::cardKind (*src) == BuilderGraphMl::CardKind::trainTestSplit;
    }
}

void BuilderGraph::setNodeMlTestDataInput (const int nodeId, const int sourceNodeId, const int sourceOutPort)
{
    auto* target = findNode (nodeId);
    if (target == nullptr || ! acceptsMlTestDataInput (*target))
        return;
    if (toolMlTestDataLinkBlockedReason (nodeId, sourceNodeId, sourceOutPort).isNotEmpty())
        return;
    target->mlTestDataInputFromNodeId = sourceNodeId;
    target->mlTestDataInputSourceOutPort = sourceOutPort;
    target->mlTestDataInputConnectedAtSec = juce::Time::getMillisecondCounterHiRes() * 0.001;
    target->mlArtifactPath.clear();
    target->leakageReportJsonPath.clear();
}

void BuilderGraph::clearMlTestDataInput (const int nodeId)
{
    if (auto* n = findNode (nodeId))
    {
        n->mlTestDataInputFromNodeId = kDisconnected;
        n->mlTestDataInputSourceOutPort = 0;
        n->mlTestDataInputConnectedAtSec = -1.0;
        n->mlArtifactPath.clear();
        n->leakageReportJsonPath.clear();
    }
}

void BuilderGraph::clearMlDataInput (const int nodeId)
{
    if (auto* n = findNode (nodeId))
    {
        n->mlDataInputFromNodeId = kDisconnected;
        n->mlDataInputSourceOutPort = 0;
        n->mlDataInputConnectedAtSec = -1.0;
        n->mlScalerSplitUpstream = false;
        if (BuilderGraphViewerInspect::isDualPortInspectMonitor (*n)
            || BuilderGraphFcInspect::isDualPortFcMatrixMonitor (*n)
            || BuilderGraphMlModelInspector::isMlModelInspectorToolNode (*n))
        {
            n->viewerInspectJsonPath.clear();
            n->viewerInspectPlotPath.clear();
            n->viewerInspectLastError.clear();
        }
    }
}

void BuilderGraph::setNodeMlTargetInput (const int nodeId, const int sourceNodeId, const int sourceOutPort)
{
    auto* target = findNode (nodeId);
    if (target == nullptr || ! acceptsMlTargetInput (*target))
        return;
    if (toolMlTargetLinkBlockedReason (nodeId, sourceNodeId, sourceOutPort).isNotEmpty())
        return;
    target->mlTargetInputFromNodeId = sourceNodeId;
    target->mlTargetInputSourceOutPort = sourceOutPort;
    target->mlTargetInputConnectedAtSec = juce::Time::getMillisecondCounterHiRes() * 0.001;
    target->confusionMatrixMonitorJsonPath.clear();
    target->classificationReportMonitorJsonPath.clear();
    target->rocAucMonitorJsonPath.clear();
}

void BuilderGraph::clearMlTargetInput (const int nodeId)
{
    if (auto* n = findNode (nodeId))
    {
        n->mlTargetInputFromNodeId = kDisconnected;
        n->mlTargetInputSourceOutPort = 0;
        n->mlTargetInputConnectedAtSec = -1.0;
        n->confusionMatrixMonitorJsonPath.clear();
        n->classificationReportMonitorJsonPath.clear();
        n->rocAucMonitorJsonPath.clear();
    }
}

void BuilderGraph::setNodeMlPredInput (const int nodeId, const int sourceNodeId, const int sourceOutPort)
{
    auto* target = findNode (nodeId);
    if (target == nullptr || ! acceptsMlPredInput (*target))
        return;
    if (toolMlPredLinkBlockedReason (nodeId, sourceNodeId, sourceOutPort).isNotEmpty())
        return;
    target->mlPredInputFromNodeId = sourceNodeId;
    target->mlPredInputSourceOutPort = sourceOutPort;
    target->mlPredInputConnectedAtSec = juce::Time::getMillisecondCounterHiRes() * 0.001;
    target->confusionMatrixMonitorJsonPath.clear();
    target->classificationReportMonitorJsonPath.clear();
}

void BuilderGraph::clearMlPredInput (const int nodeId)
{
    if (auto* n = findNode (nodeId))
    {
        n->mlPredInputFromNodeId = kDisconnected;
        n->mlPredInputSourceOutPort = 0;
        n->mlPredInputConnectedAtSec = -1.0;
        n->confusionMatrixMonitorJsonPath.clear();
        n->classificationReportMonitorJsonPath.clear();
        n->dlEvalMonitorJsonPath.clear();
    }
}

void BuilderGraph::setNodeMlHistoryInput (const int nodeId, const int sourceNodeId, const int sourceOutPort)
{
    auto* target = findNode (nodeId);
    if (target == nullptr || ! acceptsMlHistoryInput (*target))
        return;
    const auto reason = BuilderGraphDl::linkBlockedReasonHistory (*this, nodeId, sourceNodeId, sourceOutPort);
    if (reason.isNotEmpty())
        return;
    target->mlHistoryInputFromNodeId = sourceNodeId;
    target->mlHistoryInputSourceOutPort = sourceOutPort;
    target->mlHistoryInputConnectedAtSec = juce::Time::getMillisecondCounterHiRes() * 0.001;
}

void BuilderGraph::clearMlHistoryInput (const int nodeId)
{
    if (auto* n = findNode (nodeId))
    {
        n->mlHistoryInputFromNodeId = kDisconnected;
        n->mlHistoryInputSourceOutPort = 0;
        n->mlHistoryInputConnectedAtSec = -1.0;
        n->dlHistoryJsonPath.clear();
    }
}

void BuilderGraph::setNodeMlGraphInput (const int nodeId, const int sourceNodeId, const int sourceOutPort)
{
    auto* target = findNode (nodeId);
    if (target == nullptr || ! acceptsMlGraphInput (*target))
        return;
    if (toolMlGraphLinkBlockedReason (nodeId, sourceNodeId).isNotEmpty())
        return;
    target->mlGraphInputFromNodeId = sourceNodeId;
    target->mlGraphInputSourceOutPort = sourceOutPort;
    target->mlGraphInputConnectedAtSec = juce::Time::getMillisecondCounterHiRes() * 0.001;
    target->gnnBrainMonitorJsonPath.clear();
    target->gnnBrainMonitorPngPath.clear();
    if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (*target))
        BuilderGraphMlModelInspector::onMlGraphInputConnected (*target);
}

void BuilderGraph::clearMlGraphInput (const int nodeId)
{
    if (auto* n = findNode (nodeId))
    {
        n->mlGraphInputFromNodeId = kDisconnected;
        n->mlGraphInputSourceOutPort = 0;
        n->mlGraphInputConnectedAtSec = -1.0;
        n->gnnBrainMonitorJsonPath.clear();
        n->gnnBrainMonitorPngPath.clear();
        if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (*n))
            BuilderGraphMlModelInspector::invalidateInspectArtifacts (*n);
    }
}

void BuilderGraph::setNodeMlSpikesInput (const int nodeId, const int sourceNodeId, const int sourceOutPort)
{
    auto* target = findNode (nodeId);
    if (target == nullptr || ! acceptsMlSpikesInput (*target))
        return;
    if (toolMlSpikesLinkBlockedReason (nodeId, sourceNodeId, sourceOutPort).isNotEmpty())
        return;
    target->mlSpikesInputFromNodeId = sourceNodeId;
    target->mlSpikesInputSourceOutPort = sourceOutPort;
    target->mlSpikesInputConnectedAtSec = juce::Time::getMillisecondCounterHiRes() * 0.001;
    target->snnRasterMonitorJsonPath.clear();
}

void BuilderGraph::clearMlSpikesInput (const int nodeId)
{
    if (auto* n = findNode (nodeId))
    {
        n->mlSpikesInputFromNodeId = kDisconnected;
        n->mlSpikesInputSourceOutPort = 0;
        n->mlSpikesInputConnectedAtSec = -1.0;
        n->snnRasterMonitorJsonPath.clear();
    }
}

void BuilderGraph::setNodeMlDomainTargetDataInput (const int nodeId, const int sourceNodeId, const int sourceOutPort)
{
    auto* target = findNode (nodeId);
    if (target == nullptr || ! acceptsMlDomainTargetDataInput (*target))
        return;
    if (toolMlDomainTargetDataLinkBlockedReason (nodeId, sourceNodeId, sourceOutPort).isNotEmpty())
        return;
    target->mlDomainTargetDataInputFromNodeId = sourceNodeId;
    target->mlDomainTargetDataInputSourceOutPort = sourceOutPort;
    target->mlDomainTargetDataInputConnectedAtSec = juce::Time::getMillisecondCounterHiRes() * 0.001;
    target->daAlignmentMonitorJsonPath.clear();
}

void BuilderGraph::clearMlDomainTargetDataInput (const int nodeId)
{
    if (auto* n = findNode (nodeId))
    {
        n->mlDomainTargetDataInputFromNodeId = kDisconnected;
        n->mlDomainTargetDataInputSourceOutPort = 0;
        n->mlDomainTargetDataInputConnectedAtSec = -1.0;
        n->daAlignmentMonitorJsonPath.clear();
    }
}

juce::Point<int> BuilderGraph::mlDomainTargetDataInPortPosition (const Node& node, const Recording* recording)
{
    if (BuilderGraphDomainAlignmentMonitor::isDomainAlignmentMonitorToolNode (node))
        return BuilderGraphDomainAlignmentMonitor::targetDataInPortPosition (node, recording);
    return BuilderGraphDomainPorts::domainTargetDataInPortPosition (node, recording);
}

juce::String BuilderGraph::toolMlDomainTargetDataLinkBlockedReason (const int targetNodeId, const int sourceNodeId,
                                                                    const int sourceOutPort) const
{
    const auto* target = findNode (targetNodeId);
    const auto* src = findNode (sourceNodeId);
    if (target == nullptr || src == nullptr)
        return "Invalid nodes.";
    if (! acceptsMlDomainTargetDataInput (*target))
        return "Target has no TARGET DATA IN.";
    if (! BuilderGraphDomainSplitter::canEmitMlDataOut (*src))
        return "Source has no TARGET DATA OUT (port 1).";
    if (sourceOutPort != 1)
        return "Domain Splitter TARGET DATA is port 1.";
    return {};
}

void BuilderGraph::setNodeMlSyntheticDataInput (const int nodeId, const int sourceNodeId, const int sourceOutPort)
{
    auto* target = findNode (nodeId);
    if (target == nullptr || ! acceptsMlSyntheticDataInput (*target))
        return;
    if (toolMlSyntheticDataLinkBlockedReason (nodeId, sourceNodeId, sourceOutPort).isNotEmpty())
        return;
    target->mlSyntheticDataInputFromNodeId = sourceNodeId;
    target->mlSyntheticDataInputSourceOutPort = sourceOutPort;
    target->mlSyntheticDataInputConnectedAtSec = juce::Time::getMillisecondCounterHiRes() * 0.001;
    target->genInspectorJsonPath.clear();
    target->genInspectorFidScore = -1.0f;
}

void BuilderGraph::clearMlSyntheticDataInput (const int nodeId)
{
    if (auto* n = findNode (nodeId))
    {
        n->mlSyntheticDataInputFromNodeId = kDisconnected;
        n->mlSyntheticDataInputSourceOutPort = 0;
        n->mlSyntheticDataInputConnectedAtSec = -1.0;
        n->genInspectorJsonPath.clear();
        n->genInspectorFidScore = -1.0f;
    }
}

juce::Point<int> BuilderGraph::mlSyntheticDataInPortPosition (const Node& node, const Recording* recording)
{
    return BuilderGraphSyntheticPorts::syntheticDataInPortPosition (node, recording);
}

juce::String BuilderGraph::toolMlSyntheticDataLinkBlockedReason (const int targetNodeId, const int sourceNodeId,
                                                                 const int sourceOutPort) const
{
    const auto* target = findNode (targetNodeId);
    const auto* src = findNode (sourceNodeId);
    if (target == nullptr || src == nullptr)
        return "Invalid nodes.";
    if (! acceptsMlSyntheticDataInput (*target))
        return "Target has no SYNTHETIC DATA IN.";
    if (! BuilderGraphSyntheticInjector::canEmitMlDataOut (*src)
        && ! BuilderGraphMl::canEmitMlDataOut (*src) && ! BuilderGraphDl::canEmitMlDataOut (*src))
        return "Source has no SYNTHETIC DATA OUT (injector port 1).";
    if (BuilderGraphSyntheticInjector::isSyntheticInjectorToolNode (*src) && sourceOutPort != 1)
        return "Synthetic Injector SYNTHETIC DATA is port 1.";
    return {};
}

bool BuilderGraph::canProvideTopoView (const Node& node)
{
    if (node.kind == NodeKind::eeg)
        return true;
    if (isCsdToolNode (node))
        return true;
    return false;
}

bool BuilderGraph::canProvideSpectrogramView (const Node& node)
{
    if (node.kind == NodeKind::eeg)
        return true;
    if (node.kind != NodeKind::tool)
        return false;
    if (isViewerToolNode (node))
        return false;
    return true;
}

bool BuilderGraph::canProvideScatterView (const Node& node)
{
    return canProvideSpectrogramView (node);
}

bool BuilderGraph::canProvideViewOut (const Node& node)
{
    return canProvideTopoView (node) || canProvideSpectrogramView (node)
           || canProvideScatterView (node) || isEventsMarkerProviderNode (node)
           || BuilderGraphAveraging::isAveragingToolNode (node)
           || BuilderGraphChannelMath::isChannelMathToolNode (node)
           || BuilderGraphForwardModel::isForwardModelToolNode (node)
           || BuilderGraphSourceEstimate::isSourceEstimateToolNode (node)
           || BuilderGraphClusterPermutation::isClusterPermutationToolNode (node)
           || BuilderGraphBasicStats::isBasicStatsTtestToolNode (node)
           || BuilderGraphConcatenate::isConcatenateEpochsToolNode (node)
           || BuilderGraphPsdWelch::isPsdWelchToolNode (node)
           || BuilderGraphMorletTfr::isMorletTfrToolNode (node)
           || BuilderGraphFunctionalConnectivity::isFunctionalConnectivityToolNode (node)
           || BuilderGraphResample::isResampleToolNode (node)
           || BuilderGraphDropChannels::isDropChannelsToolNode (node)
           || BuilderGraphBaseline::isBaselineCorrectionToolNode (node)
           || BuilderGraphReject::isAutoRejectToolNode (node)
           || BuilderGraphReject::isMneThresholdRejectToolNode (node);
}

int BuilderGraph::findSourceNodeIdUpstream (const int nodeId) const
{
    const Node* cur = findNode (nodeId);
    while (cur != nullptr)
    {
        if (isPipelineSourceNode (*cur))
            return cur->id;
        if (cur->inputFromNodeId < 0)
            break;
        cur = findNode (cur->inputFromNodeId);
    }
    return -1;
}

int BuilderGraph::findEegNodeIdUpstream (const int nodeId) const
{
    return findSourceNodeIdUpstream (nodeId);
}

const std::vector<Recording::Channel>* BuilderGraph::channelsAtNodeForViewSource (
    int sourceNodeId,
    const std::vector<int>& toolChainFromEeg,
    const std::vector<std::vector<Recording::Channel>>* pipelineStages,
    const std::vector<Recording::Channel>* originalChannels) const
{
    const Node* src = findNode (sourceNodeId);
    if (src == nullptr)
        return nullptr;

    if (src->kind == NodeKind::eeg || src->kind == NodeKind::dataset)
        return originalChannels;

    if (pipelineStages == nullptr)
        return nullptr;

    int stageIdx = 0;
    for (int toolId : toolChainFromEeg)
    {
        const Node* n = findNode (toolId);
        if (n != nullptr && n->bypassed)
            continue;

        if (toolId == sourceNodeId)
        {
            if (stageIdx >= 0 && (size_t) stageIdx < pipelineStages->size())
                return &(*pipelineStages)[(size_t) stageIdx];
            return nullptr;
        }
        ++stageIdx;
    }
    return nullptr;
}
