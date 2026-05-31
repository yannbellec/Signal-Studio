// BUILDER UI: English ASCII only - Source/Builder/BUILDER_UI_LOCALE.md
#include "BuilderPipelinePaint.h"
#include "CardRegistry.h"
#include "BuilderMonitorPlotRender.h"
#include "BuilderGraphIca.h"
#include "BuilderGraphPsd.h"
#include "BuilderGraphErp.h"
#include "BuilderGraphTrialMap.h"
#include "BuilderGraphEpochingMonitor.h"
#include "BuilderGraphAutoRejectMonitor.h"
#include "BuilderGraphMneThresholdMonitor.h"
#include "BuilderGraphAveragingMonitor.h"
#include "BuilderGraphAveraging.h"
#include "BuilderGraphChannelMathMonitor.h"
#include "BuilderGraphChannelMath.h"
#include "BuilderGraphPsdWelchMonitor.h"
#include "BuilderGraphPsdWelch.h"
#include "BuilderGraphMorletTfrMonitor.h"
#include "BuilderGraphMorletTfr.h"
#include "BuilderGraphResampleMonitor.h"
#include "BuilderGraphResample.h"
#include "BuilderGraphDropChannelsMonitor.h"
#include "BuilderGraphDropChannels.h"
#include "BuilderGraphExportMonitor.h"
#include "BuilderGraphExportData.h"
#include "BuilderGraphManualInterpolationMonitor.h"
#include "BuilderGraphManualInterpolation.h"
#include "BuilderGraphBasicStatsMonitor.h"
#include "BuilderGraphBasicStats.h"
#include "BuilderGraphFunctionalConnectivityMonitor.h"
#include "BuilderGraphFunctionalConnectivity.h"
#include "BuilderGraphConfusionMatrixMonitor.h"
#include "BuilderGraphMlModelInspector.h"
#include "BuilderGraphGraphStructureViewer.h"
#include "BuilderGraphAutoencoder.h"
#include "BuilderGraphReconMonitor.h"
#include "BuilderGraphLatentExplorer.h"
#include "BuilderGraphSpikeEncoder.h"
#include "BuilderGraphSnn.h"
#include "BuilderGraphSpikesPorts.h"
#include "BuilderGraphSnnRasterMonitor.h"
#include "BuilderGraphDomainSplitter.h"
#include "BuilderGraphTransferLearning.h"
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
#include "BuilderGraphDomainPorts.h"
#include "BuilderGraphClassificationReportMonitor.h"
#include "BuilderGraphDataset.h"
#include "BuilderGraphRocAucMonitor.h"
#include "BuilderGraphBaselineMonitor.h"
#include "BuilderGraphBaseline.h"
#include "BuilderGraphForwardModelMonitor.h"
#include "BuilderGraphForwardModel.h"
#include "BuilderGraphSourceEstimateMonitor.h"
#include "BuilderGraphSourceEstimate.h"
#include "BuilderGraphConcatenateMonitor.h"
#include "BuilderGraphConcatenate.h"
#include "BuilderGraphClusterPermutation.h"
#include "BuilderThresholdMonitorData.h"
#include "BuilderGraphScatter.h"
#include "BuilderGraphSvm.h"
#include "BuilderGraphRiemann.h"
#include "BuilderGraphRiemannManifold.h"
#include "BuilderGraphMl.h"
#include "BuilderCardRenderer.h"
#include "BuilderGraphViewerInspect.h"
#include "BuilderGraphFcInspect.h"
#include "BuilderGraphViewerInspectMonitor.h"
#include "BuilderGraphDl.h"
#include "BuilderGraphEegNet.h"
#include "BuilderGraphDeepConvNet.h"
#include "BuilderGraphShallowConvNet.h"
#include "BuilderGraphEegTcNet.h"
#include "BuilderGraphEegConformer.h"
#include "BuilderGraphTSCeption.h"
#include "BuilderGraphGnn.h"
#include "BuilderGraphGnnPorts.h"
#include "BuilderGraphEegTransformer.h"
#include "BuilderParamUi.h"
#include "BuilderGraphEvents.h"
#include "BuilderGraphEventMapper.h"
#include "BuilderGraphLatencyShifter.h"
#include "BuilderGraphBehavioralLinker.h"
#include "BuilderGraphReject.h"
#include "BuilderGraphEventsStem.h"
#include "BuilderStrings.h"
#include "Tools/Recording.h"

namespace
{
juce::Colour categoryAccent (const juce::String& cat)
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

const Recording* resolveRec (const BuilderPipelinePaint::Context& ctx, const BuilderGraph::Node& node)
{
    if (ctx.resolveRecording)
        return ctx.resolveRecording (node);
    return ctx.primaryRecording;
}

juce::String headerTitleForNode (const BuilderPipelinePaint::Context& ctx, const BuilderGraph::Node& node)
{
    if (node.kind == BuilderGraph::NodeKind::eeg)
    {
        if (const Recording* rec = resolveRec (ctx, node))
            if (rec->fileName.isNotEmpty())
                return rec->fileName;
    }
    if (node.kind == BuilderGraph::NodeKind::dataset)
    {
        if (node.title.isNotEmpty())
            return node.title;
        return "Dataset";
    }
    if (node.title.isNotEmpty())
        return node.title;
    if (node.cardId.isNotEmpty())
    {
        auto& reg = CardRegistry::instance();
        if (! reg.isLoaded())
            reg.reload();
        if (const auto* manifest = reg.findById (node.cardId))
            if (manifest->displayName.isNotEmpty())
                return manifest->displayName;
    }
    if (node.builtinId.isNotEmpty())
        return node.builtinId;
    if (node.toolInstance.name.isNotEmpty())
        return node.toolInstance.name;
    return node.kind == BuilderGraph::NodeKind::eeg ? "EEG"
         : node.kind == BuilderGraph::NodeKind::dataset ? "Dataset"
         : "Tool";
}

const char* monitorPlotPlaceholder (const BuilderGraph& graph, const BuilderGraph::Node& node)
{
    if (BuilderGraphViewerInspect::isDualPortInspectMonitor (node))
    {
        if (node.viewerInspectLastError.isNotEmpty())
            return node.viewerInspectLastError.toRawUTF8();
        if (BuilderGraphViewerInspect::hasExclusiveInputConflict (node))
            return "Disconnect one input — MODEL or DATA only.";
        const auto mode = BuilderGraphViewerInspect::activeInputMode (node);
        if (mode == "model")
            return "MODEL linked — Run pipeline to refresh plot.";
        if (mode == "data")
            return "DATA linked — Run pipeline to refresh plot.";
        return "Connect MODEL IN (yellow) or DATA IN (cyan).";
    }
    if (BuilderGraphFcInspect::isDualPortFcMatrixMonitor (node))
    {
        if (node.viewerInspectLastError.isNotEmpty())
            return node.viewerInspectLastError.toRawUTF8();
        if (BuilderGraphFcInspect::hasExclusiveInputConflict (node))
            return "Disconnect one input — MODEL or DATA only.";
        const auto mode = BuilderGraphFcInspect::activeInputMode (node);
        if (mode == "model")
            return "MODEL linked — Run for attention connectivity.";
        if (mode == "data")
            return "DATA linked — Run for classical coherence.";
        return "Connect MODEL IN (Fit) or DATA IN (epochs).";
    }
    if (BuilderGraphRiemannManifold::isRiemannManifoldMonitorToolNode (node))
    {
        if (node.viewerInspectLastError.isNotEmpty())
            return node.viewerInspectLastError.toRawUTF8();
        if (node.mlDataInputFromNodeId < 0)
            return "Connect DATA IN (covariance stack).";
        return "Run pipeline to refresh Riemannian manifold view.";
    }
    if (BuilderGraph::isTopoMonitorToolNode (node))
        return BuilderStrings::topoMonitorPlotPlaceholder();
    if (BuilderGraph::isSpectrogramMonitorToolNode (node))
        return BuilderStrings::spectrogramMonitorPlotPlaceholder();
    if (BuilderGraph::isPsdMonitorToolNode (node))
        return BuilderStrings::psdMonitorPlotPlaceholder();
    if (BuilderGraph::isErpMonitorToolNode (node))
    {
        if (const int viewSrcId = graph.viewSourceNodeIdForMonitor (node); viewSrcId >= 0)
            if (const auto* src = graph.findNode (viewSrcId);
                src != nullptr && BuilderGraphClusterPermutation::isClusterPermutationToolNode (*src))
                return BuilderStrings::clusterPermutationErpPlotPlaceholder();
        return BuilderStrings::erpMonitorPlotPlaceholder();
    }
    if (BuilderGraph::isTrialMapMonitorToolNode (node))
        return BuilderStrings::trialMapMonitorPlotPlaceholder();
    if (BuilderGraph::isEpochingMonitorToolNode (node))
        return BuilderStrings::epochsImageMonitorPlotPlaceholder();
    if (BuilderGraph::isAutoRejectLogMonitorToolNode (node))
        return BuilderStrings::rejectLogMonitorPlotPlaceholder();
    if (BuilderGraph::isMneThresholdMonitorToolNode (node))
        return BuilderStrings::mneThresholdMonitorPlotPlaceholder();
    if (BuilderGraph::isAveragingJointMonitorToolNode (node))
        return BuilderStrings::averagingJointMonitorPlotPlaceholder();
    if (BuilderGraph::isChannelMathJointMonitorToolNode (node))
        return BuilderStrings::channelMathJointMonitorPlotPlaceholder();
    if (BuilderGraph::isPsdWelchPlotMonitorToolNode (node))
        return BuilderStrings::psdWelchMonitorPlotPlaceholder();
    if (BuilderGraph::isMorletTfrHeatmapMonitorToolNode (node))
        return BuilderStrings::morletTfrMonitorPlotPlaceholder();
    if (BuilderGraph::isResampleSummaryMonitorToolNode (node))
        return BuilderStrings::resampleMonitorPlotPlaceholder();
    if (BuilderGraph::isDropChannelsSummaryMonitorToolNode (node))
        return BuilderStrings::dropChannelsMonitorPlotPlaceholder();
    if (BuilderGraph::isBaselineCorrectionSummaryMonitorToolNode (node))
        return BuilderStrings::baselineCorrectionMonitorPlotPlaceholder();
    if (BuilderGraph::isForwardModelSummaryMonitorToolNode (node))
        return BuilderStrings::forwardModelMonitorPlotPlaceholder();
    if (BuilderGraph::isSourceEstimateBrainMonitorToolNode (node))
        return BuilderStrings::sourceEstimateBrainMonitorPlotPlaceholder();
    if (BuilderGraphGraphStructureViewer::isGraphStructureViewerToolNode (node))
    {
        if (node.mlGraphInputFromNodeId < 0)
            return "Connect GRAPH IN (Graph Adjacency Builder).";
        return "Run pipeline to refresh adjacency graph view.";
    }
    if (BuilderGraphReconMonitor::isSignalReconstructionMonitorToolNode (node))
    {
        if (node.mlPredInputFromNodeId < 0 || node.mlTargetInputFromNodeId < 0)
            return "Connect PRED + TARGET (Neural Net Predict outputs).";
        return "Run pipeline to compare reconstructed vs original EEG.";
    }
    if (BuilderGraphLatentExplorer::isLatentSpaceExplorerToolNode (node))
    {
        if (node.modelInputFromNodeId < 0 || node.mlDataInputFromNodeId < 0)
            return "Connect MODEL IN (Fit) and DATA IN (Predict latent manifest).";
        return "Run pipeline to project latent embeddings (PCA / UMAP / t-SNE).";
    }
    if (BuilderGraphSnnRasterMonitor::isSnnRasterMonitorToolNode (node))
    {
        if (node.modelInputFromNodeId < 0 || node.mlSpikesInputFromNodeId < 0)
            return "Connect MODEL IN + SPIKES IN (Fit/Predict).";
        return "Run pipeline to render raster or membrane trace.";
    }
    if (BuilderGraphDomainAlignmentMonitor::isDomainAlignmentMonitorToolNode (node))
    {
        if (node.modelInputFromNodeId < 0 || node.mlDataInputFromNodeId < 0
            || node.mlDomainTargetDataInputFromNodeId < 0)
            return "Connect MODEL + SOURCE DATA + TARGET DATA.";
        return "Run pipeline to project source/target feature clouds (alignment XAI).";
    }
    if (BuilderGraphSyntheticInspector::isSyntheticInspectorToolNode (node))
    {
        if (node.mlDataInputFromNodeId < 0 || node.mlSyntheticDataInputFromNodeId < 0)
            return "Connect REAL DATA + SYNTHETIC DATA (injector port 1).";
        return "Run pipeline for time/PSD/UMAP Turing test and optional FID score.";
    }
    if (BuilderGraphFbcspSelectionViewer::isFbcspSelectionViewerToolNode (node))
    {
        if (node.modelInputFromNodeId < 0)
            return "Connect MODEL IN (trained Model Fit).";
        return "Run pipeline for band importance bars and CSP spatial patterns.";
    }
    if (BuilderGraphXdawnErpViewer::isXdawnErpViewerToolNode (node))
    {
        if (node.modelInputFromNodeId < 0 || node.mlDataInputFromNodeId < 0)
            return "Connect MODEL IN + DATA IN (xDAWN Spatial Filter).";
        return "Run pipeline for target vs non-target ERP (P300 at 300 ms).";
    }
    if (BuilderGraph::isGnnBrainMonitorToolNode (node))
    {
        if (node.modelInputFromNodeId < 0 || node.mlGraphInputFromNodeId < 0)
            return "Connect MODEL IN (Fit) and GRAPH IN (Adjacency Builder).";
        return "Run pipeline to refresh GNN XAI graph view.";
    }
    if (BuilderGraph::isConcatenateSummaryMonitorToolNode (node))
        return BuilderStrings::concatenateMonitorPlotPlaceholder();
    if (BuilderGraph::isExportSummaryMonitorToolNode (node))
        return BuilderStrings::exportMonitorPlotPlaceholder();
    if (BuilderGraph::isManualInterpolationTopoMonitorToolNode (node))
        return BuilderStrings::manualInterpolationTopoPlotPlaceholder();
    if (BuilderGraph::isBasicStatsReportMonitorToolNode (node))
        return BuilderStrings::basicStatsReportPlotPlaceholder();
    if (BuilderGraph::isFunctionalConnectivityMatrixMonitorToolNode (node))
        return BuilderStrings::functionalConnectivityPlotPlaceholder();
    if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (node))
    {
        if (node.viewerInspectLastError.isNotEmpty())
            return node.viewerInspectLastError.toRawUTF8();
        if (node.modelInputFromNodeId < 0)
            return "Connect MODEL IN (SVM, Riemann, EEGNet, or trained Model Fit).";
        if (node.viewerInspectJsonPath.isEmpty())
            return "Run pipeline to generate model inspector view.";
        return "Model inspector ready — re-Run if you changed sliders.";
    }
    if (BuilderGraph::isConfusionMatrixMonitorToolNode (node))
        return "Connect PRED + TRUTH, then Run ML pipeline upstream.";
    if (BuilderGraph::isClassificationReportMonitorToolNode (node))
        return "Connect PRED + TRUTH, then Run ML pipeline upstream.";
    if (BuilderGraph::isRocAucMonitorToolNode (node))
        return "Connect PRED (with y_prob) + TRUTH, then re-Run Model Predict.";
    if (BuilderGraph::isScatterMonitorToolNode (node))
        return BuilderStrings::scatterMonitorPlotPlaceholder();
    if (BuilderGraph::isEventsStemMonitorToolNode (node))
        return BuilderStrings::eventsStemMonitorPlotPlaceholder();
    return BuilderStrings::viewerPlotPlaceholder();
}

void drawChevron (juce::Graphics& g, juce::Rectangle<float> area, bool collapsed, juce::Colour colour)
{
    const float cx = area.getCentreX();
    const float cy = area.getCentreY();
    const float s = juce::jmin (area.getWidth(), area.getHeight()) * 0.26f;
    juce::Path path;
    if (collapsed)
    {
        path.startNewSubPath (cx - s * 0.35f, cy - s);
        path.lineTo (cx + s * 0.65f, cy);
        path.lineTo (cx - s * 0.35f, cy + s);
    }
    else
    {
        path.startNewSubPath (cx - s, cy - s * 0.35f);
        path.lineTo (cx, cy + s * 0.65f);
        path.lineTo (cx + s, cy - s * 0.35f);
    }
    g.setColour (colour);
    g.strokePath (path, juce::PathStrokeType (1.35f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void drawStepperArrow (juce::Graphics& g, juce::Rectangle<float> area, bool pointLeft, juce::Colour colour)
{
    const float cx = area.getCentreX();
    const float cy = area.getCentreY();
    const float s = juce::jmin (area.getWidth(), area.getHeight()) * 0.24f;
    juce::Path path;
    if (pointLeft)
    {
        path.startNewSubPath (cx + s * 0.35f, cy - s);
        path.lineTo (cx - s * 0.55f, cy);
        path.lineTo (cx + s * 0.35f, cy + s);
    }
    else
    {
        path.startNewSubPath (cx - s * 0.35f, cy - s);
        path.lineTo (cx + s * 0.55f, cy);
        path.lineTo (cx - s * 0.35f, cy + s);
    }
    path.closeSubPath();
    g.setColour (colour);
    g.fillPath (path);
}

void drawMenuChevronDown (juce::Graphics& g, juce::Rectangle<float> control, juce::Colour colour)
{
    const float w = 7.0f;
    const float h = 4.0f;
    const float cx = control.getRight() - 12.0f;
    const float cy = control.getCentreY();
    juce::Path path;
    path.startNewSubPath (cx - w * 0.5f, cy - h * 0.35f);
    path.lineTo (cx, cy + h * 0.55f);
    path.lineTo (cx + w * 0.5f, cy - h * 0.35f);
    g.setColour (colour);
    g.strokePath (path, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

/** 1 / φ — horizontal control-arm length for wire tangents. */
constexpr float kGoldenRatioInv = 0.618033988749895f;
/** 1 − 1/φ — vertical easing on diagonal links. */
constexpr float kGoldenRatioComplement = 0.381966011250105f;

juce::Path wirePathGoldenRatio (float ax, float ay, float bx, float by)
{
    const float dx = bx - ax;
    const float dy = by - ay;
    const float horiz = std::abs (dx);
    const float vert = std::abs (dy);

    const float armH = juce::jmax (32.0f, horiz * kGoldenRatioInv);
    const float armV = vert * kGoldenRatioComplement * 0.5f;
    const float signX = dx >= 0.0f ? 1.0f : -1.0f;
    const float signY = dy >= 0.0f ? 1.0f : -1.0f;

    const float c1x = ax + signX * armH;
    const float c1y = ay + signY * armV;
    const float c2x = bx - signX * armH;
    const float c2y = by - signY * armV;

    juce::Path path;
    path.startNewSubPath (ax, ay);
    path.cubicTo (c1x, c1y, c2x, c2y, bx, by);
    return path;
}

void strokeElegantWire (juce::Graphics& g, const juce::Path& path, float alpha)
{
    const juce::Colour wireWhite (0xffffffff);

    g.setColour (wireWhite.withAlpha (alpha * 0.2f));
    g.strokePath (path, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour (wireWhite.withAlpha (alpha));
    g.strokePath (path, juce::PathStrokeType (0.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
} // namespace

void BuilderPipelinePaint::paintPipeline (juce::Graphics& g, const Context& ctx, juce::Rectangle<int> bounds)
{
    const auto& graph = ctx.graph;
    const auto& nodes = graph.getNodes();
    if (nodes.empty())
        return;

    const int cardW = BuilderGraph::cardWidth;
    const int headerH = BuilderGraph::headerHeight;
    const int footerH = BuilderGraph::footerHeight;
    const int bodyGap = BuilderGraph::bodyTopGap;
    const int rowH = BuilderGraph::paramRowHeight;
    constexpr float cornerRadius = 14.0f;
    constexpr float portRadius = 5.0f;
    constexpr float portHaloRadius = 3.0f;
    const bool litePipelinePaint = (ctx.draggedNodeId >= 0);

    const juce::Colour cardBg (0xff35363c);
    const juce::Colour borderCol (0xff8a8b94);
    const juce::Colour borderColDim (0xff5e5f68);
    const juce::Colour labelCol (0xff9a9aa3);
    const juce::Colour pillBg (0xff232428);
    const juce::Colour pillBorder (0xff3e3f45);
    const juce::Colour valueCol (0xfff0f0f4);
    const juce::Colour portFill (0xffe8e8ec);
    const juce::Colour portIdle (0xff6a6b72);
    const juce::Font paramFont (juce::FontOptions (12.0f, juce::Font::plain));

    auto drawCardPlotArea = [&] (const BuilderGraph::Node& node,
                                 const juce::Rectangle<float>& plotR,
                                 const char* placeholderWhenEmpty) -> bool
    {
        if (plotR.isEmpty())
            return false;

        BuilderMonitorPlotRender::drawPlotAreaChrome (g, plotR, pillBg, pillBorder);

        if (ctx.paintMonitorPlot && ctx.paintMonitorPlot (g, node, plotR))
            return true;

        if (placeholderWhenEmpty != nullptr)
        {
            g.setFont (paramFont);
            g.setColour (labelCol.withAlpha (0.85f));
            g.drawText (placeholderWhenEmpty,
                        plotR.reduced (6.0f),
                        juce::Justification::centred,
                        true);
        }
        return false;
    };

    auto outPortFor = [&] (const BuilderGraph::Node& n)
    {
        return BuilderGraph::outPortPosition (n);
    };
    auto inPortFor = [&] (const BuilderGraph::Node& n)
    {
        return BuilderGraph::inPortPosition (n);
    };
    auto in2PortFor = [&] (const BuilderGraph::Node& n)
    {
        return BuilderGraph::in2PortPosition (n);
    };

    auto categoryForNode = [&] (const BuilderGraph::Node& n) -> juce::String
    {
        if (n.kind == BuilderGraph::NodeKind::eeg)
            return "SOURCE";
        if (n.kind == BuilderGraph::NodeKind::dataset)
            return "DATASET";
        return BuilderGraph::categoryForBuiltinId (n.builtinId.isNotEmpty() ? n.builtinId : n.toolInstance.name);
    };

    auto drawConnection = [&] (juce::Point<int> fromPort, juce::Point<int> toPort, juce::Colour /*lineColour*/)
    {
        const auto path = wirePathGoldenRatio ((float) fromPort.x, (float) fromPort.y,
                                               (float) toPort.x, (float) toPort.y);
        strokeElegantWire (g, path, litePipelinePaint ? 0.44f : 0.8f);
    };

    for (const auto& node : nodes)
    {
        if (node.kind != BuilderGraph::NodeKind::tool)
            continue;
        if (node.inputFromNodeId >= 0)
            if (auto* src = graph.findNode (node.inputFromNodeId))
            {
                const auto wireCol = categoryAccent (categoryForNode (*src));
                drawConnection (outPortFor (*src), inPortFor (node), wireCol);
            }
        if (node.secondInputFromNodeId >= 0)
            if (auto* src2 = graph.findNode (node.secondInputFromNodeId))
            {
                auto wireCol = categoryAccent (categoryForNode (*src2));
                wireCol = wireCol.brighter (0.1f);
                drawConnection (outPortFor (*src2), in2PortFor (node), wireCol);
            }
    }

    for (const auto& node : nodes)
    {
        const int viewSrcId = graph.viewSourceNodeIdForMonitor (node);
        if (viewSrcId < 0)
            continue;
        if (auto* src = graph.findNode (viewSrcId))
        {
            juce::Colour wireCol = juce::Colour (0xff6ec9b8);
            if (BuilderGraph::isSpectrogramMonitorToolNode (node))
                wireCol = juce::Colour (0xffc9a86e);
            else if (BuilderGraph::isScatterMonitorToolNode (node))
                wireCol = juce::Colour (0xffc98ed4);
            else if (BuilderGraph::isPsdMonitorToolNode (node))
                wireCol = juce::Colour (0xff7eb8e8);
            else if (BuilderGraph::isErpMonitorToolNode (node))
                wireCol = juce::Colour (0xff9ed48a);
            else if (BuilderGraph::isTrialMapMonitorToolNode (node))
                wireCol = juce::Colour (0xffd48ac9);
            else if (BuilderGraph::isEpochingMonitorToolNode (node))
                wireCol = juce::Colour (0xff8ac9d4);
            else if (BuilderGraph::isAutoRejectLogMonitorToolNode (node))
                wireCol = juce::Colour (0xffc9a88a);
            else if (BuilderGraph::isMneThresholdMonitorToolNode (node))
                wireCol = juce::Colour (0xffa8c97a);
            else if (BuilderGraph::isAveragingJointMonitorToolNode (node))
                wireCol = juce::Colour (0xff9ed4a8);
            else if (BuilderGraph::isChannelMathJointMonitorToolNode (node))
                wireCol = juce::Colour (0xffd4a89e);
            else if (BuilderGraph::isPsdWelchPlotMonitorToolNode (node))
                wireCol = juce::Colour (0xffa89ed4);
            else if (BuilderGraph::isMorletTfrHeatmapMonitorToolNode (node))
                wireCol = juce::Colour (0xff9ed4c8);
            else if (BuilderGraph::isResampleSummaryMonitorToolNode (node))
                wireCol = juce::Colour (0xffc8b89e);
            else if (BuilderGraph::isDropChannelsSummaryMonitorToolNode (node))
                wireCol = juce::Colour (0xffb8a8c9);
            else if (BuilderGraph::isExportSummaryMonitorToolNode (node))
                wireCol = juce::Colour (0xffc9b8a8);
            else if (BuilderGraph::isManualInterpolationTopoMonitorToolNode (node))
                wireCol = juce::Colour (0xffd4a89e);
            else if (BuilderGraph::isBasicStatsReportMonitorToolNode (node))
                wireCol = juce::Colour (0xff9eb8d4);
            else if (BuilderGraph::isFunctionalConnectivityMatrixMonitorToolNode (node))
                wireCol = juce::Colour (0xff8ed4a8);
            else if (BuilderGraph::isBaselineCorrectionSummaryMonitorToolNode (node))
                wireCol = juce::Colour (0xffa8b8d4);
            else if (BuilderGraph::isForwardModelSummaryMonitorToolNode (node))
                wireCol = juce::Colour (0xff9ed4b8);
            else if (BuilderGraph::isSourceEstimateBrainMonitorToolNode (node))
                wireCol = juce::Colour (0xffd4a89e);
            else if (BuilderGraph::isConcatenateSummaryMonitorToolNode (node))
                wireCol = juce::Colour (0xffa8c9b8);
            else if (BuilderGraph::isEventsStemMonitorToolNode (node))
                wireCol = juce::Colour (0xff6ecf8a);
            wireCol = wireCol.withAlpha (litePipelinePaint ? 0.5f : 0.85f);
            const auto vOut = BuilderGraph::viewOutPortPosition (*src, resolveRec (ctx, *src));
            const auto vIn = BuilderGraph::viewInPortPosition (node, resolveRec (ctx, node));
            drawConnection (vOut, vIn, wireCol);
        }
    }

    for (const auto& node : nodes)
    {
        if (node.modelInputFromNodeId < 0)
            continue;
        if (auto* src = graph.findNode (node.modelInputFromNodeId))
        {
            if (! BuilderGraph::canEmitModelOut (*src))
                continue;
            const auto mOut = BuilderGraph::modelOutPortPosition (*src, resolveRec (ctx, *src));
            const auto mIn = BuilderGraph::modelInPortPosition (node, resolveRec (ctx, node));
            auto wireCol = BuilderGraphSvm::modelWireColour();
            wireCol = wireCol.withAlpha (litePipelinePaint ? 0.5f : 0.88f);
            drawConnection (mOut, mIn, wireCol);
        }
    }

    for (const auto& node : nodes)
    {
        if (node.mlDataInputFromNodeId < 0)
            continue;
        if (auto* src = graph.findNode (node.mlDataInputFromNodeId))
        {
            if (! BuilderGraph::canEmitMlDataOut (*src))
                continue;
            const auto dOut = BuilderGraph::mlDataOutPortPosition (
                *src, node.mlDataInputSourceOutPort, resolveRec (ctx, *src));
            const auto dIn = BuilderGraph::mlDataInPortPosition (node, resolveRec (ctx, node));
            auto wireCol = BuilderGraphMl::dataWireColour();
            wireCol = wireCol.withAlpha (litePipelinePaint ? 0.5f : 0.88f);
            drawConnection (dOut, dIn, wireCol);
        }
    }

    for (const auto& node : nodes)
    {
        if (node.mlTestDataInputFromNodeId < 0)
            continue;
        if (auto* src = graph.findNode (node.mlTestDataInputFromNodeId))
        {
            if (! BuilderGraph::canEmitMlDataOut (*src))
                continue;
            const auto dOut = BuilderGraph::mlDataOutPortPosition (
                *src, node.mlTestDataInputSourceOutPort, resolveRec (ctx, *src));
            const auto dIn = BuilderGraph::mlTestDataInPortPosition (node, resolveRec (ctx, node));
            auto wireCol = BuilderGraphMl::dataWireColour();
            wireCol = wireCol.withAlpha (litePipelinePaint ? 0.5f : 0.88f);
            drawConnection (dOut, dIn, wireCol);
        }
    }

    for (const auto& node : nodes)
    {
        if (node.mlDomainTargetDataInputFromNodeId < 0)
            continue;
        if (auto* src = graph.findNode (node.mlDomainTargetDataInputFromNodeId))
        {
            if (! BuilderGraph::canEmitMlDataOut (*src))
                continue;
            const auto dOut = BuilderGraph::mlDataOutPortPosition (
                *src, node.mlDomainTargetDataInputSourceOutPort, resolveRec (ctx, *src));
            const auto dIn = BuilderGraph::mlDomainTargetDataInPortPosition (node, resolveRec (ctx, node));
            auto wireCol = BuilderGraphDomainPorts::targetDomainWireColour();
            wireCol = wireCol.withAlpha (litePipelinePaint ? 0.5f : 0.88f);
            drawConnection (dOut, dIn, wireCol);
        }
    }

    for (const auto& node : nodes)
    {
        if (node.mlSyntheticDataInputFromNodeId < 0)
            continue;
        if (auto* src = graph.findNode (node.mlSyntheticDataInputFromNodeId))
        {
            if (! BuilderGraph::canEmitMlDataOut (*src))
                continue;
            const auto dOut = BuilderGraph::mlDataOutPortPosition (
                *src, node.mlSyntheticDataInputSourceOutPort, resolveRec (ctx, *src));
            const auto dIn = BuilderGraph::mlSyntheticDataInPortPosition (node, resolveRec (ctx, node));
            auto wireCol = BuilderGraphSyntheticPorts::syntheticWireColour();
            wireCol = wireCol.withAlpha (litePipelinePaint ? 0.5f : 0.88f);
            drawConnection (dOut, dIn, wireCol);
        }
    }

    for (const auto& node : nodes)
    {
        if (node.mlTargetInputFromNodeId < 0)
            continue;
        if (auto* src = graph.findNode (node.mlTargetInputFromNodeId))
        {
            if (! BuilderGraph::canEmitMlTargetOut (*src))
                continue;
            const auto tOut = BuilderGraph::mlTargetOutPortPosition (
                *src, node.mlTargetInputSourceOutPort, resolveRec (ctx, *src));
            const auto tIn = BuilderGraph::mlTargetInPortPosition (node, resolveRec (ctx, node));
            auto wireCol = BuilderGraphMl::targetWireColour();
            wireCol = wireCol.withAlpha (litePipelinePaint ? 0.5f : 0.88f);
            drawConnection (tOut, tIn, wireCol);
        }
    }

    for (const auto& node : nodes)
    {
        if (node.mlPredInputFromNodeId < 0)
            continue;
        if (auto* src = graph.findNode (node.mlPredInputFromNodeId))
        {
            if (! BuilderGraph::canEmitMlTargetOut (*src))
                continue;
            const auto tOut = BuilderGraph::mlTargetOutPortPosition (
                *src, node.mlPredInputSourceOutPort, resolveRec (ctx, *src));
            const auto pIn = BuilderGraph::mlPredInPortPosition (node, resolveRec (ctx, node));
            auto wireCol = BuilderGraphMl::targetWireColour();
            wireCol = wireCol.withAlpha (litePipelinePaint ? 0.5f : 0.88f);
            drawConnection (tOut, pIn, wireCol);
        }
    }

    for (const auto& node : nodes)
    {
        if (node.mlHistoryInputFromNodeId < 0)
            continue;
        if (auto* src = graph.findNode (node.mlHistoryInputFromNodeId))
        {
            if (! BuilderGraph::canEmitMlHistoryOut (*src))
                continue;
            const auto hOut = BuilderGraph::historyOutPortPosition (*src, resolveRec (ctx, *src));
            const auto hIn = BuilderGraph::historyInPortPosition (node, resolveRec (ctx, node));
            auto wireCol = BuilderGraphDl::historyWireColour();
            wireCol = wireCol.withAlpha (litePipelinePaint ? 0.5f : 0.88f);
            drawConnection (hOut, hIn, wireCol);
        }
    }

    for (const auto& node : nodes)
    {
        if (node.mlGraphInputFromNodeId < 0)
            continue;
        if (auto* src = graph.findNode (node.mlGraphInputFromNodeId))
        {
            if (! BuilderGraph::canEmitMlGraphOut (*src))
                continue;
            const auto gOut = BuilderGraph::mlGraphOutPortPosition (*src, resolveRec (ctx, *src));
            const auto gIn = BuilderGraph::mlGraphInPortPosition (node, resolveRec (ctx, node));
            auto wireCol = BuilderGraphGnnPorts::graphWireColour();
            wireCol = wireCol.withAlpha (litePipelinePaint ? 0.5f : 0.88f);
            drawConnection (gOut, gIn, wireCol);
        }
    }

    for (const auto& node : nodes)
    {
        if (node.mlSpikesInputFromNodeId < 0)
            continue;
        if (auto* src = graph.findNode (node.mlSpikesInputFromNodeId))
        {
            if (! BuilderGraph::canEmitMlSpikesOut (*src))
                continue;
            const auto sOut = BuilderGraph::mlSpikesOutPortPosition (*src, resolveRec (ctx, *src));
            const auto sIn = BuilderGraph::mlSpikesInPortPosition (node, resolveRec (ctx, node));
            auto wireCol = BuilderGraphSpikesPorts::spikesWireColour();
            wireCol = wireCol.withAlpha (litePipelinePaint ? 0.5f : 0.88f);
            drawConnection (sOut, sIn, wireCol);
        }
    }

    const Recording* rec = ctx.primaryRecording;

    auto paramLabelArea = [] (const BuilderGraph::Node& node, int paramIndex) -> juce::Rectangle<float>
    {
        return BuilderGraph::paramLabelBounds (node, paramIndex).toFloat();
    };

    auto paramControlArea = [] (const BuilderGraph::Node& node, int paramIndex) -> juce::Rectangle<float>
    {
        return BuilderGraph::paramControlBounds (node, paramIndex).toFloat();
    };

    auto drawParamRowLabel = [&] (const BuilderGraph::Node& node, int paramIndex, const juce::String& label)
    {
        g.setFont (paramFont);
        g.setColour (labelCol);
        g.drawText (label, paramLabelArea (node, paramIndex), juce::Justification::centredLeft, true);
    };

    auto drawParamValueBox = [&] (const BuilderGraph::Node& node, int paramIndex, const juce::String& value)
    {
        const auto control = paramControlArea (node, paramIndex);
        g.setColour (pillBg);
        g.fillRoundedRectangle (control, 5.0f);
        g.setColour (pillBorder);
        g.drawRoundedRectangle (control, 5.0f, 0.6f);
        g.setColour (valueCol);
        g.setFont (paramFont);
        g.drawText (value, control.reduced (6.0f, 0.0f), juce::Justification::centredLeft, true);
    };

    auto drawParamDropdown = [&] (const BuilderGraph::Node& node, int paramIndex,
                                  const juce::String& label, const juce::String& value)
    {
        drawParamRowLabel (node, paramIndex, label);
        const auto control = paramControlArea (node, paramIndex);
        g.setColour (pillBg);
        g.fillRoundedRectangle (control, 5.0f);
        g.setColour (pillBorder);
        g.drawRoundedRectangle (control, 5.0f, 0.6f);
        g.setColour (valueCol);
        g.setFont (paramFont);
        auto textArea = BuilderParamUi::paramDropdownValueBounds (node, paramIndex).toFloat().reduced (6.0f, 0.0f);
        g.drawText (value, textArea, juce::Justification::centredLeft, true);
        BuilderParamUi::drawDropdownChevron (g, node, paramIndex, labelCol.withAlpha (0.85f));
    };

    auto drawParamStepper = [&] (const BuilderGraph::Node& node, int paramIndex,
                                 const juce::String& label, const juce::String& value, bool appendX)
    {
        drawParamRowLabel (node, paramIndex, label);
        const auto control = paramControlArea (node, paramIndex);
        g.setColour (pillBg);
        g.fillRoundedRectangle (control, 5.0f);
        g.setColour (pillBorder);
        g.drawRoundedRectangle (control, 5.0f, 0.6f);

        BuilderParamUi::drawStepperArrows (g, node, paramIndex, labelCol.withAlpha (0.9f));

        juce::String display = value;
        if (appendX)
            display += "x";
        const auto valueArea = BuilderParamUi::paramStepperValueBounds (node, paramIndex).toFloat();
        g.setColour (valueCol);
        g.drawText (display, valueArea.reduced (2.0f, 0.0f), juce::Justification::centred, true);
    };

    auto drawParamSlider = [&] (const BuilderGraph::Node& node, int paramIndex,
                                const juce::String& label, float normalised01,
                                const juce::String& valueText, juce::Colour accent)
    {
        drawParamRowLabel (node, paramIndex, label);
        const auto control = BuilderGraph::paramControlBounds (node, paramIndex).toFloat();
        const float t = juce::jlimit (0.0f, 1.0f, normalised01);
        g.setColour (pillBg);
        g.fillRoundedRectangle (control, 5.0f);
        g.setColour (pillBorder.withAlpha (0.7f));
        g.drawRoundedRectangle (control, 5.0f, 0.5f);

        const float valueW = 36.0f;
        auto trackArea = control.reduced (8.0f, control.getHeight() * 0.28f);
        trackArea.setWidth (juce::jmax (24.0f, trackArea.getWidth() - valueW));
        const float trackH = juce::jmax (3.0f, trackArea.getHeight() * 0.22f);
        auto track = trackArea.withSizeKeepingCentre (trackArea.getWidth(), trackH);
        g.setColour (juce::Colour (0xff1a1a1e));
        g.fillRoundedRectangle (track, trackH * 0.5f);
        g.setColour (pillBorder.withAlpha (0.45f));
        g.drawRoundedRectangle (track, trackH * 0.5f, 0.5f);

        const float fillW = track.getWidth() * t;
        if (fillW > 1.0f)
        {
            g.setColour (accent.withAlpha (0.35f));
            g.fillRoundedRectangle (track.getX(), track.getY(), fillW, track.getHeight(), trackH * 0.5f);
        }

        const float thumbD = juce::jmax (track.getHeight() + 4.0f, 9.0f);
        const float thumbX = track.getX() + t * juce::jmax (0.0f, track.getWidth() - thumbD);
        g.setColour (accent.withAlpha (0.95f));
        g.fillEllipse (thumbX, track.getCentreY() - thumbD * 0.5f, thumbD, thumbD);
        g.setColour (juce::Colours::white.withAlpha (0.25f));
        g.drawEllipse (thumbX + 0.5f, track.getCentreY() - thumbD * 0.5f + 0.5f, thumbD - 1.0f, thumbD - 1.0f, 0.8f);

        g.setColour (valueCol.withAlpha (0.92f));
        g.setFont (paramFont);
        auto valueArea = control;
        valueArea.removeFromLeft (juce::jmax (0.0f, valueArea.getWidth() - valueW - 4.0f));
        g.drawText (valueText, valueArea.reduced (2.0f, 0.0f), juce::Justification::centredRight, true);
    };

    auto drawParamLinkStatus = [&] (const BuilderGraph::Node& node, int paramIndex,
                                    const juce::String& label, const juce::String& value)
    {
        drawParamRowLabel (node, paramIndex, label);
        const auto control = paramControlArea (node, paramIndex);
        g.setColour (pillBg.withAlpha (0.55f));
        g.fillRoundedRectangle (control, 5.0f);
        g.setColour (pillBorder.withAlpha (0.35f));
        g.drawRoundedRectangle (control, 5.0f, 0.5f);
        g.setColour (valueCol.withAlpha (0.75f));
        g.setFont (paramFont);
        g.drawText (value, control.reduced (8.0f, 0.0f), juce::Justification::centredLeft, true);
    };

    auto drawBandPassStyleStepperInBounds = [&] (juce::Rectangle<float> bounds, const juce::String& value, float alpha)
    {
        g.setColour (pillBg);
        g.fillRoundedRectangle (bounds, 4.0f);
        g.setColour (pillBorder);
        g.drawRoundedRectangle (bounds, 4.0f, 0.6f);

        const float arrowW = juce::jmin (18.0f, bounds.getWidth() * 0.28f);
        const auto prevBox = juce::Rectangle<float> (bounds.getX(), bounds.getY(), arrowW, bounds.getHeight());
        const auto nextBox = juce::Rectangle<float> (bounds.getRight() - arrowW, bounds.getY(), arrowW, bounds.getHeight());
        drawStepperArrow (g, prevBox, true, labelCol.withAlpha (0.9f * alpha));
        drawStepperArrow (g, nextBox, false, labelCol.withAlpha (0.9f * alpha));

        g.setColour (valueCol.withAlpha (alpha));
        g.setFont (paramFont);
        const juce::Rectangle<float> valueArea (prevBox.getRight(), bounds.getY(),
                                               nextBox.getX() - prevBox.getRight(), bounds.getHeight());
        g.drawText (value + " Hz", valueArea.reduced (2.0f, 0.0f), juce::Justification::centred, true);
    };

    auto drawSpatialToggle = [&] (const BuilderGraph::Node& node, int paramIndex,
                                  const juce::String& label, bool on,
                                  juce::Rectangle<int> toggleBounds)
    {
        drawParamRowLabel (node, paramIndex, label);
        const auto switchR = toggleBounds.toFloat();
        const float switchH = switchR.getHeight();
        const juce::Colour toggleAccent = BuilderGraph::accentColourForNode (node);
        const float trackRadius = switchH * 0.5f;
        g.setColour (on ? toggleAccent.withAlpha (0.85f) : pillBg);
        g.fillRoundedRectangle (switchR, trackRadius);
        g.setColour (on ? toggleAccent : pillBorder);
        g.drawRoundedRectangle (switchR, trackRadius, 0.8f);
        const float thumbPad = 2.0f;
        const float thumbD = switchH - thumbPad * 2.0f;
        const float thumbX = on ? switchR.getRight() - thumbD - thumbPad : switchR.getX() + thumbPad;
        g.setColour (juce::Colours::white.withAlpha (on ? 0.98f : 0.7f));
        g.fillEllipse (thumbX, switchR.getCentreY() - thumbD * 0.5f, thumbD, thumbD);
    };

    auto drawCarToggle = [&] (const BuilderGraph::Node& node, int paramIndex, const juce::String& label, bool on)
    {
        drawSpatialToggle (node, paramIndex, label, on, BuilderGraph::carToggleBounds (node, paramIndex));
    };

    auto drawPolyBandPassRow = [&] (const BuilderGraph::Node& node, int rowParamIndex, const juce::String& label)
    {
        const int bandIndex = BuilderGraph::polyBandPassBandIndexFromRowParam (rowParamIndex);
        const bool on = BuilderGraph::polyBandPassIsBandEnabled (node, bandIndex);
        const float fLow = BuilderGraph::clampedPolyBandPassLowHz (node, bandIndex);
        const float fHigh = BuilderGraph::clampedPolyBandPassHighHz (node, bandIndex);
        const int dec = (fLow < 10.0f || fHigh < 10.0f) ? 1 : 0;

        drawParamRowLabel (node, rowParamIndex, label);

        const auto toggleR = BuilderGraph::polyBandPassRowToggleBounds (node, rowParamIndex).toFloat();
        constexpr float switchH = 16.0f;
        auto switchR = juce::Rectangle<float> (toggleR.getCentreX() - (toggleR.getWidth() - 12.0f) * 0.5f,
                                             toggleR.getCentreY() - switchH * 0.5f,
                                             toggleR.getWidth() - 12.0f, switchH);
        const juce::Colour toggleAccent = BuilderGraph::accentColourForNode (node);
        const float trackRadius = switchH * 0.5f;
        g.setColour (on ? toggleAccent.withAlpha (0.85f) : pillBg);
        g.fillRoundedRectangle (switchR, trackRadius);
        g.setColour (on ? toggleAccent : pillBorder);
        g.drawRoundedRectangle (switchR, trackRadius, 0.8f);
        const float thumbPad = 2.0f;
        const float thumbD = switchH - thumbPad * 2.0f;
        const float thumbX = on ? switchR.getRight() - thumbD - thumbPad : switchR.getX() + thumbPad;
        g.setColour (juce::Colours::white.withAlpha (on ? 0.98f : 0.7f));
        g.fillEllipse (thumbX, switchR.getCentreY() - thumbD * 0.5f, thumbD, thumbD);

        const float hzAlpha = on ? 1.0f : 0.45f;
        drawBandPassStyleStepperInBounds (
            BuilderGraph::polyBandPassRowLowStepperBounds (node, rowParamIndex).toFloat().reduced (0.0f, 1.0f),
            juce::String (fLow, dec), hzAlpha);
        drawBandPassStyleStepperInBounds (
            BuilderGraph::polyBandPassRowHighStepperBounds (node, rowParamIndex).toFloat().reduced (0.0f, 1.0f),
            juce::String (fHigh, dec), hzAlpha);
    };

    auto notchParamLabelForIndex = [] (int paramIndex, const juce::String& key) -> juce::String
    {
        if (paramIndex == BuilderGraph::notchCutoffParamIndex)
            return "cutoff";
        if (paramIndex == BuilderGraph::notchBandwidthParamIndex)
            return "dF";
        if (paramIndex == BuilderGraph::notchQParamIndex)
            return "Q";
        if (paramIndex == BuilderGraph::notchFilterOrderParamIndex)
            return "ordre";
        if (paramIndex == BuilderGraph::notchTopologyParamIndex)
            return "topo";
        if (paramIndex == BuilderGraph::notchPhaseParamIndex)
            return "phase";
        return key.toLowerCase();
    };

    auto builderParamLabelForIndex = [&] (const BuilderGraph::Node& node, int paramIndex,
                                          const juce::String& key) -> juce::String
    {
        if (BuilderGraph::isHighPassToolNode (node))
        {
            if (paramIndex == BuilderGraph::highPassFcParamIndex)
                return BuilderStrings::highPassLabelFc();
            if (paramIndex == BuilderGraph::highPassOrderParamIndex)
                return BuilderStrings::highPassLabelOrder();
            if (paramIndex == BuilderGraph::highPassTransitionBwParamIndex)
                return BuilderStrings::highPassLabelTransitionBw();
            if (paramIndex == BuilderGraph::highPassArchitectureParamIndex)
                return BuilderStrings::highPassLabelArchitecture();
            if (paramIndex == BuilderGraph::highPassPhaseParamIndex)
                return BuilderStrings::highPassLabelPhase();
        }
        if (BuilderGraph::isLowPassToolNode (node))
        {
            if (paramIndex == BuilderGraph::lowPassFcParamIndex)
                return BuilderStrings::lowPassLabelFc();
            if (paramIndex == BuilderGraph::lowPassOrderParamIndex)
                return BuilderStrings::lowPassLabelOrder();
            if (paramIndex == BuilderGraph::lowPassTransitionBwParamIndex)
                return BuilderStrings::lowPassLabelTransitionBw();
            if (paramIndex == BuilderGraph::lowPassArchitectureParamIndex)
                return BuilderStrings::lowPassLabelArchitecture();
            if (paramIndex == BuilderGraph::lowPassPhaseParamIndex)
                return BuilderStrings::lowPassLabelPhase();
        }
        if (BuilderGraph::isBandPassToolNode (node))
        {
            if (paramIndex == BuilderGraph::bandPassPresetParamIndex)
                return BuilderStrings::bandPassLabelPreset();
            if (paramIndex == BuilderGraph::bandPassLowParamIndex)
                return BuilderStrings::bandPassLabelLow();
            if (paramIndex == BuilderGraph::bandPassHighParamIndex)
                return BuilderStrings::bandPassLabelHigh();
            if (paramIndex == BuilderGraph::bandPassOrderParamIndex)
                return BuilderStrings::bandPassLabelOrder();
            if (paramIndex == BuilderGraph::bandPassArchitectureParamIndex)
                return BuilderStrings::bandPassLabelArchitecture();
            if (paramIndex == BuilderGraph::bandPassPhaseParamIndex)
                return BuilderStrings::bandPassLabelPhase();
        }
        if (BuilderGraph::isPolyBandPassToolNode (node))
        {
            if (BuilderGraph::polyBandPassIsBandRowParam (paramIndex))
                return BuilderGraph::polyBandPassBandRowLabel (paramIndex);
            if (paramIndex == BuilderGraph::polyBandPassCombineParamIndex)
                return BuilderStrings::polyBandPassLabelCombine();
            if (paramIndex == BuilderGraph::polyBandPassOrderParamIndex)
                return BuilderStrings::polyBandPassLabelOrder();
            if (paramIndex == BuilderGraph::polyBandPassArchitectureParamIndex)
                return BuilderStrings::polyBandPassLabelArchitecture();
            if (paramIndex == BuilderGraph::polyBandPassPhaseParamIndex)
                return BuilderStrings::polyBandPassLabelPhase();
        }
        if (BuilderGraph::isCarToolNode (node))
        {
            if (paramIndex == BuilderGraph::carActiveParamIndex)
                return BuilderStrings::carLabelActive();
            if (paramIndex == BuilderGraph::carMinChannelsParamIndex)
                return BuilderStrings::carLabelMinChannels();
            if (paramIndex == BuilderGraph::carIncludeExcludedParamIndex)
                return BuilderStrings::carLabelIncludeExcluded();
        }
        if (BuilderGraph::isCsdToolNode (node))
        {
            if (paramIndex == BuilderGraph::csdActiveParamIndex)
                return BuilderStrings::csdLabelActive();
            if (paramIndex == BuilderGraph::csdLambdaParamIndex)
                return BuilderStrings::csdLabelLambda();
            if (paramIndex == BuilderGraph::csdSplineOrderParamIndex)
                return BuilderStrings::csdLabelSplineOrder();
            if (paramIndex == BuilderGraph::csdHeadRadiusParamIndex)
                return BuilderStrings::csdLabelHeadRadius();
        }
        if (BuilderGraphIca::isIcaToolNode (node))
            return BuilderGraphIca::paramLabel (paramIndex);
        if (BuilderGraphPsd::isPsdMonitorToolNode (node))
            return BuilderGraphPsd::paramLabel (paramIndex);
        if (BuilderGraphErp::isErpMonitorToolNode (node))
            return BuilderGraphErp::paramLabel (paramIndex);
        if (BuilderGraphTrialMap::isTrialMapMonitorToolNode (node))
            return BuilderGraphTrialMap::paramLabel (paramIndex);
        if (BuilderGraphEpochingMonitor::isEpochingMonitorToolNode (node))
            return BuilderGraphEpochingMonitor::paramLabel (paramIndex);
        if (BuilderGraphAutoRejectMonitor::isAutoRejectLogMonitorToolNode (node))
            return BuilderGraphAutoRejectMonitor::paramLabel (paramIndex);
        if (BuilderGraphMneThresholdMonitor::isMneThresholdMonitorToolNode (node))
            return BuilderGraphMneThresholdMonitor::paramLabel (paramIndex);
        if (BuilderGraphAveragingMonitor::isAveragingJointMonitorToolNode (node))
            return BuilderGraphAveragingMonitor::paramLabel (paramIndex);
        if (BuilderGraphChannelMathMonitor::isChannelMathJointMonitorToolNode (node))
            return BuilderGraphChannelMathMonitor::paramLabel (paramIndex);
        if (BuilderGraphPsdWelchMonitor::isPsdWelchPlotMonitorToolNode (node))
            return BuilderGraphPsdWelchMonitor::paramLabel (paramIndex);
        if (BuilderGraphMorletTfrMonitor::isMorletTfrHeatmapMonitorToolNode (node))
            return BuilderGraphMorletTfrMonitor::paramLabel (paramIndex);
        if (BuilderGraphResampleMonitor::isResampleSummaryMonitorToolNode (node))
            return BuilderGraphResampleMonitor::paramLabel (paramIndex);
        if (BuilderGraphDropChannelsMonitor::isDropChannelsSummaryMonitorToolNode (node))
            return BuilderGraphDropChannelsMonitor::paramLabel (paramIndex);
        if (BuilderGraphExportMonitor::isExportSummaryMonitorToolNode (node))
            return BuilderGraphExportMonitor::paramLabel (paramIndex);
        if (BuilderGraphManualInterpolationMonitor::isManualInterpolationTopoMonitorToolNode (node))
            return BuilderGraphManualInterpolationMonitor::paramLabel (paramIndex);
        if (BuilderGraphBasicStatsMonitor::isBasicStatsReportMonitorToolNode (node))
            return BuilderGraphBasicStatsMonitor::paramLabel (paramIndex);
        if (BuilderGraphFunctionalConnectivityMonitor::isFunctionalConnectivityMatrixMonitorToolNode (node))
            return BuilderGraphFunctionalConnectivityMonitor::paramLabel (paramIndex);
        if (BuilderGraph::isConfusionMatrixMonitorToolNode (node))
            return BuilderGraphConfusionMatrixMonitor::paramLabel (paramIndex);
        if (BuilderGraph::isClassificationReportMonitorToolNode (node))
            return BuilderGraphClassificationReportMonitor::paramLabel (paramIndex);
        if (BuilderGraph::isRocAucMonitorToolNode (node))
            return BuilderGraphRocAucMonitor::paramLabel (paramIndex);
        if (BuilderGraphBaselineMonitor::isBaselineCorrectionSummaryMonitorToolNode (node))
            return BuilderGraphBaselineMonitor::paramLabel (paramIndex);
        if (BuilderGraphForwardModelMonitor::isForwardModelSummaryMonitorToolNode (node))
            return BuilderGraphForwardModelMonitor::paramLabel (paramIndex);
        if (BuilderGraphSourceEstimateMonitor::isSourceEstimateBrainMonitorToolNode (node))
            return BuilderGraphSourceEstimateMonitor::paramLabel (paramIndex);
        if (BuilderGraphConcatenateMonitor::isConcatenateSummaryMonitorToolNode (node))
            return BuilderGraphConcatenateMonitor::paramLabel (paramIndex);
        if (BuilderGraphScatter::isScatterMonitorToolNode (node))
            return BuilderGraphScatter::paramLabel (paramIndex);
        if (BuilderGraph::isLatencyShifterToolNode (node))
        {
            if (paramIndex == BuilderGraphLatencyShifter::targetParamIndex)
                return "target";
            if (paramIndex == BuilderGraphLatencyShifter::offsetParamIndex)
                return "shift";
            if (paramIndex == BuilderGraphLatencyShifter::visualizeParamIndex)
                return "timeline";
        }
        if (BuilderGraph::isEventMapperToolNode (node))
        {
            if (paramIndex == BuilderGraphEventMapper::unmappedActionParamIndex)
                return "unmapped";
            if (paramIndex == BuilderGraphEventMapper::rulesSummaryParamIndex)
                return "mapping";
            if (paramIndex == BuilderGraphEventMapper::editMappingParamIndex)
                return "table";
            if (paramIndex == BuilderGraphEventMapper::visualizeParamIndex)
                return "sanity";
        }
        if (BuilderGraph::isBehavioralLinkerToolNode (node))
        {
            if (paramIndex == BuilderGraphBehavioralLinker::triggerAParamIndex)
                return "trigger";
            if (paramIndex == BuilderGraphBehavioralLinker::conditionBParamIndex)
                return "condition";
            if (paramIndex == BuilderGraphBehavioralLinker::windowMinParamIndex
                || paramIndex == BuilderGraphBehavioralLinker::windowMaxParamIndex)
                return "window";
            if (paramIndex == BuilderGraphBehavioralLinker::outputNameParamIndex)
                return "output";
            if (paramIndex == BuilderGraphBehavioralLinker::placeAtParamIndex)
                return "place";
            if (paramIndex == BuilderGraphBehavioralLinker::notToggleParamIndex)
                return "not";
            if (paramIndex == BuilderGraphBehavioralLinker::bvTrimToggleParamIndex)
                return "bv";
            if (paramIndex == BuilderGraphBehavioralLinker::previewParamIndex)
                return "preview";
        }
        if (BuilderGraphReject::isEpochingToolNode (node))
        {
            if (paramIndex == BuilderGraphReject::epochTminParamIndex)
                return "tmin";
            if (paramIndex == BuilderGraphReject::epochTmaxParamIndex)
                return "tmax";
            if (paramIndex == BuilderGraphReject::epochBaselineToggleParamIndex)
                return "at create";
            if (paramIndex == BuilderGraphReject::epochBaselineBminParamIndex)
                return "bmin";
            if (paramIndex == BuilderGraphReject::epochBaselineBmaxParamIndex)
                return "bmax";
            if (paramIndex == BuilderGraphReject::epochRejectByAnnotationParamIndex)
                return "drop bad";
            if (paramIndex == BuilderGraphReject::epochEventRepeatedParamIndex)
                return "dup events";
        }
        if (BuilderGraphMl::cardKind (node) == BuilderGraphMl::CardKind::labelExtractor)
        {
            if (BuilderGraphMl::paramIsLabelExtractorAddClassRow (node, paramIndex))
                return {};
            if (BuilderGraphMl::paramIsLabelExtractorCutoffRow (node, paramIndex))
                return "Cutoff";
            return BuilderGraphMl::paramLabel (node, paramIndex);
        }
        if (BuilderGraphReject::isAutoRejectToolNode (node))
        {
            if (paramIndex == BuilderGraphReject::autoRejectConsensusParamIndex)
                return "consensus";
            if (paramIndex == BuilderGraphReject::autoRejectInterpolateParamIndex)
                return "interpolate";
            if (paramIndex == BuilderGraphReject::autoRejectCvParamIndex)
                return "cv folds";
            if (paramIndex == BuilderGraphReject::autoRejectNInterpolateParamIndex)
                return "n_interp";
            if (paramIndex == BuilderGraphReject::autoRejectModeParamIndex)
                return "mode";
        }
        if (BuilderGraphReject::isMneThresholdRejectToolNode (node))
        {
            if (paramIndex == BuilderGraphReject::mnePeakEegParamIndex)
                return "peak eeg";
            if (paramIndex == BuilderGraphReject::mnePeakEogParamIndex)
                return "peak eog";
            if (paramIndex == BuilderGraphReject::mneFlatEegParamIndex)
                return "flat eeg";
            if (paramIndex == BuilderGraphReject::mneFlatEogParamIndex)
                return "flat eog";
            if (paramIndex == BuilderGraphReject::mneThresholdTargetParamIndex)
                return "target";
        }
        if (BuilderGraph::isEventsReadToolNode (node))
        {
            if (paramIndex == BuilderGraphEvents::eventsImportParamIndex)
                return "import";
        }
        if (BuilderGraph::isCspToolNode (node))
        {
            if (paramIndex == BuilderGraph::cspActiveParamIndex)
                return BuilderStrings::cspLabelActive();
            if (paramIndex == BuilderGraph::cspNComponentsParamIndex)
                return BuilderStrings::cspLabelNComponents();
            if (paramIndex == BuilderGraph::cspCovarianceParamIndex)
                return BuilderStrings::cspLabelCovariance();
            if (paramIndex == BuilderGraph::cspShrinkageParamIndex)
                return BuilderStrings::cspLabelShrinkage();
            if (paramIndex == BuilderGraph::cspCovEstParamIndex)
                return BuilderStrings::cspLabelCovEst();
            if (paramIndex == BuilderGraph::cspLogParamIndex)
                return BuilderStrings::cspLabelLog();
            if (paramIndex == BuilderGraph::cspNormTraceParamIndex)
                return BuilderStrings::cspLabelNormTrace();
            if (paramIndex == BuilderGraph::cspEpochLenParamIndex)
                return BuilderStrings::cspLabelEpochLen();
            if (paramIndex == BuilderGraph::cspOverlapParamIndex)
                return BuilderStrings::cspLabelOverlap();
            if (paramIndex == BuilderGraph::cspLabelModeParamIndex)
                return BuilderStrings::cspLabelLabels();
            if (paramIndex == BuilderGraph::cspClassTagsParamIndex)
                return BuilderStrings::cspLabelClassTags();
            if (paramIndex == BuilderGraph::cspCompOrderParamIndex)
                return BuilderStrings::cspLabelCompOrder();
        }
        return notchParamLabelForIndex (paramIndex, key);
    };

    auto drawParamPill = [&] (const BuilderGraph::Node& node, int paramIndex,
                              const juce::String& key, const juce::String& value)
    {
        drawParamRowLabel (node, paramIndex, key.toLowerCase());
        drawParamValueBox (node, paramIndex, value);
    };

    auto drawPortDot = [&] (int x, int y, bool active, juce::Colour accent)
    {
        const float cx = (float) x;
        const float cy = (float) y;
        const float outer = portRadius + portHaloRadius;
        g.setColour (cardBg);
        g.fillEllipse (cx - outer, cy - outer, outer * 2.0f, outer * 2.0f);
        g.setColour (juce::Colours::white);
        g.fillEllipse (cx - portRadius, cy - portRadius, portRadius * 2.0f, portRadius * 2.0f);
        if (active)
        {
            g.setColour (accent);
            g.fillEllipse (cx - portRadius + 1.0f, cy - portRadius + 1.0f,
                           (portRadius - 1.0f) * 2.0f, (portRadius - 1.0f) * 2.0f);
        }
        else
        {
            g.setColour (portIdle);
            g.fillEllipse (cx - portRadius + 1.5f, cy - portRadius + 1.5f,
                           (portRadius - 1.5f) * 2.0f, (portRadius - 1.5f) * 2.0f);
        }
    };

    auto drawPortLabel = [&] (int x, int y, const juce::String& text, bool onRight, int labelW = 28)
    {
        g.setFont (juce::FontOptions (10.0f, juce::Font::plain));
        g.setColour (labelCol);
        const int labelH = 12;
        const int gap = 10;
        const int lx = onRight ? (x - labelW - gap) : (x + (int) portRadius + gap);
        g.drawText (text, lx, y - labelH / 2, labelW, labelH, onRight ? juce::Justification::centredRight
                                                                         : juce::Justification::centredLeft,
                    true);
    };

    auto isLeftRoundedEegCard = [&] (const BuilderGraph::Node& node) -> bool
    {
        return BuilderGraph::isPipelineSourceNode (node);
    };

    auto addCardShapePath = [&] (juce::Path& p, juce::Rectangle<float> r, const BuilderGraph::Node& node)
    {
        if (isLeftRoundedEegCard (node))
        {
            p.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), r.getHeight(),
                                   cornerRadius, cornerRadius,
                                   true, false, true, false);
            return;
        }
        p.addRoundedRectangle (r, cornerRadius);
    };

    auto addHeaderShapePath = [&] (juce::Path& p, juce::Rectangle<float> card, juce::Rectangle<float> headerRow,
                                   const BuilderGraph::Node& node, bool collapsed)
    {
        if (collapsed)
        {
            addCardShapePath (p, card, node);
            return;
        }

        if (isLeftRoundedEegCard (node))
        {
            p.addRoundedRectangle (headerRow.getX(), headerRow.getY(), headerRow.getWidth(), headerRow.getHeight(),
                                   cornerRadius, cornerRadius,
                                   true, false, false, false);
            return;
        }

        p.addRoundedRectangle (headerRow.getX(), headerRow.getY(), headerRow.getWidth(), headerRow.getHeight(),
                               cornerRadius, cornerRadius, true, true, false, false);
    };

    auto addFooterShapePath = [&] (juce::Path& p, juce::Rectangle<float> footerRow, const BuilderGraph::Node& node)
    {
        if (isLeftRoundedEegCard (node))
        {
            p.addRoundedRectangle (footerRow.getX(),
                                   footerRow.getY(),
                                   footerRow.getWidth(),
                                   footerRow.getHeight(),
                                   cornerRadius,
                                   cornerRadius,
                                   false,
                                   false,
                                   true,
                                   false);
            return;
        }

        p.addRoundedRectangle (footerRow.getX(),
                               footerRow.getY(),
                               footerRow.getWidth(),
                               footerRow.getHeight(),
                               cornerRadius,
                               cornerRadius,
                               false,
                               false,
                               true,
                               true);
    };

    auto drawHeaderBand = [&] (const BuilderGraph::Node& node, juce::Rectangle<float> card, juce::Colour accent, bool collapsed)
    {
        const juce::Rectangle<float> headerRow (card.getX(), card.getY(), card.getWidth(), (float) headerH);
        juce::Path headerPath;
        addHeaderShapePath (headerPath, card, headerRow, node, collapsed);
        g.setColour (accent);
        g.fillPath (headerPath);
        return headerRow;
    };

    auto drawFooterBand = [&] (const BuilderGraph::Node& node, juce::Rectangle<float> card, juce::Colour accent)
    {
        const juce::Rectangle<float> footerRow (card.getX(), card.getBottom() - (float) footerH, card.getWidth(), (float) footerH);
        juce::Path footerPath;
        addFooterShapePath (footerPath, footerRow, node);
        g.setColour (accent);
        g.fillPath (footerPath);
    };

    auto drawHeaderLabel = [&] (juce::Rectangle<float> headerRow, const juce::String& displayTitle, bool collapsed)
    {
        const float chevronSize = (float) BuilderGraph::collapseChevronSize;
        const juce::Rectangle<float> chevronBounds (headerRow.getX() + 6.0f,
                                                     headerRow.getCentreY() - chevronSize * 0.5f,
                                                     chevronSize, chevronSize);
        const float titleRightPad = (float) BuilderGraph::outPortLaneWidth;
        const juce::Rectangle<float> titleArea (chevronBounds.getRight() + 5.0f, headerRow.getY(),
                                                headerRow.getWidth() - chevronBounds.getWidth() - titleRightPad,
                                                headerRow.getHeight());
        const juce::Font headerFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.setFont (headerFont);
        g.setColour (juce::Colours::white);
        drawChevron (g, chevronBounds, collapsed, juce::Colours::white);
        g.drawText (displayTitle, titleArea, juce::Justification::centredLeft, true);
    };

    auto drawCrate = [&] (const BuilderGraph::Node& node,
                          const std::vector<std::pair<juce::String, juce::String>>& params,
                          bool isDragging)
    {
        const int cardH = BuilderGraph::cardHeightForNode (node, resolveRec (ctx, node));
        const juce::Point<int> pos = node.position;
        const bool inPipeline = graph.isNodeInPipeline (node);
        const bool bypassed = node.bypassed;
        const bool isSelected = (ctx.selectedNodeId == node.id);
        const juce::Colour accent = BuilderGraph::accentColourForNode (node);
        const juce::Colour bodyBg = BuilderGraph::cardBgColourForNode (node);
        const auto card = juce::Rectangle<float> ((float) pos.x, (float) pos.y, (float) cardW, (float) cardH);

        juce::String displayTitle = headerTitleForNode (ctx, node);
        if (displayTitle.length() > 34)
            displayTitle = displayTitle.substring (0, 31) + "...";

        if (isDragging)
        {
            g.setColour (juce::Colours::black.withAlpha (0.35f));
            juce::Path shadowPath;
            addCardShapePath (shadowPath, card.translated (2.0f, 3.0f), node);
            g.fillPath (shadowPath);
        }

        if (node.collapsed)
        {
            juce::Colour headerAccent = accent;
            if (bypassed)
                headerAccent = accent.overlaidWith (juce::Colours::black.withAlpha (0.55f));
            const auto headerRow = drawHeaderBand (node, card, headerAccent, true);
            drawHeaderLabel (headerRow, displayTitle, true);
        }
        else
        {
            const float bodyAlpha = bypassed ? 0.35f : (inPipeline ? 1.0f : 0.42f);
            if (! inPipeline || bypassed)
            {
                g.saveState();
                g.setOpacity (bodyAlpha);
            }

            g.setColour (bodyBg);
            juce::Path cardBodyPath;
            addCardShapePath (cardBodyPath, card, node);
            g.fillPath (cardBodyPath);

            if (BuilderGraph::isEventsReadToolNode (node) && BuilderGraphEvents::hasImportConfirmation (node))
            {
                const auto banner = BuilderGraphEvents::statusBannerBounds (node).toFloat();
                g.setColour (juce::Colour (0xff1e3a28));
                g.fillRoundedRectangle (banner, 4.0f);
                g.setColour (juce::Colour (0xff6ecf8a).withAlpha (0.9f));
                g.drawRoundedRectangle (banner, 4.0f, 1.0f);
                g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
                g.setColour (juce::Colour (0xffb8f0c8));
                g.drawText (BuilderGraphEvents::importConfirmationText (node),
                            banner.reduced (4.0f, 1.0f),
                            juce::Justification::centred,
                            true);
            }

            if (BuilderGraph::isEventMapperToolNode (node) && BuilderGraphEventMapper::hasStatusBanner (node))
            {
                const auto banner = BuilderGraphEventMapper::statusBannerBounds (node).toFloat();
                g.setColour (juce::Colour (0xff1e2a3a));
                g.fillRoundedRectangle (banner, 4.0f);
                g.setColour (juce::Colour (0xff6ea8cf).withAlpha (0.9f));
                g.drawRoundedRectangle (banner, 4.0f, 1.0f);
                g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
                g.setColour (juce::Colour (0xffb8d8f0));
                g.drawText (BuilderGraphEventMapper::statusBannerText (node),
                            banner.reduced (4.0f, 1.0f),
                            juce::Justification::centred,
                            true);
            }

            if (BuilderGraph::isLatencyShifterToolNode (node) && BuilderGraphLatencyShifter::hasStatusBanner (node))
            {
                const auto banner = BuilderGraphLatencyShifter::statusBannerBounds (node).toFloat();
                g.setColour (juce::Colour (0xff2a2830));
                g.fillRoundedRectangle (banner, 4.0f);
                g.setColour (juce::Colour (0xffb89a6a).withAlpha (0.9f));
                g.drawRoundedRectangle (banner, 4.0f, 1.0f);
                g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
                g.setColour (juce::Colour (0xfff0d8b8));
                g.drawText (BuilderGraphLatencyShifter::statusBannerText (node),
                            banner.reduced (4.0f, 1.0f),
                            juce::Justification::centred,
                            true);
            }

            if (BuilderGraph::isLatencyShifterToolNode (node) && BuilderGraphLatencyShifter::visualizeOpen (node))
            {
                const auto plotR = BuilderGraphLatencyShifter::timelinePlotAreaBounds (node).toFloat();
                drawCardPlotArea (node, plotR, "Run or Show preview");
            }

            if (BuilderGraph::isBehavioralLinkerToolNode (node) && BuilderGraphBehavioralLinker::hasStatusBanner (node))
            {
                const auto banner = BuilderGraphBehavioralLinker::statusBannerBounds (node).toFloat();
                g.setColour (juce::Colour (0xff2a1e3a));
                g.fillRoundedRectangle (banner, 4.0f);
                g.setColour (juce::Colour (0xffa86ecf).withAlpha (0.9f));
                g.drawRoundedRectangle (banner, 4.0f, 1.0f);
                g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
                g.setColour (juce::Colour (0xffe8b8f0));
                g.drawText (BuilderGraphBehavioralLinker::statusBannerText (node),
                            banner.reduced (4.0f, 1.0f),
                            juce::Justification::centred,
                            true);
            }

            if ((BuilderGraphSvm::isSvmToolNode (node) || BuilderGraphSvm::isSvmTrainToolNode (node)
                 || BuilderGraphRiemann::isRiemannClassifierToolNode (node)
                 || BuilderGraphMl::isMlPipelineNode (node))
                 && (BuilderGraphSvm::hasStatusBanner (node) || BuilderGraphMl::hasStatusBanner (node)
                     || BuilderGraphRiemann::hasStatusBanner (node)))
            {
                const auto banner = BuilderGraphMl::isMlPipelineNode (node)
                                        ? BuilderGraphMl::statusBannerBounds (node).toFloat()
                                        : (BuilderGraphRiemann::isRiemannClassifierToolNode (node)
                                               ? BuilderGraphRiemann::statusBannerBounds (node).toFloat()
                                               : BuilderGraphSvm::statusBannerBounds (node).toFloat());
                const bool isErr = node.rejectLastError.isNotEmpty();
                const bool isWarn = ! isErr && node.mlRunWarning && BuilderGraphMl::isMlPipelineNode (node);
                if (isErr)
                    g.setColour (juce::Colour (0xffc04040));
                else if (isWarn)
                    g.setColour (juce::Colour (0xff4a4020));
                else
                    g.setColour (accent.withAlpha (0.25f));
                g.fillRoundedRectangle (banner, 4.0f);
                g.setFont (paramFont);
                const auto bannerText = BuilderGraphMl::isMlPipelineNode (node)
                                            ? BuilderGraphMl::statusBannerText (node)
                                            : (BuilderGraphRiemann::isRiemannClassifierToolNode (node)
                                                   ? BuilderGraphRiemann::statusBannerText (node)
                                                   : BuilderGraphSvm::statusBannerText (node));
                g.setColour (isErr ? juce::Colour (0xfff0b8b8)
                                   : (isWarn ? juce::Colour (0xfff0d080) : labelCol));
                g.drawText (bannerText,
                            banner.reduced (6.0f, 2.0f),
                            juce::Justification::centredLeft,
                            true);
            }

            if (BuilderGraphDl::isDlHistoryMonitorToolNode (node))
            {
                const auto stopR = BuilderGraphDl::stopButtonBounds (node).toFloat();
                g.setColour (juce::Colour (0xff4a2828));
                g.fillRoundedRectangle (stopR, 5.0f);
                g.setColour (juce::Colour (0xffe08080));
                g.drawRoundedRectangle (stopR, 5.0f, 1.0f);
                g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
                g.setColour (juce::Colour (0xfff0c0c0));
                g.drawText ("Stop training", stopR, juce::Justification::centred, true);
            }

            if (BuilderGraphDl::isDlPipelineNode (node) && ! BuilderGraphDl::isDlHistoryMonitorToolNode (node)
                && ! BuilderGraphDl::isDlEvalMonitorToolNode (node)
                && BuilderGraphDl::hasStatusBanner (node))
            {
                const auto banner = BuilderGraphDl::statusBannerBounds (node).toFloat();
                const bool isErr = node.mlLastSampleCount == -2;
                const bool isWarn = ! isErr && node.mlRunWarning;
                if (isErr)
                    g.setColour (juce::Colour (0xff3a2020));
                else if (isWarn)
                    g.setColour (juce::Colour (0xff4a4020));
                else
                    g.setColour (accent.withAlpha (0.25f));
                g.fillRoundedRectangle (banner, 4.0f);
                g.setColour (isErr ? juce::Colour (0xffe8a0a0)
                                   : (isWarn ? juce::Colour (0xfff0d080) : labelCol));
                g.setFont (paramFont);
                g.drawText (BuilderGraphDl::statusBannerText (node),
                            banner.reduced (6.0f, 2.0f),
                            juce::Justification::centredLeft,
                            true);
            }

            if (BuilderGraphReject::isRejectPipelineToolNode (node) && BuilderGraphReject::hasStatusBanner (node))
            {
                const auto banner = BuilderGraphReject::statusBannerBounds (node).toFloat();
                const bool isErr = node.rejectLastError.isNotEmpty();
                g.setColour (isErr ? juce::Colour (0xff3a2020) : juce::Colour (0xff3a2828));
                g.fillRoundedRectangle (banner, 4.0f);
                g.setColour (isErr ? juce::Colour (0xffcf6e6e) : juce::Colour (0xffcf8a6e));
                g.drawRoundedRectangle (banner, 4.0f, 1.0f);
                g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
                g.setColour (isErr ? juce::Colour (0xfff0b8b8) : juce::Colour (0xfff0d0b8));
                g.drawText (BuilderGraphReject::statusBannerText (node),
                            banner.reduced (4.0f, 1.0f),
                            juce::Justification::centred,
                            true);
            }

            if (BuilderGraph::isBehavioralLinkerToolNode (node) && BuilderGraphBehavioralLinker::visualizeOpen (node))
            {
                const auto plotR = BuilderGraphBehavioralLinker::previewPlotAreaBounds (node).toFloat();
                drawCardPlotArea (node, plotR, "Run pipeline or Show rule plot");
            }

            if (BuilderGraph::isEventMapperToolNode (node) && BuilderGraphEventMapper::visualizeOpen (node))
            {
                const auto plotR = BuilderGraphEventMapper::sanityPlotAreaBounds (node).toFloat();
                drawCardPlotArea (node, plotR, "Click Visualize — needs markers on EEG");
            }

            const bool paintManifestParams = BuilderCardRenderer::nodeUsesManifestParams (node);
            const std::vector<BuilderCardRenderer::ParamRow> manifestPaintRows =
                paintManifestParams ? BuilderCardRenderer::paramRowsForNode (node)
                                    : std::vector<BuilderCardRenderer::ParamRow>{};

            for (size_t pi = 0; pi < params.size(); ++pi)
            {
                const auto& kv = params[pi];
                const int paramIndex = (int) pi;

                if (paintManifestParams)
                {
                    if (paramIndex < 0 || paramIndex >= (int) manifestPaintRows.size())
                        continue;

                    const auto& mrow = manifestPaintRows[(size_t) paramIndex];
                    const juce::String rowLabel = mrow.label.isNotEmpty() ? mrow.label : mrow.paramKey;

                    if (BuilderCardRenderer::manifestParamIsToggle (mrow))
                        drawSpatialToggle (node, paramIndex, rowLabel,
                                           BuilderCardRenderer::manifestParamValueIsOn (mrow),
                                           BuilderCardRenderer::toggleBounds (node, paramIndex));
                    else if (BuilderCardRenderer::manifestParamIsDropdown (mrow))
                        drawParamDropdown (node, paramIndex, rowLabel, mrow.value);
                    else
                        drawParamStepper (node, paramIndex, rowLabel, mrow.value, false);
                    continue;
                }

                if (BuilderGraph::isNotchToolNode (node))
                {
                    const juce::String rowLabel = notchParamLabelForIndex (paramIndex, kv.first);
                    if (paramIndex == 0)
                        drawParamPill (node, paramIndex, kv.first, kv.second);
                    else if (BuilderGraph::notchParamIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else if (kv.first.equalsIgnoreCase ("cutoff") || kv.first.equalsIgnoreCase ("harmonics")
                             || kv.first.equalsIgnoreCase ("bande") || kv.first.equalsIgnoreCase ("q")
                             || kv.first.equalsIgnoreCase ("phase"))
                    {
                        const bool appendX = kv.first.equalsIgnoreCase ("harmonics");
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, appendX);
                    }
                    else
                        drawParamPill (node, paramIndex, kv.first, kv.second);
                }
                else if (BuilderGraph::isCarToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    const bool on = kv.second.equalsIgnoreCase (BuilderStrings::carOn());
                    if (BuilderGraph::carParamIsToggle (paramIndex))
                        drawCarToggle (node, paramIndex, rowLabel, on);
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraph::isCsdToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    const bool on = kv.second.equalsIgnoreCase (BuilderStrings::csdOn());
                    if (BuilderGraph::csdParamIsToggle (paramIndex))
                        drawSpatialToggle (node, paramIndex, rowLabel, on,
                                           BuilderGraph::csdToggleBounds (node, paramIndex));
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraph::isCspToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    const bool on = kv.second.equalsIgnoreCase (BuilderStrings::cspOn());
                    if (BuilderGraph::cspParamIsToggle (paramIndex))
                        drawSpatialToggle (node, paramIndex, rowLabel, on,
                                           BuilderGraph::cspToggleBounds (node, paramIndex));
                    else if (BuilderGraph::cspParamIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraph::isConfusionMatrixMonitorToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphConfusionMatrixMonitor::paramIsLinkStatus (paramIndex))
                        drawParamLinkStatus (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphConfusionMatrixMonitor::paramIsSlider (paramIndex))
                        drawParamSlider (node, paramIndex, rowLabel,
                                         BuilderGraphConfusionMatrixMonitor::sliderNormalised (node),
                                         kv.second,
                                         BuilderGraphMl::targetWireColour());
                    else if (BuilderGraphConfusionMatrixMonitor::paramIsToggle (paramIndex))
                        drawSpatialToggle (node, paramIndex, rowLabel, kv.second.equalsIgnoreCase ("Show"),
                                           BuilderGraphConfusionMatrixMonitor::toggleBounds (node, paramIndex));
                }
                else if (BuilderGraphGraphStructureViewer::isGraphStructureViewerToolNode (node))
                {
                    const juce::String rowLabel = BuilderGraphGraphStructureViewer::paramLabel (paramIndex);
                    if (paramIndex == 3)
                        drawParamLinkStatus (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphGraphStructureViewer::paramIsSlider (paramIndex))
                        drawParamSlider (node, paramIndex, rowLabel,
                                         BuilderGraphGraphStructureViewer::sliderNormalised (node, paramIndex),
                                         kv.second,
                                         BuilderGraphGnnPorts::graphWireColour());
                    else if (BuilderGraphGraphStructureViewer::paramIsToggle (paramIndex))
                        drawSpatialToggle (node, paramIndex, rowLabel, kv.second.equalsIgnoreCase ("On"),
                                           BuilderGraphGraphStructureViewer::toggleBounds (node, paramIndex));
                    else if (BuilderGraphGraphStructureViewer::paramIsCycle (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                }
                else if (BuilderGraphAutoencoder::isAutoencoderArchitectureToolNode (node))
                {
                    const juce::String rowLabel = BuilderGraphAutoencoder::paramLabel (paramIndex);
                    if (BuilderGraphAutoencoder::paramSliderEnabled (paramIndex))
                        drawParamSlider (node, paramIndex, rowLabel,
                                         BuilderGraphAutoencoder::sliderNormalised (node, paramIndex),
                                         kv.second,
                                         BuilderGraphSvm::modelWireColour());
                    else if (BuilderGraphAutoencoder::paramIsToggle (paramIndex))
                        drawSpatialToggle (node, paramIndex, rowLabel, kv.second.equalsIgnoreCase ("On"),
                                           BuilderGraph::paramControlBounds (node, paramIndex));
                    else if (BuilderGraphAutoencoder::paramIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                }
                else if (BuilderGraphReconMonitor::isSignalReconstructionMonitorToolNode (node))
                {
                    const juce::String rowLabel = BuilderGraphReconMonitor::paramLabel (paramIndex);
                    if (BuilderGraphReconMonitor::paramIsLinkStatus (paramIndex))
                        drawParamLinkStatus (node, paramIndex, rowLabel.isNotEmpty() ? rowLabel : kv.first, kv.second);
                    else if (BuilderGraphReconMonitor::paramIsCycle (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel.isNotEmpty() ? rowLabel : kv.first, kv.second);
                }
                else if (BuilderGraphLatentExplorer::isLatentSpaceExplorerToolNode (node))
                {
                    const juce::String rowLabel = kv.first;
                    if (BuilderGraphLatentExplorer::paramIsLinkStatus (node, paramIndex))
                        drawParamLinkStatus (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphLatentExplorer::paramIsCycle (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                }
                else if (BuilderGraphSpikeEncoder::isSpikeEncoderToolNode (node))
                {
                    const juce::String rowLabel = BuilderGraphSpikeEncoder::paramLabel (paramIndex);
                    if (BuilderGraphSpikeEncoder::paramSliderEnabled (paramIndex))
                        drawParamSlider (node, paramIndex, rowLabel,
                                         BuilderGraphSpikeEncoder::sliderNormalised (node, paramIndex),
                                         kv.second, BuilderGraphSpikesPorts::spikesWireColour());
                    else if (BuilderGraphSpikeEncoder::paramIsCycle (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                }
                else if (BuilderGraphSnn::isSnnArchitectureToolNode (node))
                {
                    const juce::String rowLabel = BuilderGraphSnn::paramLabel (paramIndex);
                    if (BuilderGraphSnn::paramSliderEnabled (paramIndex))
                        drawParamSlider (node, paramIndex, rowLabel,
                                         BuilderGraphSnn::sliderNormalised (node, paramIndex),
                                         kv.second, BuilderGraphSvm::modelWireColour());
                    else if (BuilderGraphSnn::paramIsToggle (paramIndex))
                        drawSpatialToggle (node, paramIndex, rowLabel, kv.second.containsIgnoreCase ("Soft"),
                                           BuilderGraph::paramControlBounds (node, paramIndex));
                    else if (BuilderGraphSnn::paramIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                }
                else if (BuilderGraphDomainSplitter::isDomainSplitterToolNode (node))
                {
                    const juce::String rowLabel = BuilderGraphDomainSplitter::paramLabel (paramIndex);
                    if (BuilderGraphDomainSplitter::paramSliderEnabled (paramIndex))
                        drawParamSlider (node, paramIndex, rowLabel,
                                         BuilderGraphDomainSplitter::sliderNormalised (node, paramIndex),
                                         kv.second, BuilderGraphDomainPorts::targetDomainWireColour());
                    else if (BuilderGraphDomainSplitter::paramIsCycle (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                }
                else if (BuilderGraphTransferLearning::isTransferLearningArchitectureToolNode (node))
                {
                    const juce::String rowLabel = BuilderGraphTransferLearning::paramLabel (paramIndex);
                    if (BuilderGraphTransferLearning::paramIsCycle (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                }
                else if (BuilderGraphDomainAlignmentMonitor::isDomainAlignmentMonitorToolNode (node))
                {
                    const juce::String rowLabel = kv.first;
                    if (BuilderGraphDomainAlignmentMonitor::paramIsLinkStatus (node, paramIndex))
                        drawParamLinkStatus (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphDomainAlignmentMonitor::paramIsToggle (paramIndex))
                        drawSpatialToggle (node, paramIndex, rowLabel, kv.second.containsIgnoreCase ("Domain"),
                                           BuilderGraph::paramControlBounds (node, paramIndex));
                    else if (BuilderGraphDomainAlignmentMonitor::paramIsCycle (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                }
                else if (BuilderGraphGenerativeArchitecture::isGenerativeArchitectureToolNode (node))
                {
                    const juce::String rowLabel = BuilderGraphGenerativeArchitecture::paramLabel (paramIndex);
                    if (BuilderGraphGenerativeArchitecture::paramIsToggle (paramIndex))
                        drawSpatialToggle (node, paramIndex, rowLabel, kv.second.containsIgnoreCase ("On"),
                                           BuilderGraph::paramControlBounds (node, paramIndex));
                    else if (BuilderGraphGenerativeArchitecture::paramSliderEnabled (paramIndex))
                        drawParamSlider (node, paramIndex, rowLabel,
                                         BuilderGraphGenerativeArchitecture::sliderNormalised (node, paramIndex),
                                         kv.second, juce::Colour (0xffffd54f));
                    else if (BuilderGraphGenerativeArchitecture::paramIsCycle (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                }
                else if (BuilderGraphAdversarialFit::isAdversarialFitToolNode (node))
                {
                    const juce::String rowLabel = BuilderGraphAdversarialFit::paramLabel (paramIndex);
                    if (BuilderGraphAdversarialFit::paramSliderEnabled (paramIndex))
                        drawParamSlider (node, paramIndex, rowLabel,
                                         BuilderGraphAdversarialFit::sliderNormalised (node, paramIndex),
                                         kv.second, juce::Colour (0xffffd54f));
                }
                else if (BuilderGraphSyntheticInjector::isSyntheticInjectorToolNode (node))
                {
                    const juce::String rowLabel = BuilderGraphSyntheticInjector::paramLabel (paramIndex);
                    if (BuilderGraphSyntheticInjector::paramIsToggle (paramIndex))
                        drawSpatialToggle (node, paramIndex, rowLabel, kv.second.containsIgnoreCase ("On"),
                                           BuilderGraph::paramControlBounds (node, paramIndex));
                    else if (BuilderGraphSyntheticInjector::paramSliderEnabled (paramIndex))
                        drawParamSlider (node, paramIndex, rowLabel,
                                         BuilderGraphSyntheticInjector::sliderNormalised (node, paramIndex),
                                         kv.second, BuilderGraphSyntheticPorts::syntheticWireColour());
                    else if (BuilderGraphSyntheticInjector::paramIsTextField (paramIndex))
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphSyntheticInspector::isSyntheticInspectorToolNode (node))
                {
                    const juce::String rowLabel = kv.first;
                    if (BuilderGraphSyntheticInspector::paramIsLinkStatus (node, paramIndex))
                        drawParamLinkStatus (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphSyntheticInspector::paramIsCycle (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphSyntheticInspector::paramIsButton (paramIndex))
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphFilterBankExtractor::isFilterBankExtractorToolNode (node))
                {
                    const juce::String rowLabel = BuilderGraphFilterBankExtractor::paramLabel (paramIndex);
                    if (BuilderGraphFilterBankExtractor::paramIsTextField (paramIndex))
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                    else if (BuilderGraphFilterBankExtractor::paramIsCycle (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphFilterBankExtractor::paramSliderEnabled (paramIndex))
                        drawParamSlider (node, paramIndex, rowLabel,
                                         BuilderGraphFilterBankExtractor::sliderNormalised (node, paramIndex),
                                         kv.second, BuilderGraphMl::dataWireColour());
                }
                else if (BuilderGraphFbcspClassifier::isFbcspClassifierToolNode (node))
                {
                    const juce::String rowLabel = BuilderGraphFbcspClassifier::paramLabel (paramIndex);
                    if (BuilderGraphFbcspClassifier::paramIsCycle (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphFbcspClassifier::paramSliderEnabled (paramIndex))
                        drawParamSlider (node, paramIndex, rowLabel,
                                         BuilderGraphFbcspClassifier::sliderNormalised (node, paramIndex),
                                         kv.second, BuilderGraphRiemann::modelWireColour());
                }
                else if (BuilderGraphFbcspSelectionViewer::isFbcspSelectionViewerToolNode (node))
                {
                    const juce::String rowLabel = kv.first;
                    if (BuilderGraphFbcspSelectionViewer::paramIsLinkStatus (node, paramIndex))
                        drawParamLinkStatus (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphFbcspSelectionViewer::paramIsCycle (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                }
                else if (BuilderGraphXdawnSpatialFilter::isXdawnSpatialFilterToolNode (node))
                {
                    const juce::String rowLabel = BuilderGraphXdawnSpatialFilter::paramLabel (paramIndex);
                    if (BuilderGraphXdawnSpatialFilter::paramIsCycle (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphXdawnSpatialFilter::paramSliderEnabled (paramIndex))
                        drawParamSlider (node, paramIndex, rowLabel,
                                         BuilderGraphXdawnSpatialFilter::sliderNormalised (node, paramIndex),
                                         kv.second, BuilderGraphMl::dataWireColour());
                }
                else if (BuilderGraphXdawnClassifier::isXdawnClassifierToolNode (node))
                {
                    const juce::String rowLabel = BuilderGraphXdawnClassifier::paramLabel (paramIndex);
                    if (BuilderGraphXdawnClassifier::paramIsCycle (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                }
                else if (BuilderGraphXdawnErpViewer::isXdawnErpViewerToolNode (node))
                {
                    const juce::String rowLabel = kv.first;
                    if (BuilderGraphXdawnErpViewer::paramIsLinkStatus (node, paramIndex))
                        drawParamLinkStatus (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphXdawnErpViewer::paramIsToggle (paramIndex))
                        drawSpatialToggle (node, paramIndex, rowLabel, kv.second.containsIgnoreCase ("On"),
                                           BuilderGraph::paramControlBounds (node, paramIndex));
                    else if (BuilderGraphXdawnErpViewer::paramIsCycle (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                }
                else if (BuilderGraphSnnRasterMonitor::isSnnRasterMonitorToolNode (node))
                {
                    const juce::String rowLabel = kv.first;
                    if (BuilderGraphSnnRasterMonitor::paramIsLinkStatus (node, paramIndex))
                        drawParamLinkStatus (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphSnnRasterMonitor::paramIsToggle (paramIndex))
                        drawSpatialToggle (node, paramIndex, rowLabel, kv.second.containsIgnoreCase ("Membrane"),
                                           BuilderGraph::paramControlBounds (node, paramIndex));
                    else if (BuilderGraphSnnRasterMonitor::paramIsCycle (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                }
                else if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphMlModelInspector::paramIsLinkStatus (node, paramIndex))
                        drawParamLinkStatus (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphMlModelInspector::paramIsToggle (node, paramIndex))
                        drawSpatialToggle (node, paramIndex, rowLabel, kv.second.equalsIgnoreCase ("Play"),
                                           BuilderGraph::paramControlBounds (node, paramIndex));
                    else if (BuilderGraphMlModelInspector::paramIsSlider (node, paramIndex))
                    {
                        const bool enabled = BuilderGraphMlModelInspector::paramSliderEnabled (node, paramIndex);
                        drawParamSlider (node, paramIndex, rowLabel,
                                         BuilderGraphMlModelInspector::sliderNormalised (node, paramIndex),
                                         kv.second,
                                         enabled ? BuilderGraphSvm::modelWireColour()
                                                 : juce::Colour (0xff505058));
                    }
                }
                else if (BuilderGraph::isClassificationReportMonitorToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphClassificationReportMonitor::paramIsLinkStatus (paramIndex))
                        drawParamLinkStatus (node, paramIndex, rowLabel, kv.second);
                }
                else if (BuilderGraph::isRocAucMonitorToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphRocAucMonitor::paramIsLinkStatus (paramIndex))
                        drawParamLinkStatus (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphRocAucMonitor::paramIsToggle (paramIndex))
                        drawSpatialToggle (node, paramIndex, rowLabel, kv.second.equalsIgnoreCase ("On"),
                                           BuilderGraphRocAucMonitor::toggleBounds (node, paramIndex));
                    else if (BuilderGraphRocAucMonitor::paramIsCycle (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                }
                else if (BuilderGraphMl::isMlPipelineNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphMl::paramIsLinkStatus (node, paramIndex))
                        drawParamLinkStatus (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphMl::paramIsSlider (node, paramIndex))
                        drawParamSlider (node, paramIndex, rowLabel,
                                         BuilderGraphMl::sliderNormalised (node, paramIndex),
                                         BuilderGraphMl::sliderDisplayValue (node, paramIndex),
                                         BuilderGraphMl::dataWireColour());
                    else if (BuilderGraphMl::paramIsToggle (node, paramIndex))
                        drawSpatialToggle (node, paramIndex, rowLabel, kv.second.equalsIgnoreCase ("On"),
                                           BuilderGraphMl::mlToggleBounds (node, paramIndex));
                    else if (BuilderGraphMl::paramIsLabelExtractorAddClassRow (node, paramIndex))
                    {
                        auto addR = BuilderGraphMl::labelExtractorAddRowBounds (node).toFloat();
                        const juce::Colour addBg (0xff404248);
                        g.setColour (addBg);
                        g.fillRoundedRectangle (addR, 6.0f);
                        g.setColour (pillBorder.withAlpha (0.55f));
                        g.drawRoundedRectangle (addR, 6.0f, 0.7f);

                        const float plusSize = juce::jmin (addR.getHeight() * 0.42f, 11.0f);
                        const auto plusArea = addR.removeFromLeft (addR.getHeight()).reduced (addR.getHeight() * 0.28f);
                        g.setColour (labelCol.withAlpha (0.92f));
                        g.drawLine (plusArea.getCentreX(), plusArea.getCentreY() - plusSize * 0.5f,
                                    plusArea.getCentreX(), plusArea.getCentreY() + plusSize * 0.5f, 1.35f);
                        g.drawLine (plusArea.getCentreX() - plusSize * 0.5f, plusArea.getCentreY(),
                                    plusArea.getCentreX() + plusSize * 0.5f, plusArea.getCentreY(), 1.35f);

                        g.setFont (paramFont);
                        g.setColour (valueCol.withAlpha (0.9f));
                        g.drawText ("add", addR.reduced (6.0f, 0.0f), juce::Justification::centredLeft, true);
                    }
                    else if (BuilderGraphMl::paramIsTextField (node, paramIndex))
                    {
                        drawParamRowLabel (node, paramIndex, rowLabel);
                        drawParamValueBox (node, paramIndex, kv.second);
                        if (BuilderGraphMl::canRemoveLabelExtractorClass (node, paramIndex))
                        {
                            const auto btn = BuilderGraphMl::labelExtractorClassRemoveButtonBounds (node, paramIndex)
                                                 .toFloat();
                            g.setColour (juce::Colour (0xff3a3d44));
                            g.fillEllipse (btn);
                            g.setColour (pillBorder.withAlpha (0.75f));
                            g.drawEllipse (btn, 0.65f);
                            const float arm = btn.getWidth() * 0.19f;
                            const float cx = btn.getCentreX();
                            const float cy = btn.getCentreY();
                            g.setColour (labelCol.withAlpha (0.88f));
                            g.drawLine (cx - arm, cy - arm, cx + arm, cy + arm, 1.25f);
                            g.drawLine (cx + arm, cy - arm, cx - arm, cy + arm, 1.25f);
                        }
                    }
                    else if (BuilderGraphMl::paramIsDropdown (node, paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphSvm::isSvmToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphSvm::paramIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphSvm::paramIsSlider (paramIndex))
                        drawParamSlider (node, paramIndex, rowLabel, BuilderGraphSvm::sliderNormalised (node),
                                         juce::String (BuilderGraphSvm::penaltyC (node), 1),
                                         BuilderGraphSvm::modelWireColour());
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphRiemann::isRiemannClassifierToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphRiemann::paramIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphRiemannManifold::isRiemannManifoldMonitorToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphRiemannManifold::paramIsDropdown (node, paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphRiemannManifold::paramIsToggle (node, paramIndex))
                        drawSpatialToggle (node, paramIndex, rowLabel, kv.second.equalsIgnoreCase ("On"),
                                           BuilderGraph::paramControlBounds (node, paramIndex));
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphGnn::isGraphAdjacencyBuilderToolNode (node))
                {
                    const juce::String rowLabel = BuilderGraphGnn::graphAdjacencyParamLabel (paramIndex);
                    if (BuilderGraphGnn::graphAdjacencyParamIsSlider (paramIndex))
                        drawParamSlider (node, paramIndex, rowLabel,
                                         BuilderGraphGnn::graphAdjacencySliderNormalised (node, paramIndex),
                                         kv.second,
                                         BuilderGraphGnnPorts::graphWireColour());
                    else if (BuilderGraphGnn::graphAdjacencyParamIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                }
                else if (BuilderGraphGnn::isGnnArchitectureToolNode (node))
                {
                    const juce::String rowLabel = BuilderGraphGnn::gnnArchitectureParamLabel (paramIndex);
                    if (BuilderGraphGnn::gnnArchitectureParamIsSlider (paramIndex))
                        drawParamSlider (node, paramIndex, rowLabel,
                                         BuilderGraphGnn::gnnArchitectureSliderNormalised (node, paramIndex),
                                         kv.second,
                                         BuilderGraphGnnPorts::graphWireColour());
                    else if (BuilderGraphGnn::gnnArchitectureParamIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                }
                else if (BuilderGraphGnn::isGnnBrainMonitorToolNode (node))
                {
                    const juce::String rowLabel = BuilderGraphGnn::gnnBrainMonitorParamLabel (paramIndex);
                    if (BuilderGraphGnn::gnnBrainMonitorParamIsToggle (paramIndex))
                        drawSpatialToggle (node, paramIndex, rowLabel,
                                           kv.second.equalsIgnoreCase ("Play"),
                                           BuilderGraphGnn::gnnBrainMonitorToggleBounds (node, paramIndex));
                    else if (BuilderGraphGnn::gnnBrainMonitorParamIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else if (paramIndex >= BuilderGraphGnn::gnnMonModelLinkParamIndex)
                        drawParamLinkStatus (node, paramIndex, rowLabel, kv.second);
                }
                else if (BuilderGraphEegNet::isEegNetToolNode (node))
                {
                    const juce::String rowLabel = BuilderGraphEegNet::paramLabel (paramIndex);
                    if (BuilderGraphEegNet::paramIsSlider (paramIndex))
                        drawParamSlider (node, paramIndex, rowLabel.isNotEmpty() ? rowLabel : kv.first,
                                         BuilderGraphEegNet::sliderNormalised (node, paramIndex),
                                         kv.second,
                                         BuilderGraphDl::dataWireColour());
                }
                else if (BuilderGraphDeepConvNet::isDeepConvNetToolNode (node))
                {
                    const juce::String rowLabel = BuilderGraphDeepConvNet::paramLabel (paramIndex);
                    if (BuilderGraphDeepConvNet::paramIsSlider (paramIndex))
                        drawParamSlider (node, paramIndex, rowLabel.isNotEmpty() ? rowLabel : kv.first,
                                         BuilderGraphDeepConvNet::sliderNormalised (node, paramIndex),
                                         kv.second,
                                         BuilderGraphDl::dataWireColour());
                    else if (BuilderGraphDeepConvNet::paramIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                }
                else if (BuilderGraphShallowConvNet::isShallowConvNetToolNode (node))
                {
                    const juce::String rowLabel = BuilderGraphShallowConvNet::paramLabel (paramIndex);
                    if (BuilderGraphShallowConvNet::paramIsSlider (paramIndex))
                        drawParamSlider (node, paramIndex, rowLabel.isNotEmpty() ? rowLabel : kv.first,
                                         BuilderGraphShallowConvNet::sliderNormalised (node, paramIndex),
                                         kv.second,
                                         BuilderGraphDl::dataWireColour());
                }
                else if (BuilderGraphEegTcNet::isEegTcNetToolNode (node))
                {
                    const juce::String rowLabel = BuilderGraphEegTcNet::paramLabel (paramIndex);
                    if (BuilderGraphEegTcNet::paramIsSlider (paramIndex))
                        drawParamSlider (node, paramIndex, rowLabel.isNotEmpty() ? rowLabel : kv.first,
                                         BuilderGraphEegTcNet::sliderNormalised (node, paramIndex),
                                         kv.second,
                                         BuilderGraphDl::dataWireColour());
                    else if (BuilderGraphEegTcNet::paramIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphEegTcNet::paramIsToggle (paramIndex))
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphEegConformer::isEegConformerToolNode (node))
                {
                    const juce::String rowLabel = BuilderGraphEegConformer::paramLabel (paramIndex);
                    if (BuilderGraphEegConformer::paramIsSlider (paramIndex))
                        drawParamSlider (node, paramIndex, rowLabel.isNotEmpty() ? rowLabel : kv.first,
                                         BuilderGraphEegConformer::sliderNormalised (node, paramIndex),
                                         kv.second,
                                         BuilderGraphDl::dataWireColour());
                }
                else if (BuilderGraphTSCeption::isTSCeptionToolNode (node))
                {
                    const juce::String rowLabel = BuilderGraphTSCeption::paramLabel (paramIndex);
                    if (BuilderGraphTSCeption::paramIsSlider (paramIndex))
                        drawParamSlider (node, paramIndex, rowLabel.isNotEmpty() ? rowLabel : kv.first,
                                         BuilderGraphTSCeption::sliderNormalised (node, paramIndex),
                                         kv.second,
                                         BuilderGraphDl::dataWireColour());
                }
                else if (BuilderGraphEegTransformer::isEegTransformerToolNode (node))
                {
                    const juce::String rowLabel = BuilderGraphEegTransformer::paramLabel (paramIndex);
                    if (BuilderGraphEegTransformer::paramIsSlider (paramIndex))
                        drawParamSlider (node, paramIndex, rowLabel.isNotEmpty() ? rowLabel : kv.first,
                                         BuilderGraphEegTransformer::sliderNormalised (node, paramIndex),
                                         kv.second,
                                         BuilderGraphDl::dataWireColour());
                    else if (BuilderGraphEegTransformer::paramIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                }
                else if (BuilderGraphDl::isDlHistoryMonitorToolNode (node)
                         || BuilderGraphDl::isDlEvalMonitorToolNode (node))
                {
                    const juce::String rowLabel = BuilderGraphDl::paramLabel (node, paramIndex);
                    if (BuilderGraphDl::paramIsLinkStatus (node, paramIndex))
                        drawParamLinkStatus (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphDl::paramIsSlider (node, paramIndex))
                        drawParamSlider (node, paramIndex, rowLabel,
                                         BuilderGraphDl::sliderNormalised (node, paramIndex),
                                         BuilderGraphDl::sliderDisplayValue (node, paramIndex),
                                         BuilderGraphDl::historyWireColour());
                    else if (BuilderGraphDl::paramIsToggle (node, paramIndex))
                        drawSpatialToggle (node, paramIndex, rowLabel, kv.second.equalsIgnoreCase ("On")
                                                                  || kv.second.equalsIgnoreCase ("Show"),
                                           BuilderGraph::paramControlBounds (node, paramIndex));
                    else if (BuilderGraphDl::paramIsDropdown (node, paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                }
                else if (BuilderGraphDl::isDlPipelineNode (node))
                {
                    const juce::String rowLabel = BuilderGraphDl::paramLabel (node, paramIndex);
                    if (BuilderGraphDl::paramIsSlider (node, paramIndex))
                        drawParamSlider (node, paramIndex, rowLabel.isNotEmpty() ? rowLabel : kv.first,
                                         BuilderGraphDl::sliderNormalised (node, paramIndex),
                                         BuilderGraphDl::sliderDisplayValue (node, paramIndex),
                                         BuilderGraphDl::dataWireColour());
                    else if (BuilderGraphDl::paramIsLinkStatus (node, paramIndex))
                        drawParamLinkStatus (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphDl::paramIsReadOnlyInfo (node, paramIndex))
                    {
                        drawParamRowLabel (node, paramIndex, rowLabel);
                        drawParamValueBox (node, paramIndex, kv.second);
                    }
                    else if (BuilderGraphDl::paramIsToggle (node, paramIndex))
                        drawSpatialToggle (node, paramIndex, rowLabel, kv.second.equalsIgnoreCase ("On"),
                                           BuilderGraph::paramControlBounds (node, paramIndex));
                    else if (BuilderGraphDl::paramIsDropdown (node, paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                }
                else if (BuilderGraphIca::isIcaToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    const bool on = kv.second.equalsIgnoreCase (BuilderStrings::icaOn());
                    if (BuilderGraphIca::paramIsToggle (paramIndex))
                        drawSpatialToggle (node, paramIndex, rowLabel, on,
                                           BuilderGraphIca::toggleBounds (node, paramIndex));
                    else if (BuilderGraphIca::paramIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphViewerInspect::isDualPortInspectMonitor (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphViewerInspectMonitor::paramIsDropdown (node, paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphPsd::isPsdMonitorToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    const bool on = kv.second.equalsIgnoreCase (BuilderStrings::psdOn());
                    if (BuilderGraphPsd::paramIsToggle (paramIndex))
                        drawSpatialToggle (node, paramIndex, rowLabel, on,
                                           BuilderGraphPsd::toggleBounds (node, paramIndex));
                    else if (BuilderGraphPsd::paramIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphErp::isErpMonitorToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    const bool on = kv.second.equalsIgnoreCase (BuilderStrings::erpOn());
                    if (BuilderGraphErp::paramIsToggle (paramIndex))
                        drawSpatialToggle (node, paramIndex, rowLabel, on,
                                           BuilderGraphErp::toggleBounds (node, paramIndex));
                    else if (BuilderGraphErp::paramIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphTrialMap::isTrialMapMonitorToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    const bool on = kv.second.equalsIgnoreCase (BuilderStrings::trialMapOn());
                    if (BuilderGraphTrialMap::paramIsToggle (paramIndex))
                        drawSpatialToggle (node, paramIndex, rowLabel, on,
                                           BuilderGraphTrialMap::toggleBounds (node, paramIndex));
                    else if (BuilderGraphTrialMap::paramIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphEpochingMonitor::isEpochingMonitorToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    const bool on = kv.second.equalsIgnoreCase (BuilderStrings::trialMapOn());
                    if (BuilderGraphEpochingMonitor::paramIsToggle (paramIndex))
                        drawSpatialToggle (node, paramIndex, rowLabel, on,
                                           BuilderGraphEpochingMonitor::toggleBounds (node, paramIndex));
                    else if (BuilderGraphEpochingMonitor::paramIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphAutoRejectMonitor::isAutoRejectLogMonitorToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    const bool on = kv.second.equalsIgnoreCase (BuilderStrings::trialMapOn());
                    if (BuilderGraphAutoRejectMonitor::paramIsToggle (paramIndex))
                        drawSpatialToggle (node, paramIndex, rowLabel, on,
                                           BuilderGraphAutoRejectMonitor::toggleBounds (node, paramIndex));
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphMneThresholdMonitor::isMneThresholdMonitorToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphMneThresholdMonitor::paramIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphAveragingMonitor::isAveragingJointMonitorToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphAveragingMonitor::paramIsToggle (paramIndex))
                    {
                        const bool on = kv.second.equalsIgnoreCase ("On");
                        drawSpatialToggle (node, paramIndex, rowLabel, on,
                                           BuilderGraphAveragingMonitor::toggleBounds (node, paramIndex));
                    }
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphChannelMathMonitor::isChannelMathJointMonitorToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphChannelMathMonitor::paramIsToggle (paramIndex))
                    {
                        const bool on = kv.second.equalsIgnoreCase ("On");
                        drawSpatialToggle (node, paramIndex, rowLabel, on,
                                           BuilderGraphChannelMathMonitor::toggleBounds (node, paramIndex));
                    }
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphPsdWelchMonitor::isPsdWelchPlotMonitorToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphPsdWelchMonitor::paramIsToggle (paramIndex))
                    {
                        const bool on = kv.second.equalsIgnoreCase ("On");
                        drawSpatialToggle (node, paramIndex, rowLabel, on,
                                           BuilderGraphPsdWelchMonitor::toggleBounds (node, paramIndex));
                    }
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphMorletTfrMonitor::isMorletTfrHeatmapMonitorToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphMorletTfrMonitor::paramIsToggle (paramIndex))
                    {
                        const bool on = kv.second.equalsIgnoreCase ("On");
                        drawSpatialToggle (node, paramIndex, rowLabel, on,
                                           BuilderGraphMorletTfrMonitor::toggleBounds (node, paramIndex));
                    }
                    else if (BuilderGraphMorletTfrMonitor::paramIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphResampleMonitor::isResampleSummaryMonitorToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphResampleMonitor::paramIsToggle (paramIndex))
                    {
                        const bool on = kv.second.equalsIgnoreCase ("On");
                        drawSpatialToggle (node, paramIndex, rowLabel, on,
                                           BuilderGraphResampleMonitor::toggleBounds (node, paramIndex));
                    }
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphDropChannelsMonitor::isDropChannelsSummaryMonitorToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphDropChannelsMonitor::paramIsToggle (paramIndex))
                    {
                        const bool on = kv.second.equalsIgnoreCase ("On");
                        drawSpatialToggle (node, paramIndex, rowLabel, on,
                                           BuilderGraphDropChannelsMonitor::toggleBounds (node, paramIndex));
                    }
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphExportMonitor::isExportSummaryMonitorToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphExportMonitor::paramIsToggle (paramIndex))
                    {
                        const bool on = kv.second.equalsIgnoreCase ("On");
                        drawSpatialToggle (node, paramIndex, rowLabel, on,
                                           BuilderGraphExportMonitor::toggleBounds (node, paramIndex));
                    }
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphManualInterpolationMonitor::isManualInterpolationTopoMonitorToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphManualInterpolationMonitor::paramIsToggle (paramIndex))
                    {
                        const bool on = kv.second.equalsIgnoreCase ("On");
                        drawSpatialToggle (node, paramIndex, rowLabel, on,
                                           BuilderGraphManualInterpolationMonitor::toggleBounds (node, paramIndex));
                    }
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphBasicStatsMonitor::isBasicStatsReportMonitorToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphBasicStatsMonitor::paramIsToggle (paramIndex))
                    {
                        const bool on = kv.second.equalsIgnoreCase ("On");
                        drawSpatialToggle (node, paramIndex, rowLabel, on,
                                           BuilderGraphBasicStatsMonitor::toggleBounds (node, paramIndex));
                    }
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphFunctionalConnectivityMonitor::isFunctionalConnectivityMatrixMonitorToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphFunctionalConnectivityMonitor::paramIsSlider (node, paramIndex))
                        drawParamSlider (node, paramIndex, rowLabel,
                                         BuilderGraphFunctionalConnectivityMonitor::thresholdSliderNormalised (node),
                                         kv.second,
                                         BuilderGraphDl::dataWireColour());
                    else if (BuilderGraphFunctionalConnectivityMonitor::paramIsToggle (paramIndex))
                    {
                        const bool on = kv.second.equalsIgnoreCase ("On")
                                          || kv.second.equalsIgnoreCase ("viridis");
                        drawSpatialToggle (node, paramIndex, rowLabel, on,
                                           BuilderGraphFunctionalConnectivityMonitor::toggleBounds (node, paramIndex));
                    }
                    else if (BuilderGraphFunctionalConnectivityMonitor::paramIsDropdown (node, paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphBaselineMonitor::isBaselineCorrectionSummaryMonitorToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphBaselineMonitor::paramIsToggle (paramIndex))
                    {
                        const bool on = kv.second.equalsIgnoreCase ("On");
                        drawSpatialToggle (node, paramIndex, rowLabel, on,
                                           BuilderGraphBaselineMonitor::toggleBounds (node, paramIndex));
                    }
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphForwardModelMonitor::isForwardModelSummaryMonitorToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphForwardModelMonitor::paramIsToggle (paramIndex))
                    {
                        const bool on = kv.second.equalsIgnoreCase ("On");
                        drawSpatialToggle (node, paramIndex, rowLabel, on,
                                           BuilderGraphForwardModelMonitor::toggleBounds (node, paramIndex));
                    }
                    else if (BuilderGraphForwardModelMonitor::paramIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphSourceEstimateMonitor::isSourceEstimateBrainMonitorToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphSourceEstimateMonitor::paramIsToggle (paramIndex))
                    {
                        const bool on = kv.second.equalsIgnoreCase ("On");
                        drawSpatialToggle (node, paramIndex, rowLabel, on,
                                           BuilderGraphSourceEstimateMonitor::toggleBounds (node, paramIndex));
                    }
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphConcatenateMonitor::isConcatenateSummaryMonitorToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphConcatenateMonitor::paramIsToggle (paramIndex))
                    {
                        const bool on = kv.second.equalsIgnoreCase ("On");
                        drawSpatialToggle (node, paramIndex, rowLabel, on,
                                           BuilderGraphConcatenateMonitor::toggleBounds (node, paramIndex));
                    }
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraphScatter::isScatterMonitorToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    const bool on = kv.second.equalsIgnoreCase (BuilderStrings::scatterOn());
                    if (BuilderGraphScatter::paramIsToggle (paramIndex))
                        drawSpatialToggle (node, paramIndex, rowLabel, on,
                                           BuilderGraphScatter::toggleBounds (node, paramIndex));
                    else if (BuilderGraphScatter::paramIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraph::isEventsReadToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphEvents::paramIsImportButton (paramIndex))
                    {
                        drawParamRowLabel (node, paramIndex, rowLabel.toLowerCase());
                        const auto control = paramControlArea (node, paramIndex);
                        g.setColour (accent.withAlpha (0.35f));
                        g.fillRoundedRectangle (control, 5.0f);
                        g.setColour (accent);
                        g.drawRoundedRectangle (control, 5.0f, 1.0f);
                        g.setColour (juce::Colours::white);
                        g.setFont (paramFont);
                        g.drawText (kv.second, control, juce::Justification::centred, true);
                    }
                    else
                        drawParamPill (node, paramIndex, rowLabel, kv.second);
                }
                else if (BuilderGraph::isLatencyShifterToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphLatencyShifter::paramIsVisualizeButton (paramIndex))
                    {
                        drawParamRowLabel (node, paramIndex, rowLabel.toLowerCase());
                        const auto control = paramControlArea (node, paramIndex);
                        g.setColour (accent.withAlpha (0.35f));
                        g.fillRoundedRectangle (control, 5.0f);
                        g.setColour (accent);
                        g.drawRoundedRectangle (control, 5.0f, 1.0f);
                        g.setColour (juce::Colours::white);
                        g.setFont (paramFont);
                        g.drawText (kv.second, control, juce::Justification::centred, true);
                    }
                    else if (BuilderGraphLatencyShifter::paramIsTargetDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphLatencyShifter::paramIsOffsetStepper (paramIndex))
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                    else
                        drawParamPill (node, paramIndex, rowLabel, kv.second);
                }
                else if (BuilderGraph::isEventMapperToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphEventMapper::paramIsUnmappedToggle (paramIndex))
                    {
                        const bool keep = kv.second.containsIgnoreCase ("Keep");
                        drawCarToggle (node, paramIndex, rowLabel, keep);
                    }
                    else if (BuilderGraphEventMapper::paramIsEditButton (paramIndex)
                             || BuilderGraphEventMapper::paramIsVisualizeButton (paramIndex))
                    {
                        drawParamRowLabel (node, paramIndex, rowLabel.toLowerCase());
                        const auto control = paramControlArea (node, paramIndex);
                        g.setColour (accent.withAlpha (0.35f));
                        g.fillRoundedRectangle (control, 5.0f);
                        g.setColour (accent);
                        g.drawRoundedRectangle (control, 5.0f, 1.0f);
                        g.setColour (juce::Colours::white);
                        g.setFont (paramFont);
                        g.drawText (kv.second, control, juce::Justification::centred, true);
                    }
                    else
                        drawParamPill (node, paramIndex, rowLabel, kv.second);
                }
                else if (BuilderGraphReject::isRejectPipelineToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphReject::epochingParamIsToggle (node, paramIndex)
                        || BuilderGraphReject::autoRejectParamIsInterpolateToggle (node, paramIndex)
                        || (BuilderGraphAveraging::isAveragingToolNode (node)
                            && BuilderGraphAveraging::paramIsToggle (paramIndex))
                        || (BuilderGraphChannelMath::isChannelMathToolNode (node)
                            && BuilderGraphChannelMath::paramIsToggle (paramIndex))
                        || (BuilderGraphPsdWelch::isPsdWelchToolNode (node)
                            && BuilderGraphPsdWelch::paramIsToggle (paramIndex))
                        || (BuilderGraphMorletTfr::isMorletTfrToolNode (node)
                            && BuilderGraphMorletTfr::paramIsToggle (paramIndex))
                        || (BuilderGraphResample::isResampleToolNode (node)
                            && BuilderGraphResample::paramIsToggle (paramIndex))
                        || (BuilderGraphDropChannels::isDropChannelsToolNode (node)
                            && BuilderGraphDropChannels::paramIsToggle (paramIndex))
                        || (BuilderGraphManualInterpolation::isManualInterpolationToolNode (node)
                            && BuilderGraphManualInterpolation::paramIsToggle (paramIndex))
                        || (BuilderGraphBasicStats::isBasicStatsTtestToolNode (node)
                            && BuilderGraphBasicStats::paramIsToggle (paramIndex))
                        || (BuilderGraphFunctionalConnectivity::isFunctionalConnectivityToolNode (node)
                            && BuilderGraphFunctionalConnectivity::paramIsToggle (paramIndex))
                        || (BuilderGraphBaseline::isBaselineCorrectionToolNode (node)
                            && BuilderGraphBaseline::paramIsToggle (paramIndex))
                        || (BuilderGraphForwardModel::isForwardModelToolNode (node)
                            && BuilderGraphForwardModel::paramIsToggle (paramIndex))
                        || (BuilderGraphSourceEstimate::isSourceEstimateToolNode (node)
                            && BuilderGraphSourceEstimate::paramIsToggle (paramIndex))
                        || (BuilderGraphConcatenate::isConcatenateEpochsToolNode (node)
                            && BuilderGraphConcatenate::paramIsToggle (paramIndex))
                        || (BuilderGraphClusterPermutation::isClusterPermutationToolNode (node)
                            && BuilderGraphClusterPermutation::paramIsToggle (paramIndex)))
                    {
                        const bool on = kv.second.equalsIgnoreCase ("On")
                                         || kv.second.containsIgnoreCase ("On (");
                        drawCarToggle (node, paramIndex, rowLabel, on);
                    }
                    else if (BuilderGraphReject::isMneThresholdRejectToolNode (node)
                             && paramIndex == BuilderGraphReject::mneThresholdTargetParamIndex)
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphReject::autoRejectParamIsDropdown (node, paramIndex)
                             || BuilderGraphReject::epochingParamIsDropdown (node, paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphResample::isResampleToolNode (node)
                             && BuilderGraphResample::paramIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphDropChannels::isDropChannelsToolNode (node)
                             && (BuilderGraphDropChannels::paramIsDropdown (paramIndex)
                                 || BuilderGraphDropChannels::paramIsChannelPicker (paramIndex)))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphManualInterpolation::isManualInterpolationToolNode (node)
                             && BuilderGraphManualInterpolation::paramIsChannelPicker (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphBasicStats::isBasicStatsTtestToolNode (node)
                             && BuilderGraphBasicStats::paramIsChannelPicker (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphFunctionalConnectivity::isFunctionalConnectivityToolNode (node)
                             && BuilderGraphFunctionalConnectivity::paramIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphBasicStats::isBasicStatsTtestToolNode (node)
                             && paramIndex == BuilderGraphBasicStats::bsTypeParamIndex)
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphForwardModel::isForwardModelToolNode (node)
                             && BuilderGraphForwardModel::paramIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphSourceEstimate::isSourceEstimateToolNode (node)
                             && BuilderGraphSourceEstimate::paramIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphSourceEstimate::isSourceEstimateToolNode (node)
                             && paramIndex == BuilderGraphSourceEstimate::seSnrParamIndex)
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                    else if (BuilderGraphConcatenate::isConcatenateEpochsToolNode (node)
                             && BuilderGraphConcatenate::paramIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphConcatenate::isConcatenateEpochsToolNode (node)
                             && (kv.first.equalsIgnoreCase ("IN A") || kv.first.equalsIgnoreCase ("IN B")))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphClusterPermutation::isClusterPermutationToolNode (node)
                             && (kv.first.equalsIgnoreCase ("IN A") || kv.first.equalsIgnoreCase ("IN B")))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphExportData::isExportDataToolNode (node)
                             && BuilderGraphExportData::paramIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphExportData::isExportDataToolNode (node)
                             && BuilderGraphExportData::paramIsBrowseButton (paramIndex))
                    {
                        drawParamRowLabel (node, paramIndex, rowLabel.toLowerCase());
                        const auto control = paramControlArea (node, paramIndex);
                        g.setColour (accent.withAlpha (0.35f));
                        g.fillRoundedRectangle (control, 5.0f);
                        g.setColour (accent);
                        g.drawRoundedRectangle (control, 5.0f, 1.0f);
                        g.setColour (juce::Colours::white);
                        g.setFont (paramFont);
                        g.drawText (kv.second, control, juce::Justification::centred, true);
                    }
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraph::isBehavioralLinkerToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    if (BuilderGraphBehavioralLinker::paramIsPreviewButton (paramIndex))
                    {
                        drawParamRowLabel (node, paramIndex, rowLabel.toLowerCase());
                        const auto control = paramControlArea (node, paramIndex);
                        g.setColour (accent.withAlpha (0.35f));
                        g.fillRoundedRectangle (control, 5.0f);
                        g.setColour (accent);
                        g.drawRoundedRectangle (control, 5.0f, 1.0f);
                        g.setColour (juce::Colours::white);
                        g.setFont (paramFont);
                        g.drawText (kv.second, control, juce::Justification::centred, true);
                    }
                    else if (BuilderGraphBehavioralLinker::paramIsToggle (paramIndex))
                    {
                        const bool on = kv.second.equalsIgnoreCase ("On");
                        drawCarToggle (node, paramIndex, rowLabel, on);
                    }
                    else if (BuilderGraphBehavioralLinker::paramIsDropdown (node, paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else if (BuilderGraphBehavioralLinker::paramIsStepper (paramIndex))
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                    else
                        drawParamPill (node, paramIndex, rowLabel, kv.second);
                }
                else if (BuilderGraph::isHighPassToolNode (node)
                         || BuilderGraph::isLowPassToolNode (node)
                         || BuilderGraph::isBandPassToolNode (node)
                         || BuilderGraph::isPolyBandPassToolNode (node))
                {
                    const juce::String rowLabel = builderParamLabelForIndex (node, paramIndex, kv.first);
                    bool isDropdown = false;
                    if (BuilderGraph::isHighPassToolNode (node))
                        isDropdown = BuilderGraph::highPassParamIsDropdown (paramIndex);
                    else if (BuilderGraph::isLowPassToolNode (node))
                        isDropdown = BuilderGraph::lowPassParamIsDropdown (paramIndex);
                    else if (BuilderGraph::isBandPassToolNode (node))
                        isDropdown = BuilderGraph::bandPassParamIsDropdown (paramIndex);
                    else
                        isDropdown = BuilderGraph::polyBandPassParamIsDropdown (paramIndex);

                    if (BuilderGraph::isPolyBandPassToolNode (node)
                        && BuilderGraph::polyBandPassIsBandRowParam (paramIndex))
                    {
                        drawPolyBandPassRow (node, paramIndex, rowLabel);
                    }
                    else if (isDropdown)
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else
                        drawParamStepper (node, paramIndex, rowLabel, kv.second, false);
                }
                else if (BuilderGraph::isDatasetNode (node))
                {
                    const juce::String rowLabel = kv.first;
                    if (BuilderGraphDataset::paramIsDropdown (paramIndex))
                        drawParamDropdown (node, paramIndex, rowLabel, kv.second);
                    else
                        drawParamPill (node, paramIndex, rowLabel, kv.second);
                }
                else
                    drawParamStepper (node, paramIndex, kv.first, kv.second, false);
            }

            if (BuilderGraph::isUniversalEmbeddedMonitorPlotNode (node))
            {
                const auto plotR = BuilderGraph::viewerPlotAreaBounds (node).toFloat();
                drawCardPlotArea (node, plotR, monitorPlotPlaceholder (ctx.graph, node));
            }
            else
            {
                const auto plotBounds = BuilderGraph::viewerPlotAreaBounds (node);
                if (plotBounds.getHeight() > 4)
                {
                    const auto plotR = plotBounds.toFloat();
                    drawCardPlotArea (node, plotR, monitorPlotPlaceholder (ctx.graph, node));
                }
            }

            if (! inPipeline || bypassed)
                g.restoreState();

            juce::Colour bandAccent = accent;
            if (bypassed)
                bandAccent = accent.overlaidWith (juce::Colours::black.withAlpha (0.55f));
            const auto headerRow = drawHeaderBand (node, card, bandAccent, false);
            drawHeaderLabel (headerRow, displayTitle, false);
            drawFooterBand (node, card, bandAccent);
        }

        if (! isSelected)
        {
            const float borderAlpha = bypassed ? 0.35f : (inPipeline ? 0.88f : 0.62f);
            const float borderWidth = inPipeline && ! bypassed ? 1.6f : 1.35f;
            g.setColour ((inPipeline && ! bypassed ? borderCol : borderColDim).withAlpha (borderAlpha));
            juce::Path borderPath;
            addCardShapePath (borderPath, card, node);
            g.strokePath (borderPath, juce::PathStrokeType (borderWidth));
        }

        if (bypassed)
        {
            g.setColour (juce::Colour (0xff1a1a1e).withAlpha (0.62f));
            juce::Path bypassPath;
            addCardShapePath (bypassPath, card, node);
            g.fillPath (bypassPath);

            const float fontSize = juce::jlimit (20.0f, 34.0f,
                                                 juce::jmin (card.getWidth() * 0.13f, card.getHeight() * 0.26f));
            g.setFont (juce::FontOptions (fontSize, juce::Font::bold));

            const auto textArea = card.reduced (card.getWidth() * 0.06f, card.getHeight() * 0.08f);
            for (const float dx : { -1.0f, 0.0f, 1.0f })
                for (const float dy : { -1.0f, 0.0f, 1.0f })
                    if (dx != 0.0f || dy != 0.0f)
                    {
                        g.setColour (juce::Colours::black.withAlpha (0.45f));
                        g.drawText ("BYPASS", textArea.translated (dx, dy + 1.0f), juce::Justification::centred, true);
                    }
            g.setColour (juce::Colours::white.withAlpha (0.95f));
            g.drawText ("BYPASS", textArea, juce::Justification::centred, true);
        }
    };

    auto drawCardSelectionOutline = [&] (const BuilderGraph::Node& node)
    {
        const Recording* nodeRec = resolveRec (ctx, node);
        const int cardH = BuilderGraph::cardHeightForNode (node, nodeRec);
        const auto card = juce::Rectangle<float> ((float) node.position.x, (float) node.position.y,
                                                  (float) cardW, (float) cardH);
        constexpr float expand = 2.0f;
        constexpr float stroke = 2.0f;
        const auto outline = card.expanded (expand);
        g.setColour (juce::Colours::white);
        juce::Path outlinePath;
        addCardShapePath (outlinePath, outline, node);
        g.strokePath (outlinePath, juce::PathStrokeType (stroke));
    };

    for (const auto& node : nodes)
    {
        BuilderGraph::Node drawNode = node;
        std::vector<std::pair<juce::String, juce::String>> params;
        if (BuilderGraph::isEventsReadToolNode (node))
            params = BuilderGraphEvents::paramsRows (node, resolveRec (ctx, node));
        else if (BuilderGraph::isEventMapperToolNode (node))
            params = BuilderGraphEventMapper::paramsRows (node);
        else if (BuilderGraph::isLatencyShifterToolNode (node))
            params = BuilderGraphLatencyShifter::paramsRows (node, resolveRec (ctx, node));
        else if (BuilderGraph::isBehavioralLinkerToolNode (node))
            params = BuilderGraphBehavioralLinker::paramsRows (node, resolveRec (ctx, node));
        else if (BuilderGraphMneThresholdMonitor::isMneThresholdMonitorToolNode (node))
        {
            BuilderThresholdMonitorData monData;
            const int viewSrcId = ctx.graph.viewSourceNodeIdForMonitor (node);
            if (viewSrcId >= 0)
                if (const auto* src = ctx.graph.findNode (viewSrcId))
                    if (src->rejectThresholdMonitorJsonPath.isNotEmpty())
                        monData = BuilderThresholdMonitorData::fromJsonFile (
                            juce::File (src->rejectThresholdMonitorJsonPath));
            params = BuilderGraphMneThresholdMonitor::paramsRows (node, monData.valid ? &monData : nullptr);
        }
        else if (BuilderGraphAveragingMonitor::isAveragingJointMonitorToolNode (node))
            params = BuilderGraphAveragingMonitor::paramsRows (node);
        else if (BuilderGraphChannelMathMonitor::isChannelMathJointMonitorToolNode (node))
            params = BuilderGraphChannelMathMonitor::paramsRows (node);
        else if (BuilderGraphPsdWelchMonitor::isPsdWelchPlotMonitorToolNode (node))
            params = BuilderGraphPsdWelchMonitor::paramsRows (node);
        else if (BuilderGraphMorletTfrMonitor::isMorletTfrHeatmapMonitorToolNode (node))
            params = BuilderGraphMorletTfrMonitor::paramsRows (node);
        else if (BuilderGraphResampleMonitor::isResampleSummaryMonitorToolNode (node))
            params = BuilderGraphResampleMonitor::paramsRows (node);
        else if (BuilderGraphDropChannelsMonitor::isDropChannelsSummaryMonitorToolNode (node))
            params = BuilderGraphDropChannelsMonitor::paramsRows (node);
        else if (BuilderGraphExportMonitor::isExportSummaryMonitorToolNode (node))
            params = BuilderGraphExportMonitor::paramsRows (node);
        else if (BuilderGraphManualInterpolationMonitor::isManualInterpolationTopoMonitorToolNode (node))
            params = BuilderGraphManualInterpolationMonitor::paramsRows (node);
        else if (BuilderGraphBasicStatsMonitor::isBasicStatsReportMonitorToolNode (node))
            params = BuilderGraphBasicStatsMonitor::paramsRows (node);
        else if (BuilderGraphFunctionalConnectivityMonitor::isFunctionalConnectivityMatrixMonitorToolNode (node))
            params = BuilderGraphFunctionalConnectivityMonitor::paramsRows (node);
        else if (BuilderGraphBaselineMonitor::isBaselineCorrectionSummaryMonitorToolNode (node))
            params = BuilderGraphBaselineMonitor::paramsRows (node);
        else if (BuilderGraphForwardModelMonitor::isForwardModelSummaryMonitorToolNode (node))
            params = BuilderGraphForwardModelMonitor::paramsRows (node);
        else if (BuilderGraphSourceEstimateMonitor::isSourceEstimateBrainMonitorToolNode (node))
            params = BuilderGraphSourceEstimateMonitor::paramsRows (node);
        else if (BuilderGraphReject::isRejectPipelineToolNode (node)
                 && BuilderGraphForwardModel::isForwardModelToolNode (node))
            params = BuilderGraphForwardModel::paramsRows (node);
        else if (BuilderGraphReject::isRejectPipelineToolNode (node)
                 && BuilderGraphSourceEstimate::isSourceEstimateToolNode (node))
            params = BuilderGraphSourceEstimate::paramsRows (node, &ctx.graph);
        else if (BuilderGraphConcatenateMonitor::isConcatenateSummaryMonitorToolNode (node))
            params = BuilderGraphConcatenateMonitor::paramsRows (node);
        else if (BuilderGraphReject::isRejectPipelineToolNode (node)
                 && BuilderGraphBaseline::isBaselineCorrectionToolNode (node))
            params = BuilderGraphBaseline::paramsRows (node);
        else if (BuilderGraphReject::isRejectPipelineToolNode (node)
                 && BuilderGraphConcatenate::isConcatenateEpochsToolNode (node))
            params = BuilderGraphConcatenate::paramsRows (node, &ctx.graph);
        else if (BuilderGraphReject::isRejectPipelineToolNode (node)
                 && BuilderGraphClusterPermutation::isClusterPermutationToolNode (node))
            params = BuilderGraphClusterPermutation::paramsRows (node, &ctx.graph);
        else if (BuilderGraphReject::isRejectPipelineToolNode (node)
                 && BuilderGraphExportData::isExportDataToolNode (node))
            params = BuilderGraphExportData::paramsRows (node);
        else if (BuilderGraphReject::isRejectPipelineToolNode (node)
                 && BuilderGraphManualInterpolation::isManualInterpolationToolNode (node))
            params = BuilderGraphManualInterpolation::paramsRows (node);
        else if (BuilderGraphReject::isRejectPipelineToolNode (node)
                 && BuilderGraphBasicStats::isBasicStatsTtestToolNode (node))
            params = BuilderGraphBasicStats::paramsRows (node, &ctx.graph);
        else if (BuilderGraphReject::isRejectPipelineToolNode (node)
                 && BuilderGraphFunctionalConnectivity::isFunctionalConnectivityToolNode (node))
            params = BuilderGraphFunctionalConnectivity::paramsRows (node);
        else if (BuilderGraphEpochingMonitor::isEpochingMonitorToolNode (node))
            params = BuilderGraphEpochingMonitor::paramsRows (node, &ctx.graph);
        else if (BuilderGraphAutoRejectMonitor::isAutoRejectLogMonitorToolNode (node))
            params = BuilderGraphAutoRejectMonitor::paramsRows (node);
        else if (BuilderGraphReject::isRejectPipelineToolNode (node))
            params = BuilderGraphReject::paramsRows (node);
        else if (BuilderGraph::isConfusionMatrixMonitorToolNode (node))
            params = BuilderGraphConfusionMatrixMonitor::paramsRows (node);
        else if (BuilderGraph::isRocAucMonitorToolNode (node))
            params = BuilderGraphRocAucMonitor::paramsRows (node);
        else if (BuilderGraphGraphStructureViewer::isGraphStructureViewerToolNode (node))
            params = BuilderGraphGraphStructureViewer::paramsRows (node);
        else if (BuilderGraphAutoencoder::isAutoencoderArchitectureToolNode (node))
            params = BuilderGraphAutoencoder::paramsRows (node);
        else if (BuilderGraphReconMonitor::isSignalReconstructionMonitorToolNode (node))
            params = BuilderGraphReconMonitor::paramsRows (node);
        else if (BuilderGraphLatentExplorer::isLatentSpaceExplorerToolNode (node))
            params = BuilderGraphLatentExplorer::paramsRows (node);
        else if (BuilderGraphSpikeEncoder::isSpikeEncoderToolNode (node))
            params = BuilderGraphSpikeEncoder::paramsRows (node);
        else if (BuilderGraphDomainSplitter::isDomainSplitterToolNode (node))
            params = BuilderGraphDomainSplitter::paramsRows (node);
        else if (BuilderGraphTransferLearning::isTransferLearningArchitectureToolNode (node))
            params = BuilderGraphTransferLearning::paramsRows (node);
        else if (BuilderGraphDomainAlignmentMonitor::isDomainAlignmentMonitorToolNode (node))
            params = BuilderGraphDomainAlignmentMonitor::paramsRows (node);
        else if (BuilderGraphGenerativeArchitecture::isGenerativeArchitectureToolNode (node))
            params = BuilderGraphGenerativeArchitecture::paramsRows (node);
        else if (BuilderGraphAdversarialFit::isAdversarialFitToolNode (node))
            params = BuilderGraphAdversarialFit::paramsRows (node);
        else if (BuilderGraphSyntheticInjector::isSyntheticInjectorToolNode (node))
            params = BuilderGraphSyntheticInjector::paramsRows (node);
        else if (BuilderGraphSyntheticInspector::isSyntheticInspectorToolNode (node))
            params = BuilderGraphSyntheticInspector::paramsRows (node);
        else if (BuilderGraphFilterBankExtractor::isFilterBankExtractorToolNode (node))
            params = BuilderGraphFilterBankExtractor::paramsRows (node);
        else if (BuilderGraphFbcspClassifier::isFbcspClassifierToolNode (node))
            params = BuilderGraphFbcspClassifier::paramsRows (node);
        else if (BuilderGraphFbcspSelectionViewer::isFbcspSelectionViewerToolNode (node))
            params = BuilderGraphFbcspSelectionViewer::paramsRows (node);
        else if (BuilderGraphXdawnSpatialFilter::isXdawnSpatialFilterToolNode (node))
            params = BuilderGraphXdawnSpatialFilter::paramsRows (node);
        else if (BuilderGraphXdawnClassifier::isXdawnClassifierToolNode (node))
            params = BuilderGraphXdawnClassifier::paramsRows (node);
        else if (BuilderGraphXdawnErpViewer::isXdawnErpViewerToolNode (node))
            params = BuilderGraphXdawnErpViewer::paramsRows (node);
        else if (BuilderGraphSnn::isSnnArchitectureToolNode (node))
            params = BuilderGraphSnn::paramsRows (node);
        else if (BuilderGraphSnnRasterMonitor::isSnnRasterMonitorToolNode (node))
            params = BuilderGraphSnnRasterMonitor::paramsRows (node);
        else if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (node))
            params = BuilderGraphMlModelInspector::paramsRows (node);
        else if (BuilderGraphRiemannManifold::isRiemannManifoldMonitorToolNode (node))
            params = BuilderGraphRiemannManifold::paramsRows (node);
        else if (BuilderGraphDl::isDlPipelineNode (node) || BuilderGraphDl::isDlHistoryMonitorToolNode (node)
                 || BuilderGraphDl::isDlEvalMonitorToolNode (node))
            params = BuilderGraphDl::paramsRows (&ctx.graph, node);
        else
            params = BuilderGraph::paramsForNode (node);
        if (node.kind == BuilderGraph::NodeKind::eeg)
        {
            const Recording* nodeRec = resolveRec (ctx, node);
            if (nodeRec != nullptr)
            {
                const juce::String fileLabel = nodeRec->fileName.isEmpty()
                                                   ? "-"
                                                   : (nodeRec->fileName.length() > 18
                                                          ? nodeRec->fileName.substring (0, 15) + "..."
                                                          : nodeRec->fileName);
                const auto& chSrc = nodeRec->originalChannels.empty() ? nodeRec->channels : nodeRec->originalChannels;
                const juce::String chLabel = chSrc.empty() ? "0" : juce::String (chSrc.size());
                const juce::String srLabel = juce::String ((int) nodeRec->sampleRate) + " Hz";
                params = { { "file", fileLabel }, { "channels", chLabel }, { "sample_rate", srLabel } };
                if (drawNode.title.isEmpty() && nodeRec->fileName.isNotEmpty())
                    drawNode.title = nodeRec->fileName;
            }
        }
        else if (node.kind == BuilderGraph::NodeKind::dataset)
        {
            params = BuilderGraphDataset::paramsRows (node);
            if (drawNode.title.isEmpty())
                drawNode.title = node.title.isNotEmpty() ? node.title : "Dataset";
        }
        else
        {
            for (auto& kv : params)
                kv.first = kv.first.toLowerCase();
        }

        drawCrate (drawNode, params, ctx.draggedNodeId == node.id);
    }

    for (const auto& node : nodes)
    {
        const auto accent = categoryAccent (categoryForNode (node));
        const bool inPipeline = graph.isNodeInPipeline (node);
        if (BuilderGraph::usesStandardPipelineOutPort (node))
        {
            const auto outP = outPortFor (node);
            drawPortDot (outP.x, outP.y, inPipeline, accent);
            drawPortLabel (outP.x, outP.y, "OUT", true);
        }

        if (node.kind == BuilderGraph::NodeKind::tool && ! node.collapsed)
        {
            const auto inP = inPortFor (node);
            if (BuilderGraph::hasDualEpochInputs (node))
            {
                const auto inA = BuilderGraph::inPortPosition (node);
                const auto inB = BuilderGraph::in2PortPosition (node);
                const bool connA = node.inputFromNodeId >= 0;
                const bool connB = node.secondInputFromNodeId >= 0;
                juce::Colour accentA = portIdle;
                juce::Colour accentB = portIdle;
                if (connA)
                    if (auto* srcA = graph.findNode (node.inputFromNodeId))
                        accentA = categoryAccent (categoryForNode (*srcA));
                if (connB)
                    if (auto* srcB = graph.findNode (node.secondInputFromNodeId))
                        accentB = categoryAccent (categoryForNode (*srcB));
                drawPortDot (inA.x, inA.y, connA, accentA);
                drawPortLabel (inA.x, inA.y, "A", false);
                drawPortDot (inB.x, inB.y, connB, accentB);
                drawPortLabel (inB.x, inB.y, "B", false);
            }
            else if (! BuilderGraphSvm::isSvmToolNode (node))
            {
                const bool connected = node.inputFromNodeId >= 0;
                juce::Colour inAccent = portIdle;
                if (connected)
                    if (auto* src = graph.findNode (node.inputFromNodeId))
                        inAccent = categoryAccent (categoryForNode (*src));
                drawPortDot (inP.x, inP.y, connected, inAccent);
                drawPortLabel (inP.x, inP.y, "IN", false);
            }
        }

        if (! node.collapsed)
        {
            const bool mlPortBand = BuilderGraph::usesMlPortBand (node, resolveRec (ctx, node));
            const bool viewOutActive = ! mlPortBand && BuilderGraph::canProvideViewOut (node)
                                       && (! BuilderGraph::acceptsViewInput (node));
            if (viewOutActive || BuilderGraph::acceptsViewInput (node))
            {
                const auto vP = BuilderGraph::viewOutPortPosition (node, resolveRec (ctx, node));
                const bool vConnected = BuilderGraph::acceptsViewInput (node)
                                            ? (node.viewInputFromNodeId >= 0)
                                            : false;
                juce::Colour vAccent = juce::Colour (0xff6ec9b8);
                if (BuilderGraph::isSpectrogramMonitorToolNode (node))
                    vAccent = juce::Colour (0xffc9a86e);
                else if (BuilderGraph::isScatterMonitorToolNode (node))
                    vAccent = juce::Colour (0xffc98ed4);
                else if (BuilderGraph::isPsdMonitorToolNode (node))
                    vAccent = juce::Colour (0xff7eb8e8);
                else if (BuilderGraph::isErpMonitorToolNode (node))
                    vAccent = juce::Colour (0xff9ed48a);
                else if (BuilderGraph::isTrialMapMonitorToolNode (node))
                    vAccent = juce::Colour (0xffd48ac9);
                else if (BuilderGraph::isEpochingMonitorToolNode (node))
                    vAccent = juce::Colour (0xff8ac9d4);
                else if (BuilderGraph::isAutoRejectLogMonitorToolNode (node))
                    vAccent = juce::Colour (0xffc9a88a);
                else if (BuilderGraph::isMneThresholdMonitorToolNode (node))
                    vAccent = juce::Colour (0xffa8c97a);
                else if (BuilderGraph::isAveragingJointMonitorToolNode (node))
                    vAccent = juce::Colour (0xff9ed4a8);
                else if (BuilderGraph::isChannelMathJointMonitorToolNode (node))
                    vAccent = juce::Colour (0xffd4a89e);
                else if (BuilderGraph::isPsdWelchPlotMonitorToolNode (node))
                    vAccent = juce::Colour (0xffa89ed4);
                else if (BuilderGraph::isMorletTfrHeatmapMonitorToolNode (node))
                    vAccent = juce::Colour (0xff9ed4c8);
                else if (BuilderGraph::isResampleSummaryMonitorToolNode (node))
                    vAccent = juce::Colour (0xffc8b89e);
                else if (BuilderGraph::isDropChannelsSummaryMonitorToolNode (node))
                    vAccent = juce::Colour (0xffb8a8c9);
                else if (BuilderGraph::isExportSummaryMonitorToolNode (node))
                    vAccent = juce::Colour (0xffc9b8a8);
                else if (BuilderGraph::isManualInterpolationTopoMonitorToolNode (node))
                    vAccent = juce::Colour (0xffd4a89e);
                else if (BuilderGraph::isBasicStatsReportMonitorToolNode (node))
                    vAccent = juce::Colour (0xff9eb8d4);
                else if (BuilderGraph::isFunctionalConnectivityMatrixMonitorToolNode (node))
                    vAccent = juce::Colour (0xff8ed4a8);
                else if (BuilderGraph::isBaselineCorrectionSummaryMonitorToolNode (node))
                    vAccent = juce::Colour (0xffa8b8d4);
                else if (BuilderGraph::isForwardModelSummaryMonitorToolNode (node))
                    vAccent = juce::Colour (0xff9ed4b8);
                else if (BuilderGraph::isSourceEstimateBrainMonitorToolNode (node))
                    vAccent = juce::Colour (0xffd4a89e);
                else if (BuilderGraph::isConcatenateSummaryMonitorToolNode (node))
                    vAccent = juce::Colour (0xffa8c9b8);
                else if (BuilderGraph::isEventsStemMonitorToolNode (node))
                    vAccent = juce::Colour (0xff6ecf8a);
                if (const int viewSrcId = graph.viewSourceNodeIdForMonitor (node); viewSrcId >= 0)
                {
                    if (auto* src = graph.findNode (viewSrcId))
                        vAccent = categoryAccent (categoryForNode (*src));
                }
                drawPortDot (vP.x, vP.y, vConnected || viewOutActive, vAccent);
                drawPortLabel (vP.x, vP.y, "view", false);
            }

            if (mlPortBand)
            {
                for (int dp = 0; dp < BuilderGraph::mlDataOutPortCount (node); ++dp)
                {
                    const auto dP = BuilderGraph::mlDataOutPortPosition (node, dp, resolveRec (ctx, node));
                    const bool linked = [&]
                    {
                        for (const auto& other : nodes)
                            if (other.mlDataInputFromNodeId == node.id
                                && other.mlDataInputSourceOutPort == dp)
                                return true;
                        return false;
                    }();
                    drawPortDot (dP.x, dP.y, linked || true, BuilderGraphMl::dataWireColour());
                    const int labelW = BuilderGraphMl::isMlPipelineNode (node)
                                           && BuilderGraphMl::cardKind (node) == BuilderGraphMl::CardKind::trainTestSplit
                                       ? 30
                                       : 36;
                    drawPortLabel (dP.x, dP.y, BuilderGraph::mlDataOutPortLabel (node, dp), true, labelW);
                }
                for (int tp = 0; tp < BuilderGraph::mlTargetOutPortCount (node); ++tp)
                {
                    const auto tP = BuilderGraph::mlTargetOutPortPosition (node, tp, resolveRec (ctx, node));
                    const bool linked = [&]
                    {
                        for (const auto& other : nodes)
                        {
                            if (other.mlTargetInputFromNodeId == node.id
                                && other.mlTargetInputSourceOutPort == tp)
                                return true;
                            if (other.mlPredInputFromNodeId == node.id
                                && other.mlPredInputSourceOutPort == tp)
                                return true;
                        }
                        return false;
                    }();
                    drawPortDot (tP.x, tP.y, linked || true, BuilderGraphMl::targetWireColour());
                    const int labelW = BuilderGraphMl::isMlPipelineNode (node)
                                           && BuilderGraphMl::cardKind (node) == BuilderGraphMl::CardKind::trainTestSplit
                                       ? 30
                                       : 36;
                    drawPortLabel (tP.x, tP.y, BuilderGraph::mlTargetOutPortLabel (node, tp), true, labelW);
                }
                if (BuilderGraph::acceptsMlDataInput (node))
                {
                    const auto dIn = BuilderGraph::mlDataInPortPosition (node, resolveRec (ctx, node));
                    const bool conn = node.mlDataInputFromNodeId >= 0;
                    const bool blocked = BuilderGraphViewerInspect::isDualPortInspectMonitor (node)
                                         && BuilderGraphViewerInspect::hasModelInput (node);
                    drawPortDot (dIn.x, dIn.y, conn && ! blocked,
                                 conn && ! blocked ? BuilderGraphMl::dataWireColour() : portIdle);
                    drawPortLabel (dIn.x, dIn.y, "DATA", false, 36);
                }
                if (BuilderGraph::acceptsMlPredInput (node))
                {
                    const auto pIn = BuilderGraph::mlPredInPortPosition (node, resolveRec (ctx, node));
                    const bool conn = node.mlPredInputFromNodeId >= 0;
                    drawPortDot (pIn.x, pIn.y, conn, conn ? BuilderGraphMl::targetWireColour() : portIdle);
                    const int predLabelW = BuilderGraph::isMlPredTruthMonitorToolNode (node) ? 44 : 36;
                    drawPortLabel (pIn.x, pIn.y, "PRED", false, predLabelW);
                }
                if (BuilderGraph::acceptsMlTargetInput (node))
                {
                    const auto tIn = BuilderGraph::mlTargetInPortPosition (node, resolveRec (ctx, node));
                    const bool conn = node.mlTargetInputFromNodeId >= 0;
                    drawPortDot (tIn.x, tIn.y, conn, conn ? BuilderGraphMl::targetWireColour() : portIdle);
                    const char* inLab = BuilderGraph::isMlPredTruthMonitorToolNode (node) ? "TRUTH" : "TGT";
                    const int truthLabelW = BuilderGraph::isMlPredTruthMonitorToolNode (node) ? 48 : 36;
                    drawPortLabel (tIn.x, tIn.y, inLab, false, truthLabelW);
                }
                if (BuilderGraph::canEmitMlHistoryOut (node))
                {
                    const auto hP = BuilderGraph::historyOutPortPosition (node, resolveRec (ctx, node));
                    const bool hLinked = [&]
                    {
                        for (const auto& other : nodes)
                            if (other.mlHistoryInputFromNodeId == node.id)
                                return true;
                        return false;
                    }();
                    drawPortDot (hP.x, hP.y, hLinked || true, BuilderGraphDl::historyWireColour());
                    drawPortLabel (hP.x, hP.y, "HIST", true, 36);
                }
                if (BuilderGraph::acceptsMlHistoryInput (node))
                {
                    const auto hIn = BuilderGraph::historyInPortPosition (node, resolveRec (ctx, node));
                    const bool conn = node.mlHistoryInputFromNodeId >= 0;
                    drawPortDot (hIn.x, hIn.y, conn, conn ? BuilderGraphDl::historyWireColour() : portIdle);
                    drawPortLabel (hIn.x, hIn.y, "HIST", false, 36);
                }
                if (BuilderGraph::canEmitMlGraphOut (node))
                {
                    const auto gP = BuilderGraph::mlGraphOutPortPosition (node, resolveRec (ctx, node));
                    const bool gLinked = [&]
                    {
                        for (const auto& other : nodes)
                            if (other.mlGraphInputFromNodeId == node.id)
                                return true;
                        return false;
                    }();
                    drawPortDot (gP.x, gP.y, gLinked || true, BuilderGraphGnnPorts::graphWireColour());
                    drawPortLabel (gP.x, gP.y, "GRAPH", true, 44);
                }
                if (BuilderGraph::acceptsMlGraphInput (node))
                {
                    const auto gIn = BuilderGraph::mlGraphInPortPosition (node, resolveRec (ctx, node));
                    const bool conn = node.mlGraphInputFromNodeId >= 0;
                    drawPortDot (gIn.x, gIn.y, conn, conn ? BuilderGraphGnnPorts::graphWireColour() : portIdle);
                    drawPortLabel (gIn.x, gIn.y, "GRAPH", false, 44);
                }
                if (BuilderGraph::acceptsMlSpikesInput (node))
                {
                    const auto sIn = BuilderGraph::mlSpikesInPortPosition (node, resolveRec (ctx, node));
                    const bool conn = node.mlSpikesInputFromNodeId >= 0;
                    drawPortDot (sIn.x, sIn.y, conn, conn ? BuilderGraphSpikesPorts::spikesWireColour() : portIdle);
                    drawPortLabel (sIn.x, sIn.y, "SPIKES", false, 44);
                }
                if (BuilderGraph::canEmitMlSpikesOut (node))
                {
                    const auto sOut = BuilderGraph::mlSpikesOutPortPosition (node, resolveRec (ctx, node));
                    const bool sLinked = [&]
                    {
                        for (const auto& other : nodes)
                            if (other.mlSpikesInputFromNodeId == node.id)
                                return true;
                        return false;
                    }();
                    drawPortDot (sOut.x, sOut.y, sLinked || true, BuilderGraphSpikesPorts::spikesWireColour());
                    drawPortLabel (sOut.x, sOut.y, "SPIKES", true, 44);
                }
                if (BuilderGraph::canEmitModelOut (node))
                {
                    const auto mP = BuilderGraph::modelOutPortPosition (node, resolveRec (ctx, node));
                    const bool mLinked = [&]
                    {
                        for (const auto& other : nodes)
                            if (other.modelInputFromNodeId == node.id)
                                return true;
                        return false;
                    }();
                    drawPortDot (mP.x, mP.y, mLinked || true, BuilderGraphSvm::modelWireColour());
                    drawPortLabel (mP.x, mP.y, "MODEL", true, 42);
                }
                if (BuilderGraph::acceptsModelInput (node))
                {
                    const auto mIn = BuilderGraph::modelInPortPosition (node, resolveRec (ctx, node));
                    const bool mConn = node.modelInputFromNodeId >= 0;
                    const bool blocked = BuilderGraphViewerInspect::isDualPortInspectMonitor (node)
                                         && BuilderGraphViewerInspect::hasDataInput (node);
                    juce::Colour mAccent = portIdle;
                    if (mConn && ! blocked)
                        mAccent = BuilderGraphSvm::modelWireColour();
                    drawPortDot (mIn.x, mIn.y, mConn && ! blocked, mAccent);
                    drawPortLabel (mIn.x, mIn.y, "MODEL", false, 42);
                }
            }
        }
    }

    if (ctx.pendingModelOutNodeId >= 0)
    {
        if (auto* pending = graph.findNode (ctx.pendingModelOutNodeId))
        {
            const auto mP = BuilderGraph::modelOutPortPosition (*pending, resolveRec (ctx, *pending));
            const float hlRad = portRadius + 3.0f;
            g.setColour (BuilderGraphSvm::modelWireColour().withAlpha (0.35f));
            g.fillEllipse ((float) mP.x - hlRad, (float) mP.y - hlRad, hlRad * 2.0f, hlRad * 2.0f);
            g.setColour (BuilderGraphSvm::modelWireColour().brighter (0.15f));
            g.drawEllipse ((float) mP.x - hlRad, (float) mP.y - hlRad, hlRad * 2.0f, hlRad * 2.0f, 1.2f);
        }
    }

    if (ctx.pendingMlDataOutNodeId >= 0)
    {
        if (auto* pending = graph.findNode (ctx.pendingMlDataOutNodeId))
        {
            const auto dP = BuilderGraph::mlDataOutPortPosition (
                *pending, ctx.pendingMlDataOutPort, resolveRec (ctx, *pending));
            const float hlRad = portRadius + 3.0f;
            g.setColour (BuilderGraphMl::dataWireColour().withAlpha (0.35f));
            g.fillEllipse ((float) dP.x - hlRad, (float) dP.y - hlRad, hlRad * 2.0f, hlRad * 2.0f);
            g.setColour (BuilderGraphMl::dataWireColour().brighter (0.15f));
            g.drawEllipse ((float) dP.x - hlRad, (float) dP.y - hlRad, hlRad * 2.0f, hlRad * 2.0f, 1.2f);
        }
    }

    if (ctx.pendingMlTargetOutNodeId >= 0)
    {
        if (auto* pending = graph.findNode (ctx.pendingMlTargetOutNodeId))
        {
            const auto tP = BuilderGraph::mlTargetOutPortPosition (
                *pending, ctx.pendingMlTargetOutPort, resolveRec (ctx, *pending));
            const float hlRad = portRadius + 3.0f;
            g.setColour (BuilderGraphMl::targetWireColour().withAlpha (0.35f));
            g.fillEllipse ((float) tP.x - hlRad, (float) tP.y - hlRad, hlRad * 2.0f, hlRad * 2.0f);
            g.setColour (BuilderGraphMl::targetWireColour().brighter (0.15f));
            g.drawEllipse ((float) tP.x - hlRad, (float) tP.y - hlRad, hlRad * 2.0f, hlRad * 2.0f, 1.2f);
        }
    }

    if (ctx.pendingMlGraphOutNodeId >= 0)
    {
        if (auto* pending = graph.findNode (ctx.pendingMlGraphOutNodeId))
        {
            const auto gP = BuilderGraph::mlGraphOutPortPosition (*pending, resolveRec (ctx, *pending));
            const float hlRad = portRadius + 3.0f;
            g.setColour (BuilderGraphGnnPorts::graphWireColour().withAlpha (0.35f));
            g.fillEllipse ((float) gP.x - hlRad, (float) gP.y - hlRad, hlRad * 2.0f, hlRad * 2.0f);
            g.setColour (BuilderGraphGnnPorts::graphWireColour().brighter (0.15f));
            g.drawEllipse ((float) gP.x - hlRad, (float) gP.y - hlRad, hlRad * 2.0f, hlRad * 2.0f, 1.2f);
        }
    }

    if (ctx.pendingMlHistoryOutNodeId >= 0)
    {
        if (auto* pending = graph.findNode (ctx.pendingMlHistoryOutNodeId))
        {
            const auto hP = BuilderGraph::historyOutPortPosition (*pending, resolveRec (ctx, *pending));
            const float hlRad = portRadius + 3.0f;
            g.setColour (BuilderGraphDl::historyWireColour().withAlpha (0.35f));
            g.fillEllipse ((float) hP.x - hlRad, (float) hP.y - hlRad, hlRad * 2.0f, hlRad * 2.0f);
            g.setColour (BuilderGraphDl::historyWireColour().brighter (0.15f));
            g.drawEllipse ((float) hP.x - hlRad, (float) hP.y - hlRad, hlRad * 2.0f, hlRad * 2.0f, 1.2f);
        }
    }

    if (ctx.pendingMlSpikesOutNodeId >= 0)
    {
        if (auto* pending = graph.findNode (ctx.pendingMlSpikesOutNodeId))
        {
            const auto sP = BuilderGraph::mlSpikesOutPortPosition (*pending, resolveRec (ctx, *pending));
            const float hlRad = portRadius + 3.0f;
            g.setColour (BuilderGraphSpikesPorts::spikesWireColour().withAlpha (0.35f));
            g.fillEllipse ((float) sP.x - hlRad, (float) sP.y - hlRad, hlRad * 2.0f, hlRad * 2.0f);
            g.setColour (BuilderGraphSpikesPorts::spikesWireColour().brighter (0.15f));
            g.drawEllipse ((float) sP.x - hlRad, (float) sP.y - hlRad, hlRad * 2.0f, hlRad * 2.0f, 1.2f);
        }
    }

    if (ctx.pendingViewOutNodeId >= 0)
    {
        if (auto* pending = graph.findNode (ctx.pendingViewOutNodeId))
        {
            const auto vP = BuilderGraph::viewOutPortPosition (*pending, resolveRec (ctx, *pending));
            const float hlRad = portRadius + 3.0f;
            g.setColour (juce::Colour (0xff6ec9b8).withAlpha (0.35f));
            g.fillEllipse ((float) vP.x - hlRad, (float) vP.y - hlRad, hlRad * 2.0f, hlRad * 2.0f);
            g.setColour (juce::Colour (0xff9be8d8));
            g.drawEllipse ((float) vP.x - hlRad, (float) vP.y - hlRad, hlRad * 2.0f, hlRad * 2.0f, 1.2f);
        }
    }

    if (ctx.pendingLinkOutputNodeId >= 0)
    {
        if (auto* pending = graph.findNode (ctx.pendingLinkOutputNodeId))
        {
            const int cardH = BuilderGraph::cardHeightForNode (*pending, ctx.primaryRecording);
            const auto outP = outPortFor (*pending);
            const float hlRad = portRadius + 3.0f;
            g.setColour (juce::Colour (0xff90caf9).withAlpha (0.35f));
            g.fillEllipse ((float) outP.x - hlRad, (float) outP.y - hlRad, hlRad * 2.0f, hlRad * 2.0f);
            g.setColour (juce::Colour (0xffb8d4f8));
            g.drawEllipse ((float) outP.x - hlRad, (float) outP.y - hlRad, hlRad * 2.0f, hlRad * 2.0f, 1.2f);
        }
    }

    if (ctx.selectedNodeId >= 0)
        if (const BuilderGraph::Node* selected = graph.findNode (ctx.selectedNodeId))
            drawCardSelectionOutline (*selected);

    juce::ignoreUnused (bounds);
}
