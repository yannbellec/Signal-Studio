#include "MainComponent.h"
#include "CardRegistry.h"
#include "CardGraphSync.h"
#include "CardSettings.h"
#include "LicenseValidator.h"
#include "MainComponentFileImport.h"
#include "BuilderRunGolden.h"
#include "BuilderWorkflowWiring.h"
#include "RunScheduler.h"
#include "RunPhaseOrder.h"

#include <algorithm>
#include <numeric>
#include <set>
#include "BuilderPipelineProcessor.h"
#include "BuilderTopoRenderer.h"
#include "BuilderSpectrogramRenderer.h"
#include "BuilderPsdRenderer.h"
#include "BuilderGraphPsd.h"
#include "BuilderErpRenderer.h"
#include "BuilderGraphErp.h"
#include "BuilderTrialMapRenderer.h"
#include "BuilderGraphTrialMap.h"
#include "BuilderEpochsImageRenderer.h"
#include "BuilderGraphEpochingMonitor.h"
#include "BuilderRejectLogRenderer.h"
#include "BuilderGraphAutoRejectMonitor.h"
#include "BuilderMneThresholdMonitorRenderer.h"
#include "BuilderGraphMneThresholdMonitor.h"
#include "BuilderThresholdMonitorData.h"
#include "BuilderRejectRunner.h"
#include "BuilderGraphScatter.h"
#include "BuilderGraphEvents.h"
#include "BuilderGraphEventMapper.h"
#include "BuilderGraphReject.h"
#include "BuilderGraphAveraging.h"
#include "BuilderGraphAveragingMonitor.h"
#include "BuilderGraphChannelMath.h"
#include "BuilderGraphChannelMathMonitor.h"
#include "BuilderGraphPsdWelch.h"
#include "BuilderGraphPsdWelchMonitor.h"
#include "BuilderPsdWelchRenderer.h"
#include "BuilderPsdWelchMonitorData.h"
#include "BuilderGraphMorletTfr.h"
#include "BuilderGraphMorletTfrMonitor.h"
#include "BuilderMorletTfrRenderer.h"
#include "BuilderMorletTfrMonitorData.h"
#include "BuilderGraphResample.h"
#include "BuilderGraphResampleMonitor.h"
#include "BuilderResampleRenderer.h"
#include "BuilderResampleMonitorData.h"
#include "BuilderGraphDropChannels.h"
#include "BuilderGraphDropChannelsMonitor.h"
#include "BuilderGraphExportData.h"
#include "BuilderGraphExportMonitor.h"
#include "BuilderExportRenderer.h"
#include "BuilderGraphManualInterpolation.h"
#include "BuilderGraphManualInterpolationMonitor.h"
#include "BuilderManualInterpolationRenderer.h"
#include "BuilderGraphBasicStats.h"
#include "BuilderGraphBasicStatsMonitor.h"
#include "BuilderBasicStatsReportRenderer.h"
#include "BuilderGraphFunctionalConnectivity.h"
#include "BuilderGraphFunctionalConnectivityMonitor.h"
#include "BuilderFunctionalConnectivityRenderer.h"
#include "BuilderGraphBaseline.h"
#include "BuilderGraphBaselineMonitor.h"
#include "BuilderBaselineRenderer.h"
#include "BuilderGraphForwardModel.h"
#include "BuilderGraphForwardModelMonitor.h"
#include "BuilderForwardModelRenderer.h"
#include "BuilderGraphSourceEstimate.h"
#include "BuilderGraphSourceEstimateMonitor.h"
#include "BuilderSourceEstimateBrainRenderer.h"
#include "BuilderDropChannelsRenderer.h"
#include "BuilderDropChannelsMonitorData.h"
#include "BuilderGraphConcatenate.h"
#include "BuilderGraphConcatenateMonitor.h"
#include "BuilderGraphClusterPermutation.h"
#include "BuilderClusterPermutationErpRenderer.h"
#include "BuilderConcatenateRenderer.h"
#include "BuilderConcatenateMonitorData.h"
#include "BuilderAveragingJointRenderer.h"
#include "BuilderAveragingMonitorData.h"
#include "BuilderGraphLatencyShifter.h"
#include "BuilderGraphBehavioralLinker.h"
#include "BuilderGraphSvm.h"
#include "BuilderGraphMl.h"
#include "BuilderGraphLeakageAuditor.h"
#include "BuilderMlRunner.h"
#include "BuilderGraphConfusionMatrixMonitor.h"
#include "BuilderConfusionMatrixMonitorData.h"
#include "BuilderConfusionMatrixRenderer.h"
#include "BuilderConfusionMatrixRunner.h"
#include "BuilderGraphClassificationReportMonitor.h"
#include "BuilderClassificationReportMonitorData.h"
#include "BuilderClassificationReportRenderer.h"
#include "BuilderClassificationReportRunner.h"
#include "BuilderGraphRocAucMonitor.h"
#include "BuilderRocAucMonitorData.h"
#include "BuilderRocAucRenderer.h"
#include "BuilderRocAucRunner.h"
#include "BuilderMlEvaluationRunner.h"
#include "BuilderGraphMlModelInspector.h"
#include "BuilderGraphGraphStructureViewer.h"
#include "BuilderGraphStructureRenderer.h"
#include "BuilderGraphAutoencoder.h"
#include "BuilderAutoencoderExporter.h"
#include "BuilderGraphReconMonitor.h"
#include "BuilderReconMonitorRenderer.h"
#include "BuilderGraphLatentExplorer.h"
#include "BuilderLatentExplorerRenderer.h"
#include "BuilderGraphSpikeEncoder.h"
#include "BuilderSpikeEncoderRunner.h"
#include "BuilderGraphSnn.h"
#include "BuilderSnnExporter.h"
#include "BuilderGraphSnnRasterMonitor.h"
#include "BuilderSnnRasterRenderer.h"
#include "BuilderGraphDomainSplitter.h"
#include "BuilderGraphTransferLearning.h"
#include "BuilderGraphDomainAlignmentMonitor.h"
#include "BuilderGraphGenerativeArchitecture.h"
#include "BuilderGraphAdversarialFit.h"
#include "BuilderGraphSyntheticInjector.h"
#include "BuilderGraphSyntheticInspector.h"
#include "BuilderGenerativeExporter.h"
#include "BuilderAdversarialFitRunner.h"
#include "BuilderSyntheticInjectorRunner.h"
#include "BuilderSyntheticInspectorRenderer.h"
#include "BuilderDomainSplitterRunner.h"
#include "BuilderTransferLearningExporter.h"
#include "BuilderDomainAlignmentRenderer.h"
#include "BuilderMlModelInspectorRenderer.h"
#include "BuilderMlModelInspectorRunner.h"
#include "BuilderSvmClassifier.h"
#include "BuilderGraphDl.h"
#include "BuilderGraphEegNet.h"
#include "BuilderGraphEegTransformer.h"
#include "BuilderGraphFcInspect.h"
#include "BuilderGraphRiemann.h"
#include "BuilderGraphRiemannManifold.h"
#include "BuilderGraphFilterBankExtractor.h"
#include "BuilderGraphFbcspClassifier.h"
#include "BuilderGraphFbcspSelectionViewer.h"
#include "BuilderFilterBankExtractorRunner.h"
#include "BuilderFbcspClassifier.h"
#include "BuilderFbcspSelectionRenderer.h"
#include "BuilderGraphXdawnSpatialFilter.h"
#include "BuilderGraphXdawnClassifier.h"
#include "BuilderGraphXdawnErpViewer.h"
#include "BuilderXdawnSpatialFilterRunner.h"
#include "BuilderXdawnClassifier.h"
#include "BuilderXdawnErpViewerRenderer.h"
#include "BuilderRiemannClassifier.h"
#include "BuilderRiemannManifoldRenderer.h"
#include "BuilderDlRunner.h"
#include "BuilderEegNetExporter.h"
#include "BuilderGraphDeepConvNet.h"
#include "BuilderDeepConvNetExporter.h"
#include "BuilderGraphShallowConvNet.h"
#include "BuilderShallowConvNetExporter.h"
#include "BuilderGraphEegTcNet.h"
#include "BuilderEegTcNetExporter.h"
#include "BuilderGraphEegConformer.h"
#include "BuilderEegConformerExporter.h"
#include "BuilderGraphTSCeption.h"
#include "BuilderTSCeptionExporter.h"
#include "BuilderGnnExporter.h"
#include "BuilderGraphGnn.h"
#include "BuilderGnnBrainRenderer.h"
#include "BuilderEegTransformerExporter.h"
#include "BuilderDlHistoryRenderer.h"
#include "BuilderDlEvalRenderer.h"
#include "BuilderDlEvalRunner.h"
#include "BuilderGraphViewerInspect.h"
#include "BuilderGraphViewerInspectMonitor.h"
#include "BuilderToolLibrary.h"
#include "BuilderDrag.h"
#include "BuilderLatencyShifterRenderer.h"
#include "BuilderBehavioralLinkerRenderer.h"
#include "BuilderMonitorPlotRender.h"
#include "Tools/LatencyShifter.h"
#include "Tools/BehavioralLinker.h"
#include "BuilderEventMapperEditor.h"
#include "BuilderEventMapperSanityRenderer.h"
#include "BuilderGraphEventsStem.h"
#include "Tools/EventMapper.h"
#include "BuilderEventsStemRenderer.h"
#include "BuilderScatterRenderer.h"
#include "Utf8Literal.h"
#include "DebugLog.h"
#include "Tools/Recording.h" // Explicitly include Recording.h for struct definition
#include "Tools/EventsImporter.h"
#include "Tools/HDF5Serializer.h"
#include "Tools/PresetManager.h"
#include "Tools/SignalProcessor.h"
#include "Tools/ICAWindow.h"
#include "MontageResolver.h"
#include "Import/EegImportFacade.h"
#include "SignalStudioPython.h"
#include <functional>
#include <cmath>
#include <limits>
#include <optional>
#include <vector>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h> // Required for juce::File and juce::FileOutputStream

std::unique_ptr<juce::FileOutputStream> debugLogStream;

// ── Public accessor implementations ─────────────────────────────────
BuilderGraph&       MainComponent::getBuilderGraph() noexcept        { return builderGraph_; }
const BuilderGraph& MainComponent::getBuilderGraph() const noexcept  { return builderGraph_; }

int MainComponent::getRecordingCount() const noexcept { return static_cast<int>(recordings.size()); }

Recording* MainComponent::getRecording (int index) noexcept
{
    if (index >= 0 && index < static_cast<int>(recordings.size()))
        return recordings[static_cast<size_t>(index)].get();
    return nullptr;
}

const Recording* MainComponent::getRecording (int index) const noexcept
{
    if (index >= 0 && index < static_cast<int>(recordings.size()))
        return recordings[static_cast<size_t>(index)].get();
    return nullptr;
}

namespace
{
std::vector<std::vector<Recording::Channel>> buildMonitorStagesForEegChain (
    const BuilderGraph& graph,
    const int eegNodeId,
    const std::vector<Recording::Channel>& originalChannels,
    const double sampleRate,
    const std::map<int, std::vector<Recording::Channel>>& rejectSnapshots)
{
    std::vector<std::vector<Recording::Channel>> stages;
    const auto chainIds = graph.getToolChainFromEegNode (eegNodeId);
    std::vector<Recording::Channel> current = originalChannels;
    std::vector<Recording::ToolInstance> toolsSoFar;

    for (const int toolId : chainIds)
    {
        const auto* n = graph.findNode (toolId);
        if (n == nullptr || n->bypassed)
            continue;

        if (BuilderGraphReject::isRejectPipelineToolNode (*n))
        {
            const auto it = rejectSnapshots.find (toolId);
            if (it != rejectSnapshots.end())
                current = it->second;
            stages.push_back (current);
            continue;
        }

        if (graph.isViewerToolNode (*n))
            continue;

        toolsSoFar.push_back (n->toolInstance);
        current = originalChannels;
        SignalProcessor::processChannelsInPlace (current, sampleRate, toolsSoFar);
        stages.push_back (current);
    }
    return stages;
}

/** Calcule PSD z-score (μ, σ sur la baseline) et met à jour le content Band B2. Si pas de baseline, vide les données Z. */
void updateBandB2ZScorePsd(Recording* rec, BandB1Window::ContentComponent* content)
{
    if (!rec || !content) return;
    if (!rec->hasPsdBaseline())
    {
        content->setPsdInZ({}, {});
        content->setPsdOutZ({}, {});
        return;
    }
    const int fftSize = 4096;
    const int nBins = fftSize / 2;
    if (rec->originalChannels.empty() || rec->originalFftDataDb.size() != (size_t)nBins || rec->fftDataDb.size() != (size_t)nBins
        || rec->fftFreqs.size() != (size_t)nBins)
    {
        content->setPsdInZ({}, {});
        content->setPsdOutZ({}, {});
        return;
    }
    const int startS = (int)(rec->psdBaselineStartSec * rec->sampleRate);
    const int endS = (int)(rec->psdBaselineEndSec * rec->sampleRate);
    if (endS - startS < 2 * fftSize)
    {
        content->setPsdInZ({}, {});
        content->setPsdOutZ({}, {});
        return;
    }
    const std::vector<float>& ch0 = rec->originalChannels[0].samples;
    const int numEpochs = (endS - startS) / fftSize;
    if (numEpochs < 1) { content->setPsdInZ({}, {}); content->setPsdOutZ({}, {}); return; }

    std::vector<double> sum(nBins, 0.0), sumSq(nBins, 0.0);
    for (int e = 0; e < numEpochs; ++e)
    {
        const int off = startS + e * fftSize;
        if (off + fftSize > (int)ch0.size()) break;
        std::vector<float> epoch(ch0.begin() + off, ch0.begin() + off + fftSize);
        std::vector<float> spec = SignalProcessor::calculateFFT(epoch, rec->sampleRate, fftSize);
        for (int b = 0; b < nBins && b < (int)spec.size(); ++b)
        {
            const double v = (double)spec[b];
            sum[b] += v;
            sumSq[b] += v * v;
        }
    }
    std::vector<float> mu(nBins), sigma(nBins);
    for (int b = 0; b < nBins; ++b)
    {
        mu[b] = (float)(sum[b] / numEpochs);
        double var = (sumSq[b] / numEpochs) - ((double)mu[b] * (double)mu[b]);
        sigma[b] = (float)std::sqrt(std::max(var, 0.0));
        if (sigma[b] < 1e-6f) sigma[b] = 1e-6f;
    }
    std::vector<float> zIn(nBins), zOut(nBins);
    for (int b = 0; b < nBins; ++b)
    {
        zIn[b] = (rec->originalFftDataDb[b] - mu[b]) / sigma[b];
        zOut[b] = (rec->fftDataDb[b] - mu[b]) / sigma[b];
    }
    content->setPsdInZ(rec->fftFreqs, zIn);
    content->setPsdOutZ(rec->fftFreqs, zOut);
}

static int tabLabelTextWidthPx(const juce::Font& font, const juce::String& text)
{
    juce::GlyphArrangement glyphs;
    glyphs.addLineOfText(font, text, 0.f, 0.f);
    const int n = glyphs.getNumGlyphs();
    if (n <= 0)
        return 0;
    return juce::roundToInt(glyphs.getBoundingBox(0, n, true).getWidth());
}

/** Auto-load edf.edf: projet / cwd d’abord, puis ~/Documents/edf.edf par défaut, puis ~/Desktop/edf.edf, ~/Downloads/edf.edf. */
[[nodiscard]] static juce::File findAutoLoadEdfFile()
{
    auto edfAt = [](const juce::File& root) -> juce::File
    {
        const juce::File inData = root.getChildFile("data").getChildFile("edf.edf");
        if (inData.existsAsFile())
            return inData;
        const juce::File inRoot = root.getChildFile("edf.edf");
        if (inRoot.existsAsFile())
            return inRoot;
        return {};
    };

    juce::File dir = juce::File::getSpecialLocation(juce::File::currentApplicationFile).getParentDirectory();
    for (int i = 0; i < 16; ++i)
    {
        juce::File f = edfAt(dir);
        if (f.existsAsFile())
            return f;
        juce::File parent = dir.getParentDirectory();
        if (parent == dir)
            break;
        dir = parent;
    }

    juce::File cwd = juce::File::getCurrentWorkingDirectory();
    juce::File f = edfAt(cwd);
    if (f.existsAsFile())
        return f;

    juce::File documents = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                               .getChildFile("edf.edf");
    if (documents.existsAsFile())
        return documents;

    juce::File desktop = juce::File::getSpecialLocation(juce::File::userDesktopDirectory)
                             .getChildFile("edf.edf");
    if (desktop.existsAsFile())
        return desktop;

    juce::File downloads = juce::File::getSpecialLocation(juce::File::userHomeDirectory)
                              .getChildFile("Downloads")
                              .getChildFile("edf.edf");
    if (downloads.existsAsFile())
        return downloads;

    return {};
}
} // namespace

namespace {

/** MarkerFile= cite « … .vmrk » alors que sur disque le fichier est « … .vmrk.txt » (macOS / export BIDS). */
static juce::File bvTryVmrkWithDotTxtOnDisk (juce::File vmrk)
{
    if (vmrk.getFullPathName().isEmpty())
        return vmrk;
    if (vmrk.existsAsFile())
        return vmrk;
    const juce::File withTxt (vmrk.getFullPathName() + ".txt");
    if (withTxt.existsAsFile())
        return withTxt;
    return vmrk;
}

//==============================================================================
// BIDS EEG : même dossier que *_eeg.edf → *_channels.tsv (noms réels pour Map2D / registre).
//==============================================================================

static void bvStripUtf8BomFromLines (juce::StringArray& lines); // définition plus bas (BrainVision)

/** Même normalisation « lettres/chiffres » que `ElectrodeRegistry::normalizeNameForLookup` (alias BIDS ↔ clef JSON). */
static juce::String bidsNameAlnumKey (const juce::String& raw)
{
    juce::String s = raw.trim();
    if (s.isEmpty())
        return {};

    juce::String out;
    out.preallocateBytes (s.getNumBytesAsUTF8());
    for (auto c : s)
    {
        if (juce::CharacterFunctions::isLetterOrDigit (c))
            out << juce::String::charToString (juce::CharacterFunctions::toUpperCase (c));
    }

    if (out == "T3") return juce::String ("T7");
    if (out == "T4") return juce::String ("T8");
    if (out == "T5") return juce::String ("P7");
    if (out == "T6") return juce::String ("P8");
    if (out == "A1") return juce::String ("M1");
    if (out == "A2") return juce::String ("M2");

    return out;
}

/** Longueur du préfixe commun (caractères), casse ignorée — pour choisir un *_electrodes.tsv parmi plusieurs. */
static int bidsCommonPrefixLengthIgnoreCase (const juce::String& a, const juce::String& b)
{
    const int n = juce::jmin (a.length(), b.length());
    int i = 0;
    while (i < n
           && juce::CharacterFunctions::toUpperCase (a[i]) == juce::CharacterFunctions::toUpperCase (b[i]))
        ++i;
    return i;
}

/** Choisit un fichier `*_electrodes.tsv` dans le dossier du run EEG (plusieurs sidecars possibles : space-CapTrak, etc.). */
static juce::File bidsPickElectrodesTsvFile (const juce::File& edfOrBdfFile)
{
    const auto dir = edfOrBdfFile.getParentDirectory();
    juce::Array<juce::File> matches;
    dir.findChildFiles (matches, juce::File::findFiles, false, "*_electrodes.tsv");

    if (matches.isEmpty())
        return {};

    if (matches.size() == 1)
        return matches.getReference (0);

    juce::String stem = edfOrBdfFile.getFileNameWithoutExtension();
    if (! stem.endsWithIgnoreCase ("_eeg"))
        stem.clear();

    const juce::String runStemNoEeg = stem.isNotEmpty() ? stem.dropLastCharacters (4) : juce::String();

    int bestLen = -1;
    juce::File best = matches.getReference (0);

    for (int i = 0; i < matches.size(); ++i)
    {
        const juce::File f = matches.getReference (i);
        const juce::String fnStem = f.getFileNameWithoutExtension();

        int score = 0;
        if (runStemNoEeg.isNotEmpty())
            score = bidsCommonPrefixLengthIgnoreCase (runStemNoEeg, fnStem);

        if (score > bestLen)
        {
            bestLen = score;
            best = f;
        }
        else if (score == bestLen && score >= 0)
        {
            if (f.getFileName().compareIgnoreCase (best.getFileName()) < 0)
                best = f;
        }
    }

    return best;
}

struct BidsVec3f
{
    float x = 0.f, y = 0.f, z = 0.f;
};

/** Parse BIDS *_electrodes.tsv : colonnes name, x, y, z (unités comme dans le jeu ; on normalise en direction pour la topo). */
static bool parseBidsElectrodesTsv (const juce::File& tsv, juce::HashMap<juce::String, BidsVec3f>& outByKey, juce::String& errOut)
{
    outByKey.clear();
    errOut.clear();

    if (! tsv.existsAsFile())
    {
        errOut = "fichier introuvable";
        return false;
    }

    juce::String txt = tsv.loadFileAsString();
    if (txt.isEmpty())
    {
        errOut = "fichier vide";
        return false;
    }

    juce::StringArray lines;
    lines.addLines (txt);
    bvStripUtf8BomFromLines (lines);

    int nameCol = -1, xCol = -1, yCol = -1, zCol = -1;

    for (int li = 0; li < lines.size(); ++li)
    {
        juce::String line = lines[li].trimEnd();
        if (line.trim().isEmpty() || line.trimStart().startsWithChar ('#'))
            continue;

        const juce::StringArray cols = juce::StringArray::fromTokens (line, "\t", "");

        if (nameCol < 0)
        {
            for (int c = 0; c < cols.size(); ++c)
            {
                const juce::String h = cols[c].trim();
                if (h.equalsIgnoreCase ("name"))
                    nameCol = c;
                else if (h.equalsIgnoreCase ("x"))
                    xCol = c;
                else if (h.equalsIgnoreCase ("y"))
                    yCol = c;
                else if (h.equalsIgnoreCase ("z"))
                    zCol = c;
            }

            if (nameCol < 0 || xCol < 0 || yCol < 0 || zCol < 0)
            {
                errOut = "colonnes name,x,y,z requises dans l'en-tête";
                return false;
            }
            continue;
        }

        if (cols.size() <= juce::jmax (nameCol, juce::jmax (xCol, juce::jmax (yCol, zCol))))
            continue;

        juce::String nm = cols[nameCol].trim();
        if (nm.startsWithChar ('\"') && nm.endsWithChar ('\"') && nm.length() >= 2)
            nm = nm.substring (1, nm.length() - 1).trim();

        if (nm.isEmpty() || nm.equalsIgnoreCase ("n/a"))
            continue;

        auto parseCoord = [&] (int col) -> float
        {
            juce::String s = cols[col].trim();
            if (s.equalsIgnoreCase ("n/a"))
                return std::numeric_limits<float>::quiet_NaN();
            return (float) s.getDoubleValue();
        };

        const float xv = parseCoord (xCol);
        const float yv = parseCoord (yCol);
        const float zv = parseCoord (zCol);

        if (!std::isfinite (xv) || !std::isfinite (yv) || !std::isfinite (zv))
            continue;

        const juce::String key = bidsNameAlnumKey (nm);
        if (key.isEmpty())
            continue;

        outByKey.set (key, BidsVec3f { xv, yv, zv });
    }

    if (outByKey.size() == 0)
    {
        errOut = "aucune ligne valide avec coordonnées";
        return false;
    }

    return true;
}

/** Position 2D topo : projection orthographique équatoriale sur les deux premiers axes MNE_head (x droite, y nez). */
static void bidsMneDirectionToTopo2d (float x, float y, float z, float& outX, float& outY)
{
    float nx = x, ny = y, nz = z;
    const float len = std::sqrt (nx * nx + ny * ny + nz * nz);
    if (len > 1.0e-15f && std::isfinite (len))
    {
        nx /= len;
        ny /= len;
        nz /= len;
    }
    outX = nx;
    outY = ny;
}

/** Applique les coordonnées BIDS aux canaux du Recording (clef = bidsNameAlnumKey(channel.name)). */
static int tryApplyBidsElectrodesTsvFromEegSibling (Recording& rec, const juce::File& edfOrBdfFile)
{
    const juce::String stem = edfOrBdfFile.getFileNameWithoutExtension();
    if (! stem.endsWithIgnoreCase ("_eeg"))
    {
        DBG_TO_FILE("[BIDS electrodes] « " << edfOrBdfFile.getFileName()
                    << " » : pas de motif *_eeg — pas de lookup *_electrodes.tsv");
        return 0;
    }

    const juce::File tsv = bidsPickElectrodesTsvFile (edfOrBdfFile);
    DBG_TO_FILE("[BIDS electrodes] dossier=\"" << edfOrBdfFile.getParentDirectory().getFullPathName() << "\" choisi=\""
                << tsv.getFullPathName() << "\"");

    if (! tsv.existsAsFile())
    {
        DBG_TO_FILE("[BIDS electrodes] aucun fichier *_electrodes.tsv dans ce dossier");
        return 0;
    }

    juce::HashMap<juce::String, BidsVec3f> byKey;
    juce::String err;
    if (! parseBidsElectrodesTsv (tsv, byKey, err))
    {
        DBG_TO_FILE("[BIDS electrodes] « " << tsv.getFileName() << " » ignoré : " << err);
        return 0;
    }

    DBG_TO_FILE("[BIDS electrodes] « " << tsv.getFileName() << " » : " << (int) byKey.size() << " entrée(s) name→(x,y,z)");

    int applied = 0;
    for (auto& ch : rec.channels)
    {
        const juce::String key = bidsNameAlnumKey (ch.name);
        if (key.isEmpty())
            continue;

        if (! byKey.contains (key))
            continue;

        const BidsVec3f v = byKey[key];
        float px = 0.f, py = 0.f;
        bidsMneDirectionToTopo2d (v.x, v.y, v.z, px, py);

        float nx = v.x, ny = v.y, nz = v.z;
        const float len = std::sqrt (nx * nx + ny * ny + nz * nz);
        if (len > 1.0e-15f && std::isfinite (len))
        {
            nx /= len;
            ny /= len;
            nz /= len;
        }

        ch.position3dX = nx;
        ch.position3dY = ny;
        ch.position3dZ = nz;
        ch.hasPosition3d = true;

        ch.positionX = px;
        ch.positionY = py;
        ch.hasPosition = true;

        ++applied;

        if (applied <= 24)
            DBG_TO_FILE("[BIDS electrodes]   « " << ch.name << "\" → 3d=(" << nx << "," << ny << "," << nz << ") topo2d=(" << px
                                                    << "," << py << ")");
    }

    DBG_TO_FILE("[BIDS electrodes] positions appliquées sur " << applied << " canal(aux) — Map2D utilisera ces XY avant le registre");

    return applied;
}

/** Chemin attendu du sidecar : préfixe du fichier sans le suffixe `_eeg` + `_channels.tsv`. */
static juce::File bidsChannelsTsvBesideEegDatafile (const juce::File& dataFile)
{
    const juce::String stem = dataFile.getFileNameWithoutExtension();
    if (! stem.endsWithIgnoreCase ("_eeg"))
        return {};
    // Stem se termine par `_eeg` (4 caractères) ; le préfixe BIDS est tout ce qui précède.
    const juce::String prefix = stem.dropLastCharacters (4);
    return dataFile.getParentDirectory().getChildFile (prefix + "_channels.tsv");
}

/** Lit la colonne `name` (insensible à la casse) des lignes tabulées après l’en-tête. */
static bool parseBidsEegChannelsTsv (const juce::File& tsv, juce::StringArray& outNames, juce::String& errOut)
{
    outNames.clear();
    errOut.clear();

    if (! tsv.existsAsFile())
    {
        errOut = "fichier introuvable";
        return false;
    }

    juce::String txt = tsv.loadFileAsString();
    if (txt.isEmpty())
    {
        errOut = "fichier vide";
        return false;
    }

    juce::StringArray lines;
    lines.addLines (txt);
    bvStripUtf8BomFromLines (lines);

    int nameCol = -1;

    for (int li = 0; li < lines.size(); ++li)
    {
        juce::String line = lines[li].trimEnd();
        if (line.trim().isEmpty() || line.trimStart().startsWithChar ('#'))
            continue;

        const juce::StringArray cols = juce::StringArray::fromTokens (line, "\t", "");

        if (nameCol < 0)
        {
            for (int c = 0; c < cols.size(); ++c)
            {
                if (cols[c].trim().equalsIgnoreCase ("name"))
                {
                    nameCol = c;
                    break;
                }
            }
            if (nameCol < 0)
            {
                errOut = "aucune colonne « name » dans l'en-tête";
                return false;
            }
            continue;
        }

        if (cols.size() <= nameCol)
            continue;

        juce::String nm = cols[nameCol].trim();
        if (nm.startsWithChar ('\"') && nm.endsWithChar ('\"') && nm.length() >= 2)
            nm = nm.substring (1, nm.length() - 1).trim();

        outNames.add (nm);
    }

    if (outNames.isEmpty())
    {
        errOut = "aucune ligne de données après l'en-tête";
        return false;
    }

    return true;
}

/** Champs fixes EDF (libellé canal 16 octets, etc.) : souvent ASCII ou ISO 8859-1.
 *  `juce::String(const char*)` interprète de l’UTF-8 ; un octet 0xE4–0xFF seul est invalide en UTF-8 et l’UI affiche des « mauvais caractères ».
 *  Ici chaque octet est mappé sur U+0000…U+00FF (Latin-1). */
static juce::String edfIso8859_1BytesToString (const char* data, int len)
{
    juce::String s;
    for (int i = 0; i < len; ++i)
    {
        const auto b = (unsigned char) data[i];
        if (b == 0) break;
        s += juce::String::charToString ((juce::juce_wchar) b);
    }
    return s.trim();
}

/** Renomme les canaux du Recording selon le sidecar BIDS si présent (ordre des lignes = ordre EDF). Retourne le nombre de canaux renommés.
 *  @param edfToRec  Si non nul, taille \a ns : pour la ligne TSV/EDF d’indice i, l’indice du canal dans \a rec, ou -1 si ce canal
 *  EDF n’a pas été importé (ex. PSG : signaux lents exclus).
 */
static int tryApplyBidsChannelsTsvFromEdfSibling (Recording& rec, const juce::File& edfOrBdfFile, int ns, const int* edfToRec = nullptr)
{
    const juce::String stem = edfOrBdfFile.getFileNameWithoutExtension();
    if (! stem.endsWithIgnoreCase ("_eeg"))
    {
        DBG_TO_FILE("[BIDS EEG] « " << edfOrBdfFile.getFileName()
                    << " » : pas de motif *_eeg — pas de lookup *_channels.tsv");
        return 0;
    }

    const juce::File tsv = bidsChannelsTsvBesideEegDatafile (edfOrBdfFile);

    DBG_TO_FILE("[BIDS EEG] données=\"" << edfOrBdfFile.getFileName() << "\" dossier=\""
                << edfOrBdfFile.getParentDirectory().getFullPathName() << "\" sidecar attendu=\""
                << tsv.getFileName() << "\"");

    if (! tsv.existsAsFile())
    {
        DBG_TO_FILE("[BIDS EEG] sidecar absent : « " << tsv.getFullPathName() << " »");
        return 0;
    }

    juce::StringArray bidsNames;
    juce::String parseErr;
    if (! parseBidsEegChannelsTsv (tsv, bidsNames, parseErr))
    {
        DBG_TO_FILE("[BIDS EEG] « " << tsv.getFileName() << " » ignoré : " << parseErr);
        return 0;
    }

    const int nApply = juce::jmin (ns, bidsNames.size());
    DBG_TO_FILE("[BIDS EEG] « " << tsv.getFileName() << " » : " << bidsNames.size()
                << " ligne(s) colonne name → application " << nApply << " / " << ns << " canaux");

    int renamed = 0;
    for (int i = 0; i < nApply; ++i)
    {
        const juce::String nm = bidsNames[i].trim();
        if (nm.isEmpty() || nm.equalsIgnoreCase ("n/a"))
            continue;

        int dest;
        if (edfToRec == nullptr)
        {
            dest = i;
            if (dest < 0 || (size_t) dest >= rec.channels.size())
                continue;
        }
        else
        {
            dest = edfToRec[i];
            if (dest < 0)
                continue;
            if ((size_t) dest >= rec.channels.size())
                continue;
        }

        rec.channels[(size_t) dest].name = nm;
        rec.channels[(size_t) dest].originalName = nm;
        ++renamed;

        if (renamed <= 24)
            DBG_TO_FILE("[BIDS EEG]   ch[" << i << "] ← \"" << nm << "\"");
    }

    if (renamed > 24)
        DBG_TO_FILE("[BIDS EEG]   ... (" << renamed << " canaux renommés, journal tronqué après 24)");

    DBG_TO_FILE("[BIDS EEG] renommés=" << renamed << " (lignes TSV utilisées=" << nApply << ")");

    if (bidsNames.size() != ns)
        DBG_TO_FILE("[BIDS EEG] attention : " << bidsNames.size() << " lignes dans le TSV vs " << ns
                    << " canaux dans le fichier");

    return renamed;
}

/** BrainVision autorise « DataFile=… », « DataFile = … », etc. */
static bool bvParseKeyValueLine (const juce::String& lineTrimmed, const juce::String& keyExpected, juce::String& outValue)
{
    const int eq = lineTrimmed.indexOfChar ('=');
    if (eq <= 0)
        return false;
    const juce::String key = lineTrimmed.substring (0, eq).trim();
    if (! key.equalsIgnoreCase (keyExpected))
        return false;
    outValue = lineTrimmed.substring (eq + 1).trim();
    if (outValue.length() >= 2 && outValue.startsWithChar ('"') && outValue.endsWithChar ('"'))
        outValue = outValue.substring (1, outValue.length() - 1);
    return true;
}

static void bvStripUtf8BomFromLines (juce::StringArray& lines)
{
    if (lines.isEmpty())
        return;
    juce::String& first = lines.getReference (0);
    if (first.startsWith ("\xef\xbb\xbf"))
        first = first.substring (3);
}

static juce::File bvResolvePathRelativeToHeader (const juce::File& headerDir, const juce::String& valRaw)
{
    const juce::String v = valRaw.trim();
    if (v.isEmpty())
    {
        DBG_TO_FILE("[BV resolve] valRaw vide (rien à résoudre depuis headerDir=\"" << headerDir.getFullPathName() << "\")");
        return {};
    }
    if (juce::File::isAbsolutePath (v))
    {
        const juce::File out = juce::File (v).getLinkedTarget();
        DBG_TO_FILE("[BV resolve] CHEMIN ABSOLU dans en-tête : valRaw=\"" << v << "\" -> \"" << out.getFullPathName()
                    << "\" existsAsFile=" << (out.existsAsFile() ? "oui" : "non"));
        return out;
    }
    const juce::File out = headerDir.getChildFile (v).getLinkedTarget();
    DBG_TO_FILE("[BV resolve] CHEMIN RELATIF au .vhdr : headerDir=\"" << headerDir.getFullPathName() << "\" valRaw=\"" << v
                << "\" -> \"" << out.getFullPathName() << "\" existsAsFile=" << (out.existsAsFile() ? "oui" : "non")
                << " (pas le CWD : le CWD est \"" << juce::File::getCurrentWorkingDirectory().getFullPathName() << "\")");
    return out;
}

static void bvLogSiblingEegLikeFiles (const juce::File& dir, const char* context)
{
    if (! dir.isDirectory())
    {
        DBG_TO_FILE("[BV siblings] " << context << " — « " << dir.getFullPathName() << " » n'est pas un dossier.");
        return;
    }
    juce::Array<juce::File> kids;
    dir.findChildFiles (kids, juce::File::findFiles, false);
    DBG_TO_FILE("[BV siblings] " << context << " — dossier « " << dir.getFullPathName() << " » : " << kids.size() << " fichier(s) (non récursif)");
    for (int i = 0; i < kids.size(); ++i)
    {
        const juce::File f = kids.getReference (i);
        const juce::String n = f.getFileName();
        if (n.endsWithIgnoreCase (".eeg") || n.endsWithIgnoreCase (".dat") || n.endsWithIgnoreCase (".vhdr")
            || n.endsWithIgnoreCase (".vmrk"))
            DBG_TO_FILE("[BV siblings]   .  " << f.getFullPathName());
    }
}

/** DataFile= pointe-t-il vers ce fichier (chemins, noms, même radical .eeg/.dat) ? */
static bool bvDataFileValueMatches (const juce::File& headerDir, const juce::File& selectedData, const juce::String& valRaw)
{
    const juce::String v = valRaw.trim();
    if (v.isEmpty())
    {
        DBG_TO_FILE("[BV DataFile match] valRaw vide -> false");
        return false;
    }
    const juce::File resolved = bvResolvePathRelativeToHeader (headerDir, v);
    const bool eqPath = resolved.getFullPathName().equalsIgnoreCase (selectedData.getFullPathName());
    const juce::String wantName = selectedData.getFileName();
    const juce::String valLeaf = juce::File (v).getFileName();
    const bool eqLeaf = valLeaf.equalsIgnoreCase (wantName);
    const juce::String wantStem = selectedData.getFileNameWithoutExtension();
    const juce::String valStem = juce::File (valLeaf).getFileNameWithoutExtension();
    const bool eqStem = wantStem.equalsIgnoreCase (valStem);
    const bool result = eqPath || eqLeaf || eqStem;
    DBG_TO_FILE("[BV DataFile match] selectedData=\"" << selectedData.getFullPathName() << "\" valRaw=\"" << v
                << "\" | eqPathIgnoreCase=" << (eqPath ? "oui" : "non") << " eqLeafIgnoreCase=" << (eqLeaf ? "oui" : "non")
                << " eqStemIgnoreCase=" << (eqStem ? "oui" : "non") << " -> " << (result ? "MATCH" : "no match"));
    return result;
}

/** Si un seul .vhdr est présent dans le dossier (jeux BIDS / exports incomplets). */
static juce::File bvFindSoleVhdrInDirectory (const juce::File& dir)
{
    juce::Array<juce::File> candidates;
    dir.findChildFiles (candidates, juce::File::findFiles, false);
    juce::File sole;
    int n = 0;
    for (int i = 0; i < candidates.size(); ++i)
    {
        const juce::File f = candidates.getReference (i);
        if (f.getFileName().endsWithIgnoreCase (".vhdr"))
        {
            ++n;
            sole = f;
        }
    }
    return n == 1 ? sole : juce::File();
}

/** Répartition circulaire des fichiers pour la vue RELATION (points, pas de cartes). */
static juce::Point<float> relationFilePointPosition(int index, int total, juce::Rectangle<float> area)
{
    if (total <= 0)
        return area.getCentre();
    const float cx = area.getCentreX();
    const float cy = area.getCentreY();
    const float minDim = juce::jmin(area.getWidth(), area.getHeight());
    // Rayon des ancres : était ×8 sur 0,24 ; ÷4 → facteur 2 sur la base 0,24.
    const float r = minDim * 0.24f * 2.0f;
    if (total == 1)
        return { cx, cy };
    const float a = -juce::MathConstants<float>::halfPi
                    + (float)index * juce::MathConstants<float>::twoPi / (float)total;
    return { cx + r * std::cos(a), cy + r * std::sin(a) };
}

static void brainVisionImportLog(const juce::String& msg)
{
    DBG_TO_FILE("[BrainVision Import] " << msg);
}

static juce::File findVhdrReferencingDataFile(const juce::File& dataFile)
{
    const juce::File dir = dataFile.getParentDirectory();
    juce::Array<juce::File> candidates;
    dir.findChildFiles(candidates, juce::File::findFiles, true);
    brainVisionImportLog("Scan DataFile= (récursif) : dossier=\"" + dir.getFullPathName() + "\" fichiers=" + juce::String(candidates.size()));

    for (int i = 0; i < candidates.size(); ++i)
    {
        const juce::File vhdrCand = candidates.getReference(i);
        if (! vhdrCand.getFileName().endsWithIgnoreCase(".vhdr"))
            continue;
        juce::StringArray lines;
        vhdrCand.readLines(lines);
        if (lines.isEmpty() && vhdrCand.getSize() > 0)
        {
            brainVisionImportLog("Impossible de lire les lignes : " + vhdrCand.getFullPathName());
            continue;
        }
        for (const auto& line : lines)
        {
            juce::String l = line.trim();
            juce::String val;
            if (! bvParseKeyValueLine (l, "DataFile", val))
                continue;
            brainVisionImportLog ("  candidat vhdr=\"" + vhdrCand.getFileName() + "\" DataFile=\"" + val + "\"");
            if (bvDataFileValueMatches (vhdrCand.getParentDirectory(), dataFile, val))
                return vhdrCand;
        }
    }
    return {};
}

static juce::File findVhdrReferencingMarkerFile(const juce::File& vmrkFile)
{
    const juce::File dir = vmrkFile.getParentDirectory();
    juce::Array<juce::File> candidates;
    dir.findChildFiles(candidates, juce::File::findFiles, true);
    for (int i = 0; i < candidates.size(); ++i)
    {
        const juce::File vhdrCand = candidates.getReference(i);
        if (! vhdrCand.getFileName().endsWithIgnoreCase(".vhdr"))
            continue;
        juce::StringArray lines;
        vhdrCand.readLines(lines);
        for (const auto& line : lines)
        {
            juce::String l = line.trim();
            juce::String val;
            if (! bvParseKeyValueLine (l, "MarkerFile", val))
                continue;
            const juce::File resolved = bvResolvePathRelativeToHeader (vhdrCand.getParentDirectory(), val);
            brainVisionImportLog ("  MarkerFile ligne : vhdr=\"" + vhdrCand.getFileName() + "\" val=\"" + val + "\" resolved=\""
                                  + resolved.getFullPathName() + "\"");
            if (resolved.getFullPathName().equalsIgnoreCase (vmrkFile.getFullPathName())
                || val.trim().equalsIgnoreCase (vmrkFile.getFileName()))
                return vhdrCand;
        }
    }
    return {};
}

static juce::File resolveBrainVisionHeaderFileImpl (const juce::File& selected)
{
    brainVisionImportLog("--- résolution .vhdr ---");
    brainVisionImportLog("fichier choisi : " + selected.getFullPathName());

    if (! selected.existsAsFile())
    {
        brainVisionImportLog("ECHEC : le fichier n'existe pas ou n'est pas un fichier.");
        return {};
    }

    juce::String ext = selected.getFileExtension().toLowerCase();
    brainVisionImportLog("extension : " + ext);

    if (ext == ".vhdr")
    {
        brainVisionImportLog("OK : sélection directe d'un .vhdr");
        return selected;
    }

    const juce::File dir = selected.getParentDirectory();
    const juce::String base = selected.getFileNameWithoutExtension();
    juce::File vhdrSameBase = dir.getChildFile(base + ".vhdr");
    brainVisionImportLog("essai même nom de base : " + vhdrSameBase.getFullPathName() + " existe=" + (vhdrSameBase.existsAsFile() ? "oui" : "non"));

    if (vhdrSameBase.existsAsFile())
    {
        brainVisionImportLog("OK : .vhdr trouvé avec le même nom de base.");
        return vhdrSameBase;
    }

    if (ext == ".eeg" || ext == ".dat")
    {
        brainVisionImportLog("recherche par ligne DataFile= dans les .vhdr du dossier...");
        juce::File byData = findVhdrReferencingDataFile(selected);
        if (byData.existsAsFile())
        {
            brainVisionImportLog("OK : .vhdr trouvé via DataFile= -> " + byData.getFullPathName());
            return byData;
        }
        brainVisionImportLog("ECHEC : aucun .vhdr du dossier ne correspond au fichier données (DataFile= / chemins / noms).");
        juce::File soleVhdr = bvFindSoleVhdrInDirectory (dir);
        if (soleVhdr.existsAsFile())
        {
            brainVisionImportLog ("HEURISTIQUE : un seul .vhdr dans le dossier — utilisation : " + soleVhdr.getFullPathName());
            return soleVhdr;
        }
    }

    if (ext == ".vmrk")
    {
        brainVisionImportLog("recherche par ligne MarkerFile= dans les .vhdr du dossier...");
        juce::File byMrk = findVhdrReferencingMarkerFile(selected);
        if (byMrk.existsAsFile())
        {
            brainVisionImportLog("OK : .vhdr trouvé via MarkerFile= -> " + byMrk.getFullPathName());
            return byMrk;
        }
        brainVisionImportLog("ECHEC : aucun .vhdr ne référence MarkerFile=\"" + selected.getFileName() + "\".");
    }

    brainVisionImportLog("ECHEC final : impossible de déterminer le .vhdr pour ce fichier.");
    bvLogSiblingEegLikeFiles (selected.getParentDirectory(), "après ECHEC résolution .vhdr — voisins BrainVision dans le dossier du fichier choisi");
    return {};
}

} // namespace

juce::File resolveBrainVisionHeaderFile (const juce::File& selected)
{
    return resolveBrainVisionHeaderFileImpl (selected);
}

void MainComponent::closeBrainVisionCompanionWindow()
{
    brainVisionCompanionWindow_.reset();
}

//==============================================================================
MainComponent::ToolItem::ToolItem(const juce::String& name, ToolCategory cat) 
    : toolName(name), category(cat) {}

void MainComponent::ToolItem::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    const float iconX = 6.0f;
    const float iconSize = 4.0f;
    const float textLeft = iconX + iconSize + 8.0f;

    juce::Colour accent = juce::Colours::white.withAlpha(0.5f);
    switch (category)
    {
    case ToolCategory::Filters:
        accent = juce::Colour(0xff4a7ab8);
        break;
    case ToolCategory::Visualizers:
        accent = juce::Colour(0xffe6a23c);
        break;
    case ToolCategory::Analyzers:
        accent = juce::Colour(0xff9b59b6);
        break;
    case ToolCategory::Cleaning:
        accent = juce::Colour(0xff00b8d4);
        break;
    case ToolCategory::UI:
        accent = juce::Colour(0xfff39c12);
        break;
    case ToolCategory::Classifiers:
        accent = juce::Colour(0xff2ecc71);
        break;
    default:
        break;
    }

    // Petite icône (point) à gauche — couleur = famille d’outil
    g.setColour(accent);
    g.fillEllipse(iconX, (area.getHeight() - iconSize) * 0.5f, iconSize, iconSize);

    // Texte intégré, pas de boîte
    g.setFont(juce::FontOptions(11.0f, juce::Font::plain));
    g.setColour(juce::Colours::white.withAlpha(0.88f));
    g.drawText(toolName, area.withLeft(textLeft).reduced(0, 2), juce::Justification::centredLeft, true);
}

void MainComponent::ToolItem::mouseDown(const juce::MouseEvent&)
{
    if (auto* container = juce::DragAndDropContainer::findParentDragContainerFor(this))
    {
        container->startDragging(toolName, this);
    }
}

//==============================================================================
MainComponent::ToolCategorySection::ToolCategorySection(const juce::String& name, ToolCategory cat)
    : categoryName(name), category(cat) {}

void MainComponent::ToolCategorySection::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds();
    const int headerH = 28;
    headerBounds = bounds.removeFromTop(headerH);
    auto headerForDraw = headerBounds.toFloat();

    // Ligne de séparation au-dessus du titre de section
    g.setColour(juce::Colours::white.withAlpha(0.08f));
    g.fillRect(0, 0, getWidth(), 1);

    // Titre de section : texte intégré, pas de boîte
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.setColour(juce::Colours::white.withAlpha(0.5f));
    auto textArea = headerForDraw.reduced(6, 2);
    g.drawText(categoryName, textArea.removeFromLeft(getWidth() - 28), juce::Justification::centredLeft, true);

    // Icône plier / déplier (triangle)
    g.setColour(juce::Colours::white.withAlpha(0.6f));
    g.setFont(juce::FontOptions(10.0f, juce::Font::plain));
    g.drawText(expanded_ ? "-" : "+", textArea, juce::Justification::centred);

    // Ligne de séparation sous le titre
    g.setColour(juce::Colours::white.withAlpha(0.06f));
    g.fillRect(0, headerH - 1, getWidth(), 1);
}

void MainComponent::ToolCategorySection::resized()
{
    auto area = getLocalBounds().withTrimmedTop(28).reduced(8, 0);
    
    if (!expanded_)
    {
        // Masquer tous les tools si la section est repliée
        for (auto* tool : tools)
            tool->setVisible(false);
        return;
    }
    
    // Lignes de texte (outils) compactes
    const int itemHeight = 26;
    const int gap = 2;

    for (auto* tool : tools)
    {
        tool->setVisible(true);
        tool->setBounds(area.removeFromTop(itemHeight));
        area.removeFromTop(gap);
    }
}

void MainComponent::ToolCategorySection::mouseDown(const juce::MouseEvent& e)
{
    if (headerBounds.contains(e.getPosition()))
    {
        setExpanded(!expanded_);
        resized();
        repaint();
    }
}

void MainComponent::ToolCategorySection::setExpanded(bool expanded)
{
    if (expanded_ == expanded) return;
    expanded_ = expanded;
    resized();
    repaint();
    if (auto* parent = getParentComponent())
        parent->resized();
}

void MainComponent::ToolCategorySection::addTool(ToolItem* tool)
{
    tools.push_back(tool);
    addAndMakeVisible(tool);
}

int MainComponent::ToolCategorySection::getPreferredHeight() const
{
    const int sectionHeader = 28;
    const int itemHeight = 26;
    const int gap = 2;
    if (!expanded_) return sectionHeader;
    int n = static_cast<int>(tools.size());
    return sectionHeader + n * (itemHeight + gap);
}

//==============================================================================
MainComponent::Toolbox::Toolbox()
{
    // Ajouter les sections
    addAndMakeVisible(filtersSection);
    addAndMakeVisible(visualizersSection);
    addAndMakeVisible(analyzersSection);
    addAndMakeVisible(cleaningSection);
    addAndMakeVisible(uiSection);
    addAndMakeVisible(classifiersSection);
    
    // Ajouter les tools à leurs catégories respectives
    filtersSection.addTool(&filterProTool);
    filtersSection.addTool(&notchTool);
    filtersSection.addTool(&bandB1Tool);
    filtersSection.addTool(&bandB2Tool);
    filtersSection.addTool(&reRefTool);
    cleaningSection.addTool(&r1RejectTool);
    cleaningSection.addTool(&icaTool);
    visualizersSection.addTool(&map2DTool);
    visualizersSection.addTool(&topomapTool);
    visualizersSection.addTool(&signalProcessorTool);
    visualizersSection.addTool(&templateTool);
    visualizersSection.addTool(&testTool);
    visualizersSection.addTool(&kestrelTool);
    visualizersSection.addTool(&eegnetTool);
    analyzersSection.addTool(&sensorHealthCheckTool);
    analyzersSection.addTool(&statssTool);
    uiSection.addTool(&knobTool);
    classifiersSection.addTool(&naiveBayesQdaTool);
}

void MainComponent::Toolbox::paint(juce::Graphics& g)
{
    (void)g;
    // Plus d’annotation « BOITE A OUTILS »
}

void MainComponent::Toolbox::resized()
{
    const int sectionGap = 6;
    const int pad = 6;
    auto area = getLocalBounds().reduced(pad, pad);

    // Calculer et appliquer les bounds de chaque section (évite la superposition)
    int h1 = filtersSection.getPreferredHeight();
    filtersSection.setBounds(area.getX(), area.getY(), area.getWidth(), h1);
    area.removeFromTop(h1 + sectionGap);

    int h2 = visualizersSection.getPreferredHeight();
    visualizersSection.setBounds(area.getX(), area.getY(), area.getWidth(), h2);
    area.removeFromTop(h2 + sectionGap);

    int h3 = analyzersSection.getPreferredHeight();
    analyzersSection.setBounds(area.getX(), area.getY(), area.getWidth(), h3);
    area.removeFromTop(h3 + sectionGap);

    int h4 = cleaningSection.getPreferredHeight();
    cleaningSection.setBounds(area.getX(), area.getY(), area.getWidth(), h4);
    area.removeFromTop(h4 + sectionGap);

    int h5 = uiSection.getPreferredHeight();
    uiSection.setBounds(area.getX(), area.getY(), area.getWidth(), h5);
    area.removeFromTop(h5 + sectionGap);

    int h6 = classifiersSection.getPreferredHeight();
    classifiersSection.setBounds(area.getX(), area.getY(), area.getWidth(), h6);

    filtersSection.resized();
    visualizersSection.resized();
    analyzersSection.resized();
    cleaningSection.resized();
    uiSection.resized();
    classifiersSection.resized();
}

//==============================================================================
MainComponent::ProcessingStrip::AppliedTool::AppliedTool(const juce::String& name, double initialVal,
                                                       std::function<void(double)> onValChange,
                                                       std::function<void()> onRemove,
                                                       std::function<void()> onSettings) 
    : toolName(name) 
{
    isFilter = (name.containsIgnoreCase("PASS") || name.containsIgnoreCase("NOTCH") || name.containsIgnoreCase("BAND B1") || name.containsIgnoreCase("BAND B2") || name.containsIgnoreCase("FILTER") || name.containsIgnoreCase("PROCESSOR") || name.containsIgnoreCase("STATSS") || name.containsIgnoreCase("SENSOR HEALTH CHECK"));

    addAndMakeVisible(removeButton);
    removeButton.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    removeButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white.withAlpha(0.5f));
    removeButton.onClick = onRemove;

    addAndMakeVisible(settingsButton);
    settingsButton.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    settingsButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white.withAlpha(0.5f));
    settingsButton.onClick = onSettings;
    settingsButton.setVisible(onSettings != nullptr);

    if (isFilter)
    {
        addAndMakeVisible(paramSlider);
        paramSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        paramSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 40, 15);
        
        if (toolName == "LOW PASS") paramSlider.setRange(1.0, 100.0, 1.0);
        else if (toolName == "HIGH PASS") paramSlider.setRange(0.1, 20.0, 0.1);
        else if (toolName == "NOTCH") paramSlider.setRange(45.0, 55.0, 0.1);
        else if (toolName == "BAND B1" || toolName == "BAND B2") paramSlider.setRange(1.0, 100.0, 1.0);
        else paramSlider.setRange(1.0, 100.0, 1.0);

        paramSlider.setValue(initialVal > 0 ? initialVal : (toolName == "NOTCH" ? 50.0 : ((toolName == "BAND B1" || toolName == "BAND B2") ? 1.0 : 10.0)));
        paramSlider.setColour(juce::Slider::thumbColourId, juce::Colours::cyan);
        paramSlider.setColour(juce::Slider::trackColourId, juce::Colours::white.withAlpha(0.1f));
        paramSlider.onValueChange = [this, onValChange] { onValChange(paramSlider.getValue()); };
    }
}

void MainComponent::ProcessingStrip::AppliedTool::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().reduced(2).toFloat();
    const bool cleaningTool = (toolName == "R1 REJECT" || toolName == "NEURICA");
    g.setColour(cleaningTool ? juce::Colour(0xff00b8d4).withAlpha(0.14f) : juce::Colours::white.withAlpha(0.1f));
    g.fillRoundedRectangle(area, 4.0f);
    g.setColour(cleaningTool ? juce::Colour(0xff00b8d4).withAlpha(0.55f) : juce::Colours::white.withAlpha(0.4f));
    g.drawRoundedRectangle(area, 4.0f, 1.0f);
    
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.setColour(juce::Colours::white);
    g.drawText(toolName, area.removeFromTop(15).reduced(5, 0), juce::Justification::centredLeft, true);
}

void MainComponent::ProcessingStrip::AppliedTool::resized()
{
    auto area = getLocalBounds();
    removeButton.setBounds(area.removeFromRight(20).withSizeKeepingCentre(16, 16).translated(-2, 2));
    
    if (settingsButton.isVisible())
        settingsButton.setBounds(area.removeFromRight(20).withSizeKeepingCentre(16, 16).translated(-2, 2));

    if (isFilter)
    {
        area.removeFromTop(15);
        paramSlider.setBounds(area.reduced(5, 2));
    }
}

//==============================================================================
MainComponent::ProcessingStrip::ProcessingStrip(MainComponent& p) : parent(p) 
{
    addAndMakeVisible(fileSelector);
    fileSelector.setTextWhenNoChoicesAvailable("No files loaded");
    fileSelector.setTextWhenNothingSelected("Select active recording...");
    fileSelector.onChange = [this] {
        int idx = fileSelector.getSelectedId() - 1;
        if (idx >= 0) parent.selectRecording(idx);
    };

    addAndMakeVisible(selectorLabel);
    selectorLabel.setText("TARGET:", juce::dontSendNotification);
    selectorLabel.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    selectorLabel.setColour(juce::Label::textColourId, juce::Colours::white.withAlpha(0.5f));
}

void MainComponent::ProcessingStrip::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    
    // Fond de la bande avec un dégradé subtil
    juce::ColourGradient grad(juce::Colours::black.withAlpha(0.3f), 0, 0,
                              juce::Colours::black.withAlpha(0.1f), 0, area.getHeight(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(area, 6.0f);
    
    // Bordure d'accentuation si survolé par un drag
    if (isDraggingOver)
    {
        g.setColour(juce::Colours::cyan.withAlpha(0.4f));
        g.drawRoundedRectangle(area.reduced(1.0f), 6.0f, 2.0f);
    }
    else
    {
        g.setColour(juce::Colours::white.withAlpha(0.1f));
        g.drawRoundedRectangle(area.reduced(0.5f), 6.0f, 1.0f);
    }
    
    // Zone vide d'outils (à droite du sélecteur)
    auto toolZone = getLocalBounds().withTrimmedLeft(210);
    if (tools.isEmpty())
    {
        g.setColour(juce::Colours::white.withAlpha(0.2f));
        g.setFont(juce::FontOptions(13.0f, juce::Font::italic));
        g.drawText("DROP TOOLS HERE", toolZone, juce::Justification::centred);
    }
}

void MainComponent::ProcessingStrip::resized()
{
    auto area = getLocalBounds();
    
    // Layout du sélecteur à gauche
    auto selectorArea = area.removeFromLeft(200).reduced(10, 5);
    selectorLabel.setBounds(selectorArea.removeFromLeft(50));
    fileSelector.setBounds(selectorArea);
    
    updateLayout();
}

void MainComponent::ProcessingStrip::updateLayout()
{
    int x = 210;
    int toolW = 120;
    int gap = 8;
    
    for (auto* t : tools)
    {
        t->setBounds(x, 5, toolW, getHeight() - 10);
        x += toolW + gap;
    }
}

void MainComponent::ProcessingStrip::updateFileSelector()
{
    fileSelector.clear(juce::dontSendNotification);
    for (int i = 0; i < (int)parent.recordings.size(); ++i)
    {
        fileSelector.addItem(parent.recordings[i]->fileName, i + 1);
    }
    
    if (parent.selectedRecordingIdx >= 0)
        fileSelector.setSelectedId(parent.selectedRecordingIdx + 1, juce::dontSendNotification);
}

void MainComponent::ProcessingStrip::refreshFromCurrentRecording()
{
    tools.clear();
    
    if (parent.selectedRecordingIdx >= 0 && parent.selectedRecordingIdx < (int)parent.recordings.size())
    {
        auto& rec = *parent.recordings[parent.selectedRecordingIdx];
        for (int i = 0; i < (int)rec.appliedTools.size(); ++i)
        {
            auto& toolInfo = rec.appliedTools[i];
            
            std::function<void()> settingsCallback = nullptr;
            if (toolInfo.name == "NOTCH")
            {
                settingsCallback = [this, i]() {
                    auto* newWindow = new NotchWindow("NOTCH", parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);
                    newWindow->onParameterChanged = [this, newWindow]() {
                        parent.updateVisualizerProcessing();
                        if (auto* bandContent = dynamic_cast<BandB1Window::ContentComponent*>(newWindow->getContentComponent()))
                        {
                            const float low = bandContent->getBandFreqLow();
                            const float high = bandContent->getBandFreqHigh();
                            for (auto* topoWin : parent.testWindows)
                                if (auto* topoContent = dynamic_cast<TestWindow::ContentComponent*>(topoWin->getContentComponent()))
                                    topoContent->setActiveBand(low, high);
                        }
                    };
                    newWindow->onClose = [this, newWindow]() {
                        juce::MessageManager::callAsync([this, newWindow]() { parent.notchWindows.removeObject(newWindow); });
                    };
                    parent.notchWindows.add(newWindow);
                };
            }
            else if (toolInfo.name == "BAND B1" || toolInfo.name == "BAND B2")
            {
                settingsCallback = [this, i, toolName = toolInfo.name]() {
                    auto* newWindow = new BandB1Window(toolName, parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);
                    if (auto* content = dynamic_cast<BandB1Window::ContentComponent*>(newWindow->getContentComponent()))
                    {
                        content->setBandB1ToolIndex(i);
                        if (parent.selectedRecordingIdx >= 0 && parent.selectedRecordingIdx < (int)parent.recordings.size())
                        {
                            auto* rec = parent.recordings[parent.selectedRecordingIdx].get();
                            content->setRecording(rec);
                            if (!rec->fftFreqs.empty() && !rec->originalFftDataDb.empty())
                                content->setPsdIn(rec->fftFreqs, rec->originalFftDataDb);
                            if (!rec->fftFreqs.empty() && !rec->fftDataDb.empty())
                                content->setPsdOut(rec->fftFreqs, rec->fftDataDb);
                            updateBandB2ZScorePsd(rec, content);
                        }
                    }
                    newWindow->onParameterChanged = [this]() { parent.updateVisualizerProcessing(); };
                    newWindow->onBandListChanged = [this]() { refreshFromCurrentRecording(); };
                    if (toolName == "BAND B2")
                    {
                        newWindow->getBandB2ThresholdMode = [this]() { return parent.getBandB2ThresholdMode(); };
                        newWindow->onBandB2ThresholdModeChanged = [this](Recording::BandB2ThresholdMode m) {
                            parent.setBandB2ThresholdMode(m);
                            parent.updateVisualizerProcessing();
                        };
                        newWindow->getBandB2ThresholdPercent = [this](int toolIndex) -> float {
                            if (parent.selectedRecordingIdx < 0 || parent.selectedRecordingIdx >= (int)parent.recordings.size()) return -1.0f;
                            Recording* rec = parent.recordings[parent.selectedRecordingIdx].get();
                            if (!rec || toolIndex < 0 || toolIndex >= (int)rec->appliedTools.size()) return -1.0f;
                            if (rec->fftFreqs.empty() || rec->fftDataDb.empty() || rec->fftFreqs.size() != rec->fftDataDb.size()) return -1.0f;
                            const float minF = 0.5f, maxF = 80.0f;
                            double totalPower = 0.0;
                            for (size_t i = 0; i < rec->fftFreqs.size(); ++i)
                                if (rec->fftFreqs[i] >= minF && rec->fftFreqs[i] <= maxF)
                                    totalPower += std::pow(10.0, (double)rec->fftDataDb[i] * 0.1);
                            if (totalPower <= 0.0) return -1.0f;
                            const float thresholdDb = rec->appliedTools[toolIndex].thresholdDb;
                            double thresholdPower = std::pow(10.0, (double)thresholdDb * 0.1);
                            return (float)(100.0 * thresholdPower / totalPower);
                        };
                        newWindow->onBandB2ThresholdPercentChanged = [this](int toolIndex, float percent) {
                            if (parent.selectedRecordingIdx < 0 || parent.selectedRecordingIdx >= (int)parent.recordings.size()) return;
                            Recording* rec = parent.recordings[parent.selectedRecordingIdx].get();
                            if (!rec || toolIndex < 0 || toolIndex >= (int)rec->appliedTools.size()) return;
                            if (rec->fftFreqs.empty() || rec->fftDataDb.empty() || rec->fftFreqs.size() != rec->fftDataDb.size()) return;
                            const float minF = 0.5f, maxF = 80.0f;
                            double totalPower = 0.0;
                            for (size_t i = 0; i < rec->fftFreqs.size(); ++i)
                                if (rec->fftFreqs[i] >= minF && rec->fftFreqs[i] <= maxF)
                                    totalPower += std::pow(10.0, (double)rec->fftDataDb[i] * 0.1);
                            if (totalPower <= 0.0) return;
                            double thresholdPower = (double)(juce::jlimit(0.0f, 100.0f, percent) / 100.0f) * totalPower;
                            float dB = (thresholdPower > 1e-30) ? (float)(10.0 * std::log10(thresholdPower)) : -70.0f;
                            rec->appliedTools[toolIndex].thresholdDb = juce::jlimit(-68.0f, 96.0f, dB);  // plafond aligné avec BandB1Window kThresholdDbMax
                            if (parent.selectedRecordingIdx >= 0) parent.updateVisualizerProcessing();
                        };
                        newWindow->onPsdBaselineChanged = [this, newWindow](double startSec, double endSec) {
                            if (parent.selectedRecordingIdx < 0 || parent.selectedRecordingIdx >= (int)parent.recordings.size()) return;
                            Recording* rec = parent.recordings[parent.selectedRecordingIdx].get();
                            if (!rec) return;
                            rec->psdBaselineStartSec = startSec;
                            rec->psdBaselineEndSec = endSec;
                            auto* content = dynamic_cast<BandB1Window::ContentComponent*>(newWindow->getContentComponent());
                            if (content) { updateBandB2ZScorePsd(rec, content); content->repaint(); }
                        };
                    }
                    newWindow->onClose = [this, newWindow]() {
                        juce::MessageManager::callAsync([this, newWindow]() { parent.bandB1Windows.removeObject(newWindow); });
                    };
                    parent.bandB1Windows.add(newWindow);
                };
            }
            else if (toolInfo.name == "LOW PASS" || toolInfo.name == "HIGH PASS" || toolInfo.name == "FILTER PRO")
            {
                settingsCallback = [this, name = toolInfo.name, i]() {
                    auto* newWindow = new FilterParametersWindow(name);
                    
                    // Pré-remplir les réglages de la fenêtre avec les valeurs de l'outil existant
                    if (parent.selectedRecordingIdx >= 0)
                    {
                        auto& rec = *parent.recordings[parent.selectedRecordingIdx];
                        if (i >= 0 && i < (int)rec.appliedTools.size())
                        {
                            auto& tool = rec.appliedTools[i];
                            if (auto* content = dynamic_cast<FilterParametersWindow::ContentComponent*>(newWindow->getContentComponent()))
                            {
                                content->settings.filterCutoff = (float)tool.value;
                                content->settings.filterGain = tool.gain;
                                content->settings.filterQ = tool.q;
                                content->settings.filterOrder = tool.order;
                                content->settings.filterSlope = tool.slope;
                                if (tool.name == "FILTER PRO")
                                    content->typeSelector.setText(tool.filterType, juce::dontSendNotification);
                                
                                content->spectrumGraph.currentType = (tool.name == "FILTER PRO") ? tool.filterType : tool.name;
                                content->spectrumGraph.previousType = content->spectrumGraph.currentType;
                                content->updateParameterVisibility();
                            }
                        }
                    }
                    if (auto* content = dynamic_cast<FilterParametersWindow::ContentComponent*>(newWindow->getContentComponent()))
                        content->setRecording(parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);

                    newWindow->onParameterChanged = [this, name, newWindow, i]() {
                        if (parent.selectedRecordingIdx >= 0)
                        {
                            parent.pushCanvasStateForUndo();
                            auto& rec = *parent.recordings[parent.selectedRecordingIdx];
                            if (i >= 0 && i < (int)rec.appliedTools.size())
                            {
                                auto& tool = rec.appliedTools[i];
                                if (auto* content = dynamic_cast<FilterParametersWindow::ContentComponent*>(newWindow->getContentComponent()))
                                {
                                    tool.filterType = (name == "FILTER PRO") ? content->typeSelector.getText() : name;
                                    tool.order = content->settings.filterOrder;
                                    tool.q = content->settings.filterQ;
                                    tool.gain = content->settings.filterGain;
                                    tool.slope = content->settings.filterSlope;
                                    tool.value = content->settings.filterCutoff;
                                }
                            }
                        }
                        parent.updateVisualizerProcessing();
                    };

                    newWindow->onClose = [this, newWindow]() {
                        juce::MessageManager::callAsync([this, newWindow]() {
                            parent.filterWindows.removeObject(newWindow);
                        });
                    };
                    parent.filterWindows.add(newWindow);
                };
            }
            else if (toolInfo.name == "SIGNAL PROCESSOR")
            {
                settingsCallback = [this, name = toolInfo.name, i]() {
                    auto* newWindow = new SignalProcessorWindow(name, parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);
                    
                    // Pré-remplir les réglages de la fenêtre avec les valeurs de l'outil existant
                    if (parent.selectedRecordingIdx >= 0)
                    {
                        auto& rec = *parent.recordings[parent.selectedRecordingIdx];
                            // Fenêtre vide pour l'instant
                    }

                    newWindow->onParameterChanged = [this, name, newWindow, i]() {
                        if (parent.selectedRecordingIdx >= 0)
                        {
                            parent.pushCanvasStateForUndo();
                            auto& rec = *parent.recordings[parent.selectedRecordingIdx];
                            if (i >= 0 && i < (int)rec.appliedTools.size())
                            {
                                auto& tool = rec.appliedTools[i];
                                // Fenêtre vide pour l'instant
                            }
                        }
                        parent.updateVisualizerProcessing();
                    };

                    newWindow->onClose = [this, newWindow]() {
                        juce::MessageManager::callAsync([this, newWindow]() {
                            parent.signalProcessorWindows.removeObject(newWindow);
                        });
                    };
                    parent.signalProcessorWindows.add(newWindow);
                };
            }
            else if (toolInfo.name == "2D MAP")
            {
                settingsCallback = [this, name = toolInfo.name]() {
                    Recording* rec = parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr;
                    auto* newWindow = new Map2DWindow(name, rec);
                    newWindow->onClose = [this, newWindow]() {
                        juce::MessageManager::callAsync([this, newWindow]() { parent.map2DWindows.removeObject(newWindow); });
                    };
                    parent.map2DWindows.add(newWindow);
                };
            }
            else if (toolInfo.name == "TOPOMAP")
            {
                settingsCallback = [this, name = toolInfo.name]() {
                    Recording* rec = parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr;
                    auto* newWindow = new TopomapWindow(name, rec);
                    newWindow->onClose = [this, newWindow]() {
                        juce::MessageManager::callAsync([this, newWindow]() { parent.topomapWindows.removeObject(newWindow); });
                    };
                    parent.topomapWindows.add(newWindow);
                };
            }
            else if (toolInfo.name == "R1 REJECT")
            {
                settingsCallback = [this, name = toolInfo.name]() {
                    Recording* rec = parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr;
                    auto* newWindow = new R1RejectWindow(name, rec);
                    newWindow->onClose = [this, newWindow]() {
                        juce::MessageManager::callAsync([this, newWindow]() { parent.r1RejectWindows.removeObject(newWindow); });
                    };
                    parent.r1RejectWindows.add(newWindow);
                };
            }
            else if (toolInfo.name == "NEURICA")
            {
                settingsCallback = [this, name = toolInfo.name]() {
                    Recording* rec = parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr;
                    auto* newWindow = new ICAWindow(name, rec);
                    newWindow->onIcaRunComplete = [this]() { parent.updateVisualizerProcessing(); };
                    newWindow->onClose = [this, newWindow]() {
                        juce::MessageManager::callAsync([this, newWindow]() { parent.icaWindows.removeObject(newWindow); });
                    };
                    parent.icaWindows.add(newWindow);
                };
            }
            else if (toolInfo.name == "SENSOR HEALTH CHECK")
            {
                settingsCallback = [this, name = toolInfo.name, i]() {
                    auto* newWindow = new SensorHealthCheckWindow(name, parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);

                    newWindow->onParameterChanged = [this, name, newWindow, i]() {
                        if (parent.selectedRecordingIdx >= 0)
                        {
                            parent.pushCanvasStateForUndo();
                            auto& rec = *parent.recordings[parent.selectedRecordingIdx];
                            if (i >= 0 && i < (int)rec.appliedTools.size())
                            {
                                auto& tool = rec.appliedTools[i];
                                // Logique spécifique au Sensor Health Check
                            }
                        }
                        parent.updateVisualizerProcessing();
                    };

                    newWindow->onClose = [this, newWindow]() {
                        juce::MessageManager::callAsync([this, newWindow]() {
                            parent.sensorHealthCheckWindows.removeObject(newWindow);
                        });
                    };
                    parent.sensorHealthCheckWindows.add(newWindow);
                };
            }
            else if (toolInfo.name == "STATSS")
            {
                settingsCallback = [this, name = toolInfo.name, i]() {
                    auto* newWindow = new StatsWindow(name, parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);

                    newWindow->onClose = [this, newWindow]() {
                        juce::MessageManager::callAsync([this, newWindow]() {
                            parent.statssWindows.removeObject(newWindow);
                        });
                    };
                    parent.statssWindows.add(newWindow);
                };
            }
            else if (toolInfo.name == "TEMPLATE")
            {
                settingsCallback = [this, name = toolInfo.name, i]() {
                    auto* newWindow = new TemplateWindow(name, parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);

                    newWindow->onClose = [this, newWindow]() {
                        juce::MessageManager::callAsync([this, newWindow]() {
                            parent.templateWindows.removeObject(newWindow);
                        });
                    };
                    parent.templateWindows.add(newWindow);
                };
            }
            else if (toolInfo.name == "EEGNET")
            {
                settingsCallback = [this, name = toolInfo.name, i]() {
                    auto* newWindow = new TemplateWindow(name, parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);

                    newWindow->onClose = [this, newWindow]() {
                        juce::MessageManager::callAsync([this, newWindow]() {
                            parent.templateWindows.removeObject(newWindow);
                        });
                    };
                    parent.templateWindows.add(newWindow);
                };
            }
            else if (toolInfo.name == "KNOB")
            {
                settingsCallback = [this]() {
                    auto* newWindow = new KnobWindow();
                    newWindow->onClose = [this, newWindow]() {
                        juce::MessageManager::callAsync([this, newWindow]() {
                            parent.knobWindows.removeObject(newWindow);
                        });
                    };
                    parent.knobWindows.add(newWindow);
                };
            }
            else if (toolInfo.name == NaiveBayesQdaTool::displayName())
            {
                settingsCallback = [this, name = toolInfo.name]() {
                    auto* newWindow = new NaiveBayesQdaWindow(name, parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);
                    newWindow->onClose = [this, newWindow]() {
                        juce::MessageManager::callAsync([this, newWindow]() {
                            parent.naiveBayesQdaWindows.removeObject(newWindow);
                        });
                    };
                    parent.naiveBayesQdaWindows.add(newWindow);
                };
            }
            else if (toolInfo.name == "Exponent")
            {
                settingsCallback = [this, name = toolInfo.name, i]() {
                    auto* newWindow = new TestWindow(name, parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);
                    newWindow->setOnElectrodeClicked([this](int channelIndex) {
                        if (parent.selectedRecordingIdx < 0 || parent.selectedRecordingIdx >= (int)parent.recordings.size()) return;
                        Recording* rec = parent.recordings[parent.selectedRecordingIdx].get();
                        if (!rec) return;
                        rec->psdReferenceChannelIndex = channelIndex;
                        parent.updateVisualizerProcessing();
                    });

                    newWindow->onClose = [this, newWindow]() {
                        juce::MessageManager::callAsync([this, newWindow]() {
                            parent.testWindows.removeObject(newWindow);
                        });
                    };
                    parent.testWindows.add(newWindow);
                };
            }

            auto* newTool = new AppliedTool(toolInfo.name, toolInfo.value,
                [this, i](double newVal) {
                    if (parent.selectedRecordingIdx >= 0 && parent.selectedRecordingIdx < (int)parent.recordings.size()) {
                        auto& rec = *parent.recordings[parent.selectedRecordingIdx];
                        if (i >= 0 && i < (int)rec.appliedTools.size()) {
                            parent.pushCanvasStateForUndo();
                            rec.appliedTools[i].value = newVal;
                            parent.updateVisualizerProcessing();
                        }
                    }
                },
                [this, i]() {
                    if (parent.selectedRecordingIdx >= 0 && parent.selectedRecordingIdx < (int)parent.recordings.size()) {
                        auto& rec = *parent.recordings[parent.selectedRecordingIdx];
                        if (i >= 0 && i < (int)rec.appliedTools.size()) {
                            parent.pushCanvasStateForUndo();
                            int recIdx = parent.selectedRecordingIdx;
                            const auto removedToolName = rec.appliedTools[(size_t)i].name;
                            int oldSize = (int)rec.appliedTools.size();
                            rec.appliedTools.erase(rec.appliedTools.begin() + i);
                            auto& m = parent.toolPositionsOnCanvas;
                            m.erase({recIdx, i});
                            for (int j = i + 1; j < oldSize; ++j) {
                                auto it = m.find({recIdx, j});
                                if (it != m.end()) {
                                    m[{recIdx, j - 1}] = it->second;
                                    m.erase(it);
                                }
                            }
                            auto itSrc = parent.toolInputSourceByRecording_.find(recIdx);
                            if (itSrc != parent.toolInputSourceByRecording_.end()) {
                                auto& oldV = itSrc->second;
                                int oldN = (int)oldV.size();
                                std::vector<int> newV;
                                newV.reserve(oldN - 1);
                                for (int k = 0; k < oldN; ++k) {
                                    if (k == i) continue;
                                    int v = oldV[k];
                                    if (v == i) v = -2;
                                    else if (v > i) v--;
                                    newV.push_back(v);
                                }
                                parent.toolInputSourceByRecording_[recIdx] = std::move(newV);
                            }

                            // Universal tool behavior: closing windows when tool is removed.
                            if (removedToolName == "2D MAP")
                            {
                                for (auto* w : parent.map2DWindows)
                                    if (w != nullptr) w->closeButtonPressed();
                            }
                            if (removedToolName == "TOPOMAP")
                            {
                                for (auto* w : parent.topomapWindows)
                                    if (w != nullptr) w->closeButtonPressed();
                            }
                            if (removedToolName == "R1 REJECT")
                            {
                                for (auto* w : parent.r1RejectWindows)
                                    if (w != nullptr) w->closeButtonPressed();
                            }
                            if (removedToolName == "NEURICA")
                            {
                                for (auto* w : parent.icaWindows)
                                    if (w != nullptr) w->closeButtonPressed();
                            }
                            juce::MessageManager::callAsync([this]() {
                                refreshFromCurrentRecording();
                                parent.updateVisualizerProcessing();
                            });
                        }
                    }
                },
                settingsCallback);
            tools.add(newTool);
            addAndMakeVisible(newTool);
        }
    }
    
    updateLayout();
    repaint();
}

bool MainComponent::ProcessingStrip::isInterestedInDragSource(const juce::DragAndDropTarget::SourceDetails&) 
{ 
    return parent.selectedRecordingIdx >= 0; 
}

void MainComponent::ProcessingStrip::itemDragEnter(const juce::DragAndDropTarget::SourceDetails&) { isDraggingOver = true; repaint(); }
void MainComponent::ProcessingStrip::itemDragExit(const juce::DragAndDropTarget::SourceDetails&) { isDraggingOver = false; repaint(); }

void MainComponent::ProcessingStrip::itemDropped(const juce::DragAndDropTarget::SourceDetails& dragSourceDetails)
{
    isDraggingOver = false;
    
    if (parent.selectedRecordingIdx >= 0)
    {
        parent.pushCanvasStateForUndo();
        juce::String toolName = dragSourceDetails.description.toString();
        
        double initialVal = 50.0;
        if (toolName == "LOW PASS") initialVal = 0.0;
        else if (toolName == "HIGH PASS") initialVal = 1.0;
        else if (toolName == "NOTCH") initialVal = 50.0;
        else if (toolName == "BAND B1" || toolName == "BAND B2") initialVal = 1.0;
        else if (toolName == "FILTER PRO") initialVal = 50.0;
        else if (toolName == "RE-REF") initialVal = -1.0; // -1 = moyenne (CAR)
        else if (toolName == "2D MAP") initialVal = 1.0;
        else if (toolName == "TOPOMAP") initialVal = 1.0;
        else if (toolName == "R1 REJECT") initialVal = 1.0;
        else if (toolName == "NEURICA") initialVal = 1.0;
        else if (toolName == "SIGNAL PROCESSOR") initialVal = 1.0;
        else if (toolName == "SENSOR HEALTH CHECK") initialVal = 1.0;
        else if (toolName == "STATSS") initialVal = 1.0; // Initial value for STATSS
        else if (toolName == "Exponent") initialVal = 1.0; // Initial value for Exponent
        else if (toolName == "EEGNET") initialVal = 1.0;
        else if (toolName == "KNOB") initialVal = 1.0;
        else if (toolName == NaiveBayesQdaTool::displayName()) initialVal = 1.0;

        if (toolName == "NOTCH")
        {
            Recording::ToolInstance notchTool;
            notchTool.name = "NOTCH";
            notchTool.value = 50.0;
            notchTool.filterType = "Notch";
            notchTool.order = 1;
            notchTool.q = 30.0f;
            parent.recordings[parent.selectedRecordingIdx]->appliedTools.push_back(notchTool);
        }
        else if (toolName == "BAND B1" || toolName == "BAND B2")
        {
            parent.recordings[parent.selectedRecordingIdx]->appliedTools.push_back({ toolName, initialVal });
        }
        else
            parent.recordings[parent.selectedRecordingIdx]->appliedTools.push_back({ toolName, initialVal });
        parent.ensureToolInputSourceSize(parent.selectedRecordingIdx);
        refreshFromCurrentRecording();
        parent.updateVisualizerProcessing();

        if (toolName == "NOTCH")
        {
            int toolIdx = (int)parent.recordings[parent.selectedRecordingIdx]->appliedTools.size() - 1;
            auto* newWindow = new NotchWindow(toolName, parent.recordings[parent.selectedRecordingIdx].get());
            if (auto* content = dynamic_cast<NotchWindow::ContentComponent*>(newWindow->getContentComponent()))
                content->setNotchToolIndex(toolIdx);
            newWindow->onParameterChanged = [this, newWindow]() {
                parent.updateVisualizerProcessing();
                if (auto* bandContent = dynamic_cast<BandB1Window::ContentComponent*>(newWindow->getContentComponent()))
                {
                    const float low = bandContent->getBandFreqLow();
                    const float high = bandContent->getBandFreqHigh();
                    for (auto* topoWin : parent.testWindows)
                        if (auto* topoContent = dynamic_cast<TestWindow::ContentComponent*>(topoWin->getContentComponent()))
                            topoContent->setActiveBand(low, high);
                }
            };
            newWindow->onClose = [this, newWindow]() {
                juce::MessageManager::callAsync([this, newWindow]() { parent.notchWindows.removeObject(newWindow); });
            };
            parent.notchWindows.add(newWindow);
        }
        else if (toolName == "BAND B1" || toolName == "BAND B2")
        {
            int toolIdx = (int)parent.recordings[parent.selectedRecordingIdx]->appliedTools.size() - 1;
            auto* newWindow = new BandB1Window(toolName, parent.recordings[parent.selectedRecordingIdx].get());
            if (auto* content = dynamic_cast<BandB1Window::ContentComponent*>(newWindow->getContentComponent()))
            {
                content->setBandB1ToolIndex(toolIdx);
                if (parent.selectedRecordingIdx >= 0 && parent.selectedRecordingIdx < (int)parent.recordings.size())
                {
                    auto* rec = parent.recordings[parent.selectedRecordingIdx].get();
                    content->setRecording(rec);
                    if (!rec->fftFreqs.empty() && !rec->originalFftDataDb.empty())
                        content->setPsdIn(rec->fftFreqs, rec->originalFftDataDb);
                    if (!rec->fftFreqs.empty() && !rec->fftDataDb.empty())
                        content->setPsdOut(rec->fftFreqs, rec->fftDataDb);
                    updateBandB2ZScorePsd(rec, content);
                }
            }
            newWindow->onParameterChanged = [this]() { parent.updateVisualizerProcessing(); };
            newWindow->onBandListChanged = [this]() { refreshFromCurrentRecording(); };
            if (toolName == "BAND B2")
            {
                newWindow->getBandB2ThresholdMode = [this]() { return parent.getBandB2ThresholdMode(); };
                newWindow->onBandB2ThresholdModeChanged = [this](Recording::BandB2ThresholdMode m) {
                    parent.setBandB2ThresholdMode(m);
                    parent.updateVisualizerProcessing();
                };
                newWindow->getBandB2ThresholdPercent = [this](int toolIndex) -> float {
                    if (parent.selectedRecordingIdx < 0 || parent.selectedRecordingIdx >= (int)parent.recordings.size()) return -1.0f;
                    Recording* rec = parent.recordings[parent.selectedRecordingIdx].get();
                    if (!rec || toolIndex < 0 || toolIndex >= (int)rec->appliedTools.size()) return -1.0f;
                    if (rec->fftFreqs.empty() || rec->fftDataDb.empty() || rec->fftFreqs.size() != rec->fftDataDb.size()) return -1.0f;
                    const float minF = 0.5f, maxF = 80.0f;
                    double totalPower = 0.0;
                    for (size_t i = 0; i < rec->fftFreqs.size(); ++i)
                        if (rec->fftFreqs[i] >= minF && rec->fftFreqs[i] <= maxF)
                            totalPower += std::pow(10.0, (double)rec->fftDataDb[i] * 0.1);
                    if (totalPower <= 0.0) return -1.0f;
                    const float thresholdDb = rec->appliedTools[toolIndex].thresholdDb;
                    double thresholdPower = std::pow(10.0, (double)thresholdDb * 0.1);
                    return (float)(100.0 * thresholdPower / totalPower);
                };
                newWindow->onBandB2ThresholdPercentChanged = [this](int toolIndex, float percent) {
                    if (parent.selectedRecordingIdx < 0 || parent.selectedRecordingIdx >= (int)parent.recordings.size()) return;
                    Recording* rec = parent.recordings[parent.selectedRecordingIdx].get();
                    if (!rec || toolIndex < 0 || toolIndex >= (int)rec->appliedTools.size()) return;
                    if (rec->fftFreqs.empty() || rec->fftDataDb.empty() || rec->fftFreqs.size() != rec->fftDataDb.size()) return;
                    const float minF = 0.5f, maxF = 80.0f;
                    double totalPower = 0.0;
                    for (size_t i = 0; i < rec->fftFreqs.size(); ++i)
                        if (rec->fftFreqs[i] >= minF && rec->fftFreqs[i] <= maxF)
                            totalPower += std::pow(10.0, (double)rec->fftDataDb[i] * 0.1);
                    if (totalPower <= 0.0) return;
                    double thresholdPower = (double)(juce::jlimit(0.0f, 100.0f, percent) / 100.0f) * totalPower;
                    float dB = (thresholdPower > 1e-30) ? (float)(10.0 * std::log10(thresholdPower)) : -70.0f;
                    rec->appliedTools[toolIndex].thresholdDb = juce::jlimit(-68.0f, 96.0f, dB);  // plafond aligné avec BandB1Window kThresholdDbMax
                    if (parent.selectedRecordingIdx >= 0) parent.updateVisualizerProcessing();
                };
                newWindow->onPsdBaselineChanged = [this, newWindow](double startSec, double endSec) {
                    if (parent.selectedRecordingIdx < 0 || parent.selectedRecordingIdx >= (int)parent.recordings.size()) return;
                    Recording* rec = parent.recordings[parent.selectedRecordingIdx].get();
                    if (!rec) return;
                    rec->psdBaselineStartSec = startSec;
                    rec->psdBaselineEndSec = endSec;
                    auto* content = dynamic_cast<BandB1Window::ContentComponent*>(newWindow->getContentComponent());
                    if (content) { updateBandB2ZScorePsd(rec, content); content->repaint(); }
                };
            }
            newWindow->onClose = [this, newWindow]() {
                juce::MessageManager::callAsync([this, newWindow]() { parent.bandB1Windows.removeObject(newWindow); });
            };
            parent.bandB1Windows.add(newWindow);
        }
        else if (toolName == "RE-REF")
        {
            int toolIdx = (int)parent.recordings[parent.selectedRecordingIdx]->appliedTools.size() - 1;
            auto* newWindow = new ReRefWindow(toolName, parent.recordings[parent.selectedRecordingIdx].get());
            if (auto* content = dynamic_cast<ReRefWindow::ContentComponent*>(newWindow->getContentComponent()))
            {
                content->setRecording(parent.recordings[parent.selectedRecordingIdx].get());
                content->setToolIndex(toolIdx);
            }
            newWindow->onParameterChanged = [this]() { parent.updateVisualizerProcessing(); };
            newWindow->onTopoBandSelected = [this](float lowHz, float highHz) {
                for (auto* topoWin : parent.testWindows)
                    if (auto* topoContent = dynamic_cast<TestWindow::ContentComponent*>(topoWin->getContentComponent()))
                        topoContent->setActiveBand(lowHz, highHz);
            };
            newWindow->onLinesToggled = [this](bool show) {
                for (auto* topoWin : parent.testWindows)
                    if (auto* topoContent = dynamic_cast<TestWindow::ContentComponent*>(topoWin->getContentComponent()))
                        topoContent->setShowContaminationLinesAfter(show);
            };
            newWindow->onDeltaHeadToggled = [this](bool show) {
                for (auto* topoWin : parent.testWindows)
                    if (auto* topoContent = dynamic_cast<TestWindow::ContentComponent*>(topoWin->getContentComponent()))
                        topoContent->setShowDeltaHead(show);
            };
            newWindow->onVisualBypassChanged = [this, toolIdx](bool enabled) {
                if (parent.selectedRecordingIdx < 0) return;
                parent.toolVisualBypassByRecAndTool_[{ parent.selectedRecordingIdx, toolIdx }] = enabled;
                parent.updateVisualizerProcessing();
            };
            newWindow->onClose = [this, newWindow]() {
                juce::MessageManager::callAsync([this, newWindow]() { parent.reRefWindows.removeObject(newWindow); });
            };
            parent.reRefWindows.add(newWindow);
        }
        else if (toolName == "2D MAP")
        {
            auto* newWindow = new Map2DWindow(toolName, parent.recordings[parent.selectedRecordingIdx].get());
            newWindow->onClose = [this, newWindow]() {
                juce::MessageManager::callAsync([this, newWindow]() { parent.map2DWindows.removeObject(newWindow); });
            };
            parent.map2DWindows.add(newWindow);
        }
        else if (toolName == "TOPOMAP")
        {
            auto* newWindow = new TopomapWindow(toolName, parent.recordings[parent.selectedRecordingIdx].get());
            newWindow->onClose = [this, newWindow]() {
                juce::MessageManager::callAsync([this, newWindow]() { parent.topomapWindows.removeObject(newWindow); });
            };
            parent.topomapWindows.add(newWindow);
        }
        else if (toolName == "R1 REJECT")
        {
            auto* newWindow = new R1RejectWindow(toolName, parent.recordings[parent.selectedRecordingIdx].get());
            newWindow->onClose = [this, newWindow]() {
                juce::MessageManager::callAsync([this, newWindow]() { parent.r1RejectWindows.removeObject(newWindow); });
            };
            parent.r1RejectWindows.add(newWindow);
        }
        else if (toolName == "NEURICA")
        {
            auto* newWindow = new ICAWindow(toolName, parent.recordings[parent.selectedRecordingIdx].get());
            newWindow->onIcaRunComplete = [this]() { parent.updateVisualizerProcessing(); };
            newWindow->onClose = [this, newWindow]() {
                juce::MessageManager::callAsync([this, newWindow]() { parent.icaWindows.removeObject(newWindow); });
            };
            parent.icaWindows.add(newWindow);
        }
        else if (toolName == "LOW PASS" || toolName == "HIGH PASS" || toolName == "FILTER PRO")
        {
            auto* newWindow = new FilterParametersWindow(toolName);
            int toolIdx = (int)parent.recordings[parent.selectedRecordingIdx]->appliedTools.size() - 1;
            if (auto* content = dynamic_cast<FilterParametersWindow::ContentComponent*>(newWindow->getContentComponent()))
                content->setRecording(parent.recordings[parent.selectedRecordingIdx].get());

            newWindow->onParameterChanged = [this, toolName, newWindow, toolIdx]() {
                if (parent.selectedRecordingIdx >= 0)
                {
                    parent.pushCanvasStateForUndo();
                    auto& rec = *parent.recordings[parent.selectedRecordingIdx];
                    if (toolIdx >= 0 && toolIdx < (int)rec.appliedTools.size())
                    {
                        auto& tool = rec.appliedTools[toolIdx];
                        if (auto* content = dynamic_cast<FilterParametersWindow::ContentComponent*>(newWindow->getContentComponent()))
                        {
                            tool.filterType = (toolName == "FILTER PRO") ? content->typeSelector.getText() : toolName;
                            tool.order = content->settings.filterOrder;
                            tool.q = content->settings.filterQ;
                            tool.gain = content->settings.filterGain;
                            tool.slope = content->settings.filterSlope;
                            tool.value = content->settings.filterCutoff;
                        }
                    }
                }
                parent.updateVisualizerProcessing();
            };
            newWindow->onClose = [this, newWindow]() {
                juce::MessageManager::callAsync([this, newWindow]() {
                    parent.filterWindows.removeObject(newWindow);
                });
            };
            parent.filterWindows.add(newWindow);
        }
        // Si c'est le Signal Processor, on ouvre sa fenêtre
        else if (toolName == "SIGNAL PROCESSOR")
        {
            auto* newWindow = new SignalProcessorWindow(toolName, parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);
            int toolIdx = (int)parent.recordings[parent.selectedRecordingIdx]->appliedTools.size() - 1;

            newWindow->onParameterChanged = [this, toolName, newWindow, toolIdx]() {
                if (parent.selectedRecordingIdx >= 0)
                {
                    parent.pushCanvasStateForUndo();
                    auto& rec = *parent.recordings[parent.selectedRecordingIdx];
                    if (toolIdx >= 0 && toolIdx < (int)rec.appliedTools.size())
                    {
                        auto& tool = rec.appliedTools[toolIdx];
                        // Fenêtre vide pour l'instant
                    }
                }
                parent.updateVisualizerProcessing();
            };
            newWindow->onClose = [this, newWindow]() {
                juce::MessageManager::callAsync([this, newWindow]() {
                    parent.signalProcessorWindows.removeObject(newWindow);
                });
            };
            parent.signalProcessorWindows.add(newWindow);
        }
        // Si c'est le Sensor Health Check, on ouvre sa fenêtre
        else if (toolName == "SENSOR HEALTH CHECK")
        {
            auto* newWindow = new SensorHealthCheckWindow(toolName, parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);
            int toolIdx = (int)parent.recordings[parent.selectedRecordingIdx]->appliedTools.size() - 1;

            newWindow->onParameterChanged = [this, toolName, newWindow, toolIdx]() {
                if (parent.selectedRecordingIdx >= 0)
                {
                    parent.pushCanvasStateForUndo();
                    auto& rec = *parent.recordings[parent.selectedRecordingIdx];
                    if (toolIdx >= 0 && toolIdx < (int)rec.appliedTools.size())
                    {
                        auto& tool = rec.appliedTools[toolIdx];
                        // Mettre à jour les paramètres spécifiques si nécessaire
                    }
                }
                parent.updateVisualizerProcessing();
            };
            newWindow->onClose = [this, newWindow]() {
                juce::MessageManager::callAsync([this, newWindow]() {
                    parent.sensorHealthCheckWindows.removeObject(newWindow);
                });
            };
            parent.sensorHealthCheckWindows.add(newWindow);
        }
        else if (toolName == "STATSS")
        {
            auto* newWindow = new StatsWindow(toolName, parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);
            
            newWindow->onClose = [this, newWindow]() {
                juce::MessageManager::callAsync([this, newWindow]() {
                    parent.statssWindows.removeObject(newWindow);
                });
            };
            parent.statssWindows.add(newWindow);
        }
        else if (toolName == "TEMPLATE")
        {
            auto* newWindow = new TemplateWindow(toolName, parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);
            
            newWindow->onClose = [this, newWindow]() {
                juce::MessageManager::callAsync([this, newWindow]() {
                    parent.templateWindows.removeObject(newWindow);
                });
            };
            parent.templateWindows.add(newWindow);
        }
        else if (toolName == "Exponent")
        {
            auto* newWindow = new TestWindow(toolName, parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);
            newWindow->setOnElectrodeClicked([this](int channelIndex) {
                if (parent.selectedRecordingIdx < 0 || parent.selectedRecordingIdx >= (int)parent.recordings.size()) return;
                Recording* rec = parent.recordings[parent.selectedRecordingIdx].get();
                if (!rec) return;
                rec->psdReferenceChannelIndex = channelIndex;
                parent.updateVisualizerProcessing();
            });
            
            newWindow->onClose = [this, newWindow]() {
                juce::MessageManager::callAsync([this, newWindow]() {
                    parent.testWindows.removeObject(newWindow);
                });
            };
            parent.testWindows.add(newWindow);
        }
        else if (toolName == "EEGNET")
        {
            auto* newWindow = new TemplateWindow(toolName, parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);
            newWindow->onClose = [this, newWindow]() {
                juce::MessageManager::callAsync([this, newWindow]() {
                    parent.templateWindows.removeObject(newWindow);
                });
            };
            parent.templateWindows.add(newWindow);
        }
        else if (toolName == "KNOB")
        {
            auto* newWindow = new KnobWindow();
            newWindow->onClose = [this, newWindow]() {
                juce::MessageManager::callAsync([this, newWindow]() {
                    parent.knobWindows.removeObject(newWindow);
                });
            };
            parent.knobWindows.add(newWindow);
        }
        else if (toolName == NaiveBayesQdaTool::displayName())
        {
            auto* newWindow = new NaiveBayesQdaWindow(toolName, parent.selectedRecordingIdx >= 0 ? parent.recordings[parent.selectedRecordingIdx].get() : nullptr);
            newWindow->onClose = [this, newWindow]() {
                juce::MessageManager::callAsync([this, newWindow]() {
                    parent.naiveBayesQdaWindows.removeObject(newWindow);
                });
            };
            parent.naiveBayesQdaWindows.add(newWindow);
        }
    }
}

//==============================================================================
// HomeCanvas : environnement 2D zoomable/pannable (onglets HOME et RELATION)
//==============================================================================
MainComponent::HomeCanvas::HomeCanvas(MainComponent& p)
    : parent(p), canvasContent(*this)
{
    addAndMakeVisible(canvasContent);
}

void MainComponent::HomeCanvas::mouseEnter (const juce::MouseEvent&)
{
    parent.lastInteracted2DView_ = this;
    parent.noteMainAreaContentFocused (this);
}

void MainComponent::HomeCanvas::startUiTimer()
{
    const int ms = (this == &parent.relationCanvas) ? 4 : 8;
    startTimer(ms);
}

void MainComponent::HomeCanvas::resized()
{
    updateMinZoom();
    if (getWidth() > 0 && getHeight() > 0 && !isTimerRunning())
        startUiTimer();
    int contentW = juce::jmax(canvasWidth_, (int)std::ceil(getWidth() / minZoom_));
    int contentH = juce::jmax(canvasHeight_, (int)std::ceil(getHeight() / minZoom_));
    canvasContent.setBounds(0, 0, contentW, contentH);
    if (viewZoom_ < minZoom_)
        viewZoom_ = minZoom_;
    if (!initialViewCentered_ && getWidth() > 0 && getHeight() > 0) {
        int cw = canvasContent.getWidth();
        int ch = canvasContent.getHeight();
        viewPanX_ = (int)(cw * viewZoom_ * 0.5f - getWidth() * 0.5f);
        viewPanY_ = (int)(ch * viewZoom_ * 0.5f - getHeight() * 0.5f);
        initialViewCentered_ = true;
    }
    clampViewPan();
    updateContentTransform();
}

void MainComponent::HomeCanvas::updateMinZoom()
{
    if (getWidth() > 0 && getHeight() > 0) {
        minZoom_ = juce::jmin(getWidth() / (float)canvasWidth_, getHeight() / (float)canvasHeight_);
        minZoom_ = juce::jmax(0.01f, minZoom_);
    }
}

void MainComponent::HomeCanvas::clampViewPan()
{
    int cw = canvasContent.getWidth();
    int ch = canvasContent.getHeight();
    int viewW = getWidth();
    int viewH = juce::jmax(1, getHeight());
    float scaledW = cw * viewZoom_;
    float scaledH = ch * viewZoom_;
    int maxPanX = juce::jmax(0, (int)(scaledW - viewW));
    int maxPanY = juce::jmax(0, (int)(scaledH - viewH));
    viewPanX_ = juce::jlimit(0, maxPanX, viewPanX_);
    viewPanY_ = juce::jlimit(0, maxPanY, viewPanY_);
}

void MainComponent::HomeCanvas::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    parent.lastInteracted2DView_ = this;
    parent.noteMainAreaContentFocused (this);
    if (e.mods.isShiftDown()) {
        // Maj + molette : déclenche (ne fait pas le déplacement ; c'est le glissement souris qui dirige)
        // Rien ici : le pan se fait uniquement par Maj + glisser
    } else {
        // Molette seule : zoom (sensibilité réglable dans Préférences > Moving)
        int pct = juce::jlimit(1, 25, parent.getZoomWheelSensitivityPercent());
        float zoomStep = 1.0f + (float)pct / 100.0f;
        float newZoom = viewZoom_ * (w.deltaY > 0 ? zoomStep : (w.deltaY < 0 ? 1.0f / zoomStep : 1.0f));
        newZoom = juce::jlimit(minZoom_, maxZoom_, newZoom);
        setViewZoom(newZoom);
    }
}

void MainComponent::HomeCanvas::setViewPan(int panX, int panY)
{
    viewPanX_ = panX;
    viewPanY_ = panY;
    clampViewPan();
    updateContentTransform();
}

void MainComponent::HomeCanvas::addViewPan(int deltaX, int deltaY)
{
    viewPanX_ += deltaX;
    viewPanY_ += deltaY;
    clampViewPan();
    updateContentTransform();
}

void MainComponent::HomeCanvas::setViewZoom(float zoom)
{
    viewZoom_ = juce::jlimit(minZoom_, maxZoom_, zoom);
    zoomTarget_ = viewZoom_;
    clampViewPan();
    updateContentTransform();
}

void MainComponent::HomeCanvas::animateZoomTo(float targetZoom)
{
    zoomTarget_ = juce::jlimit(minZoom_, maxZoom_, targetZoom);
    if (std::abs(viewZoom_ - zoomTarget_) < 0.0001f)
        return;
    startUiTimer();
}

void MainComponent::HomeCanvas::fitViewToDefault()
{
    animateFitViewToDefault();
}

void MainComponent::HomeCanvas::animateFitViewToDefault()
{
    cancelPanAndFitAnimation();
    zoomTarget_ = 1.0f;
    int cw = canvasContent.getWidth();
    int ch = canvasContent.getHeight();
    fitTargetPanX_ = (int)(cw * 1.0f * 0.5f - getWidth() * 0.5f);
    fitTargetPanY_ = (int)(ch * 1.0f * 0.5f - getHeight() * 0.5f);
    fitTargetPanX_ = juce::jmax(0, fitTargetPanX_);
    fitTargetPanY_ = juce::jmax(0, fitTargetPanY_);
    int maxPanX = juce::jmax(0, (int)(cw * 1.0f) - getWidth());
    int maxPanY = juce::jmax(0, (int)(ch * 1.0f) - getHeight());
    fitTargetPanX_ = juce::jmin(fitTargetPanX_, maxPanX);
    fitTargetPanY_ = juce::jmin(fitTargetPanY_, maxPanY);
    fitAnimationActive_ = true;
    startUiTimer();
}

void MainComponent::HomeCanvas::cancelPanAndFitAnimation()
{
    panInertiaActive_ = false;
    panInertiaVelX_ = 0.0f;
    panInertiaVelY_ = 0.0f;
    fitAnimationActive_ = false;
}

void MainComponent::HomeCanvas::startPanInertia(float vx, float vy)
{
    panInertiaVelX_ = vx;
    panInertiaVelY_ = vy;
    panInertiaActive_ = (std::abs(vx) >= 0.3f || std::abs(vy) >= 0.3f);
    if (panInertiaActive_)
        startUiTimer();
}

void MainComponent::HomeCanvas::timerCallback()
{
    const float zoomEase = 0.18f;  // accélération/décélération zoom
    const float panEase = 0.16f;   // transition fluide du pan (Fit)
    const float panFriction = 0.92f;  // décélération fluide du pan
    const float panStopThreshold = 0.25f;

    bool needTimer = false;

    // Animation Fit : zoom + pan vers vue par défaut
    if (fitAnimationActive_) {
        float diffZoom = zoomTarget_ - viewZoom_;
        if (std::abs(diffZoom) >= 0.001f)
            viewZoom_ += diffZoom * zoomEase;
        else
            viewZoom_ = zoomTarget_;
        int diffPanX = fitTargetPanX_ - viewPanX_;
        int diffPanY = fitTargetPanY_ - viewPanY_;
        const int panDoneThreshold = 2;
        if (std::abs(diffPanX) <= panDoneThreshold && std::abs(diffPanY) <= panDoneThreshold) {
            viewPanX_ = fitTargetPanX_;
            viewPanY_ = fitTargetPanY_;
            fitAnimationActive_ = false;
        } else {
            int stepX = (int)((float)diffPanX * panEase);
            int stepY = (int)((float)diffPanY * panEase);
            if (stepX == 0 && diffPanX != 0) stepX = diffPanX > 0 ? 1 : -1;
            if (stepY == 0 && diffPanY != 0) stepY = diffPanY > 0 ? 1 : -1;
            viewPanX_ += stepX;
            viewPanY_ += stepY;
        }
        needTimer = fitAnimationActive_;
    }

    // Zoom animé (ease-out) si pas en mode Fit
    if (!fitAnimationActive_) {
        float diff = zoomTarget_ - viewZoom_;
        if (std::abs(diff) >= 0.001f) {
            viewZoom_ += diff * zoomEase;
            needTimer = true;
        } else {
            viewZoom_ = zoomTarget_;
        }
    }

    // Inertie du pan (glissement avec décélération)
    if (panInertiaActive_ && !fitAnimationActive_) {
        int dx = (int)std::round(panInertiaVelX_);
        int dy = (int)std::round(panInertiaVelY_);
        if (dx != 0 || dy != 0) {
            int prevPanX = viewPanX_, prevPanY = viewPanY_;
            addViewPan(dx, dy);
            // Annuler la composante de vitesse qui a heurté la bordure (évite rebond)
            if (viewPanX_ == prevPanX) panInertiaVelX_ = 0.0f;
            if (viewPanY_ == prevPanY) panInertiaVelY_ = 0.0f;
        }
        panInertiaVelX_ *= panFriction;
        panInertiaVelY_ *= panFriction;
        if (std::abs(panInertiaVelX_) < panStopThreshold && std::abs(panInertiaVelY_) < panStopThreshold) {
            panInertiaVelX_ = 0.0f;
            panInertiaVelY_ = 0.0f;
            panInertiaActive_ = false;
        } else {
            needTimer = true;
        }
    }

    clampViewPan();
    updateContentTransform();

    // RELATION : timer uniquement sur le volet relation (pas lié au volet HOME, même en split).
    if (this == &parent.relationCanvas
        && parent.isMainAreaShowingComponent (this)
        && (int) parent.recordings.size() > 0)
        needTimer = true;

    // Pas de parent.repaint() ici : updateContentTransform() invalide déjà ce HomeCanvas (pas toute la fenêtre).

    if (!needTimer)
        stopTimer();
}

void MainComponent::HomeCanvas::updateContentTransform()
{
    canvasContent.setTransform(
        juce::AffineTransform::translation((float)-viewPanX_, (float)-viewPanY_)
            .scaled(viewZoom_));
    repaint();
}

//------------------------------------------------------------------------------
MainComponent::HomeCanvas::CanvasContent::CanvasContent(HomeCanvas& c) : canvas(c) {}

void MainComponent::HomeCanvas::CanvasContent::ensureRelationNodesSized()
{
    auto& mc = canvas.parent;
    const int n = (int)mc.recordings.size();
    if ((int)relationGraphEngine_.nodes.size() != n)
    {
        relationGraphEngine_.nodes.clear();
        relationGraphEngine_.nodes.reserve((size_t)n);
        auto area = getLocalBounds().toFloat().reduced(48.0f);
        constexpr float dotR = 7.0f;
        for (int i = 0; i < n; ++i)
        {
            auto p = relationFilePointPosition(i, n, area);
            Node node;
            node.id = i;
            node.radius = dotR;
            node.x = node.anchorX = p.x;
            node.y = node.anchorY = p.y;
            node.vx = node.vy = 0.0f;
            node.orbitAngle = static_cast<double>(i) * 2.318;
            relationGraphEngine_.nodes.push_back(node);
        }
    }
}

void MainComponent::HomeCanvas::CanvasContent::stepRelationPhysicsMvp(float /*dtSeconds*/)
{
    auto& mc = canvas.parent;
    if ((int)mc.recordings.size() <= 0)
        return;
    ensureRelationNodesSized();
    const juce::int64 nowTick = juce::Time::getHighResolutionTicks();
    const juce::int64 tps = juce::jmax((juce::int64)1, juce::Time::getHighResolutionTicksPerSecond());
    float dt = 1.0f / 120.0f;
    if (lastRelationPhysicsHiResTick_ > 0)
        dt = (float)juce::jlimit(0.001, 0.05, (double)(nowTick - lastRelationPhysicsHiResTick_) / (double)tps);
    lastRelationPhysicsHiResTick_ = nowTick;
    relationGraphEngine_.updatePhysics(0.f, dt);
}

void MainComponent::HomeCanvas::CanvasContent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    juce::ColourGradient gradient(juce::Colour(0xff1a1a1a), bounds.getCentre(),
                                  juce::Colour(0xff0a0a0a), {0.0f, 0.0f}, true);
    g.setGradientFill(gradient);
    g.fillAll();
    juce::Image bg = juce::ImageCache::getFromMemory(BinaryData::back_png, BinaryData::back_pngSize);
    if (bg.isValid()) {
        float w = bounds.getWidth() * 0.35f / 3.0f;  // taille réduite de 300 %
        float h = (float)bg.getHeight() * (w / (float)bg.getWidth());
        g.setOpacity(0.1f);
        g.drawImageWithin(bg, (int)((bounds.getWidth() - w) / 2.0f), (int)((bounds.getHeight() - h) / 2.0f),
                          (int)w, (int)h, juce::RectanglePlacement::centred);
    }
    float inset = 60.0f;
    auto wall = bounds.reduced(inset);
    g.setColour(juce::Colours::white.withAlpha(0.02f));
    g.drawLine(0, 0, wall.getX(), wall.getY(), 0.5f);
    g.drawLine(bounds.getWidth(), 0, wall.getRight(), wall.getY(), 0.5f);
    g.drawLine(0, bounds.getHeight(), wall.getX(), wall.getBottom(), 0.5f);
    g.drawLine(bounds.getWidth(), bounds.getHeight(), wall.getRight(), wall.getBottom(), 0.5f);
    g.drawRect(wall, 0.5f);

    MainComponent& mc = canvas.parent;
    // Grille : très coûteuse sur un grand canvas ; sautée pendant le déplacement des cartes (HOME).
    if (! (draggedToolIndex != -2 && &canvas != &mc.relationCanvas))
    {
        g.setColour(juce::Colours::white.withAlpha(0.03f));
        const int gridStep = 24;
        for (int x = 0; x < getWidth(); x += gridStep)
            g.drawVerticalLine(x, 0, getHeight());
        for (int y = 0; y < getHeight(); y += gridStep)
            g.drawHorizontalLine(y, 0, getWidth());
    }

    if (&canvas == &mc.relationCanvas)
    {
        const int n = (int)mc.recordings.size();
        if (n == 0)
        {
            g.setColour(juce::Colours::white.withAlpha(0.42f));
            g.setFont(juce::FontOptions(14.0f));
            g.drawText(SignalStudioUtf8::str(u8"Aucun fichier charg\u00e9"),
                       getLocalBounds(),
                       juce::Justification::centred,
                       true);
            return;
        }
        if (!canvas.isTimerRunning())
            canvas.startUiTimer();
        stepRelationPhysicsMvp(0.f);
        ensureRelationNodesSized();
        g.setFont(juce::FontOptions(10.5f));
        for (int i = 0; i < n; ++i)
        {
            const auto& node = relationGraphEngine_.nodes[(size_t)i];
            const juce::Point<float> pt(node.x, node.y);
            const float dotR = node.radius;
            const bool sel = (i == mc.selectedRecordingIdx);
            const auto& fileRec = *mc.recordings[(size_t)i];
            juce::String label = fileRec.fileName.isEmpty() ? juce::String("Sans nom") : fileRec.fileName;
            if (label.length() > 24)
                label = label.substring(0, 21) + "...";
            if (sel)
            {
                g.setColour(juce::Colour(0xff4a9eff).withAlpha(0.35f));
                g.fillEllipse(pt.x - dotR - 4.0f, pt.y - dotR - 4.0f, (dotR + 4.0f) * 2.0f, (dotR + 4.0f) * 2.0f);
            }
            g.setColour(sel ? juce::Colour(0xff6ec5ff) : juce::Colour(0xff8a909a));
            g.fillEllipse(pt.x - dotR, pt.y - dotR, dotR * 2.0f, dotR * 2.0f);
            g.setColour(juce::Colours::white.withAlpha(sel ? 0.95f : 0.55f));
            g.drawEllipse(pt.x - dotR, pt.y - dotR, dotR * 2.0f, dotR * 2.0f, 1.2f);
            g.setColour(juce::Colours::white.withAlpha(0.75f));
            g.drawText(label,
                       juce::Rectangle<float>(pt.x - 100.0f, pt.y + dotR + 6.0f, 200.0f, 18.0f),
                       juce::Justification::centred,
                       true);
        }
        return;
    }

    if (mc.selectedRecordingIdx >= 0 && mc.selectedRecordingIdx < (int)mc.recordings.size()) {
        auto& rec = *mc.recordings[mc.selectedRecordingIdx];
        const int cardW = 168;
        const int cardH = 90;
        int recIdx = mc.selectedRecordingIdx;
        const int liftPx = 4;
        const int gap = 16;
        const int portRadius = 2;
        const int portOffset = 6;
        const juce::Colour crateBg (0xff1a1b1e);
        const juce::Colour crateBorder (0xff2d3d36);
        /** Pendant le drag carte : moins de couches néon, pas d’animation sur les fils / formes d’onde. */
        const bool litePipelinePaint = (draggedToolIndex != -2);
        auto crateColourForCategory = [](const juce::String& cat) -> juce::Colour {
            if (cat == "SOURCE") return juce::Colour(0xff3eb489);  // vert
            if (cat == "FILTER") return juce::Colour(0xff4a7ab8);   // bleu
            if (cat == "PROC")   return juce::Colour(0xffe6a23c);   // orange
            if (cat == "CHECK")  return juce::Colour(0xff9b59b6);   // violet
            if (cat == "TOOL")   return juce::Colour(0xff3498db);   // cyan
            if (cat == "UI")     return juce::Colour(0xfff39c12);   // ambre
            if (cat == "VIZ")    return juce::Colour(0xff48dbfb);   // 2D MAP / visualisation topo
            if (cat == "CLEANING") return juce::Colour(0xff00b8d4);   // turquoise (cleaning)
            if (cat == "CLASS") return juce::Colour(0xff2ecc71);      // classifiers
            return juce::Colour(0xff6c7a89);  // gris par défaut
        };

        // ---- Positions des cases (pour dessiner les lignes derrière les cartes) ----
        const int defaultSignalX = canvas.canvasWidth_  / 2 - cardW / 2;
        const int defaultSignalY = canvas.canvasHeight_ / 2 - cardH / 2;
        juce::Point<int> signalPos;
        {
            auto itSig = mc.toolPositionsOnCanvas.find({recIdx, -1});
            signalPos = (itSig != mc.toolPositionsOnCanvas.end()) ? itSig->second : juce::Point<int>(defaultSignalX, defaultSignalY);
        }
        std::vector<juce::Point<int>> toolPositions;
        for (int i = 0; i < (int)rec.appliedTools.size(); ++i) {
            auto it = mc.toolPositionsOnCanvas.find({recIdx, i});
            toolPositions.push_back(it != mc.toolPositionsOnCanvas.end() ? it->second : juce::Point<int>(80 + (i + 1) * (cardW + gap), 80));
        }

        // Catégorie d'un outil (pour couleur de fil = couleur de la première crate)
        auto getCategoryForToolIndex = [&rec](int toolIdx) -> juce::String {
            if (toolIdx < 0 || toolIdx >= (int)rec.appliedTools.size()) return "TOOL";
            const auto& tool = rec.appliedTools[toolIdx];
            if (tool.name == "SIGNAL PROCESSOR") return "PROC";
            if (tool.name == "SENSOR HEALTH CHECK") return "CHECK";
            if (tool.name == "STATSS" || tool.name == "Exponent" || tool.name == "EEGNET") return "TOOL";
            if (tool.name == NaiveBayesQdaTool::displayName()) return "CLASS";
            if (tool.name == "KNOB") return "UI";
            if (tool.name == "R1 REJECT" || tool.name == "NEURICA") return "CLEANING";
            if (tool.name == "2D MAP" || tool.name == "TOPOMAP") return "VIZ";
            return "FILTER";
        };
        // ---- Lignes de liaison : néon très brillant et bien plus fin ----
        const float coreStroke = 1.35f;
        const struct { float width; float alpha; } neonLayersFull[] = {
            { 5.0f, 0.08f }, { 4.0f, 0.14f }, { 3.0f, 0.22f }, { 2.2f, 0.42f }, { 1.7f, 0.68f }, { coreStroke, 0.94f }
        };
        const struct { float width; float alpha; } neonLayersLite[] = {
            { 2.2f, 0.42f }, { coreStroke, 0.94f }
        };
        // Trajet étendu dans les cartes (sortie / entrée) pour que le point semble sortir et entrer
        const float extendIntoCard = 32.0f;
        // Phase 0→1 fluide (smoothstep) + pause en fin de fil
        const float tSec = juce::Time::getMillisecondCounter() * 0.001f;
        const float travelDur = 4.2f;
        const float pauseAtEnd = 1.0f;
        const float cycleDur = travelDur + pauseAtEnd;
        const float inCycle = std::fmod(tSec, cycleDur);
        float flowPhase;
        if (inCycle < travelDur) {
            float linear = inCycle / travelDur;
            flowPhase = linear * linear * (3.0f - 2.0f * linear);
        } else {
            flowPhase = 1.0f;
        }
        auto drawConnection = [&](juce::Point<int> fromPort, juce::Point<int> toPort, juce::Colour lineColour) {
            float ax = (float)fromPort.x - extendIntoCard;
            float ay = (float)fromPort.y;
            float bx = (float)toPort.x + extendIntoCard;
            float by = (float)toPort.y;
            juce::Path p;
            p.startNewSubPath(ax, ay);
            float midX = (ax + bx) * 0.5f;
            p.quadraticTo(midX, ay, midX, (ay + by) * 0.5f);
            p.quadraticTo(midX, by, bx, by);
            if (litePipelinePaint)
            {
                for (const auto& layer : neonLayersLite)
                {
                    g.setColour(lineColour.withAlpha(layer.alpha));
                    g.strokePath(p, juce::PathStrokeType(layer.width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                }
                return;
            }
            for (const auto& layer : neonLayersFull)
            {
                g.setColour(lineColour.withAlpha(layer.alpha));
                g.strokePath(p, juce::PathStrokeType(layer.width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            // Point qui circule (de l’intérieur de la carte source vers l’intérieur de la carte cible)
            const float len = p.getLength();
            if (len > 0.1f) {
                float d = len * flowPhase;
                juce::Point<float> pt = p.getPointAlongPath(d);
                g.setColour(lineColour.withAlpha(0.38f));
                g.fillEllipse(pt.x - 4, pt.y - 4, 8.0f, 8.0f);
                g.setColour(juce::Colours::white.withAlpha(0.92f));
                g.fillEllipse(pt.x - 2.0f, pt.y - 2.0f, 4.0f, 4.0f);
            }
        };
        int signalOutY = signalPos.y + cardH / 2;
        juce::Point<int> signalOut(signalPos.x + cardW, signalOutY);
        for (int j = 0; j < (int)toolPositions.size(); ++j) {
            int src = mc.getToolInputSource(recIdx, j);
            if (src < -1) continue;
            juce::Point<int> fromPort = (src == -1) ? signalOut : juce::Point<int>(toolPositions[src].x + cardW, toolPositions[src].y + cardH / 2);
            juce::Point<int> toPort(toolPositions[j].x, toolPositions[j].y + cardH / 2);
            juce::Colour sourceColour = (src == -1) ? crateColourForCategory("SOURCE") : crateColourForCategory(getCategoryForToolIndex(src));
            drawConnection(fromPort, toPort, sourceColour);
        }

        const juce::Colour disconnectedGrey(0xff505058);
        auto drawCrate = [&](juce::Point<int> pos, const juce::String& category, const juce::String& title,
                             const std::vector<std::pair<juce::String, juce::String>>& params, bool isDragging, bool isSource, juce::Colour accent, bool hasInput, bool inPipeline,
                             bool isSourceCrate, int toolIndexForViz) {
            if (!inPipeline) {
                g.saveState();
                g.setOpacity(0.52f);
            }
            juce::Colour bgCol = inPipeline ? crateBg : crateBg.interpolatedWith(juce::Colour(0xff2a2b2e), 0.4f);
            juce::Colour edgeCol = inPipeline ? accent : disconnectedGrey;
            float dy = isDragging ? (float)-liftPx : 0.0f;
            auto card = juce::Rectangle<float>((float)pos.x, (float)pos.y + dy, (float)cardW, (float)cardH);
            if (isDragging) {
                auto shadow = card.expanded(2, 2).translated(2, 2);
                g.setColour(juce::Colours::black.withAlpha(0.25f));
                g.fillRoundedRectangle(shadow, 10.0f);
            }
            g.setColour(bgCol);
            g.fillRoundedRectangle(card, 8.0f);
            g.setColour(edgeCol);
            g.fillRoundedRectangle(juce::Rectangle<float>(card.getX(), card.getY(), 3.0f, card.getHeight()), 8.0f);
            g.fillRect(card.getX(), card.getY(), card.getWidth(), 3.0f);
            g.setColour(crateBorder.withAlpha(inPipeline ? 0.6f : 0.35f));
            g.drawRoundedRectangle(card, 8.0f, 0.8f);
            float y = card.getY() + 6.0f;
            g.setFont(juce::FontOptions(9.0f, juce::Font::plain));
            g.setColour(inPipeline ? juce::Colour(0xff909098) : juce::Colour(0xff686870));
            g.drawText(category, card.getX() + 10, y - 2, 80, 14, juce::Justification::left, true);
            g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
            g.setColour(inPipeline ? juce::Colours::white : juce::Colour(0xffa0a0a8));
            g.drawText(title, card.getX() + 10, y + 8, (int)card.getWidth() - 50, 18, juce::Justification::left, true);
            g.setColour(inPipeline ? accent : disconnectedGrey);
            g.fillEllipse(card.getRight() - 36, y + 10, 5.0f, 5.0f);
            g.setColour(edgeCol);
            g.fillRoundedRectangle(juce::Rectangle<float>(card.getRight() - 28, y + 6, 22, 14), 4.0f);
            g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
            g.setColour(juce::Colours::white);
            g.drawText("OK", card.getRight() - 28, y + 5, 22, 16, juce::Justification::centred, true);
            y += 32.0f;
            g.setFont(juce::FontOptions(9.0f, juce::Font::plain));
            int maxParamLines = 2;
            for (size_t pi = 0; pi < params.size() && (int)pi < maxParamLines; ++pi) {
                const auto& kv = params[pi];
                g.setColour(inPipeline ? juce::Colour(0xff909098) : juce::Colour(0xff686870));
                g.drawText(kv.first + " ", card.getX() + 10, y - 1, 28, 14, juce::Justification::right, true);
                g.setColour((inPipeline ? juce::Colours::white : juce::Colour(0xffa0a0a8)).withAlpha(0.95f));
                g.drawText(kv.second, card.getX() + 40, y - 1, (int)card.getWidth() - 50, 14, juce::Justification::left, true);
                y += 16.0f;
            }
            float sigRectH = 14.0f;
            juce::Rectangle<float> sigRect(card.getX() + 8, y + 1, card.getWidth() - 16, sigRectH);
            g.setColour(bgCol.darker(0.2f));
            g.fillRoundedRectangle(sigRect, 4.0f);
            g.setColour(crateBorder.withAlpha(0.4f));
            g.drawRoundedRectangle(sigRect, 4.0f, 0.5f);
            juce::Colour waveCol = inPipeline ? edgeCol : disconnectedGrey;
            const float tScroll = litePipelinePaint ? 0.0f : (float)(juce::Time::getMillisecondCounter() * 0.001);
            const float scrollSpeed = 24.0f;
            auto drawWaveformInRect = [&](const std::vector<float>& samples) {
                int n = (int)samples.size();
                if (n < 2) return;
                int startIdx = (int)(tScroll * scrollSpeed) % juce::jmax(1, n);
                float maxAbs = 0.0001f;
                int step = juce::jmax(1, n / (int)sigRect.getWidth());
                for (int i = 0; i < n; i += step) maxAbs = juce::jmax(maxAbs, std::abs(samples[i]));
                float scale = (maxAbs > 0) ? (sigRect.getHeight() * 0.4f / maxAbs) : 1.0f;
                float cy = sigRect.getCentreY();
                g.setColour(waveCol);
                juce::Path p;
                bool first = true;
                const float xStride = litePipelinePaint ? 2.0f : 1.0f;
                for (float x = sigRect.getX(); x <= sigRect.getRight(); x += xStride) {
                    float u = (x - sigRect.getX()) / sigRect.getWidth();
                    int idx = (startIdx + (int)(u * (float)n)) % n;
                    if (idx < 0) idx += n;
                    idx = juce::jlimit(0, n - 1, idx);
                    float v = samples[idx] * scale;
                    if (first) { p.startNewSubPath(x, cy - v); first = false; }
                    else p.lineTo(x, cy - v);
                }
                g.strokePath(p, juce::PathStrokeType(1.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            };
            if (isSourceCrate) {
                const std::vector<float>* rawSamples = nullptr;
                if (!rec.originalChannels.empty())
                    rawSamples = &rec.originalChannels[0].samples;
                else if (!rec.channels.empty())
                    rawSamples = &rec.channels[0].samples;
                if (rawSamples && !rawSamples->empty()) {
                    drawWaveformInRect(*rawSamples);
                    g.setFont(juce::FontOptions(7.0f, juce::Font::plain));
                    g.setColour((inPipeline ? juce::Colour(0xff606068) : juce::Colour(0xff505058)).withAlpha(0.9f));
                    g.drawText("Raw signal", sigRect.getX() + 2, sigRect.getBottom() - 9, 44, 8, juce::Justification::left, true);
                }
            } else {
                const std::vector<float>* stageSamples = nullptr;
                const auto* stages = mc.getPipelineStages(recIdx);
                if (stages) {
                    std::vector<int> order = mc.getEffectiveToolOrder(recIdx);
                    int pos = -1;
                    for (size_t k = 0; k < order.size(); ++k)
                        if (order[k] == toolIndexForViz) { pos = (int)k; break; }
                    if (pos >= 0 && pos < (int)stages->size() && !(*stages)[pos].empty())
                        stageSamples = &(*stages)[pos][0].samples;
                }
                if (stageSamples && !stageSamples->empty())
                    drawWaveformInRect(*stageSamples);
            }
            float bottomY = card.getBottom() - 8.0f;
            g.setFont(juce::FontOptions(7.0f, juce::Font::plain));
            g.setColour(inPipeline ? juce::Colour(0xff707078) : juce::Colour(0xff585860));
            if (hasInput)
                g.drawText("IN", card.getX() + 6, bottomY - 5, 14, 10, juce::Justification::left, true);
            g.drawText("OUT", card.getRight() - 22, bottomY - 5, 18, 10, juce::Justification::right, true);
            if (!inPipeline)
                g.restoreState();
        };

        // Crate "Signal" (source)
        {
            juce::String fileLabel = rec.fileName.isEmpty() ? "—" : (rec.fileName.length() > 14 ? rec.fileName.substring(0, 11) + "…" : rec.fileName);
            juce::String chLabel = rec.channels.empty() ? "0" : juce::String(rec.channels.size());
            juce::String srLabel = juce::String((int)rec.sampleRate) + " Hz";
            std::vector<std::pair<juce::String, juce::String>> params = { {"FILE", fileLabel}, {"CH", chLabel}, {"SR", srLabel} };
            drawCrate(signalPos, "SOURCE", rec.fileName.isEmpty() ? "Import EEG" : "Import EEG", params, draggedToolIndex == -1, true, crateColourForCategory("SOURCE"), false, true, true, -1);
        }

        // Crates des outils
        for (int i = 0; i < (int)rec.appliedTools.size(); ++i) {
            const auto& tool = rec.appliedTools[i];
            juce::String cat = "FILTER";
            if (tool.name == "SIGNAL PROCESSOR") cat = "PROC";
            else if (tool.name == "SENSOR HEALTH CHECK") cat = "CHECK";
            else if (tool.name == "STATSS" || tool.name == "Exponent" || tool.name == "EEGNET") cat = "TOOL";
            else if (tool.name == NaiveBayesQdaTool::displayName()) cat = "CLASS";
            else if (tool.name == "KNOB") cat = "UI";
            else if (tool.name == "R1 REJECT" || tool.name == "NEURICA") cat = "CLEANING";
            else if (tool.name == "2D MAP" || tool.name == "TOPOMAP") cat = "VIZ";
            std::vector<std::pair<juce::String, juce::String>> params;
            if (tool.name == "LOW PASS" || tool.name == "HIGH PASS" || tool.name == "NOTCH" || tool.name.contains("FILTER"))
                params = { {"Type", tool.name == "FILTER PRO" ? tool.filterType : tool.name}, {"Cutoff", juce::String((int)tool.value) + " Hz"} };
            else if (tool.name == "RE-REF")
                params = { {"Ref", (tool.value >= 0.0) ? ("CH " + juce::String((int)std::llround(tool.value))) : juce::String("AVG")} };
            else
                params = { {"Value", juce::String(tool.value, 2)} };
            bool connected = (mc.getToolInputSource(recIdx, i) >= -1);
            bool active = (tool.name != "NOTCH" && tool.name != "BAND B1" && tool.name != "BAND B2" && tool.name != "RE-REF") || (tool.order != 0);
            bool inPipeline = connected && active;
            drawCrate(toolPositions[i], cat, tool.name, params, (draggedToolIndex >= 0 && i == draggedToolIndex), false, crateColourForCategory(cat), true, inPipeline, false, i);
        }

        // ---- Ports In (cercle fond sombre + bordure couleur ; remplissage gauche→droite une fois si connecté) et Out (cercle plein) ----
        const float tSecPort = (float)(juce::Time::getMillisecondCounterHiRes() * 0.001);
        const float fillDuration = 0.5f;
        auto drawInPort = [&](int x, int y, bool connected, juce::Colour borderAndFillColour, int toolIndex) {
            float cx = (float)x, cy = (float)y;
            g.setColour(crateBg);
            g.fillEllipse(cx - (float)portRadius, cy - (float)portRadius, (float)(portRadius * 2), (float)(portRadius * 2));
            if (connected) {
                double connTime = mc.getInConnectionTime(recIdx, toolIndex);
                float progress = 1.0f;
                if (connTime >= 0.0) {
                    float elapsed = tSecPort - (float)connTime;
                    progress = (elapsed < 0.0f) ? 0.0f : ((elapsed >= fillDuration) ? 1.0f : (elapsed / fillDuration));
                }
                if (progress > 0.001f) {
                    g.setColour(borderAndFillColour);
                    if (progress >= 0.999f)
                        g.fillEllipse(cx - (float)portRadius, cy - (float)portRadius, (float)(portRadius * 2), (float)(portRadius * 2));
                    else {
                        juce::Path fillPath;
                        float fromRad = juce::MathConstants<float>::pi;
                        float toRad = juce::MathConstants<float>::pi - (float)juce::MathConstants<float>::twoPi * progress;
                        fillPath.addPieSegment(cx - (float)portRadius, cy - (float)portRadius, (float)(portRadius * 2), (float)(portRadius * 2), fromRad, toRad, 0.0f);
                        g.fillPath(fillPath);
                    }
                }
                g.setColour(borderAndFillColour);
            } else {
                g.setColour(juce::Colour(0xff606070));
            }
            g.drawEllipse(cx - (float)portRadius, cy - (float)portRadius, (float)(portRadius * 2), (float)(portRadius * 2), 0.6f);
        };
        auto drawOutPort = [&](int x, int y) {
            g.setColour(juce::Colour(0xff4a7ab8));
            g.fillEllipse((float)(x - portRadius), (float)(y - portRadius), (float)(portRadius * 2), (float)(portRadius * 2));
            g.setColour(juce::Colours::white.withAlpha(0.5f));
            g.drawEllipse((float)(x - portRadius), (float)(y - portRadius), (float)(portRadius * 2), (float)(portRadius * 2), 0.5f);
        };
        drawOutPort(signalPos.x + cardW, signalPos.y + cardH / 2);
        for (int j = 0; j < (int)toolPositions.size(); ++j) {
            int src = mc.getToolInputSource(recIdx, j);
            bool inConnected = (src >= -1);
            juce::Colour inColour = (src == -1) ? crateColourForCategory("SOURCE") : crateColourForCategory(getCategoryForToolIndex(src));
            drawInPort(toolPositions[j].x, toolPositions[j].y + cardH / 2, inConnected, inColour, j);
            drawOutPort(toolPositions[j].x + cardW, toolPositions[j].y + cardH / 2);
        }
        // Mode "tracer un lien" : surligner la sortie sélectionnée (en attente d'une entrée)
        if (mc.secondaryToolBar.selectedToolIndex == 4 && pendingLinkOutputNode_ >= -1) {
            int px, py;
            if (pendingLinkOutputNode_ == -1) {
                px = signalPos.x + cardW;
                py = signalPos.y + cardH / 2;
            } else {
                int i = pendingLinkOutputNode_;
                if (i < (int)toolPositions.size()) {
                    px = toolPositions[i].x + cardW;
                    py = toolPositions[i].y + cardH / 2;
                } else { px = 0; py = 0; }
            }
            const int hlRad = portRadius + 3;
            g.setColour(juce::Colour(0xff90caf9));
            g.fillEllipse((float)(px - hlRad), (float)(py - hlRad), (float)(hlRad * 2), (float)(hlRad * 2));
            g.setColour(juce::Colours::white.withAlpha(0.8f));
            g.drawEllipse((float)(px - hlRad), (float)(py - hlRad), (float)(hlRad * 2), (float)(hlRad * 2), 1.0f);
        }
    }
}

void MainComponent::HomeCanvas::CanvasContent::resized()
{
    // Ne pas vider les nœuds ici : resized peut être appelé souvent → physique figée sur l’ancre.
    const auto inner = getLocalBounds().reduced(48);
    const int iw = juce::jmax(0, inner.getWidth());
    const int ih = juce::jmax(0, inner.getHeight());
    if (iw == relationLayoutInnerW_ && ih == relationLayoutInnerH_)
        return;

    relationLayoutInnerW_ = iw;
    relationLayoutInnerH_ = ih;
    lastRelationPhysicsHiResTick_ = 0;

    MainComponent& mc = canvas.parent;
    const int n = (int) mc.recordings.size();
    auto& nodes = relationGraphEngine_.nodes;
    if (n <= 0 || (int) nodes.size() != n)
        return;

    auto area = getLocalBounds().toFloat().reduced(48.0f);
    for (int i = 0; i < n; ++i)
    {
        auto p = relationFilePointPosition(i, n, area);
        nodes[(size_t) i].anchorX = p.x;
        nodes[(size_t) i].anchorY = p.y;
    }
}

void MainComponent::HomeCanvas::CanvasContent::mouseDown(const juce::MouseEvent& e)
{
    MainComponent& mc = canvas.parent;
    mc.lastInteracted2DView_ = &canvas;
    mc.noteMainAreaContentFocused (&canvas);
    const bool isRelationView = (&canvas == &mc.relationCanvas);
    if (isRelationView)
    {
        const int n = (int)mc.recordings.size();
        if (n > 0)
        {
            const juce::Point<float> p((float)e.getPosition().x, (float)e.getPosition().y);
            ensureRelationNodesSized();
            constexpr float hitR = 16.0f;
            for (int i = 0; i < n; ++i)
            {
                const auto& node = relationGraphEngine_.nodes[(size_t)i];
                const juce::Point<float> pt(node.x, node.y);
                if (p.getDistanceFrom(pt) <= hitR)
                {
                    mc.selectRecording(i);
                    repaint();
                    return;
                }
            }
        }
        // Même navigation 2D que HOME : Maj+glisser ou outil « main » (pan).
        if (e.mods.isShiftDown())
        {
            canvas.cancelPanAndFitAnimation();
            isPanning = true;
            isPanningWithToolButton_ = false;
            lastPanPos = e.getPosition();
            panVelX_ = 0.0f;
            panVelY_ = 0.0f;
        }
        else if (mc.secondaryToolBar.selectedToolIndex == 1)
        {
            canvas.cancelPanAndFitAnimation();
            isPanning = true;
            isPanningWithToolButton_ = true;
            lastPanPos = e.getPosition();
            panVelX_ = 0.0f;
            panVelY_ = 0.0f;
        }
        // Default move tool: click-drag empty canvas pans the 2D view (no Shift / pan button).
        else if (mc.secondaryToolBar.selectedToolIndex == 0)
        {
            canvas.cancelPanAndFitAnimation();
            isPanning = true;
            isPanningWithToolButton_ = false;
            lastPanPos = e.getPosition();
            panVelX_ = 0.0f;
            panVelY_ = 0.0f;
        }
        return;
    }

    if (mc.selectedRecordingIdx < 0 || mc.selectedRecordingIdx >= (int)mc.recordings.size())
        return;
    auto& rec = *mc.recordings[mc.selectedRecordingIdx];
    const int cardW = 168;
    const int cardH = 90;
    const int gap = 16;
    const int portOffset = 8;
    int recIdx = mc.selectedRecordingIdx;
    const int defaultSignalX = canvas.canvasWidth_  / 2 - cardW / 2;
    const int defaultSignalY = canvas.canvasHeight_ / 2 - cardH / 2;

    // Double-clic sur une carte : Signal -> onglet Visualizer ; outil -> fenêtre de paramètres
    // (désactivé sur le canevas RELATION : vue passive).
    if (!isRelationView && e.getNumberOfClicks() >= 2 && !e.mods.isRightButtonDown()) {
        juce::Point<int> signalPos;
        { auto itSig = mc.toolPositionsOnCanvas.find({recIdx, -1}); signalPos = (itSig != mc.toolPositionsOnCanvas.end()) ? itSig->second : juce::Point<int>(defaultSignalX, defaultSignalY); }
        std::vector<juce::Point<int>> toolPositions;
        for (int i = 0; i < (int)rec.appliedTools.size(); ++i) {
            auto it = mc.toolPositionsOnCanvas.find({recIdx, i});
            toolPositions.push_back(it != mc.toolPositionsOnCanvas.end() ? it->second : juce::Point<int>(80 + (i + 1) * (cardW + gap), 80));
        }
        juce::Point<int> p = e.getPosition();
        if (juce::Rectangle<int>(signalPos.x, signalPos.y, cardW, cardH).contains(p)) {
            mc.browserTabs.setSelectedIndex(2);
            repaint();
            return;
        }
        for (int i = 0; i < (int)toolPositions.size(); ++i) {
            if (juce::Rectangle<int>(toolPositions[i].x, toolPositions[i].y, cardW, cardH).contains(p)) {
                mc.openToolWindowForIndex(recIdx, i);
                repaint();
                return;
            }
        }
    }

    // Clic droit sur une carte : menu contextuel avec Delete (outils uniquement, pas sur le canevas RELATION).
    if (!isRelationView && e.mods.isRightButtonDown()) {
        juce::Point<int> signalPos;
        { auto itSig = mc.toolPositionsOnCanvas.find({recIdx, -1}); signalPos = (itSig != mc.toolPositionsOnCanvas.end()) ? itSig->second : juce::Point<int>(defaultSignalX, defaultSignalY); }
        std::vector<juce::Point<int>> toolPositions;
        for (int i = 0; i < (int)rec.appliedTools.size(); ++i) {
            auto it = mc.toolPositionsOnCanvas.find({recIdx, i});
            toolPositions.push_back(it != mc.toolPositionsOnCanvas.end() ? it->second : juce::Point<int>(80 + (i + 1) * (cardW + gap), 80));
        }
        int hitIndex = -2;
        if (juce::Rectangle<int>(signalPos.x, signalPos.y, cardW, cardH).contains(e.getPosition()))
            hitIndex = -1;
        if (hitIndex == -2) {
            for (int i = 0; i < (int)toolPositions.size(); ++i) {
                if (juce::Rectangle<int>(toolPositions[i].x, toolPositions[i].y, cardW, cardH).contains(e.getPosition())) {
                    hitIndex = i;
                    break;
                }
            }
        }
        if (hitIndex >= 0) {
            juce::PopupMenu m;
            m.addItem(1, "Delete", true, false);
            MainComponent* main = &canvas.parent;
            m.showMenuAsync(juce::PopupMenu::Options(), [this, main, recIdx, hitIndex](int result) {
                if (result != 1) return;
                if (main->selectedRecordingIdx < 0 || main->selectedRecordingIdx >= (int)main->recordings.size()) return;
                if (main->selectedRecordingIdx != recIdx) return;
                auto& rec = *main->recordings[recIdx];
                if (hitIndex < 0 || hitIndex >= (int)rec.appliedTools.size()) return;
                main->pushCanvasStateForUndo();
                int oldSize = (int)rec.appliedTools.size();
                rec.appliedTools.erase(rec.appliedTools.begin() + hitIndex);
                auto& posMap = main->toolPositionsOnCanvas;
                posMap.erase({recIdx, hitIndex});
                for (int j = hitIndex + 1; j < oldSize; ++j) {
                    auto it = posMap.find({recIdx, j});
                    if (it != posMap.end()) {
                        posMap[{recIdx, j - 1}] = it->second;
                        posMap.erase(it);
                    }
                }
                auto itSrc = main->toolInputSourceByRecording_.find(recIdx);
                if (itSrc != main->toolInputSourceByRecording_.end()) {
                    auto& oldV = itSrc->second;
                    int oldN = (int)oldV.size();
                    std::vector<int> newV;
                    newV.reserve(oldN - 1);
                    for (int k = 0; k < oldN; ++k) {
                        if (k == hitIndex) continue;
                        int v = oldV[k];
                        if (v == hitIndex) v = -2;
                        else if (v > hitIndex) v--;
                        newV.push_back(v);
                    }
                    main->toolInputSourceByRecording_[recIdx] = std::move(newV);
                }
                juce::MessageManager::callAsync([this, main]() {
                    main->processingStrip.refreshFromCurrentRecording();
                    main->updateVisualizerProcessing();
                    repaint();
                });
            });
        }
        return;
    }

    // Modes lien / couper lien / routing : désactivés sur le canevas RELATION (lecture seule).
    // Mode "couper un lien" (4e bouton) : clic sur une ligne la déconnecte
    if (!isRelationView && mc.secondaryToolBar.selectedToolIndex == 3) {
        juce::Point<int> signalPos;
        { auto itSig = mc.toolPositionsOnCanvas.find({recIdx, -1}); signalPos = (itSig != mc.toolPositionsOnCanvas.end()) ? itSig->second : juce::Point<int>(defaultSignalX, defaultSignalY); }
        std::vector<juce::Point<int>> toolPositions;
        for (int i = 0; i < (int)rec.appliedTools.size(); ++i) {
            auto it = mc.toolPositionsOnCanvas.find({recIdx, i});
            toolPositions.push_back(it != mc.toolPositionsOnCanvas.end() ? it->second : juce::Point<int>(80 + (i + 1) * (cardW + gap), 80));
        }
        const int hitThreshold = 14;
        juce::Point<int> pt = e.getPosition();
        auto pointNearCurve = [&pt, hitThreshold, portOffset](juce::Point<int> fromPort, juce::Point<int> toPort) -> bool {
            float ax = (float)(fromPort.x + portOffset); float ay = (float)fromPort.y;
            float bx = (float)(toPort.x - portOffset); float by = (float)toPort.y;
            float midX = (ax + bx) * 0.5f; float midY = (ay + by) * 0.5f;
            for (int s = 0; s <= 24; ++s) {
                float t = (float)s / 24.0f;
                float u = 1.0f - t;
                float x1 = u*u*ax + 2*u*t*midX + t*t*midX; float y1 = u*u*ay + 2*u*t*ay + t*t*midY;
                if ((pt.x - (int)x1) * (pt.x - (int)x1) + (pt.y - (int)y1) * (pt.y - (int)y1) <= hitThreshold * hitThreshold) return true;
                float x2 = u*u*midX + 2*u*t*midX + t*t*bx; float y2 = u*u*midY + 2*u*t*by + t*t*by;
                if ((pt.x - (int)x2) * (pt.x - (int)x2) + (pt.y - (int)y2) * (pt.y - (int)y2) <= hitThreshold * hitThreshold) return true;
            }
            return false;
        };
        juce::Point<int> signalOut(signalPos.x + cardW, signalPos.y + cardH / 2);
        for (int j = 0; j < (int)toolPositions.size(); ++j) {
            int src = mc.getToolInputSource(recIdx, j);
            if (src < -1) continue;
            juce::Point<int> fromPort = (src == -1) ? signalOut : juce::Point<int>(toolPositions[src].x + cardW, toolPositions[src].y + cardH / 2);
            juce::Point<int> toPort(toolPositions[j].x, toolPositions[j].y + cardH / 2);
            if (pointNearCurve(fromPort, toPort)) {
                mc.pushCanvasStateForUndo();
                mc.setToolInputSource(recIdx, j, -2);
                repaint(); mc.updateVisualizerProcessing(); return;
            }
        }
        return;
    }

    // Mode "tracer un lien" (5e bouton) : clic sortie puis entrée pour rétablir un lien (sortie→entrée uniquement, paires adjacentes)
    if (!isRelationView && mc.secondaryToolBar.selectedToolIndex == 4) {
        juce::Point<int> signalPos;
        { auto itSig = mc.toolPositionsOnCanvas.find({recIdx, -1}); signalPos = (itSig != mc.toolPositionsOnCanvas.end()) ? itSig->second : juce::Point<int>(defaultSignalX, defaultSignalY); }
        std::vector<juce::Point<int>> toolPositions;
        for (int i = 0; i < (int)rec.appliedTools.size(); ++i) {
            auto it = mc.toolPositionsOnCanvas.find({recIdx, i});
            toolPositions.push_back(it != mc.toolPositionsOnCanvas.end() ? it->second : juce::Point<int>(80 + (i + 1) * (cardW + gap), 80));
        }
        const int portHitRadius = 18;
        auto pt = e.getPosition();
        auto hitPort = [&pt, portHitRadius](int cx, int cy) {
            int dx = pt.x - cx, dy = pt.y - cy;
            return dx * dx + dy * dy <= portHitRadius * portHitRadius;
        };

        if (pendingLinkOutputNode_ >= -1) {
            // Second clic : doit être sur une entrée (sortie→entrée uniquement)
            for (int j = 0; j < (int)toolPositions.size(); ++j) {
                int inX = toolPositions[j].x, inY = toolPositions[j].y + cardH / 2;
                if (!hitPort(inX, inY)) continue;
                int source = (pendingLinkOutputNode_ == -1) ? -1 : pendingLinkOutputNode_;
                mc.pushCanvasStateForUndo();
                mc.setToolInputSource(recIdx, j, source);
                mc.updateVisualizerProcessing();
                pendingLinkOutputNode_ = -2;
                repaint();
                return;
            }
            // Clic sur une sortie : changer la source
            if (hitPort(signalPos.x + cardW, signalPos.y + cardH / 2)) {
                pendingLinkOutputNode_ = -1;
                repaint();
                return;
            }
            for (int i = 0; i < (int)toolPositions.size(); ++i) {
                if (hitPort(toolPositions[i].x + cardW, toolPositions[i].y + cardH / 2)) {
                    pendingLinkOutputNode_ = i;
                    repaint();
                    return;
                }
            }
            // Clic ailleurs : annuler
            pendingLinkOutputNode_ = -2;
            repaint();
            return;
        }

        // Premier clic : doit être sur une sortie (interdire entrée comme source)
        if (hitPort(signalPos.x + cardW, signalPos.y + cardH / 2)) {
            pendingLinkOutputNode_ = -1;
            repaint();
            return;
        }
        for (int i = 0; i < (int)toolPositions.size(); ++i) {
            if (hitPort(toolPositions[i].x + cardW, toolPositions[i].y + cardH / 2)) {
                pendingLinkOutputNode_ = i;
                repaint();
                return;
            }
        }
        return;
    }

    // Mode "déplacer" = premier bouton (index 0) ; sinon les cases sont figées.
    // Sur le canevas RELATION, les cartes ne s’appliquent pas (graphe de points).
    const bool canMoveCards = (!isRelationView && mc.secondaryToolBar.selectedToolIndex == 0);

    if (canMoveCards) {
        juce::Point<int> pos;
        auto itSig = mc.toolPositionsOnCanvas.find({recIdx, -1});
        pos = (itSig != mc.toolPositionsOnCanvas.end()) ? itSig->second : juce::Point<int>(defaultSignalX, defaultSignalY);
        if (juce::Rectangle<int>(pos.x, pos.y, cardW, cardH).contains(e.getPosition())) {
            mc.pushCanvasStateForUndo();
            draggedToolIndex = -1;
            dragStartPos = pos;
            dragStartMousePos = e.getPosition();
            lastPanPos = e.getPosition();
            skipFirstDragFrame_ = true;
            return;
        }
    }

    if (canMoveCards) {
        for (int i = 0; i < (int)rec.appliedTools.size(); ++i) {
            juce::Point<int> pos;
            auto it = mc.toolPositionsOnCanvas.find({recIdx, i});
            if (it != mc.toolPositionsOnCanvas.end())
                pos = it->second;
            else
                pos = {80 + (i + 1) * (cardW + gap), 80};
            if (juce::Rectangle<int>(pos.x, pos.y, cardW, cardH).contains(e.getPosition())) {
                mc.pushCanvasStateForUndo();
                draggedToolIndex = i;
                dragStartPos = pos;
                dragStartMousePos = e.getPosition();
                lastPanPos = e.getPosition();
                skipFirstDragFrame_ = true;
                return;
            }
        }
    }
    if (e.mods.isShiftDown()) {
        canvas.cancelPanAndFitAnimation();
        isPanning = true;
        isPanningWithToolButton_ = false;
        lastPanPos = e.getPosition();
        panVelX_ = 0.0f;
        panVelY_ = 0.0f;
    } else if (mc.secondaryToolBar.selectedToolIndex == 1) {
        // Second button (pan) selected: drag to move in 2D plane (left-right, up-down)
        canvas.cancelPanAndFitAnimation();
        isPanning = true;
        isPanningWithToolButton_ = true;
        lastPanPos = e.getPosition();
        panVelX_ = 0.0f;
        panVelY_ = 0.0f;
    } else if (mc.secondaryToolBar.selectedToolIndex == 0) {
        // Default move tool: click-drag empty canvas pans the 2D view (cards handled above).
        canvas.cancelPanAndFitAnimation();
        isPanning = true;
        isPanningWithToolButton_ = false;
        lastPanPos = e.getPosition();
        panVelX_ = 0.0f;
        panVelY_ = 0.0f;
    }
}

void MainComponent::HomeCanvas::CanvasContent::mouseDrag(const juce::MouseEvent& e)
{
    MainComponent& mc = canvas.parent;
    const bool isRelationView = (&canvas == &mc.relationCanvas);
    const bool canMoveCards = (!isRelationView && mc.secondaryToolBar.selectedToolIndex == 0);

    if ((draggedToolIndex >= 0 || draggedToolIndex == -1) && canMoveCards) {
        int recIdx = mc.selectedRecordingIdx;
        if (recIdx >= 0 && recIdx < (int)mc.recordings.size()) {
            // Ignorer la première frame de drag (souvent mauvaise coord.) pour éviter téléportation
            if (skipFirstDragFrame_) {
                skipFirstDragFrame_ = false;
                dragStartMousePos = e.getPosition();
                const int defSx = canvas.canvasWidth_  / 2 - 84;
                const int defSy = canvas.canvasHeight_ / 2 - 45;
                dragStartPos = mc.toolPositionsOnCanvas.count({recIdx, draggedToolIndex})
                    ? mc.toolPositionsOnCanvas[{recIdx, draggedToolIndex}]
                    : (draggedToolIndex == -1 ? juce::Point<int>(defSx, defSy) : juce::Point<int>(80 + (draggedToolIndex + 1) * (168 + 16), 80));
            } else {
                juce::Point<int> delta = e.getPosition() - dragStartMousePos;
                juce::Point<int> newPos = dragStartPos + delta;
                newPos.x = juce::jlimit(0, getWidth() - 168, newPos.x);
                newPos.y = juce::jlimit(0, getHeight() - 90, newPos.y);
                mc.toolPositionsOnCanvas[{recIdx, draggedToolIndex}] = newPos;
                dragStartPos = newPos;
                dragStartMousePos = e.getPosition();
            }
            const juce::uint32 nowMs = juce::Time::getMillisecondCounter();
            if (nowMs - lastCardDragRepaintMs_ >= 16u)
            {
                lastCardDragRepaintMs_ = nowMs;
                repaint();
            }
        }
    } else if (isPanning) {
        juce::Point<int> delta = e.getPosition() - lastPanPos;
        int level = isPanningWithToolButton_
            ? juce::jlimit(1, 16, canvas.parent.getPanButtonSensitivityFactor())
            : juce::jlimit(1, 16, canvas.parent.getPanSensitivityFactor());
        int factor = 17 - level;  // 1 = faible -> factor 16 ; 16 = forte -> factor 1
        float appliedX = (float)(-delta.x) / (float)factor;
        float appliedY = (float)(-delta.y) / (float)factor;
        canvas.addViewPan((int)appliedX, (int)appliedY);
        // Lissage de la vélocité pour inertie fluide au relâchement
        const float smooth = 0.35f;
        panVelX_ = panVelX_ * (1.0f - smooth) + appliedX * smooth;
        panVelY_ = panVelY_ * (1.0f - smooth) + appliedY * smooth;
        lastPanPos = e.getPosition();
    }
}

void MainComponent::HomeCanvas::CanvasContent::mouseUp(const juce::MouseEvent&)
{
    if (isPanning && (std::abs(panVelX_) >= 0.3f || std::abs(panVelY_) >= 0.3f))
        canvas.startPanInertia(panVelX_, panVelY_);
    panVelX_ = 0.0f;
    panVelY_ = 0.0f;
    isPanning = false;
    isPanningWithToolButton_ = false;
    draggedToolIndex = -2;
    skipFirstDragFrame_ = false;
    lastCardDragRepaintMs_ = 0;
}

void MainComponent::HomeCanvas::CanvasContent::mouseMove(const juce::MouseEvent& e)
{
    MainComponent& mc = canvas.parent;
    if (&canvas == &mc.relationCanvas)
    {
        if (mc.secondaryToolBar.selectedToolIndex == 1
            || mc.secondaryToolBar.selectedToolIndex == 0)
            setMouseCursor (juce::MouseCursor::DraggingHandCursor);
        else
            setMouseCursor (juce::MouseCursor::NormalCursor);
        return;
    }
    if (mc.selectedRecordingIdx < 0 || mc.selectedRecordingIdx >= (int)mc.recordings.size()) {
        setMouseCursor(juce::MouseCursor::NormalCursor);
        return;
    }
    const bool canMoveCards = (mc.secondaryToolBar.selectedToolIndex == 0);
    const bool panToolSelected = (mc.secondaryToolBar.selectedToolIndex == 1);
    auto& rec = *mc.recordings[mc.selectedRecordingIdx];
    const int cardW = 168;
    const int cardH = 90;
    const int gap = 16;
    int recIdx = mc.selectedRecordingIdx;
    juce::Point<int> p = e.getPosition();

    const int defaultSignalX = canvas.canvasWidth_  / 2 - cardW / 2;
    const int defaultSignalY = canvas.canvasHeight_ / 2 - cardH / 2;
    if (canMoveCards) {
        {
            juce::Point<int> pos;
            auto itSig = mc.toolPositionsOnCanvas.find({recIdx, -1});
            pos = (itSig != mc.toolPositionsOnCanvas.end()) ? itSig->second : juce::Point<int>(defaultSignalX, defaultSignalY);
            if (juce::Rectangle<int>(pos.x, pos.y, cardW, cardH).contains(p)) {
                setMouseCursor(juce::MouseCursor::DraggingHandCursor);
                return;
            }
        }

        for (int i = 0; i < (int)rec.appliedTools.size(); ++i) {
            juce::Point<int> pos;
            auto it = mc.toolPositionsOnCanvas.find({recIdx, i});
            if (it != mc.toolPositionsOnCanvas.end())
                pos = it->second;
            else
                pos = {80 + (i + 1) * (cardW + gap), 80};
            if (juce::Rectangle<int>(pos.x, pos.y, cardW, cardH).contains(p)) {
                setMouseCursor(juce::MouseCursor::DraggingHandCursor);
                return;
            }
        }
    }
    // Hand cursor for pan: pan tool, or default move tool on empty canvas.
    if (panToolSelected || canMoveCards) {
        setMouseCursor(juce::MouseCursor::DraggingHandCursor);
        return;
    }
    setMouseCursor(juce::MouseCursor::NormalCursor);
}

void MainComponent::HomeCanvas::CanvasContent::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (canvas.getParentComponent() != nullptr)
        canvas.mouseWheelMove(e.getEventRelativeTo(&canvas), w);
}

bool MainComponent::HomeCanvas::CanvasContent::isInterestedInFileDrag (const juce::StringArray& files)
{
    DBG_TO_FILE ("[FileDrop] CanvasContent::isInterestedInFileDrag nb=" << files.size());
    return isInterestedInEegFileDrag (files);
}

void MainComponent::HomeCanvas::CanvasContent::filesDropped (const juce::StringArray& files, int, int)
{
    DBG_TO_FILE ("[FileDrop] CanvasContent::filesDropped (HOME/RELATION) nb=" << files.size());
    canvas.parent.importDroppedPaths (files);
}

bool MainComponent::HomeCanvas::CanvasContent::isInterestedInDragSource(const juce::DragAndDropTarget::SourceDetails&)
{
    // Pas de drag depuis la toolbox sur le canevas RELATION (vue passive).
    if (&canvas == &canvas.parent.relationCanvas)
        return false;
    return canvas.parent.selectedRecordingIdx >= 0;
}

void MainComponent::HomeCanvas::CanvasContent::itemDragEnter(const juce::DragAndDropTarget::SourceDetails&)
{
    repaint();
}

void MainComponent::HomeCanvas::CanvasContent::itemDragExit(const juce::DragAndDropTarget::SourceDetails&)
{
    repaint();
}

void MainComponent::HomeCanvas::CanvasContent::itemDropped(const juce::DragAndDropTarget::SourceDetails& dragSourceDetails)
{
    MainComponent& mc = canvas.parent;
    if (&canvas == &mc.relationCanvas)
        return; // canevas RELATION : pas d’ajout d’outil
    if (mc.selectedRecordingIdx < 0 || mc.selectedRecordingIdx >= (int)mc.recordings.size())
        return;
    mc.pushCanvasStateForUndo();
    juce::String toolName = dragSourceDetails.description.toString();
    juce::Point<int> dropPos = dragSourceDetails.localPosition;

    double initialVal = 50.0;
    if (toolName == "LOW PASS") initialVal = 0.0;
    else if (toolName == "HIGH PASS") initialVal = 1.0;
    else if (toolName == "NOTCH") initialVal = 50.0;
    else if (toolName == "BAND B1" || toolName == "BAND B2") initialVal = 1.0;
    else if (toolName == "FILTER PRO") initialVal = 50.0;
    else if (toolName == "RE-REF") initialVal = -1.0; // -1 = moyenne (CAR)
    else if (toolName == "2D MAP") initialVal = 1.0;
    else if (toolName == "TOPOMAP") initialVal = 1.0;
    else if (toolName == "R1 REJECT") initialVal = 1.0;
    else if (toolName == "NEURICA") initialVal = 1.0;
    else if (toolName == "SIGNAL PROCESSOR") initialVal = 1.0;
    else if (toolName == "SENSOR HEALTH CHECK") initialVal = 1.0;
    else if (toolName == "STATSS") initialVal = 1.0;
    else if (toolName == "Exponent") initialVal = 1.0;
    else if (toolName == "EEGNET") initialVal = 1.0;
    else if (toolName == "KNOB") initialVal = 1.0;
    else if (toolName == NaiveBayesQdaTool::displayName()) initialVal = 1.0;

    if (toolName == "NOTCH") {
        Recording::ToolInstance notchTool;
        notchTool.name = "NOTCH";
        notchTool.value = 50.0;
        notchTool.filterType = "Notch";
        notchTool.order = 1;
        notchTool.q = 30.0f;
        mc.recordings[mc.selectedRecordingIdx]->appliedTools.push_back(notchTool);
    } else if (toolName == "BAND B1" || toolName == "BAND B2") {
        mc.recordings[mc.selectedRecordingIdx]->appliedTools.push_back({toolName, initialVal});
    } else
        mc.recordings[mc.selectedRecordingIdx]->appliedTools.push_back({toolName, initialVal});
    int recIdx = mc.selectedRecordingIdx;
    mc.ensureToolInputSourceSize(recIdx);
    int toolIdx = (int)mc.recordings[recIdx]->appliedTools.size() - 1;
    mc.toolPositionsOnCanvas[{recIdx, toolIdx}] = dropPos;

    mc.processingStrip.refreshFromCurrentRecording();
    mc.updateVisualizerProcessing();

    auto openToolWindows = [this, &mc, recIdx, toolIdx](const juce::String& name) {
        if (name == "NOTCH") {
            auto* newWindow = new NotchWindow(name, mc.recordings[recIdx].get());
            if (auto* content = dynamic_cast<NotchWindow::ContentComponent*>(newWindow->getContentComponent())) {
                content->setNotchToolIndex(toolIdx);
                content->setRecording(mc.recordings[recIdx].get());
            }
            newWindow->onParameterChanged = [this, newWindow]() {
                if (canvas.parent.selectedRecordingIdx >= 0)
                    canvas.parent.updateVisualizerProcessing();
                if (auto* bandContent = dynamic_cast<BandB1Window::ContentComponent*>(newWindow->getContentComponent()))
                {
                    const float low = bandContent->getBandFreqLow();
                    const float high = bandContent->getBandFreqHigh();
                    for (auto* topoWin : canvas.parent.testWindows)
                        if (auto* topoContent = dynamic_cast<TestWindow::ContentComponent*>(topoWin->getContentComponent()))
                            topoContent->setActiveBand(low, high);
                }
            };
            newWindow->onClose = [&mc, newWindow]() {
                juce::MessageManager::callAsync([&mc, newWindow]() { mc.notchWindows.removeObject(newWindow); });
            };
            mc.notchWindows.add(newWindow);
        } else if (name == "BAND B1" || name == "BAND B2") {
            auto* newWindow = new BandB1Window(name, mc.recordings[recIdx].get());
            if (auto* content = dynamic_cast<BandB1Window::ContentComponent*>(newWindow->getContentComponent())) {
                content->setBandB1ToolIndex(toolIdx);
                auto* rec = mc.recordings[recIdx].get();
                content->setRecording(rec);
                if (!rec->fftFreqs.empty() && !rec->originalFftDataDb.empty())
                    content->setPsdIn(rec->fftFreqs, rec->originalFftDataDb);
                if (!rec->fftFreqs.empty() && !rec->fftDataDb.empty())
                    content->setPsdOut(rec->fftFreqs, rec->fftDataDb);
                updateBandB2ZScorePsd(rec, content);
            }
            newWindow->onParameterChanged = [this]() {
                if (canvas.parent.selectedRecordingIdx >= 0)
                    canvas.parent.updateVisualizerProcessing();
            };
            newWindow->onBandListChanged = [&mc]() { mc.processingStrip.refreshFromCurrentRecording(); };
            if (name == "BAND B2")
            {
                newWindow->getBandB2ThresholdMode = [&mc]() { return mc.getBandB2ThresholdMode(); };
                newWindow->onBandB2ThresholdModeChanged = [&mc](Recording::BandB2ThresholdMode m) {
                    mc.setBandB2ThresholdMode(m);
                    if (mc.selectedRecordingIdx >= 0) mc.updateVisualizerProcessing();
                };
                newWindow->getBandB2ThresholdPercent = [&mc](int toolIndex) -> float {
                    if (mc.selectedRecordingIdx < 0 || mc.selectedRecordingIdx >= (int)mc.recordings.size()) return -1.0f;
                    Recording* rec = mc.recordings[mc.selectedRecordingIdx].get();
                    if (!rec || toolIndex < 0 || toolIndex >= (int)rec->appliedTools.size()) return -1.0f;
                    if (rec->fftFreqs.empty() || rec->fftDataDb.empty() || rec->fftFreqs.size() != rec->fftDataDb.size()) return -1.0f;
                    const float minF = 0.5f, maxF = 80.0f;
                    double totalPower = 0.0;
                    for (size_t i = 0; i < rec->fftFreqs.size(); ++i)
                        if (rec->fftFreqs[i] >= minF && rec->fftFreqs[i] <= maxF)
                            totalPower += std::pow(10.0, (double)rec->fftDataDb[i] * 0.1);
                    if (totalPower <= 0.0) return -1.0f;
                    const float thresholdDb = rec->appliedTools[toolIndex].thresholdDb;
                    double thresholdPower = std::pow(10.0, (double)thresholdDb * 0.1);
                    return (float)(100.0 * thresholdPower / totalPower);
                };
                newWindow->onBandB2ThresholdPercentChanged = [&mc](int toolIndex, float percent) {
                    if (mc.selectedRecordingIdx < 0 || mc.selectedRecordingIdx >= (int)mc.recordings.size()) return;
                    Recording* rec = mc.recordings[mc.selectedRecordingIdx].get();
                    if (!rec || toolIndex < 0 || toolIndex >= (int)rec->appliedTools.size()) return;
                    if (rec->fftFreqs.empty() || rec->fftDataDb.empty() || rec->fftFreqs.size() != rec->fftDataDb.size()) return;
                    const float minF = 0.5f, maxF = 80.0f;
                    double totalPower = 0.0;
                    for (size_t i = 0; i < rec->fftFreqs.size(); ++i)
                        if (rec->fftFreqs[i] >= minF && rec->fftFreqs[i] <= maxF)
                            totalPower += std::pow(10.0, (double)rec->fftDataDb[i] * 0.1);
                    if (totalPower <= 0.0) return;
                    double thresholdPower = (double)(juce::jlimit(0.0f, 100.0f, percent) / 100.0f) * totalPower;
                    float dB = (thresholdPower > 1e-30) ? (float)(10.0 * std::log10(thresholdPower)) : -70.0f;
                    rec->appliedTools[toolIndex].thresholdDb = juce::jlimit(-68.0f, 96.0f, dB);  // plafond aligné avec BandB1Window kThresholdDbMax
                    if (mc.selectedRecordingIdx >= 0) mc.updateVisualizerProcessing();
                };
                newWindow->onPsdBaselineChanged = [&mc, newWindow](double startSec, double endSec) {
                    if (mc.selectedRecordingIdx < 0 || mc.selectedRecordingIdx >= (int)mc.recordings.size()) return;
                    Recording* rec = mc.recordings[mc.selectedRecordingIdx].get();
                    if (!rec) return;
                    rec->psdBaselineStartSec = startSec;
                    rec->psdBaselineEndSec = endSec;
                    auto* content = dynamic_cast<BandB1Window::ContentComponent*>(newWindow->getContentComponent());
                    if (content) { updateBandB2ZScorePsd(rec, content); content->repaint(); }
                };
            }
            newWindow->onClose = [&mc, newWindow]() {
                juce::MessageManager::callAsync([&mc, newWindow]() { mc.bandB1Windows.removeObject(newWindow); });
            };
            mc.bandB1Windows.add(newWindow);
        } else if (name == "LOW PASS" || name == "HIGH PASS" || name == "FILTER PRO") {
            auto* newWindow = new FilterParametersWindow(name);
            if (auto* content = dynamic_cast<FilterParametersWindow::ContentComponent*>(newWindow->getContentComponent()))
                content->setRecording(mc.recordings[recIdx].get());
            newWindow->onParameterChanged = [this, name, newWindow, toolIdx]() {
                if (canvas.parent.selectedRecordingIdx >= 0) {
                    canvas.parent.pushCanvasStateForUndo();
                    auto& rec = *canvas.parent.recordings[canvas.parent.selectedRecordingIdx];
                    if (toolIdx >= 0 && toolIdx < (int)rec.appliedTools.size()) {
                        auto* content = dynamic_cast<FilterParametersWindow::ContentComponent*>(newWindow->getContentComponent());
                        if (content) {
                            auto& tool = rec.appliedTools[toolIdx];
                            tool.filterType = (name == "FILTER PRO") ? content->typeSelector.getText() : name;
                            tool.order = content->settings.filterOrder;
                            tool.q = content->settings.filterQ;
                            tool.gain = content->settings.filterGain;
                            tool.slope = content->settings.filterSlope;
                            tool.value = content->settings.filterCutoff;
                        }
                    }
                    canvas.parent.updateVisualizerProcessing();
                }
            };
            newWindow->onClose = [&mc, newWindow]() {
                juce::MessageManager::callAsync([&mc, newWindow]() { mc.filterWindows.removeObject(newWindow); });
            };
            mc.filterWindows.add(newWindow);
        } else if (name == "RE-REF") {
            auto* newWindow = new ReRefWindow(name, mc.recordings[recIdx].get());
            if (auto* content = dynamic_cast<ReRefWindow::ContentComponent*>(newWindow->getContentComponent()))
            {
                content->setRecording(mc.recordings[recIdx].get());
                content->setToolIndex(toolIdx);
            }
            newWindow->onParameterChanged = [this]() {
                if (canvas.parent.selectedRecordingIdx >= 0)
                    canvas.parent.updateVisualizerProcessing();
            };
            newWindow->onTopoBandSelected = [&mc](float lowHz, float highHz) {
                for (auto* topoWin : mc.testWindows)
                    if (auto* topoContent = dynamic_cast<TestWindow::ContentComponent*>(topoWin->getContentComponent()))
                        topoContent->setActiveBand(lowHz, highHz);
            };
            newWindow->onLinesToggled = [&mc](bool show) {
                for (auto* topoWin : mc.testWindows)
                    if (auto* topoContent = dynamic_cast<TestWindow::ContentComponent*>(topoWin->getContentComponent()))
                        topoContent->setShowContaminationLinesAfter(show);
            };
            newWindow->onDeltaHeadToggled = [&mc](bool show) {
                for (auto* topoWin : mc.testWindows)
                    if (auto* topoContent = dynamic_cast<TestWindow::ContentComponent*>(topoWin->getContentComponent()))
                        topoContent->setShowDeltaHead(show);
            };
            newWindow->onVisualBypassChanged = [&mc, recIdx, toolIdx](bool enabled) {
                mc.toolVisualBypassByRecAndTool_[{ recIdx, toolIdx }] = enabled;
                if (mc.selectedRecordingIdx >= 0) mc.updateVisualizerProcessing();
            };
            newWindow->onClose = [&mc, newWindow]() {
                juce::MessageManager::callAsync([&mc, newWindow]() { mc.reRefWindows.removeObject(newWindow); });
            };
            mc.reRefWindows.add(newWindow);
        } else if (name == "2D MAP") {
            auto* newWindow = new Map2DWindow(name, mc.recordings[recIdx].get());
            newWindow->onClose = [&mc, newWindow]() {
                juce::MessageManager::callAsync([&mc, newWindow]() { mc.map2DWindows.removeObject(newWindow); });
            };
            mc.map2DWindows.add(newWindow);
        } else if (name == "TOPOMAP") {
            auto* newWindow = new TopomapWindow(name, mc.recordings[recIdx].get());
            newWindow->onClose = [&mc, newWindow]() {
                juce::MessageManager::callAsync([&mc, newWindow]() { mc.topomapWindows.removeObject(newWindow); });
            };
            mc.topomapWindows.add(newWindow);
        } else if (name == "R1 REJECT") {
            auto* newWindow = new R1RejectWindow(name, mc.recordings[recIdx].get());
            newWindow->onClose = [&mc, newWindow]() {
                juce::MessageManager::callAsync([&mc, newWindow]() { mc.r1RejectWindows.removeObject(newWindow); });
            };
            mc.r1RejectWindows.add(newWindow);
        } else if (name == "NEURICA") {
            auto* newWindow = new ICAWindow(name, mc.recordings[recIdx].get());
            newWindow->onIcaRunComplete = [&mc]() { mc.updateVisualizerProcessing(); };
            newWindow->onClose = [&mc, newWindow]() {
                juce::MessageManager::callAsync([&mc, newWindow]() { mc.icaWindows.removeObject(newWindow); });
            };
            mc.icaWindows.add(newWindow);
        } else if (name == "SIGNAL PROCESSOR") {
            auto* newWindow = new SignalProcessorWindow(name, mc.recordings[recIdx].get());
            newWindow->onParameterChanged = [this]() {
                if (canvas.parent.selectedRecordingIdx >= 0)
                    canvas.parent.updateVisualizerProcessing();
            };
            newWindow->onClose = [&mc, newWindow]() {
                juce::MessageManager::callAsync([&mc, newWindow]() { mc.signalProcessorWindows.removeObject(newWindow); });
            };
            mc.signalProcessorWindows.add(newWindow);
        } else if (name == "SENSOR HEALTH CHECK") {
            auto* newWindow = new SensorHealthCheckWindow(name, mc.recordings[recIdx].get());
            newWindow->onParameterChanged = [this]() {
                if (canvas.parent.selectedRecordingIdx >= 0)
                    canvas.parent.updateVisualizerProcessing();
            };
            newWindow->onClose = [&mc, newWindow]() {
                juce::MessageManager::callAsync([&mc, newWindow]() { mc.sensorHealthCheckWindows.removeObject(newWindow); });
            };
            mc.sensorHealthCheckWindows.add(newWindow);
        } else if (name == "STATSS") {
            auto* newWindow = new StatsWindow(name, mc.recordings[recIdx].get());
            newWindow->onClose = [&mc, newWindow]() {
                juce::MessageManager::callAsync([&mc, newWindow]() { mc.statssWindows.removeObject(newWindow); });
            };
            mc.statssWindows.add(newWindow);
        } else if (name == "TEMPLATE") {
            auto* newWindow = new TemplateWindow(name, mc.recordings[recIdx].get());
            newWindow->onClose = [&mc, newWindow]() {
                juce::MessageManager::callAsync([&mc, newWindow]() { mc.templateWindows.removeObject(newWindow); });
            };
            mc.templateWindows.add(newWindow);
        } else if (name == "Exponent") {
            auto* newWindow = new TestWindow(name, mc.recordings[recIdx].get());
            newWindow->onClose = [&mc, newWindow]() {
                juce::MessageManager::callAsync([&mc, newWindow]() { mc.testWindows.removeObject(newWindow); });
            };
            mc.testWindows.add(newWindow);
        } else if (name == "Kestrel") {
            auto* newWindow = new KestrelWindow(name, mc.recordings[recIdx].get());
            newWindow->onClose = [&mc, newWindow]() {
                juce::MessageManager::callAsync([&mc, newWindow]() { mc.kestrelWindows.removeObject(newWindow); });
            };
            mc.kestrelWindows.add(newWindow);
        } else if (name == "EEGNET") {
            auto* newWindow = new TemplateWindow(name, mc.recordings[recIdx].get());
            newWindow->onClose = [&mc, newWindow]() {
                juce::MessageManager::callAsync([&mc, newWindow]() { mc.templateWindows.removeObject(newWindow); });
            };
            mc.templateWindows.add(newWindow);
        } else if (name == "KNOB") {
            auto* newWindow = new KnobWindow();
            newWindow->onClose = [&mc, newWindow]() {
                juce::MessageManager::callAsync([&mc, newWindow]() { mc.knobWindows.removeObject(newWindow); });
            };
            mc.knobWindows.add(newWindow);
        } else if (name == NaiveBayesQdaTool::displayName()) {
            auto* newWindow = new NaiveBayesQdaWindow(name, mc.recordings[recIdx].get());
            newWindow->onClose = [&mc, newWindow]() {
                juce::MessageManager::callAsync([&mc, newWindow]() { mc.naiveBayesQdaWindows.removeObject(newWindow); });
            };
            mc.naiveBayesQdaWindows.add(newWindow);
        }
    };
    openToolWindows(toolName);
    repaint();
}

//==============================================================================
MainComponent::SideBar::NativeFilesPanel::NativeFilesPanel(MainComponent& mc)
    : parent(mc)
    , browser(juce::FileBrowserComponent::openMode
              | juce::FileBrowserComponent::canSelectFiles
              | juce::FileBrowserComponent::canSelectDirectories
              | juce::FileBrowserComponent::canSelectMultipleItems,
              juce::File::getSpecialLocation(juce::File::userHomeDirectory),
              nullptr,
              nullptr)
{
    addAndMakeVisible(importButton);
    addAndMakeVisible(homeButton);
    addAndMakeVisible(browser);
    browser.addListener(this);

    importButton.onClick = [this]() { importSelection(); };
    homeButton.onClick = [this]() {
        browser.setRoot(juce::File::getSpecialLocation(juce::File::userHomeDirectory));
        browser.refresh();
    };
    importButton.setTooltip("Importe uniquement le fichier selectionne");
    homeButton.setTooltip("Retour au dossier utilisateur");
}

MainComponent::SideBar::NativeFilesPanel::~NativeFilesPanel()
{
    browser.removeListener(this);
}

void MainComponent::SideBar::NativeFilesPanel::resized()
{
    auto area = getLocalBounds().reduced(6);
    auto top = area.removeFromTop(28);
    importButton.setBounds(top.removeFromLeft(juce::jmax(120, top.getWidth() / 2)).reduced(0, 1));
    homeButton.setBounds(top.reduced(6, 1));
    area.removeFromTop(6);
    browser.setBounds(area);
}

void MainComponent::SideBar::NativeFilesPanel::refreshFromDisk()
{
    browser.refresh();
}

void MainComponent::SideBar::NativeFilesPanel::selectionChanged() {}

void MainComponent::SideBar::NativeFilesPanel::fileClicked(const juce::File&, const juce::MouseEvent&) {}

void MainComponent::SideBar::NativeFilesPanel::fileDoubleClicked(const juce::File& file)
{
    // Aucune importation sur double-clic: l'utilisateur doit cliquer explicitement sur Importer selection.
    if (file.isDirectory())
    {
        browser.setRoot(file);
        browser.refresh();
    }
}

void MainComponent::SideBar::NativeFilesPanel::browserRootChanged(const juce::File&) {}

void MainComponent::SideBar::NativeFilesPanel::importSelection()
{
    const int num = browser.getNumSelectedFiles();
    if (num <= 0)
        return;

    // Import minimaliste: un seul element selectionne, sans import massif.
    auto sel = browser.getSelectedFile(0);
    if (!sel.exists())
        return;

    if (sel.isDirectory())
    {
        parent.updateStatus("Selectionnez un fichier a importer (pas un dossier).");
        return;
    }

    parent.importOneDataFileByExtension(sel);
    parent.updateStatus("Import manuel: " + sel.getFileName());
}

//==============================================================================
MainComponent::SideBar::SideBar(MainComponent& p)
    : parent(p)
    , filesPanel(p)
{
    addAndMakeVisible(sidebarTabs);
    filesViewport.setViewedComponent(&filesPanel, false);
    filesViewport.setScrollBarsShown(true, false);
    sidebarTabs.setName (ModernLookAndFeel::sideBarTabbedComponentName);
    sidebarTabs.setColour (juce::TabbedComponent::backgroundColourId, ModernLookAndFeel::getSidePanelChromeColour());
    sidebarTabs.addTab("FILES", juce::Colours::transparentBlack, &filesViewport, false);
    sidebarTabs.addTab("TOOLS", juce::Colours::transparentBlack, &toolbox, false);
    sidebarTabs.setTabBarDepth (48);
    sidebarTabs.setColour (juce::TabbedComponent::outlineColourId, juce::Colour (0xff16161a));
    sidebarTabs.setLookAndFeel(&parent.modernLookAndFeel);
    for (int ti = 0; ti < sidebarTabs.getNumTabs(); ++ti)
        if (auto* tabBtn = sidebarTabs.getTabbedButtonBar().getTabButton (ti))
            tabBtn->setTooltip (ti == 0 ? "Fichiers" : "Outils");
    // Par défaut : onglet TOOLS (la palette inclut 2D MAP, etc.). FILES = index 0.
    sidebarTabs.setCurrentTabIndex(1, false);
}

void MainComponent::SideBar::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (ModernLookAndFeel::getSidePanelChromeColour());
    g.fillRect (bounds);
    g.setColour(juce::Colours::white.withAlpha(0.05f));
    g.drawVerticalLine((int)bounds.getRight() - 1, 0, bounds.getBottom());
}

void MainComponent::SideBar::resized()
{
    sidebarTabs.setBounds(getLocalBounds());
    parent.sideBarWidth = getWidth();
    filesPanel.syncSizeToContent();
    parent.resized();
}

void MainComponent::SideBar::mouseDown(const juce::MouseEvent&) {}
void MainComponent::SideBar::mouseDrag(const juce::MouseEvent&) {}

void MainComponent::SideBar::refreshFileList()
{
    filesPanel.syncSizeToContent();
    repaint();
}

//==============================================================================
MainComponent::SideBar::RecordingListPanel::RecordingListPanel(MainComponent& mc)
    : parent(mc)
{
    setWantsKeyboardFocus(false);
}

void MainComponent::SideBar::RecordingListPanel::syncSizeToContent()
{
    rebuildRows();
    const int vw = getParentComponent() != nullptr ? getParentComponent()->getWidth()
                                                   : juce::jmax(160, parent.sideBarWidth - 8);
    setSize(juce::jmax(120, vw), contentHeight_);
}

void MainComponent::SideBar::RecordingListPanel::resized()
{
    syncSizeToContent();
}

std::vector<int> MainComponent::SideBar::RecordingListPanel::buildFlatRecordingOrder() const
{
    std::vector<int> order;
    const int n = (int) parent.recordings.size();
    for (int fi = 0; fi < (int) parent.sidebarFolderNames_.size(); ++fi)
    {
        const juce::String folderName = parent.sidebarFolderNames_[(size_t) fi].trim();
        if (folderName.isEmpty())
            continue;

        if (fi >= (int) parent.sidebarFolderExpanded_.size() || ! parent.sidebarFolderExpanded_[(size_t) fi])
            continue;

        for (int ri = 0; ri < n; ++ri)
        {
            if (parent.recordings[(size_t) ri]->sidebarFolderIndex == fi)
                order.push_back(ri);
        }
    }
    for (int ri = 0; ri < n; ++ri)
    {
        const int fi = parent.recordings[(size_t) ri]->sidebarFolderIndex;
        const bool invalidFolder = fi >= 0 && (fi >= (int) parent.sidebarFolderNames_.size()
                                                || parent.sidebarFolderNames_[(size_t) fi].trim().isEmpty());
        if (fi < 0 || invalidFolder)
            order.push_back(ri);
    }
    return order;
}

int MainComponent::SideBar::RecordingListPanel::flatInsertIndexFromY(int y) const
{
    auto order = buildFlatRecordingOrder();
    if (order.empty())
        return 0;
    int flat = 0;
    int insertPos = (int) order.size();
    for (const auto& rw : rows_)
    {
        if (rw.kind != Row::FileEntry)
            continue;
        const int midY = rw.bounds.getCentreY();
        if (y < midY)
        {
            insertPos = flat;
            break;
        }
        ++flat;
        insertPos = flat;
    }
    return juce::jlimit(0, (int) order.size(), insertPos);
}

void MainComponent::SideBar::RecordingListPanel::rebuildRows()
{
    // Sanitize durablement l'etat des dossiers pour eviter les lignes fantomes apres chargement auto.
    {
        std::vector<juce::String> newNames;
        std::vector<bool> newExpanded;
        std::vector<int> newParents;
        std::vector<int> oldToNew (parent.sidebarFolderNames_.size(), -1);
        newNames.reserve (parent.sidebarFolderNames_.size());
        newExpanded.reserve (parent.sidebarFolderExpanded_.size());
        newParents.reserve (parent.sidebarFolderParent_.size());

        for (int i = 0; i < (int) parent.sidebarFolderNames_.size(); ++i)
        {
            const juce::String trimmed = parent.sidebarFolderNames_[(size_t) i].trim();
            if (trimmed.isEmpty())
                continue;

            oldToNew[(size_t) i] = (int) newNames.size();
            newNames.push_back (trimmed);
            const bool exp = i < (int) parent.sidebarFolderExpanded_.size()
                                 ? parent.sidebarFolderExpanded_[(size_t) i]
                                 : true;
            newExpanded.push_back (exp);
            const int parentId = i < (int) parent.sidebarFolderParent_.size()
                                     ? parent.sidebarFolderParent_[(size_t) i]
                                     : -1;
            newParents.push_back (parentId);
        }

        if (newNames.size() != parent.sidebarFolderNames_.size())
        {
            parent.sidebarFolderNames_ = std::move (newNames);
            parent.sidebarFolderExpanded_ = std::move (newExpanded);
            for (auto& p : newParents)
                p = (p >= 0 && p < (int) oldToNew.size()) ? oldToNew[(size_t) p] : -1;
            parent.sidebarFolderParent_ = std::move (newParents);

            for (auto& rec : parent.recordings)
            {
                if (rec == nullptr)
                    continue;
                const int oldIdx = rec->sidebarFolderIndex;
                if (oldIdx < 0 || oldIdx >= (int) oldToNew.size())
                    rec->sidebarFolderIndex = -1;
                else
                    rec->sidebarFolderIndex = oldToNew[(size_t) oldIdx];
            }
        }
    }

    rows_.clear();
    const int w = getWidth() > 0 ? getWidth() : juce::jmax(160, parent.sideBarWidth - 8);
    int y = 6;

    auto appendFolderTree = [&](auto&& self, int folderId, int depth) -> void
    {
        if (folderId < 0 || folderId >= (int) parent.sidebarFolderNames_.size())
            return;
        const juce::String folderName = parent.sidebarFolderNames_[(size_t) folderId].trim();
        if (folderName.isEmpty())
            return;

        const int indent = juce::jlimit (0, 120, depth * 14);
        const int headerX = 4 + indent;
        rows_.push_back({ Row::FolderHeader, folderId, -1, depth, juce::Rectangle<int>(headerX, y, w - 8 - indent, kFolderHeaderH) });
        y += kFolderHeaderH;

        const bool expanded = folderId < (int) parent.sidebarFolderExpanded_.size() ? parent.sidebarFolderExpanded_[(size_t) folderId] : true;
        if (!expanded)
            return;

        for (int ri = 0; ri < (int) parent.recordings.size(); ++ri)
        {
            if (parent.recordings[(size_t) ri]->sidebarFolderIndex == folderId)
            {
                const int fileX = 6 + indent + 12;
                rows_.push_back({ Row::FileEntry, folderId, ri, depth + 1, juce::Rectangle<int>(fileX, y, w - 12 - (indent + 12), kFileRowH) });
                y += kFileRowH + 1;
            }
        }

        for (int child = 0; child < (int) parent.sidebarFolderNames_.size(); ++child)
        {
            const int p = child < (int) parent.sidebarFolderParent_.size() ? parent.sidebarFolderParent_[(size_t) child] : -1;
            if (p == folderId)
                self(self, child, depth + 1);
        }
    };

    for (int fi = 0; fi < (int) parent.sidebarFolderNames_.size(); ++fi)
    {
        const int p = fi < (int) parent.sidebarFolderParent_.size() ? parent.sidebarFolderParent_[(size_t) fi] : -1;
        if (p < 0)
            appendFolderTree(appendFolderTree, fi, 0);
    }

    const int n = (int) parent.recordings.size();
    for (int ri = 0; ri < n; ++ri)
    {
        const int fi = parent.recordings[(size_t) ri]->sidebarFolderIndex;
        const bool invalidFolder = fi >= 0 && (fi >= (int) parent.sidebarFolderNames_.size()
                                                || parent.sidebarFolderNames_[(size_t) fi].trim().isEmpty());
        if (fi < 0 || invalidFolder)
        {
            rows_.push_back({ Row::FileEntry, -1, ri, 0, juce::Rectangle<int>(6, y, w - 12, kFileRowH) });
            y += kFileRowH + 1;
        }
    }

    // File de secours: quoi qu'il arrive, chaque fichier importe doit pouvoir s'afficher.
    if (rows_.empty() && ! parent.recordings.empty())
    {
        for (int ri = 0; ri < (int) parent.recordings.size(); ++ri)
        {
            rows_.push_back({ Row::FileEntry, -1, ri, 0, juce::Rectangle<int>(6, y, w - 12, kFileRowH) });
            y += kFileRowH + 1;
        }
    }

    contentHeight_ = y + 10;
}

void MainComponent::SideBar::RecordingListPanel::paint(juce::Graphics& g)
{
    rebuildRows();
    g.fillAll(juce::Colours::transparentBlack);

    if (externalDragHover_)
    {
        g.setColour(juce::Colours::cyan.withAlpha(0.15f));
        g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(3.0f), 6.0f);
        g.setColour(juce::Colours::cyan.withAlpha(0.45f));
        g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(3.0f), 6.0f, 1.2f);
    }

    for (const auto& rw : rows_)
    {
        if (rw.kind == Row::ToolbarNewFolder)
        {
            g.setColour(juce::Colours::white.withAlpha(0.08f));
            g.fillRoundedRectangle(rw.bounds.toFloat(), 4.0f);
            g.setColour(juce::Colours::white.withAlpha(0.65f));
            g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
            g.drawText("+ Nouveau dossier", rw.bounds.reduced(8, 0), juce::Justification::centredLeft);
        }
        else if (rw.kind == Row::FolderHeader)
        {
            const bool expanded = rw.folderId >= 0 && rw.folderId < (int) parent.sidebarFolderExpanded_.size()
                                      ? parent.sidebarFolderExpanded_[(size_t) rw.folderId]
                                      : true;
            if (rw.folderId == hoverRowFolderIdx_)
            {
                g.setColour(juce::Colours::white.withAlpha(0.10f));
                g.fillRoundedRectangle(rw.bounds.toFloat().reduced(1.0f), 3.0f);
            }
            g.setColour(juce::Colours::white.withAlpha(0.06f));
            g.fillRect(rw.bounds);
            const juce::String label = (rw.folderId >= 0 && rw.folderId < (int) parent.sidebarFolderNames_.size())
                                           ? parent.sidebarFolderNames_[(size_t) rw.folderId]
                                           : juce::String();

            auto line = rw.bounds.reduced(8, 0);
            auto arrowArea = line.removeFromLeft(12);

            juce::Path chevron;
            const float cx = (float) arrowArea.getCentreX();
            const float cy = (float) arrowArea.getCentreY();
            if (expanded)
            {
                // Vertical (down) when expanded.
                chevron.startNewSubPath(cx - 3.5f, cy - 2.0f);
                chevron.lineTo(cx, cy + 2.0f);
                chevron.lineTo(cx + 3.5f, cy - 2.0f);
            }
            else
            {
                // Horizontal/right when collapsed.
                chevron.startNewSubPath(cx - 2.0f, cy - 3.5f);
                chevron.lineTo(cx + 2.0f, cy);
                chevron.lineTo(cx - 2.0f, cy + 3.5f);
            }

            g.setColour(juce::Colours::white.withAlpha(0.72f));
            g.strokePath(chevron, juce::PathStrokeType(1.35f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
            g.drawText(label, line, juce::Justification::centredLeft, true);
        }
        else if (rw.kind == Row::FileEntry && rw.recordingIndex >= 0
                 && rw.recordingIndex < (int) parent.recordings.size())
        {
            auto& rec = parent.recordings[(size_t) rw.recordingIndex];
            const bool isSelected = rw.recordingIndex == parent.selectedRecordingIdx;
            const bool isHover = rw.recordingIndex == hoverRowRecordingIdx_;
            if (isSelected)
            {
                g.setColour(juce::Colours::white.withAlpha(0.14f));
                g.fillRoundedRectangle(rw.bounds.toFloat().withTrimmedTop(5.0f).withTrimmedBottom(5.0f), 3.0f);
            }
            else if (isHover)
            {
                g.setColour(juce::Colours::white.withAlpha(0.08f));
                g.fillRoundedRectangle(rw.bounds.toFloat().withTrimmedTop(5.0f).withTrimmedBottom(5.0f), 3.0f);
            }

            const juce::String fallbackName = "Fichier charge " + juce::String(rw.recordingIndex + 1);
            const juce::String cleaned = rec->fileName.trim();
            const juce::String displayName = cleaned.isNotEmpty() ? cleaned : fallbackName;
            juce::String extFirstLetter = "?";
            if (cleaned.isNotEmpty())
            {
                const juce::String ext = juce::File(cleaned).getFileExtension().fromFirstOccurrenceOf(".", false, false);
                if (ext.isNotEmpty())
                    extFirstLetter = ext.substring(0, 1).toUpperCase();
            }
            auto flashyColourForLetter = [](juce::juce_wchar ch) -> juce::Colour
            {
                static const juce::Colour palette[] = {
                    juce::Colours::red,
                    juce::Colours::lime,
                    juce::Colours::yellow,
                    juce::Colours::cyan,
                    juce::Colours::magenta,
                    juce::Colours::orange,
                    juce::Colours::blue,
                    juce::Colours::white
                };
                const int idx = juce::jmax (0, (int) ch) % (int) std::size (palette);
                return palette[(size_t) idx];
            };

            // Lettre de l'extension + texte dans une zone stable pour eviter tout effet de coupe.
            auto textBounds = rw.bounds.reduced(12, 0).withTrimmedTop(5).withTrimmedBottom(5);
            auto letterBounds = textBounds.removeFromLeft(11);
            const juce::Colour letterColour = flashyColourForLetter (extFirstLetter[0]);
            g.setColour (letterColour.withAlpha (0.95f));
            g.setFont(juce::FontOptions(12.0f, juce::Font::bold | juce::Font::italic));
            g.drawText(extFirstLetter, letterBounds, juce::Justification::centred, false);
            // Epaisseur visuelle supplementaire.
            auto shiftedLetterBounds = letterBounds.translated(1, 0);
            g.drawText(extFirstLetter, shiftedLetterBounds, juce::Justification::centred, false);

            textBounds.removeFromLeft(7);
            g.setColour(isSelected ? juce::Colours::white.withAlpha(0.95f) : juce::Colours::white.withAlpha(0.78f));
            g.setFont(juce::FontOptions(12.0f, isSelected ? juce::Font::bold : juce::Font::plain));
            g.drawFittedText(displayName, textBounds, juce::Justification::centredLeft, 1, 0.9f);
        }
    }

    const bool showingInternalDropHints = dragRecordingIndex_ >= 0 || hoverInsertFlatIndex_ >= 0 || hoverFolderDropTarget_ >= 0 || suggestDropToRoot_;
    if (showingInternalDropHints)
    {
        const float pulse = 0.55f + 0.45f * std::sin (dragPulsePhase_);
        const auto rootHintArea = getLocalBounds().toFloat().reduced (4.0f);
        const auto rootDropArea = rootHintArea.withTop (rootHintArea.getBottom() - 34.0f);
        if (suggestDropToRoot_)
        {
            g.setColour (juce::Colours::white.withAlpha (0.08f + 0.07f * pulse));
            g.fillRoundedRectangle (rootDropArea, 6.0f);
            g.setColour (juce::Colours::white.withAlpha (0.45f + 0.25f * pulse));
            g.drawRoundedRectangle (rootDropArea, 6.0f, 1.2f);
            g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
            g.drawText ("Drop to root", rootDropArea.toNearestInt(), juce::Justification::centred, true);
        }

        if (hoverFolderDropTarget_ >= 0)
        {
            for (const auto& rw : rows_)
            {
                if (rw.kind == Row::FolderHeader && rw.folderId == hoverFolderDropTarget_)
                {
                    auto r = rw.bounds.toFloat().reduced (1.0f);
                    g.setColour (juce::Colours::white.withAlpha (0.07f + 0.08f * pulse));
                    g.fillRoundedRectangle (r, 4.0f);
                    g.setColour (juce::Colours::white.withAlpha (0.42f + 0.25f * pulse));
                    g.drawRoundedRectangle (r, 4.0f, 1.2f);
                    break;
                }
            }
        }
    }

    if (hoverInsertFlatIndex_ >= 0 && dragRecordingIndex_ >= 0)
    {
        int lineY = -1;
        int flat = 0;
        for (const auto& rw : rows_)
        {
            if (rw.kind != Row::FileEntry)
                continue;
            if (hoverInsertFlatIndex_ == flat)
            {
                lineY = rw.bounds.getY() - 2;
                break;
            }
            ++flat;
        }
        if (lineY < 0 && flat == hoverInsertFlatIndex_)
            lineY = contentHeight_ - 12;
        if (lineY >= 0)
        {
            g.setColour(juce::Colours::cyan.withAlpha(0.85f));
            g.drawLine(6.0f, (float) lineY, (float) getWidth() - 6.0f, (float) lineY, 2.0f);
        }
    }
}

void MainComponent::SideBar::RecordingListPanel::mouseDown(const juce::MouseEvent& e)
{
    const bool popupGesture = e.mods.isRightButtonDown()
                           || e.mods.isPopupMenu()
                           || (e.mods.isCtrlDown() && e.mods.isLeftButtonDown());

    if (popupGesture)
    {
        juce::PopupMenu m;
        m.addItem(10, "Create folder");
        m.showMenuAsync(juce::PopupMenu::Options(), [this](int r) {
            if (r == 10)
            {
                const int newId = parent.createSidebarFolderAndGetIndex(buildAutoFolderName(), -1);
                parent.refreshFilesSidebar();
                if (newId >= 0)
                    beginInlineFolderRename(newId);
            }
        });
        return;
    }

    for (const auto& rw : rows_)
    {
        if (! rw.bounds.contains(e.getPosition()))
            continue;
        if (rw.kind == Row::ToolbarNewFolder)
        {
            auto* aw = new juce::AlertWindow("Nouveau dossier", "Nom du dossier :", juce::AlertWindow::QuestionIcon);
            aw->addTextEditor("name", "Session A", "Nom");
            aw->addButton("OK", 1, juce::KeyPress(juce::KeyPress::returnKey));
            aw->addButton("Annuler", 0, juce::KeyPress(juce::KeyPress::escapeKey));
            aw->enterModalState(true, juce::ModalCallbackFunction::create([this, aw](int result) {
                if (result == 1)
                    parent.createSidebarFolder(aw->getTextEditorContents("name"));
                delete aw;
            }), true);
            return;
        }
        if (rw.kind == Row::FolderHeader && rw.folderId >= 0)
        {
            if (popupGesture)
            {
                const int fi = rw.folderId;
                juce::PopupMenu m;
                m.addItem(201, "Create subfolder");
                m.addItem(202, "Rename...");
                m.addItem(203, "Supprimer dossier (conserver sous-dossiers)");
                m.addItem(204, "Supprimer dossier + sous-dossiers");
                m.showMenuAsync(juce::PopupMenu::Options(), [this, fi](int result) {
                    if (result == 201)
                    {
                        const int newId = parent.createSidebarFolderAndGetIndex(buildAutoFolderName(), fi);
                        parent.refreshFilesSidebar();
                        if (newId >= 0)
                            beginInlineFolderRename(newId);
                    }
                    else if (result == 202)
                    {
                        beginInlineFolderRename(fi);
                    }
                    else if (result == 203)
                    {
                        auto* aw = new juce::AlertWindow("Suppression dossier",
                                                         "Supprimer ce dossier ?\nLes sous-dossiers seront conserves et remontes a la racine.",
                                                         juce::AlertWindow::WarningIcon);
                        aw->addButton("Supprimer", 1, juce::KeyPress(juce::KeyPress::returnKey));
                        aw->addButton("Annuler", 0, juce::KeyPress(juce::KeyPress::escapeKey));
                        aw->enterModalState(true, juce::ModalCallbackFunction::create([this, fi, aw](int r) {
                            if (r == 1) parent.deleteSidebarFolder(fi, false);
                            delete aw;
                        }), true);
                    }
                    else if (result == 204)
                    {
                        auto* aw = new juce::AlertWindow("Suppression recursive",
                                                         "Supprimer ce dossier ET tous ses sous-dossiers ?",
                                                         juce::AlertWindow::WarningIcon);
                        aw->addButton("Supprimer tout", 1, juce::KeyPress(juce::KeyPress::returnKey));
                        aw->addButton("Annuler", 0, juce::KeyPress(juce::KeyPress::escapeKey));
                        aw->enterModalState(true, juce::ModalCallbackFunction::create([this, fi, aw](int r) {
                            if (r == 1) parent.deleteSidebarFolder(fi, true);
                            delete aw;
                        }), true);
                    }
                });
                return;
            }

            pendingDragFolderIdx_ = rw.folderId;
            folderDragStarted_ = false;

            const int chevronRight = rw.bounds.getX() + 20;
            if (e.getPosition().x < chevronRight)
            {
                if (rw.folderId < (int) parent.sidebarFolderExpanded_.size())
                    parent.sidebarFolderExpanded_[(size_t) rw.folderId] = ! parent.sidebarFolderExpanded_[(size_t) rw.folderId];
                syncSizeToContent();
                repaint();
            }
            return;
        }
        if (rw.kind == Row::FileEntry && rw.recordingIndex >= 0)
        {
            if (popupGesture)
            {
                const int ri = rw.recordingIndex;
                juce::PopupMenu m;
                m.addItem(1, "Décharger");
                if (! parent.sidebarFolderNames_.empty())
                {
                    juce::PopupMenu sub;
                    for (int fi = 0; fi < (int) parent.sidebarFolderNames_.size(); ++fi)
                        sub.addItem(100 + fi, parent.sidebarFolderNames_[(size_t) fi]);
                    sub.addSeparator();
                    sub.addItem(199, "Retirer du dossier");
                    m.addSubMenu("Placer dans dossier", sub);
                }
                m.showMenuAsync(juce::PopupMenu::Options(), [this, ri](int result) {
                    if (result == 1)
                        parent.deleteRecording(ri);
                    else if (result == 199)
                    {
                        if (ri >= 0 && ri < (int) parent.recordings.size())
                            parent.recordings[(size_t) ri]->sidebarFolderIndex = -1;
                        parent.refreshFilesSidebar();
                    }
                    else if (result >= 100)
                    {
                        const int fi = result - 100;
                        if (ri >= 0 && ri < (int) parent.recordings.size())
                            parent.recordings[(size_t) ri]->sidebarFolderIndex = fi;
                        parent.refreshFilesSidebar();
                    }
                });
                return;
            }
            pendingDragRecordingIdx_ = rw.recordingIndex;
            reorderDragStarted_ = false;
            return;
        }
    }
}

juce::String MainComponent::SideBar::RecordingListPanel::buildAutoFolderName() const
{
    const juce::String base = "New folder";
    juce::String candidate = base;
    int suffix = 2;
    auto existsName = [this](const juce::String& n) -> bool
    {
        for (const auto& folderName : parent.sidebarFolderNames_)
            if (folderName.equalsIgnoreCase(n))
                return true;
        return false;
    };
    while (existsName(candidate))
        candidate = base + " " + juce::String(suffix++);
    return candidate;
}

void MainComponent::SideBar::RecordingListPanel::beginInlineFolderRename(int folderId)
{
    if (folderId < 0 || folderId >= (int) parent.sidebarFolderNames_.size())
        return;

    rebuildRows();
    juce::Rectangle<int> rowBounds;
    for (const auto& rw : rows_)
    {
        if (rw.kind == Row::FolderHeader && rw.folderId == folderId)
        {
            rowBounds = rw.bounds.reduced(20, 3);
            break;
        }
    }
    if (rowBounds.isEmpty())
        return;

    editingFolderId_ = folderId;
    folderNameEditor_ = std::make_unique<juce::TextEditor>();
    auto* ed = folderNameEditor_.get();
    addAndMakeVisible(ed);
    ed->setText(parent.sidebarFolderNames_[(size_t) folderId], juce::dontSendNotification);
    ed->setSelectAllWhenFocused(true);
    ed->setBounds(rowBounds);
    ed->onReturnKey = [this]()
    {
        if (!folderNameEditor_ || editingFolderId_ < 0)
            return;
        parent.renameSidebarFolder(editingFolderId_, folderNameEditor_->getText());
        editingFolderId_ = -1;
        folderNameEditor_.reset();
    };
    ed->onEscapeKey = [this]()
    {
        editingFolderId_ = -1;
        folderNameEditor_.reset();
        repaint();
    };
    ed->onFocusLost = [this]()
    {
        if (!folderNameEditor_ || editingFolderId_ < 0)
            return;
        parent.renameSidebarFolder(editingFolderId_, folderNameEditor_->getText());
        editingFolderId_ = -1;
        folderNameEditor_.reset();
    };
    ed->grabKeyboardFocus();
}

void MainComponent::SideBar::RecordingListPanel::mouseMove(const juce::MouseEvent& e)
{
    int newHoverRec = -1;
    int newHoverFolder = -1;
    for (const auto& rw : rows_)
    {
        if (!rw.bounds.contains(e.getPosition()))
            continue;
        if (rw.kind == Row::FileEntry && rw.recordingIndex >= 0)
            newHoverRec = rw.recordingIndex;
        else if (rw.kind == Row::FolderHeader && rw.folderId >= 0)
            newHoverFolder = rw.folderId;
        break;
    }

    if (newHoverRec != hoverRowRecordingIdx_ || newHoverFolder != hoverRowFolderIdx_)
    {
        hoverRowRecordingIdx_ = newHoverRec;
        hoverRowFolderIdx_ = newHoverFolder;
        repaint();
    }
}

void MainComponent::SideBar::RecordingListPanel::mouseExit(const juce::MouseEvent&)
{
    if (hoverRowRecordingIdx_ != -1 || hoverRowFolderIdx_ != -1)
    {
        hoverRowRecordingIdx_ = -1;
        hoverRowFolderIdx_ = -1;
        repaint();
    }
}

void MainComponent::SideBar::RecordingListPanel::mouseDrag(const juce::MouseEvent& e)
{
    auto* container = juce::DragAndDropContainer::findParentDragContainerFor(this);
    if (pendingDragFolderIdx_ >= 0 && ! folderDragStarted_ && e.getDistanceFromDragStart() > 6 && container != nullptr)
    {
        folderDragStarted_ = true;
        container->startDragging(juce::var(juce::String("sigstudio-folder:") + juce::String(pendingDragFolderIdx_)),
                                 this,
                                 juce::ScaledImage(juce::Image()),
                                 true,
                                 nullptr,
                                 nullptr);
        startTimerHz (60);
        return;
    }

    if (pendingDragRecordingIdx_ < 0 || reorderDragStarted_)
        return;
    if (e.getDistanceFromDragStart() > 6 && container != nullptr)
    {
        dragRecordingIndex_ = pendingDragRecordingIdx_;
        reorderDragStarted_ = true;
        container->startDragging(juce::var(juce::String("sigstudio-rec:") + juce::String(pendingDragRecordingIdx_)),
                                 this,
                                 juce::ScaledImage(juce::Image()),
                                 true,
                                 nullptr,
                                 nullptr);
        startTimerHz (60);
    }
}

void MainComponent::SideBar::RecordingListPanel::mouseUp(const juce::MouseEvent&)
{
    if (! reorderDragStarted_ && pendingDragRecordingIdx_ >= 0)
        parent.selectRecording(pendingDragRecordingIdx_);
    pendingDragRecordingIdx_ = -1;
    reorderDragStarted_ = false;
    pendingDragFolderIdx_ = -1;
    folderDragStarted_ = false;
    hoverFolderDropTarget_ = -1;
    suggestDropToRoot_ = false;
    stopTimer();
}

bool MainComponent::SideBar::RecordingListPanel::isInterestedInFileDrag(const juce::StringArray& files)
{
    DBG_TO_FILE ("[FileDrop] RecordingListPanel::isInterestedInFileDrag nb=" << files.size() << summarizeFileDropPaths (files));
    for (int i = 0; i < files.size(); ++i)
    {
        juce::File f(files[i]);
        if (f.isDirectory())
        {
            DBG_TO_FILE ("[FileDrop] RecordingListPanel -> oui (dossier)");
            return true;
        }
        const juce::String ext = f.getFileExtension().toLowerCase();
        if (isSupportedSignalDataExtension(ext))
        {
            DBG_TO_FILE ("[FileDrop] RecordingListPanel -> oui (extension « " << ext << " »)");
            return true;
        }
        DBG_TO_FILE ("[FileDrop] RecordingListPanel — candidat « " << f.getFileName() << " » ext « " << ext << " » non pris en charge");
    }
    DBG_TO_FILE ("[FileDrop] RecordingListPanel -> non (aucun fichier/dossier compatible)");
    return false;
}

void MainComponent::SideBar::RecordingListPanel::filesDropped(const juce::StringArray& files, int /*x*/, int /*y*/)
{
    DBG_TO_FILE ("[FileDrop] RecordingListPanel::filesDropped nb=" << files.size() << summarizeFileDropPaths (files));
    externalDragHover_ = false;
    repaint();
    parent.importDroppedPaths (files);
}

void MainComponent::SideBar::RecordingListPanel::fileDragEnter(const juce::StringArray& files, int x, int y)
{
    DBG_TO_FILE ("[FileDrop] RecordingListPanel::fileDragEnter local=(" << x << "," << y << ")" << summarizeFileDropPaths (files));
    externalDragHover_ = true;
    repaint();
}

void MainComponent::SideBar::RecordingListPanel::fileDragExit(const juce::StringArray& files)
{
    DBG_TO_FILE ("[FileDrop] RecordingListPanel::fileDragExit" << summarizeFileDropPaths (files));
    externalDragHover_ = false;
    repaint();
}

bool MainComponent::SideBar::RecordingListPanel::isInterestedInDragSource(const juce::DragAndDropTarget::SourceDetails& det)
{
    const auto d = det.description.toString();
    return d.startsWith("sigstudio-rec:") || d.startsWith("sigstudio-folder:");
}

void MainComponent::SideBar::RecordingListPanel::itemDragEnter(const juce::DragAndDropTarget::SourceDetails& det)
{
    const juce::String desc = det.description.toString();
    const bool isRec = desc.startsWith("sigstudio-rec:");
    const bool isFolder = desc.startsWith("sigstudio-folder:");
    if (isRec)
        hoverInsertFlatIndex_ = flatInsertIndexFromY(det.localPosition.y);
    hoverFolderDropTarget_ = -1;
    suggestDropToRoot_ = false;
    if (isRec || isFolder)
        startTimerHz (60);
    repaint();
}

void MainComponent::SideBar::RecordingListPanel::itemDragMove(const juce::DragAndDropTarget::SourceDetails& det)
{
    const juce::String desc = det.description.toString();
    const bool isRec = desc.startsWith("sigstudio-rec:");
    const bool isFolder = desc.startsWith("sigstudio-folder:");
    if (isRec || isFolder)
    {
        if (isRec)
            hoverInsertFlatIndex_ = flatInsertIndexFromY(det.localPosition.y);

        hoverFolderDropTarget_ = -1;
        for (const auto& rw : rows_)
        {
            if (rw.kind == Row::FolderHeader && rw.folderId >= 0 && rw.bounds.contains(det.localPosition))
            {
                hoverFolderDropTarget_ = rw.folderId;
                break;
            }
        }

        const int rootMarginX = 22;
        const int rootMarginY = 18;
        const auto b = getLocalBounds();
        const bool nearOuterEdge = det.localPosition.x <= b.getX() + rootMarginX
                                || det.localPosition.x >= b.getRight() - rootMarginX
                                || det.localPosition.y <= b.getY() + rootMarginY
                                || det.localPosition.y >= b.getBottom() - rootMarginY;
        const bool inBottomSafeZone = det.localPosition.y >= b.getBottom() - 40;
        suggestDropToRoot_ = (hoverFolderDropTarget_ < 0) && (nearOuterEdge || inBottomSafeZone);

        repaint();
    }
}

void MainComponent::SideBar::RecordingListPanel::itemDragExit(const juce::DragAndDropTarget::SourceDetails&)
{
    hoverInsertFlatIndex_ = -1;
    hoverFolderDropTarget_ = -1;
    suggestDropToRoot_ = false;
    stopTimer();
    repaint();
}

void MainComponent::SideBar::RecordingListPanel::itemDropped(const juce::DragAndDropTarget::SourceDetails& det)
{
    hoverInsertFlatIndex_ = -1;
    dragRecordingIndex_ = -1;
    const bool dropToRootRequested = suggestDropToRoot_;
    suggestDropToRoot_ = false;
    hoverFolderDropTarget_ = -1;
    stopTimer();
    rebuildRows();

    const juce::String desc = det.description.toString();
    if (desc.startsWith("sigstudio-folder:"))
    {
        const int fromFolder = desc.fromFirstOccurrenceOf(":", false, false).trim().getIntValue();
        if (fromFolder < 0 || fromFolder >= (int) parent.sidebarFolderNames_.size())
            return;

        const juce::Point<int> local = det.localPosition;
        int targetFolder = -1;
        for (const auto& rw : rows_)
        {
            if (rw.kind == Row::FolderHeader && rw.folderId >= 0 && rw.bounds.contains(local))
            {
                targetFolder = rw.folderId;
                const int fromParent = fromFolder < (int) parent.sidebarFolderParent_.size()
                                           ? parent.sidebarFolderParent_[(size_t) fromFolder]
                                           : -1;
                const int targetParent = targetFolder < (int) parent.sidebarFolderParent_.size()
                                             ? parent.sidebarFolderParent_[(size_t) targetFolder]
                                             : -1;
                const bool sameParent = fromParent == targetParent;
                if (sameParent)
                {
                    const bool placeAfter = local.y > rw.bounds.getCentreY();
                    parent.reorderSidebarFolderSibling(fromFolder, targetFolder, placeAfter);
                }
                else
                {
                    parent.moveSidebarFolder(fromFolder, targetFolder);
                }
                break;
            }
        }
        if (targetFolder < 0 || dropToRootRequested)
            parent.moveSidebarFolder(fromFolder, -1);
        return;
    }

    if (desc.startsWith("sigstudio-rec:"))
    {
        const int fromIdx = desc.fromFirstOccurrenceOf(":", false, false).trim().getIntValue();
        if (fromIdx < 0 || fromIdx >= (int) parent.recordings.size())
            return;

        const juce::Point<int> local = det.localPosition;

        for (const auto& rw : rows_)
        {
            if (rw.kind == Row::FolderHeader && rw.folderId >= 0 && rw.bounds.contains(local))
            {
                parent.recordings[(size_t) fromIdx]->sidebarFolderIndex = rw.folderId;
                parent.refreshFilesSidebar();
                return;
            }
        }

        // Drop hors de tout dossier => fichier a la racine (hors dossier).
        bool overAnyFileRow = false;
        for (const auto& rw : rows_)
        {
            if (rw.kind == Row::FileEntry && rw.bounds.contains(local))
            {
                overAnyFileRow = true;
                break;
            }
        }
        if (!overAnyFileRow || dropToRootRequested)
        {
            parent.recordings[(size_t) fromIdx]->sidebarFolderIndex = -1;
            parent.refreshFilesSidebar();
            return;
        }

        auto order = buildFlatRecordingOrder();
        int insertFlat = flatInsertIndexFromY(local.y);
        int fromPos = -1;
        for (size_t i = 0; i < order.size(); ++i)
        {
            if (order[i] == fromIdx)
            {
                fromPos = (int) i;
                break;
            }
        }
        if (fromPos < 0)
            return;

        order.erase(order.begin() + fromPos);
        if (insertFlat > fromPos)
            --insertFlat;
        insertFlat = juce::jlimit(0, (int) order.size(), insertFlat);
        order.insert(order.begin() + insertFlat, fromIdx);
        parent.applyRecordingPermutation(order);
        return;
    }
}

void MainComponent::SideBar::RecordingListPanel::timerCallback()
{
    dragPulsePhase_ += 0.24f;
    if (dragPulsePhase_ > juce::MathConstants<float>::twoPi)
        dragPulsePhase_ -= juce::MathConstants<float>::twoPi;
    repaint();
}

//==============================================================================
MainComponent::EEGVisualizer::EEGVisualizer()
{
    scrollBar.setColour (juce::ScrollBar::backgroundColourId, juce::Colours::transparentBlack);
    scrollBar.setColour (juce::ScrollBar::thumbColourId, juce::Colours::white.withAlpha (0.15f));
    addAndMakeVisible (scrollBar);
    scrollBar.addListener (this);

    vScrollBar.setColour (juce::ScrollBar::backgroundColourId, juce::Colours::transparentBlack);
    vScrollBar.setColour (juce::ScrollBar::thumbColourId, juce::Colours::white.withAlpha (0.15f));
    addAndMakeVisible (vScrollBar);
    vScrollBar.addListener (this);

    clearData();
}

void MainComponent::EEGVisualizer::clearData()
{
    channels.clear();
    rawChannels.clear();
    markers.clear();
    totalDuration = 0.0;
    visibleStartTime = 0.0;
    vScrollOffset = 0;
    totalSamples = 0;
    scrollBar.setRangeLimits (0.0, 0.0);
    vScrollBar.setRangeLimits (0.0, 0.0);
    repaint();
}

void MainComponent::EEGVisualizer::loadFromRecording(const Recording& rec)
{
    clearData();
    rawChannels = rec.channels;
    channels = rec.channels; // Initial copy
    markers = rec.markers;
    totalDuration = rec.totalDuration;
    totalSamples = rec.totalSamples;
    sampleRate = rec.sampleRate;
    
    // Fermer l'éditeur si ouvert
    if (channelNameEditor != nullptr)
    {
        channelNameEditor.reset();
        editingChannelIndex = -1;
    }
    
    updateProcessing(rec.appliedTools);
    
    scrollBar.setRangeLimits(0.0, totalDuration);
    scrollBar.setCurrentRange(juce::Range<double>(0.0, juce::jmin(10.0, totalDuration)));
    
    int numGaps = groupingSize > 0 ? (int)(channels.size() - 1) / groupingSize : 0;
    vScrollBar.setRangeLimits(0.0, (double)channels.size() + (double)numGaps * 1.5);
    vScrollBar.setCurrentRange(juce::Range<double>(0.0, juce::jmin(vScrollBar.getRangeLimit().getEnd(), 8.0)));
    repaint();
}

void MainComponent::EEGVisualizer::updateChannelsOnly(const std::vector<Recording::Channel>& newChannels)
{
    if (newChannels.size() != channels.size()) return;
    for (size_t i = 0; i < channels.size(); ++i)
        channels[i].samples = newChannels[i].samples;
    repaint();
}

void MainComponent::EEGVisualizer::updateProcessing(const std::vector<Recording::ToolInstance>& /*tools*/)
{
    // Le traitement est maintenant géré en arrière-plan via runBackgroundProcessing dans MainComponent
}

void MainComponent::EEGVisualizer::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    auto vizArea = bounds.removeFromBottom(bounds.getHeight() - 0);
    vizArea.removeFromBottom(20); vizArea.removeFromRight(20);
    
    juce::ColourGradient gradient (juce::Colour (0xff1a1a1a), vizArea.getCentre(), juce::Colour (0xff0a0a0a), { 0.0f, 0.0f }, true);
    g.setGradientFill (gradient); g.fillRect (vizArea);
    
    // --- Grilles d'arrière-plan ---
    if (gridStyle > 0)
    {
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        auto r = vizArea.reduced(5);
        
        if (gridStyle == 1) { // Dotted
            for (float x = r.getX(); x < r.getRight(); x += 30)
                for (float y = r.getY(); y < r.getBottom(); y += 30)
                    g.fillEllipse (x-1, y-1, 2, 2);
        }
        else if (gridStyle == 2) { // Fine Mesh
            for (float x = r.getX(); x < r.getRight(); x += 20) g.drawVerticalLine ((int)x, r.getY(), r.getBottom());
            for (float y = r.getY(); y < r.getBottom(); y += 20) g.drawHorizontalLine ((int)y, r.getX(), r.getRight());
        }
        else if (gridStyle == 3) { // Technical
            g.setColour (juce::Colours::white.withAlpha (0.03f));
            for (float x = r.getX(); x < r.getRight(); x += 10) g.drawVerticalLine ((int)x, r.getY(), r.getBottom());
            g.setColour (juce::Colours::white.withAlpha (0.1f));
            for (float x = r.getX(); x < r.getRight(); x += 100) g.drawVerticalLine ((int)x, r.getY(), r.getBottom());
        }
        else if (gridStyle == 4) { // Blueprint
            g.setColour (juce::Colours::cyan.withAlpha (0.05f));
            for (float x = r.getX(); x < r.getRight(); x += 40) g.drawVerticalLine ((int)x, r.getY(), r.getBottom());
            for (float y = r.getY(); y < r.getBottom(); y += 40) g.drawHorizontalLine ((int)y, r.getX(), r.getRight());
        }
        else if (gridStyle == 5) { // Crosshairs
            for (float x = r.getX(); x < r.getRight(); x += 50)
                for (float y = r.getY(); y < r.getBottom(); y += 50) {
                    g.drawHorizontalLine ((int)y, x-3, x+3); g.drawVerticalLine ((int)x, y-3, y+3);
                }
        }
        else if (gridStyle == 6) { // Scanlines
            for (float y = r.getY(); y < r.getBottom(); y += 4) g.drawHorizontalLine ((int)y, r.getX(), r.getRight());
        }
        else if (gridStyle == 7) { // Isometric
            for (float i = -r.getHeight(); i < r.getWidth(); i += 40) {
                g.drawLine (r.getX() + i, r.getY(), r.getX() + i + r.getHeight(), r.getBottom(), 0.5f);
                g.drawLine (r.getX() + i + r.getHeight(), r.getY(), r.getX() + i, r.getBottom(), 0.5f);
            }
        }
        else if (gridStyle == 8) { // Vertical Strips
            for (float x = r.getX(); x < r.getRight(); x += 60) {
                g.setColour (juce::Colours::white.withAlpha (0.02f));
                g.fillRect (x, r.getY(), 30.0f, r.getHeight());
            }
        }
        else if (gridStyle == 9) { // Large Blocks
            for (float x = r.getX(); x < r.getRight(); x += 100)
                for (float y = r.getY(); y < r.getBottom(); y += 100)
                    g.drawRect (x, y, 100.0f, 100.0f, 0.2f);
        }
        else if (gridStyle == 10) { // Radar Circles (subtle)
            auto center = r.getCentre();
            for (float rad = 50; rad < 800; rad += 100)
                g.drawEllipse (center.x - rad, center.y - rad, rad*2, rad*2, 0.5f);
        }
    }
    
    juce::Image bg = juce::ImageCache::getFromMemory (BinaryData::back_png, BinaryData::back_pngSize);
    if (bg.isValid()) {
        float w = vizArea.getWidth() * 0.35f; float h = (float)bg.getHeight() * (w / (float)bg.getWidth());
        g.setOpacity (0.1f); g.drawImageWithin (bg, (int)((vizArea.getWidth()-w)/2.0f), (int)((vizArea.getHeight()-h)/2.0f), (int)w, (int)h, juce::RectanglePlacement::centred);
    }
    
    float inset = 60.0f; auto wall = vizArea.reduced (inset);
    g.setColour (juce::Colours::white.withAlpha (0.02f));
    g.drawLine (0, 0, wall.getX(), wall.getY(), 0.5f); g.drawLine (vizArea.getWidth(), 0, wall.getRight(), wall.getY(), 0.5f);
    g.drawLine (0, vizArea.getHeight(), wall.getX(), wall.getBottom(), 0.5f); g.drawLine (vizArea.getWidth(), vizArea.getHeight(), wall.getRight(), wall.getBottom(), 0.5f);
    g.drawRect (wall, 0.5f);
    
    if (channels.empty()) {
        g.setColour (juce::Colours::white.withAlpha (0.2f)); g.setFont (juce::FontOptions (16.0f));
        g.drawText ("LOAD DATA TO START VISUALIZATION", vizArea, juce::Justification::centred);
        return;
    }

    // --- Barre temporelle en haut ---
    auto timelineArea = vizArea.removeFromTop (25);
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillRect (timelineArea);
    g.setColour (juce::Colours::white.withAlpha (0.1f));
    g.drawHorizontalLine ((int)timelineArea.getBottom(), vizArea.getX(), vizArea.getRight());

    float signalStartX = vizArea.getX() + 70.0f;
    float pixelsPerSecond = timeScale;
    double endTime = visibleStartTime + (vizArea.getWidth() - 70.0f) / pixelsPerSecond;

    g.setFont (juce::FontOptions ("Consolas", 10.0f, juce::Font::plain));
    for (double t = std::floor(visibleStartTime); t <= endTime; t += 1.0) {
        if (t < 0) continue;
        float x = signalStartX + (float)(t - visibleStartTime) * pixelsPerSecond;
        if (x >= signalStartX && x <= vizArea.getRight()) {
            g.setColour (juce::Colours::white.withAlpha (0.3f));
            g.drawVerticalLine ((int)x, timelineArea.getY() + 15, timelineArea.getBottom());
            g.setColour (juce::Colours::white.withAlpha (0.5f));
            g.drawText (juce::String (t, 1) + "s", (int)x + 2, (int)timelineArea.getY() + 2, 40, 15, juce::Justification::topLeft);
        }
    }
    // --------------------------------

    float defaultChanHeight = 80.0f;
    float chanHeight = defaultChanHeight * verticalZoom;
    float gapHeight = chanHeight * 1.5f; // Espace très conséquent (150% d'un canal)
    int numVisibleChans = (int)(vizArea.getHeight() / chanHeight) + 1;
    int startIdx = (int)(visibleStartTime * sampleRate);
    int numSamplesToDraw = (int)(vizArea.getWidth() / (timeScale / (float)sampleRate));

    for (int i = vScrollOffset; i < (int)channels.size(); ++i) {
        float yOffset = (float)(i - vScrollOffset) * chanHeight;
        
        // Ajouter les espaces de groupement
        if (groupingSize > 0) {
            int numGapsBeforeVisible = vScrollOffset / groupingSize;
            int numGapsBeforeCurrent = i / groupingSize;
            yOffset += (float)(numGapsBeforeCurrent - numGapsBeforeVisible) * gapHeight;
        }

        juce::Rectangle<float> chanArea (vizArea.getX(), vizArea.getY() + yOffset, vizArea.getWidth(), chanHeight);
        if (chanArea.getY() >= vizArea.getBottom()) break;
        if (chanArea.getBottom() <= vizArea.getY()) continue;

        float centerY = chanArea.getCentreY();
        g.setColour (juce::Colours::white.withAlpha (0.03f)); g.drawHorizontalLine ((int)chanArea.getBottom(), vizArea.getX(), vizArea.getRight());
        
        // Zone du nom du canal
        auto nameArea = juce::Rectangle<int>(vizArea.getX() + 8, (int)chanArea.getY(), 60, (int)chanHeight);
        
        // Ne pas dessiner le nom si on est en train de l'éditer
        if (editingChannelIndex != i)
        {
        g.setColour (juce::Colours::white.withAlpha (0.5f)); g.setFont (juce::FontOptions ("Consolas", 11.0f, juce::Font::plain));
            g.drawText (channels[i].name, nameArea, juce::Justification::centredLeft);
        }
        
        // Calculate visible sample range
        int endIdx = juce::jmin(startIdx + (int)(vizArea.getWidth() / (timeScale / (float)sampleRate)), (int)channels[i].samples.size());
        int numVisibleSamples = endIdx - startIdx;

        if (numVisibleSamples <= 0) continue;

        // Adaptive Downsampling Strategy:
        // If there are more samples than pixels, draw min/max within each pixel range.
        // Otherwise, draw all samples.
        int numPixelsToDraw = (int)(vizArea.getWidth() - 70.0f); // Number of horizontal pixels available for signal
        float pixelsPerSample = timeScale / (float)sampleRate;

        juce::Path p;
        bool firstPoint = true;

        // Calculate mean for baseline correction.
        float sumVisibleSamples = 0.0f;
        if (numVisibleSamples > 0) {
            for (int idx = startIdx; idx < endIdx; ++idx)
            {
                sumVisibleSamples += channels[i].samples[idx];
            }
        }
        float meanVisibleSamples = (numVisibleSamples > 0) ? (sumVisibleSamples / (float)numVisibleSamples) : 0.0f;
        
        // Recalculate maxAbs for the visible range *after* baseline correction for dynamic gain.
        float maxAbsVisibleRangeCorrected = 0.00001f;
        if (numVisibleSamples > 0) {
            for (int idx = startIdx; idx < endIdx; ++idx)
            {
                maxAbsVisibleRangeCorrected = juce::jmax(maxAbsVisibleRangeCorrected, std::abs(channels[i].samples[idx] - meanVisibleSamples));
            }
        }

        // Dynamic gain adjustment: Target a certain display height for the peak-to-peak range
        // This is the desired visual height the signal should occupy at amplitudeMultiplier = 1.0
        float desiredVisualHeightAtDefaultZoom = chanHeight * 0.7f; // e.g., 70% of channel height
        float currentPeakToPeakRange = maxAbsVisibleRangeCorrected * 2.0f;

        // Ensure currentPeakToPeakRange is never zero to prevent division by zero and provide a base sensitivity
        if (currentPeakToPeakRange < 0.0001f) currentPeakToPeakRange = 0.0001f; 

        // Calculate a base gain based on the desired visual height at default zoom
        float baseGain = desiredVisualHeightAtDefaultZoom / currentPeakToPeakRange;

        // Apply the user's amplitude multiplier
        float finalGain = baseGain * amplitudeMultiplier;

        // Introduce a minimum visual height in pixels for signals to ensure they are always visible
        // even if the actual signal range is extremely small. This prevents "flat line" issues.
        float minPixelSignalHeight = 5.0f; // Minimum 5 pixels for the peak-to-peak to be rendered
        float minGainForVisibility = minPixelSignalHeight / currentPeakToPeakRange;
        
        // Ensure finalGain is at least this minimum to prevent flat lines
        finalGain = juce::jmax(finalGain, minGainForVisibility);

        // Clamp the final gain to prevent signals from excessively overlapping other channels.
        // This limit acts as a hard ceiling for visual clutter, but still allows user control up to this point.
        float maxAllowedOverallVisualHeight = chanHeight * 0.95f; // e.g., 95% of channel height
        float maxAllowedGainForOverlap = maxAllowedOverallVisualHeight / currentPeakToPeakRange;
        
        float gain = finalGain;

        if (pixelsPerSample < 1.0f) // If less than 1 pixel per sample, use min/max downsampling
        {
            // Iterate through each horizontal pixel
            for (int p_idx = 0; p_idx < numPixelsToDraw; ++p_idx)
            {
                int currentSampleStart = startIdx + (int)(p_idx / pixelsPerSample);
                int currentSampleEnd = startIdx + (int)(((p_idx + 1) / pixelsPerSample));
                currentSampleEnd = juce::jmin(currentSampleEnd, endIdx); // Clamp to end of visible samples

                if (currentSampleStart >= currentSampleEnd) continue; // Skip if no samples for this pixel

                float minVal = channels[i].samples[currentSampleStart];
                float maxVal = channels[i].samples[currentSampleStart];

                // Find min/max values within this pixel's sample range
                for (int s = currentSampleStart + 1; s < currentSampleEnd; ++s)
                {
                    minVal = juce::jmin(minVal, channels[i].samples[s]);
                    maxVal = juce::jmax(maxVal, channels[i].samples[s]);
                }

                // Apply baseline correction before applying gain
                minVal -= meanVisibleSamples;
                maxVal -= meanVisibleSamples;

                float x = vizArea.getX() + 70.0f + (float)p_idx; // X-coordinate for this pixel

                // Add min/max points for this pixel
                if (firstPoint)
                {
                    p.startNewSubPath(x, centerY - (minVal * gain));
                    p.lineTo(x, centerY - (maxVal * gain));
                    firstPoint = false;
                }
                else
                {
                    // Draw a vertical line from min to max within this pixel
                    p.lineTo(x, centerY - (minVal * gain));
                    p.lineTo(x, centerY - (maxVal * gain));
                }
            }
        }
        else // pixelsPerSample >= 1.0f, draw all individual samples
        {
            for (int s = 0; s < numVisibleSamples; ++s)
            {
                int idx = startIdx + s;
                // Apply baseline correction before applying gain
                float sampleValue = channels[i].samples[idx] - meanVisibleSamples;

                float x = vizArea.getX() + 70.0f + (float)s * pixelsPerSample;
                float y = centerY - (sampleValue * gain); // Use the overall gain and corrected sample value

                if (firstPoint) { p.startNewSubPath(x, y); firstPoint = false; }
                else p.lineTo(x, y);
            }
        }
        
        // Fonction "Light" : Augmente l'opacité et l'épaisseur si activé
        float alpha = useAntiAliasing ? 1.0f : 0.7f;
        float thickness = useAntiAliasing ? 1.5f : 0.8f;
        g.setColour (signalColour.withAlpha (alpha));
        g.strokePath (p, juce::PathStrokeType (thickness));
    }

    for (const auto& marker : markers) {
        if (marker.time >= visibleStartTime && marker.time <= visibleStartTime + (vizArea.getWidth() / timeScale)) {
            float x = vizArea.getX() + 70.0f + (float)(marker.time - visibleStartTime) * timeScale;
            g.setColour (juce::Colours::yellow.withAlpha (0.4f)); g.drawVerticalLine ((int)x, vizArea.getY(), vizArea.getBottom());
            g.setColour (juce::Colours::yellow.withAlpha (0.8f)); g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
            g.drawText (EventsImporter::sanitizeMarkerText (marker.text),
                        (int) x + 3,
                        vizArea.getY() + 5,
                        100,
                        15,
                        juce::Justification::topLeft);
        }
    }

    if (showStats && !channels.empty())
    {
        auto statsArea = vizArea.removeFromRight(200).removeFromTop(120).reduced(10);
        g.setColour(juce::Colours::black.withAlpha(0.6f));
        g.fillRoundedRectangle(statsArea, 6.0f);
        g.setColour(juce::Colours::white.withAlpha(0.1f));
        g.drawRoundedRectangle(statsArea, 6.0f, 1.0f);
        g.setColour(juce::Colours::white.withAlpha(0.8f));
        g.setFont(juce::FontOptions("Consolas", 12.0f, juce::Font::bold));
        float lineHeight = 18.0f; float curY = statsArea.getY() + 10;
        g.drawText("DATASET STATISTICS", statsArea.getX() + 10, curY, statsArea.getWidth() - 20, lineHeight, juce::Justification::centred);
        curY += lineHeight + 5; g.setFont(juce::FontOptions("Consolas", 11.0f, juce::Font::plain));
        g.drawText("Channels: " + juce::String(channels.size()), statsArea.getX() + 10, curY, statsArea.getWidth() - 20, lineHeight, juce::Justification::centredLeft);
        curY += lineHeight; g.drawText("Samples: " + juce::String(totalSamples), statsArea.getX() + 10, curY, statsArea.getWidth() - 20, lineHeight, juce::Justification::centredLeft);
        curY += lineHeight; g.drawText("Duration: " + juce::String(totalDuration, 1) + "s", statsArea.getX() + 10, curY, statsArea.getWidth() - 20, lineHeight, juce::Justification::centredLeft);
        curY += lineHeight; g.drawText("S. Rate: " + juce::String(sampleRate, 0) + "Hz", statsArea.getX() + 10, curY, statsArea.getWidth() - 20, lineHeight, juce::Justification::centredLeft);
    }
}

void MainComponent::EEGVisualizer::resized() { scrollBar.setBounds (getLocalBounds().removeFromBottom (20).reduced (20, 0)); vScrollBar.setBounds (getLocalBounds().removeFromRight (20)); }
void MainComponent::EEGVisualizer::scrollBarMoved (juce::ScrollBar* bar, double newStart) 
{ 
    if (bar == &scrollBar) visibleStartTime = newStart; 
    else if (bar == &vScrollBar) {
        // Ajuster vScrollOffset pour prendre en compte les espaces
        vScrollOffset = (int)newStart; 
    }
    repaint(); 
}
void MainComponent::EEGVisualizer::mouseEnter (const juce::MouseEvent&)
{
    if (auto* mc = findParentComponentOfClass<MainComponent>())
        mc->noteMainAreaContentFocused (this);
}

void MainComponent::EEGVisualizer::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& d) {
    if (auto* mc = findParentComponentOfClass<MainComponent>())
        mc->noteMainAreaContentFocused (this);
    if (e.mods.isCommandDown() || e.mods.isCtrlDown()) {
        timeScale = juce::jlimit(50.0f, 5000.0f, timeScale * (1.0f + d.deltaY * 0.1f));
        if (onParamUpdate) onParamUpdate("TIME ZOOM: " + juce::String((int)timeScale) + " PX/S");
    } else if (e.mods.isShiftDown()) {
        verticalZoom = juce::jlimit(0.5f, 5.0f, verticalZoom * (1.0f + d.deltaY * 0.1f));
        if (onParamUpdate) onParamUpdate("HEIGHT ZOOM: " + juce::String(verticalZoom, 2) + "X");
    } else if (e.mods.isAltDown()) {
        amplitudeMultiplier = juce::jlimit(0.1f, 20.0f, amplitudeMultiplier * (1.0f + d.deltaY * 0.1f));
        if (onParamUpdate) onParamUpdate("AMPLITUDE: " + juce::String(amplitudeMultiplier, 2) + "X");
    } else { if (std::abs(d.deltaX) > std::abs(d.deltaY)) scrollBar.setCurrentRangeStart(scrollBar.getCurrentRangeStart() - d.deltaX * 2.0); else vScrollBar.setCurrentRangeStart(vScrollBar.getCurrentRangeStart() - d.deltaY * 2.0); }
    repaint();
}

namespace {

[[nodiscard]] juce::File resolveLocalWebUiIndexFile()
{
    static constexpr const char* rel = "Assets/web/index.html";

    auto tryRelativeTo = [&] (const juce::File& base) -> juce::File
    {
        return base.getChildFile(rel);
    };

    juce::File dir = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
    for (int i = 0; i < 28; ++i)
    {
        const juce::File a = tryRelativeTo(dir);
        if (a.existsAsFile())
            return a;

        const juce::File resources = dir.getSiblingFile("Resources");
        const juce::File inResources = resources.getChildFile("web").getChildFile("index.html");
        if (inResources.existsAsFile())
            return inResources;

        const juce::File parent = dir.getParentDirectory();
        if (parent == dir)
            break;
        dir = parent;
    }

    const juce::File cwdTry = tryRelativeTo(juce::File::getCurrentWorkingDirectory());
    if (cwdTry.existsAsFile())
        return cwdTry;

    return {};
}

[[nodiscard]] juce::WebBrowserComponent::Options makeMainWebBrowserOptions()
{
    return juce::WebBrowserComponent::Options{}
        .withAppleWkWebViewOptions (
            juce::WebBrowserComponent::Options::AppleWkWebView{}.withAllowAccessToEnclosingDirectory (true))
        .withNativeIntegrationEnabled (true)
        .withEventListener (
            juce::Identifier ("knobValueChanged"),
            [] (const juce::var& payload)
            {
                float v = 0.f;
                bool ok = false;

                if (payload.isDouble() || payload.isInt() || payload.isBool())
                {
                    v = static_cast<float> (static_cast<double> (payload));
                    ok = true;
                }
                else if (const auto* obj = payload.getDynamicObject())
                {
                    if (obj->hasProperty ("value"))
                    {
                        const juce::var& p = obj->getProperty ("value");
                        if (p.isDouble() || p.isInt())
                        {
                            v = static_cast<float> (static_cast<double> (p));
                            ok = true;
                        }
                    }
                }

                if (ok)
                    DBG ("knobValueChanged: " << v);
            });
}

} // namespace

//==============================================================================
void MainComponent::setupWebComponent()
{
    addChildComponent(webComponent);

    const juce::File indexHtml = resolveLocalWebUiIndexFile();
    if (indexHtml.existsAsFile())
        webComponent.goToURL(juce::URL(indexHtml).toString(true));
}

//==============================================================================
MainComponent::MainComponent()
    : webComponent (makeMainWebBrowserOptions())
{
    // Initialize debug log file
    juce::File logFile = juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("signal_studio_debug.log");
    if (logFile.existsAsFile()) logFile.deleteFile(); // Clear previous log
    debugLogStream = std::make_unique<juce::FileOutputStream>(logFile);
    if (debugLogStream != nullptr && debugLogStream->openedOk())
    {
        DBG_TO_FILE("Application started. Log file created.");
    }
    else
    {
        // Fallback if log file cannot be opened
        juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon, "Debug Log Error", "Could not open debug log file.");
    }

    setLookAndFeel (&modernLookAndFeel);

    CardSettings::load();
    CardSettings::ensureUserCardsDirectory();
    LicenseValidator::reloadCache();
    CardRegistry::instance().reload();
    
    visualizer.onStatusUpdate = [this](const juce::String& msg) { updateStatus(msg); };
    visualizer.onParamUpdate = [this](const juce::String& msg) { updateStatus(msg); };
    
    tab2.visualizerPtr = &visualizer;

    inContentMenuBar.setModel (this);
    addAndMakeVisible (logoTitleBlock);
    addAndMakeVisible (inContentMenuBar);
    addAndMakeVisible (windowControlStrip);
    addAndMakeVisible (secondaryToolBar);

    addAndMakeVisible (sideBar);
    addAndMakeVisible (builderSideRail);
    builderSideRail.setVisible (false);
    addAndMakeVisible (builderSidePanel);
    builderSidePanel.setVisible (false);
    addAndMakeVisible (builderNodeInspector_);
    builderNodeInspector_.setVisible (false);
    addChildComponent (builderLibraryModal_);
    builderLibraryModal_.setVisible (false);
    builderLibraryModal_.onClosed = [this]
    {
        resized();
        layoutBuilderChromeZOrder();
    };
    builderLibraryModal_.onModelPlaced = [this] (const juce::String& modelId)
    {
        placeBuilderModelFromLibrary (modelId);
    };
    builderSideRail.onItemSelected = [this] (const juce::String& itemId)
    {
        if (itemId == "workflows" || itemId == "models" || itemId == "datasets")
        {
            BuilderLibraryModal::Mode mode = BuilderLibraryModal::Mode::workflows;
            if (itemId == "models")
                mode = BuilderLibraryModal::Mode::models;
            else if (itemId == "datasets")
                mode = BuilderLibraryModal::Mode::datasets;
            builderSidePanel.closePanel();
            if (builderLibraryModal_.isModalOpen() && builderLibraryModal_.getOpenMode() == mode)
                builderLibraryModal_.closeModal();
            else
                builderLibraryModal_.open (mode);
            resized();
            layoutBuilderChromeZOrder();
            return;
        }
        if (builderLibraryModal_.isModalOpen())
            builderLibraryModal_.closeModal();
        builderSidePanel.togglePanel (itemId);
        resized();
    };
    addChildComponent (builderRailTooltip_);
    builderRailTooltip_.setInterceptsMouseClicks (false, false);
    builderRailTooltip_.setVisible (false);
    sideLayoutConstraints.setMinimumWidth(0);
    sideLayoutConstraints.setMaximumWidth(600);
    
    addAndMakeVisible(resizableEdge);
    
    addAndMakeVisible (browserTabs);
    browserTabs.addTab ("HOME", &homeCanvas);
    browserTabs.addTab ("BUILDER", &builderCanvas);
    browserTabs.addTab ("RELATION", &relationCanvas);
    browserTabs.addTab ("VISUALIZER", &visualizer);
    browserTabs.addTab ("CODE", &tab2);
    browserTabs.onTabChanged = [this] (int /*newIndex*/)
    {
        const int n = browserTabs.getNumTabs();
        if (browserTabs.getLayoutMode() == MainComponent::BrowserStyleTabBar::LayoutMode::alone)
        {
            const int si = browserTabs.getSelectedIndex();
            if (si >= 0 && si < n)
            {
                noteMainAreaContentFocused (browserTabs.getTabContent (si));
                if (browserTabs.getTabContent (si) == &builderCanvas)
                    syncBuilderSecondaryToolToSelection (builderCanvas.getSelectedNodeId());
                else
                    scheduleDeferredBackgroundProcessing();
            }
        }
        auto showsRelation = [&] (int idx) -> bool
        {
            return idx >= 0 && idx < n && browserTabs.getTabContent (idx) == &relationCanvas;
        };
        bool needRelationTimer = false;
        const auto lay = browserTabs.getLayoutMode();
        if (lay == MainComponent::BrowserStyleTabBar::LayoutMode::alone)
            needRelationTimer = showsRelation (browserTabs.getSelectedIndex());
        else if (lay == MainComponent::BrowserStyleTabBar::LayoutMode::splitTwo)
            needRelationTimer = showsRelation (browserTabs.getSplitLeftTabIndex())
                             || showsRelation (browserTabs.getSplitRightTabIndex());
        else
            for (int q = 0; q < 4; ++q)
                if (showsRelation (browserTabs.getQuadPaneTabIndex (q)))
                {
                    needRelationTimer = true;
                    break;
                }
        if (needRelationTimer)
            relationCanvas.startUiTimer();
        updateBuilderChromeLayout();
        resized();
        secondaryToolBar.repaint();
    };

    addAndMakeVisible (statusBar);
    statusBar.setText ("Ready - Load dataset to begin", juce::dontSendNotification);
    statusBar.setColour (juce::Label::backgroundColourId, juce::Colours::black.withAlpha (0.3f));
    statusBar.setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.4f));
    statusBar.setFont (juce::FontOptions (13.0f));
    statusBar.setJustificationType (juce::Justification::centredLeft);
    
    addAndMakeVisible (antiAliasToggle);
    antiAliasToggle.setColour (juce::ToggleButton::textColourId, juce::Colours::white.withAlpha (0.5f));
    antiAliasToggle.onClick = [this] { visualizer.useAntiAliasing = antiAliasToggle.getToggleState(); visualizer.repaint(); };
    
    addAndMakeVisible (statsToggle);
    statsToggle.setColour (juce::ToggleButton::textColourId, juce::Colours::white.withAlpha (0.5f));
    statsToggle.onClick = [this] { visualizer.showStats = statsToggle.getToggleState(); visualizer.repaint(); };
    
    // Chargement par defaut: ~/Documents/edf.edf (si present).
    const juce::File defaultEdf = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                                      .getChildFile("edf.edf");
    if (defaultEdf.existsAsFile())
    {
        juce::MessageManager::callAsync([this, defaultEdf]()
        {
            importDataFile (defaultEdf);
        });
    }

    addAndMakeVisible (unloadButton);
    unloadButton.onClick = [this] { visualizer.clearData(); updateStatus("FILE UNLOADED"); resized(); };

    addAndMakeVisible (signalColorCombo);
    signalColorCombo.addItem ("Cyan (Default)", 1); signalColorCombo.addItem ("Electric Blue", 2);
    signalColorCombo.addItem ("Emerald Green", 3); signalColorCombo.addItem ("Neon Orange", 4);
    signalColorCombo.addItem ("Hot Pink", 5); signalColorCombo.addItem ("Bright Yellow", 6);
    signalColorCombo.addItem ("Pure White", 7); signalColorCombo.addItem ("Deep Red", 8);
    signalColorCombo.addItem ("Violet", 9); signalColorCombo.addItem ("Lime", 10);
    signalColorCombo.onChange = [this] {
        switch (signalColorCombo.getSelectedId()) {
            case 1: visualizer.signalColour = juce::Colour (0xff4da3ff); break;
            case 2: visualizer.signalColour = juce::Colours::dodgerblue; break;
            case 3: visualizer.signalColour = juce::Colour (0xff50c878); break;
            case 4: visualizer.signalColour = juce::Colours::orange; break;
            case 5: visualizer.signalColour = juce::Colours::deeppink; break;
            case 6: visualizer.signalColour = juce::Colours::yellow; break;
            case 7: visualizer.signalColour = juce::Colours::white; break;
            case 8: visualizer.signalColour = juce::Colours::red; break;
            case 9: visualizer.signalColour = juce::Colours::violet; break;
            case 10: visualizer.signalColour = juce::Colour (0xff32cd32); break;
        }
        visualizer.repaint();
    };
    signalColorCombo.setSelectedId (1);

    addAndMakeVisible(sideBarToggleButton);
    sideBarToggleButton.setButtonText(sideBarOpen ? "<" : ">");
    sideBarToggleButton.onClick = [this] {
        sideBarOpen = !sideBarOpen;
        sideBarToggleButton.setButtonText(sideBarOpen ? "<" : ">");
        if (sideBarOpen) sideBarWidth = lastSideBarWidth > 0 ? lastSideBarWidth : 200;
        else {
            lastSideBarWidth = sideBarWidth;
            sideBarWidth = 0;
        }
        resized();
    };
    sideBarToggleButton.setAlpha(0.7f);
    sideBarToggleButton.setColour(juce::TextButton::buttonColourId, juce::Colours::black.withAlpha(0.2f));
    sideBarToggleButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    
    addAndMakeVisible(processingStrip);

    setupWebComponent();

    setSize (1400, 900);
}

//==============================================================================
struct MainComponent::BrainVisionCompanionWindow : public juce::DocumentWindow
{
    MainComponent& owner;
    int folderId = -1;

    struct DropPanel : public juce::Component, public juce::FileDragAndDropTarget
    {
        BrainVisionCompanionWindow& host;
        bool dragOver = false;

        DropPanel(BrainVisionCompanionWindow& h) : host(h) {}

        void paint(juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat().reduced(4.0f);
            g.setColour(dragOver ? juce::Colours::cyan.withAlpha(0.18f) : juce::Colours::white.withAlpha(0.05f));
            g.fillRoundedRectangle(r, 8.0f);
            g.setColour(dragOver ? juce::Colours::cyan.withAlpha(0.55f) : juce::Colours::white.withAlpha(0.2f));
            g.drawRoundedRectangle(r, 8.0f, 1.2f);
            g.setColour(juce::Colours::white.withAlpha(0.88f));
            g.setFont(juce::FontOptions(13.0f, juce::Font::plain));
            g.drawFittedText(SignalStudioUtf8::str(
                                 u8"D\u00e9posez ici d'autres jeux de donn\u00e9es (m\u00eame session BrainVision)\n"
                                 u8"ou des fichiers adjacents : CSV, EDF, XDF, SET, HDF5\u2026\n"
                                 u8"Ils seront ajout\u00e9s dans le m\u00eame dossier de la barre de gauche."),
                             getLocalBounds().reduced(16, 20),
                             juce::Justification::centred,
                             5);
        }

        bool isInterestedInFileDrag(const juce::StringArray& files) override
        {
            DBG_TO_FILE ("[FileDrop] BrainVisionCompanion DropPanel::isInterestedInFileDrag nb=" << files.size() << summarizeFileDropPaths (files));
            for (int i = 0; i < files.size(); ++i)
            {
                juce::File f(files[i]);
                if (f.isDirectory() || isSupportedSignalDataExtension(f.getFileExtension().toLowerCase()))
                {
                    DBG_TO_FILE ("[FileDrop] BrainVisionCompanion DropPanel -> oui");
                    return true;
                }
            }
            DBG_TO_FILE ("[FileDrop] BrainVisionCompanion DropPanel -> non");
            return false;
        }

        void fileDragEnter(const juce::StringArray& files, int x, int y) override
        {
            DBG_TO_FILE ("[FileDrop] BrainVisionCompanion DropPanel::fileDragEnter (" << x << "," << y << ")" << summarizeFileDropPaths (files));
            dragOver = true;
            repaint();
        }

        void fileDragExit(const juce::StringArray& files) override
        {
            DBG_TO_FILE ("[FileDrop] BrainVisionCompanion DropPanel::fileDragExit" << summarizeFileDropPaths (files));
            dragOver = false;
            repaint();
        }

        void filesDropped(const juce::StringArray& filePaths, int, int) override
        {
            DBG_TO_FILE ("[FileDrop] BrainVisionCompanion DropPanel::filesDropped folderId=" << host.folderId << summarizeFileDropPaths (filePaths));
            dragOver = false;
            repaint();
            for (int i = 0; i < filePaths.size(); ++i)
                host.owner.importPathIntoSidebarFolder(juce::File(filePaths[i]), host.folderId);
        }
    };

    BrainVisionCompanionWindow(MainComponent& m, int fid, const juce::String& title)
        : juce::DocumentWindow(title, juce::Colour(0xff202028), juce::DocumentWindow::closeButton, true)
        , owner(m)
        , folderId(fid)
    {
        setUsingNativeTitleBar(true);
        setResizable(false, false);
        setContentOwned(new DropPanel(*this), true);
        setSize(480, 220);
    }

    void closeButtonPressed() override { owner.closeBrainVisionCompanionWindow(); }
};

void MainComponent::openBrainVisionCompanionImportWindow(int folderId, juce::File /*hintDirectory*/, const juce::String& sessionLabel)
{
    closeBrainVisionCompanionWindow();
    juce::String title = "Fichiers adjacents — " + (sessionLabel.isNotEmpty() ? sessionLabel : juce::String("session"));
    brainVisionCompanionWindow_ = std::make_unique<BrainVisionCompanionWindow>(*this, folderId, title);
    brainVisionCompanionWindow_->addToDesktop();
    juce::Rectangle<int> scr = getScreenBounds();
    auto* w = brainVisionCompanionWindow_.get();
    w->setTopLeftPosition(scr.getCentreX() - w->getWidth() / 2, scr.getCentreY() - w->getHeight() / 2);
    w->setVisible(true);
}

MainComponent::~MainComponent()
{
    closeBrainVisionCompanionWindow();
    setLookAndFeel (nullptr);
    threadPool.removeAllJobs(true, 2000);

    if (debugLogStream != nullptr)
    {
        DBG_TO_FILE("Application shutting down. Closing log file.");
        debugLogStream.reset();
    }
}

bool MainComponent::isInterestedInFileDrag (const juce::StringArray& files)
{
    DBG_TO_FILE ("[FileDrop] MainComponent::isInterestedInFileDrag nb=" << files.size() << summarizeFileDropPaths (files));
    return isInterestedInEegFileDrag (files);
}

void MainComponent::fileDragEnter (const juce::StringArray& files, int x, int y)
{
    DBG_TO_FILE ("[FileDrop] MainComponent::fileDragEnter local=(" << x << "," << y << ")" << summarizeFileDropPaths (files));
}

void MainComponent::fileDragExit (const juce::StringArray& files)
{
    DBG_TO_FILE ("[FileDrop] MainComponent::fileDragExit" << summarizeFileDropPaths (files));
}

void MainComponent::filesDropped (const juce::StringArray& files, int x, int y)
{
    DBG_TO_FILE ("[FileDrop] MainComponent::filesDropped local=(" << x << "," << y << ")" << summarizeFileDropPaths (files));

    if (isBuilderTabActive() && builderCanvas.isShowing())
    {
        const juce::Point<int> local = builderCanvas.getLocalPoint (this, juce::Point<int> (x, y));
        if (builderCanvas.getLocalBounds().contains (local))
        {
            builderCanvas.filesDropped (files, local.x, local.y);
            return;
        }
    }

    importDroppedPaths (files);
}

void MainComponent::paint (juce::Graphics& g) 
{ 
    juce::ColourGradient grad(juce::Colour(0xff0a0a0f), 0, 0,
                              juce::Colour(0xff12121a), 0, (float)getHeight(), false);
    g.setGradientFill(grad);
    g.fillAll(); 
}
void MainComponent::TabContent::ensureCodeToolbarWidgets()
{
    if (codeToolbarInitialized_)
        return;
    codeToolbarInitialized_ = true;

    codeLanguageLabel_.setText("Langage", juce::dontSendNotification);
    codeLanguageLabel_.setJustificationType(juce::Justification::centredLeft);
    codeLanguageLabel_.setColour(juce::Label::textColourId, juce::Colours::white.withAlpha(0.78f));
    codeLanguageLabel_.setFont(juce::Font(juce::FontOptions(12.5f)));
    addAndMakeVisible(codeLanguageLabel_);

    codeLanguageCombo_.addItem("Python", 1);
    codeLanguageCombo_.addItem("JSON", 2);
    codeLanguageCombo_.setSelectedId(codeLanguage_ == CodeLanguage::json ? 2 : 1, juce::dontSendNotification);
    codeLanguageCombo_.setColour(juce::ComboBox::textColourId, juce::Colours::white.withAlpha(0.9f));
    codeLanguageCombo_.setColour(juce::ComboBox::outlineColourId, juce::Colours::white.withAlpha(0.22f));
    codeLanguageCombo_.setColour(juce::ComboBox::arrowColourId, juce::Colours::white.withAlpha(0.55f));
    codeLanguageCombo_.setColour(juce::ComboBox::backgroundColourId, juce::Colours::black.withAlpha(0.38f));
    codeLanguageCombo_.onChange = [this] { onCodeLanguageChanged(); };
    addAndMakeVisible(codeLanguageCombo_);
}

void MainComponent::TabContent::onCodeLanguageChanged()
{
    const int id = codeLanguageCombo_.getSelectedId();
    const CodeLanguage next = (id == 2) ? CodeLanguage::json : CodeLanguage::python;
    if (next == codeLanguage_)
        return;
    codeLanguage_ = next;
    rebuildCodeEditorForLanguage();
}

void MainComponent::TabContent::rebuildCodeEditorForLanguage()
{
    std::optional<juce::CodeEditorComponent::State> saved;
    if (analysisCodeEditor_ != nullptr)
        saved.emplace(*analysisCodeEditor_);
    analysisCodeEditor_.reset();
    ensureAnalysisEditorCreated();
    // Depuis onChange du ComboBox, resized() du parent n’est pas forcément rappelé : sans setBounds l’éditeur
    // reste 0×0 → aucun hit-test, pas de focus, curseur invisible.
    if (analysisCodeEditor_ != nullptr)
    {
        analysisCodeEditor_->setBounds (getLocalBounds().reduced (60));
        if (saved.has_value())
            saved->restoreState (*analysisCodeEditor_);
        analysisCodeEditor_->grabKeyboardFocus();
        analysisCodeEditor_->repaint();
        codeLanguageLabel_.toFront (false);
        codeLanguageCombo_.toFront (false);
    }
}

void MainComponent::TabContent::ensureAnalysisEditorCreated()
{
    if (analysisCodeEditor_ != nullptr)
        return;

    juce::CodeTokeniser* tok = (codeLanguage_ == CodeLanguage::json)
                                   ? static_cast<juce::CodeTokeniser*>(&jsonCodeTokeniser_)
                                   : static_cast<juce::CodeTokeniser*>(&pythonCodeTokeniser_);

    analysisCodeEditor_ = std::make_unique<juce::CodeEditorComponent>(analysisCodeDocument_, tok);
    analysisCodeEditor_->setLineNumbersShown(true);
    analysisCodeEditor_->setWantsKeyboardFocus(true);
    analysisCodeEditor_->setColourScheme(makeVsCodeDarkPlusColourScheme());
    if (codeLanguage_ == CodeLanguage::json)
        analysisCodeEditor_->setTabSize(2, true);
    else
        analysisCodeEditor_->setTabSize(4, true);

    analysisCodeEditor_->setOpaque(false);
    analysisCodeEditor_->setColour(juce::CodeEditorComponent::backgroundColourId, juce::Colours::transparentBlack);
    analysisCodeEditor_->setColour(juce::CodeEditorComponent::lineNumberBackgroundId, juce::Colours::transparentBlack);
    analysisCodeEditor_->setColour(juce::CodeEditorComponent::lineNumberTextId, juce::Colours::white.withAlpha(0.48f));
    analysisCodeEditor_->setColour(juce::CodeEditorComponent::defaultTextColourId, juce::Colour(0xffD4D4D4));
    analysisCodeEditor_->setColour(juce::CodeEditorComponent::highlightColourId, juce::Colours::white.withAlpha(0.20f));
    analysisCodeEditor_->setFont(juce::Font(juce::FontOptions{ 13.5f }.withName(juce::Font::getDefaultMonospacedFontName())));
    addAndMakeVisible(*analysisCodeEditor_);
}

void MainComponent::TabContent::resized()
{
    ensureCodeToolbarWidgets();
    codeLanguageLabel_.setBounds(14, 5, 76, kCodeToolbarHeight - 10);
    codeLanguageCombo_.setBounds(92, 4, 160, kCodeToolbarHeight - 8);

    ensureAnalysisEditorCreated();
    if (analysisCodeEditor_ != nullptr)
        analysisCodeEditor_->setBounds(getLocalBounds().reduced(60));

    codeLanguageLabel_.toFront(false);
    codeLanguageCombo_.toFront(false);
}

void MainComponent::TabContent::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    juce::ColourGradient gradient (juce::Colour (0xff1a1a1a), bounds.getCentre(), juce::Colour (0xff0a0a0a), { 0.0f, 0.0f }, true);
    g.setGradientFill (gradient); g.fillAll();
    juce::Image bg = juce::ImageCache::getFromMemory (BinaryData::back_png, BinaryData::back_pngSize);
    if (bg.isValid()) {
        float w = bounds.getWidth() * 0.35f; float h = (float)bg.getHeight() * (w / (float)bg.getWidth());
        g.setOpacity (0.1f); g.drawImageWithin (bg, (int)((bounds.getWidth()-w)/2.0f), (int)((bounds.getHeight()-h)/2.0f), (int)w, (int)h, juce::RectanglePlacement::centred);
    }
    float inset = 60.0f; auto wall = bounds.reduced (inset);
    g.setColour (juce::Colours::white.withAlpha (0.02f));
    g.drawLine (0, 0, wall.getX(), wall.getY(), 0.5f); g.drawLine (bounds.getWidth(), 0, wall.getRight(), wall.getY(), 0.5f);
    g.drawLine (0, bounds.getHeight(), wall.getX(), wall.getBottom(), 0.5f); g.drawLine (bounds.getWidth(), bounds.getHeight(), wall.getRight(), wall.getBottom(), 0.5f);
    g.drawRect (wall, 0.5f);

    // Dessin des signaux en arrière-plan (décoration)
    if (visualizerPtr != nullptr && !visualizerPtr->channels.empty())
    {
        g.setColour (juce::Colours::white.withAlpha (0.04f));
        int numChans = juce::jmin (4, (int)visualizerPtr->channels.size());
        float sectionH = bounds.getHeight() / (float)numChans;

        for (int i = 0; i < numChans; ++i)
        {
            auto& chan = visualizerPtr->channels[i];
            if (chan.samples.empty()) continue;

            juce::Path p;
            float centerY = sectionH * (i + 0.5f);
            int numSamples = juce::jmin (1200, (int)chan.samples.size());
            float xStep = bounds.getWidth() / (float)numSamples;

            float maxAbs = 0.0001f;
            for (int s = 0; s < numSamples; ++s) maxAbs = juce::jmax(maxAbs, std::abs(chan.samples[s]));
            float gain = (sectionH * 0.35f) / maxAbs;

            for (int s = 0; s < numSamples; ++s)
            {
                float x = s * xStep;
                float y = centerY - (chan.samples[s] * gain);
                if (s == 0) p.startNewSubPath (x, y);
                else p.lineTo (x, y);
            }
            g.strokePath (p, juce::PathStrokeType (1.2f));
        }
    }

    const float th = (float) kCodeToolbarHeight;
    g.setColour(juce::Colours::black.withAlpha(0.45f));
    g.fillRect(0.0f, 0.0f, bounds.getWidth(), th);
    g.setColour(juce::Colours::white.withAlpha(0.16f));
    g.drawHorizontalLine((int) th - 1, 0.0f, bounds.getWidth());
}

void MainComponent::TabContent::mouseDown(const juce::MouseEvent& e)
{
    if (auto* mc = findParentComponentOfClass<MainComponent>())
        mc->noteMainAreaContentFocused (this);
    if (visualizerPtr) visualizerPtr->mouseDown(e);
}

void MainComponent::TabContent::mouseDoubleClick(const juce::MouseEvent& e)
{
    if (visualizerPtr) visualizerPtr->mouseDoubleClick(e);
}

bool MainComponent::TabContent::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (int i = 0; i < files.size(); ++i)
    {
        const juce::File f (files[i]);
        if (f.isDirectory())
            return true;
        if (isSupportedSignalDataExtension (f.getFileExtension().toLowerCase()))
            return true;
    }
    return false;
}

void MainComponent::TabContent::filesDropped (const juce::StringArray& files, int, int)
{
    if (auto* mc = findParentComponentOfClass<MainComponent>())
    {
        DBG_TO_FILE ("[FileDrop] TabContent::filesDropped (onglet CODE) nb=" << files.size());
        mc->importDroppedPaths (files);
    }
}

int MainComponent::EEGVisualizer::getChannelIndexAtPosition(int x, int y)
{
    if (channels.empty()) 
    {
        DBG_TO_FILE("getChannelIndexAtPosition: channels empty");
        return -1;
    }
    
    // Calculer vizArea exactement comme dans paint()
    auto bounds = getLocalBounds().toFloat();
    auto vizArea = bounds;
    vizArea.removeFromBottom(20); 
    vizArea.removeFromRight(20);
    
    // Retirer la timeline (25 pixels en haut)
    auto timelineArea = vizArea.removeFromTop(25);
    
    DBG_TO_FILE("getChannelIndexAtPosition: x=" << x << ", y=" << y);
    DBG_TO_FILE("getChannelIndexAtPosition: vizArea=" << vizArea.toString());
    DBG_TO_FILE("getChannelIndexAtPosition: timelineArea=" << timelineArea.toString());
    
    // Vérifier que le clic est dans la zone de visualisation (pas dans la timeline)
    if (y < static_cast<int>(vizArea.getY()) || y >= static_cast<int>(vizArea.getBottom()))
    {
        DBG_TO_FILE("getChannelIndexAtPosition: y not in vizArea (y=" << y << ", vizArea.y=" << vizArea.getY() << ", bottom=" << vizArea.getBottom() << ")");
        return -1;
    }
    
    // Calculer l'index du canal en tenant compte du scroll vertical
    float defaultChanHeight = 80.0f;
    float chanHeight = defaultChanHeight * verticalZoom;
    float gapHeight = chanHeight * 1.5f;
    
    // Ajuster y par rapport à vizArea (après avoir retiré la timeline)
    float relativeY = static_cast<float>(y - vizArea.getY());
    DBG_TO_FILE("getChannelIndexAtPosition: relativeY=" << relativeY << ", vScrollOffset=" << vScrollOffset);
    
    // Trouver quel canal est à cette position Y
    for (int i = vScrollOffset; i < static_cast<int>(channels.size()); ++i)
    {
        float yOffset = (float)(i - vScrollOffset) * chanHeight;
        
        // Ajouter les espaces de groupement
        if (groupingSize > 0)
        {
            int numGapsBeforeVisible = vScrollOffset / groupingSize;
            int numGapsBeforeCurrent = i / groupingSize;
            yOffset += (float)(numGapsBeforeCurrent - numGapsBeforeVisible) * gapHeight;
        }
        
        float chanTop = yOffset;
        float chanBottom = chanTop + chanHeight;
        
        DBG_TO_FILE("Channel " << i << ": top=" << chanTop << ", bottom=" << chanBottom << ", name=" << channels[i].name);
        
        // Vérifier que le clic est dans la zone du nom (entre vizArea.getX() et vizArea.getX() + 70)
        if (relativeY >= chanTop && relativeY < chanBottom && x >= static_cast<int>(vizArea.getX()) && x < static_cast<int>(vizArea.getX()) + 70)
        {
            DBG_TO_FILE("Found channel " << i << " at position");
            return i;
        }
    }
    
    DBG_TO_FILE("getChannelIndexAtPosition: no channel found");
    return -1;
}

juce::Rectangle<int> MainComponent::EEGVisualizer::getChannelNameBounds(int channelIndex)
{
    if (channelIndex < 0 || channelIndex >= static_cast<int>(channels.size()))
        return juce::Rectangle<int>();
    
    auto vizArea = getLocalBounds().reduced(60, 25);
    float defaultChanHeight = 80.0f;
    float chanHeight = defaultChanHeight * verticalZoom;
    float gapHeight = chanHeight * 1.5f;
    
    float yOffset = (float)(channelIndex - vScrollOffset) * chanHeight;
    
    // Ajouter les espaces de groupement
    if (groupingSize > 0)
    {
        int numGapsBeforeVisible = vScrollOffset / groupingSize;
        int numGapsBeforeCurrent = channelIndex / groupingSize;
        yOffset += (float)(numGapsBeforeCurrent - numGapsBeforeVisible) * gapHeight;
    }
    
    return juce::Rectangle<int>(vizArea.getX() + 8, vizArea.getY() + static_cast<int>(yOffset), 60, static_cast<int>(chanHeight));
}

void MainComponent::EEGVisualizer::startRenamingChannel(int channelIndex)
{
    if (channelIndex < 0 || channelIndex >= static_cast<int>(channels.size()) || !currentRecording)
        return;
    
    // Fermer l'éditeur précédent s'il existe
    if (channelNameEditor != nullptr)
    {
        channelNameEditor.reset();
    }
    
    editingChannelIndex = channelIndex;
    
    // Créer l'éditeur de texte
    channelNameEditor = std::make_unique<juce::TextEditor>();
    channelNameEditor->setText(channels[channelIndex].name);
    channelNameEditor->setMultiLine(false);
    channelNameEditor->setReturnKeyStartsNewLine(false);
    channelNameEditor->setSelectAllWhenFocused(true);
    channelNameEditor->setFont(juce::Font(juce::FontOptions("Consolas", 11.0f, juce::Font::plain)));
    channelNameEditor->setColour(juce::TextEditor::textColourId, juce::Colours::white);
    channelNameEditor->setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff2a2a2e));
    channelNameEditor->setColour(juce::TextEditor::outlineColourId, juce::Colours::cyan);
    channelNameEditor->setColour(juce::TextEditor::focusedOutlineColourId, juce::Colours::cyan.brighter());
    
    auto bounds = getChannelNameBounds(channelIndex);
    channelNameEditor->setBounds(bounds);
    addAndMakeVisible(channelNameEditor.get());
    channelNameEditor->grabKeyboardFocus();
    
    // Callback pour valider le nouveau nom
    channelNameEditor->onReturnKey = [this]() {
        if (editingChannelIndex >= 0 && editingChannelIndex < static_cast<int>(channels.size()) && currentRecording)
        {
            juce::String newName = channelNameEditor->getText().trim();
            if (newName.isNotEmpty())
            {
                // Mettre à jour le nom dans la copie locale
                channels[editingChannelIndex].name = newName;
                
                // Mettre à jour le nom dans le Recording original
                if (editingChannelIndex < static_cast<int>(currentRecording->channels.size()))
                {
                    currentRecording->channels[editingChannelIndex].name = newName;
                }
            }
        }
        
        channelNameEditor.reset();
        editingChannelIndex = -1;
        repaint();
    };
    
    // Callback pour annuler (Escape)
    channelNameEditor->onEscapeKey = [this]() {
        channelNameEditor.reset();
        editingChannelIndex = -1;
        repaint();
    };
    
    // Callback pour perdre le focus
    channelNameEditor->onFocusLost = [this]() {
        if (editingChannelIndex >= 0 && editingChannelIndex < static_cast<int>(channels.size()) && currentRecording)
        {
            juce::String newName = channelNameEditor->getText().trim();
            if (newName.isNotEmpty())
            {
                channels[editingChannelIndex].name = newName;
                if (editingChannelIndex < static_cast<int>(currentRecording->channels.size()))
                {
                    currentRecording->channels[editingChannelIndex].name = newName;
                }
            }
        }
        
        channelNameEditor.reset();
        editingChannelIndex = -1;
        repaint();
    };
}

void MainComponent::EEGVisualizer::mouseDown(const juce::MouseEvent& e)
{
    if (auto* mc = findParentComponentOfClass<MainComponent>())
        mc->noteMainAreaContentFocused (this);
    // Si on clique ailleurs que sur l'éditeur, fermer l'édition en cours
    if (editingChannelIndex >= 0 && channelNameEditor != nullptr)
    {
        if (!channelNameEditor->getBounds().contains(e.getPosition()))
        {
            // Valider le nom
            if (editingChannelIndex >= 0 && editingChannelIndex < static_cast<int>(channels.size()) && currentRecording)
            {
                juce::String newName = channelNameEditor->getText().trim();
                if (newName.isNotEmpty())
                {
                    channels[editingChannelIndex].name = newName;
                    if (editingChannelIndex < static_cast<int>(currentRecording->channels.size()))
                    {
                        currentRecording->channels[editingChannelIndex].name = newName;
                    }
                }
            }
            
            channelNameEditor.reset();
            editingChannelIndex = -1;
            repaint();
        }
    }
}

void MainComponent::EEGVisualizer::mouseDoubleClick(const juce::MouseEvent& e)
{
    // Debug: afficher la position du clic
    DBG_TO_FILE("Double-click at: " << e.x << ", " << e.y);
    
    int channelIndex = getChannelIndexAtPosition(e.x, e.y);
    DBG_TO_FILE("Channel index found: " << channelIndex);
    
    if (channelIndex >= 0)
    {
        DBG_TO_FILE("Starting rename for channel: " << channelIndex << " (" << channels[channelIndex].name << ")");
        startRenamingChannel(channelIndex);
    }
    else
    {
        DBG_TO_FILE("No channel found at position");
    }
}

bool MainComponent::EEGVisualizer::isInterestedInFileDrag (const juce::StringArray& files)
{
    DBG_TO_FILE ("[FileDrop] EEGVisualizer::isInterestedInFileDrag nb=" << files.size() << summarizeFileDropPaths (files));
    for (int i = 0; i < files.size(); ++i)
    {
        juce::File f (files[i]);
        if (f.isDirectory())
        {
            DBG_TO_FILE ("[FileDrop] EEGVisualizer -> oui (dossier)");
            return true;
        }
        const juce::String ext = f.getFileExtension().toLowerCase();
        if (isSupportedSignalDataExtension (ext))
        {
            DBG_TO_FILE ("[FileDrop] EEGVisualizer -> oui (extension « " << ext << " »)");
            return true;
        }
        DBG_TO_FILE ("[FileDrop] EEGVisualizer — « " << f.getFileName() << " » ext « " << ext << " » refusé ici (remontée possible vers MainComponent)");
    }
    DBG_TO_FILE ("[FileDrop] EEGVisualizer -> non (types non reconnus sous le curseur)");
    return false;
}

void MainComponent::EEGVisualizer::fileDragEnter (const juce::StringArray& files, int x, int y)
{
    DBG_TO_FILE ("[FileDrop] EEGVisualizer::fileDragEnter local=(" << x << "," << y << ")" << summarizeFileDropPaths (files));
}

void MainComponent::EEGVisualizer::fileDragExit (const juce::StringArray& files)
{
    DBG_TO_FILE ("[FileDrop] EEGVisualizer::fileDragExit" << summarizeFileDropPaths (files));
}

void MainComponent::EEGVisualizer::filesDropped (const juce::StringArray& files, int, int)
{
    auto* mc = findParentComponentOfClass<MainComponent>();
    if (mc == nullptr)
    {
        DBG_TO_FILE ("[FileDrop] EEGVisualizer::filesDropped ERREUR : MainComponent introuvable");
        return;
    }

    DBG_TO_FILE ("[FileDrop] EEGVisualizer::filesDropped nb=" << files.size() << summarizeFileDropPaths (files));
    mc->importDroppedPaths (files);
}

//==============================================================================
int MainComponent::DraggableMenuBar::getItemIndexAt (int x, int y)
{
    juce::MenuBarModel* model = getModel();
    if (model == nullptr) return -1;
    if (y < 0 || y >= getHeight()) return -1;

    juce::StringArray names = model->getMenuBarNames();
    int xPos = 0;
    for (int i = 0; i < names.size(); ++i)
    {
        const int w = getLookAndFeel().getMenuBarItemWidth (*this, i, names[i]);
        if (x >= xPos && x < xPos + w)
            return i;
        xPos += w;
    }
    return -1;
}

void MainComponent::DraggableMenuBar::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.getEventRelativeTo (this).getPosition();
    int idx = getItemIndexAt (p.x, p.y);
    if (idx >= 0)
    {
        dragWindowMode = false;
        showMenu (idx);
        return;
    }
    dragWindowMode = true;
    dragStarted = false;
}

void MainComponent::DraggableMenuBar::mouseDrag (const juce::MouseEvent& e)
{
    if (dragWindowMode)
    {
        auto* rw = findParentComponentOfClass<juce::ResizableWindow>();
        if (rw == nullptr || ! rw->isOnDesktop()) return;
        if (! dragStarted)
        {
            dragStarted = true;
            windowDragger.startDraggingComponent (rw, e);
        }
        windowDragger.dragComponent (rw, e, nullptr);
        return;
    }
    juce::MenuBarComponent::mouseDrag (e);
}

void MainComponent::DraggableMenuBar::mouseUp (const juce::MouseEvent& e)
{
    juce::MenuBarComponent::mouseUp (e);
    dragWindowMode = false;
    dragStarted = false;
}

//==============================================================================
void MainComponent::LogoTitleBlock::paint (juce::Graphics& g)
{
    juce::String title = "Signal Studio";
    if (auto* w = findParentComponentOfClass<juce::DocumentWindow>())
        title = w->getName();

    juce::Font font (juce::FontOptions(12.0f));
    if (auto* modern = dynamic_cast<ModernLookAndFeel*> (&getLookAndFeel()))
        font = modern->getMenuBarFont();

    g.setColour (findColour (juce::DocumentWindow::textColourId, true).withAlpha (0.95f));
    const int leftMargin = 10;
    int x = leftMargin;

    juce::Image logo = juce::ImageCache::getFromMemory (BinaryData::pet_png, BinaryData::pet_pngSize);
    if (logo.isValid() && getHeight() > 4)
    {
        int logoSize = juce::jmax (10, (int) ((getHeight() - 4) * 0.7f * 0.67f));
        int logoY = (getHeight() - logoSize) / 2;
        g.drawImageWithin (logo, x, logoY, logoSize, logoSize, juce::RectanglePlacement::centred);
        x += logoSize + 10;
    }

    const int titleWidth = preferredWidth - x - 8;
    g.setFont (font);
    g.drawText (title, x, 0, titleWidth, getHeight(), juce::Justification::centredLeft, true);
}

void MainComponent::LogoTitleBlock::mouseDown (const juce::MouseEvent& e)
{
    dragStarted = false;
}

void MainComponent::LogoTitleBlock::mouseDrag (const juce::MouseEvent& e)
{
    auto* rw = findParentComponentOfClass<juce::ResizableWindow>();
    if (rw == nullptr || ! rw->isOnDesktop()) return;
    if (! dragStarted)
    {
        dragStarted = true;
        windowDragger.startDraggingComponent (rw, e);
    }
    windowDragger.dragComponent (rw, e, nullptr);
}

void MainComponent::LogoTitleBlock::mouseUp (const juce::MouseEvent&)
{
    dragStarted = false;
}

//==============================================================================
int MainComponent::WindowControlStrip::getButtonIndexAt (int x, int y) const
{
    if (y < 0 || y >= getHeight()) return -1;
    int ix = 0;
    for (int i = 0; i < numButtons; ++i)
    {
        if (x >= ix && x < ix + buttonSize) return i;
        ix += buttonSize;
    }
    return -1;
}

void MainComponent::WindowControlStrip::paint (juce::Graphics& g)
{
    const juce::Colour bgBase (0xff0f0f11);
    const juce::Colour bgHover (0xff2a2a2e);
    const juce::Colour iconColour (juce::Colours::white.withAlpha (0.9f));
    const juce::Colour closeHover (juce::Colour (0xffdd5544));

    for (int i = 0; i < numButtons; ++i)
    {
        auto r = juce::Rectangle<int> (i * buttonSize, 0, buttonSize, getHeight()).reduced (1);
        bool isHover = (hoverButton == i);
        g.setColour (isHover ? (i == 2 ? closeHover : bgHover) : bgBase);
        g.fillRoundedRectangle (r.toFloat(), 4.0f);

        auto iconArea = r.reduced (12).toFloat();
        g.setColour (i == 2 && isHover ? juce::Colours::white : iconColour);

        if (i == 0) // Minimise : trait horizontal
        {
            float cy = iconArea.getCentreY();
            g.drawLine (iconArea.getX(), cy, iconArea.getRight(), cy, 1.5f);
        }
        else if (i == 1) // Plein écran : carré
        {
            auto sq = iconArea.reduced (2);
            g.drawRoundedRectangle (sq, 2.0f, 1.2f);
        }
        else if (i == 2) // Fermer : croix
        {
            float t = 2.0f;
            g.drawLine (iconArea.getX(), iconArea.getY(), iconArea.getRight(), iconArea.getBottom(), t);
            g.drawLine (iconArea.getRight(), iconArea.getY(), iconArea.getX(), iconArea.getBottom(), t);
        }
    }
}

void MainComponent::WindowControlStrip::mouseMove (const juce::MouseEvent& e)
{
    int idx = getButtonIndexAt (e.x, e.y);
    if (idx != hoverButton) { hoverButton = idx; repaint(); }
}

void MainComponent::WindowControlStrip::mouseExit (const juce::MouseEvent&)
{
    if (hoverButton != -1) { hoverButton = -1; repaint(); }
}

void MainComponent::WindowControlStrip::mouseDown (const juce::MouseEvent& e)
{
    int idx = getButtonIndexAt (e.x, e.y);
    auto* dw = findParentComponentOfClass<juce::DocumentWindow>();
    if (dw == nullptr || idx < 0) return;
    if (idx == 0) dw->minimiseButtonPressed();
    else if (idx == 1) dw->maximiseButtonPressed();
    else if (idx == 2) dw->closeButtonPressed();
}

//==============================================================================
//==============================================================================
MainComponent::SecondaryToolBar::SecondaryToolBar()
{
    setInterceptsMouseClicks (true, true);
    setMouseCursor (juce::MouseCursor::NormalCursor);
    redoButton.isRedo = true;
    undoButton.setInterceptsMouseClicks (true, true);
    redoButton.setInterceptsMouseClicks (true, true);
    addAndMakeVisible (undoButton);
    addAndMakeVisible (redoButton);
}

void MainComponent::SecondaryToolBar::UndoRedoButton::mouseDown (const juce::MouseEvent&)
{
    auto* main = dynamic_cast<MainComponent*>(getParentComponent() != nullptr ? getParentComponent()->getParentComponent() : nullptr);
    if (main == nullptr) return;
    const bool builderView = main->getActive2DViewport() == Active2DViewport::Builder;
    if (isRedo)
    {
        if (builderView)
        {
            if (main->canRedoBuilderCanvas())
                main->redoBuilderCanvas();
        }
        else if (main->canRedoCanvas())
            main->redoCanvas();
    }
    else
    {
        if (builderView)
        {
            if (main->canUndoBuilderCanvas())
                main->undoBuilderCanvas();
        }
        else if (main->canUndoCanvas())
            main->undoCanvas();
    }
}

void MainComponent::SecondaryToolBar::resized()
{
    const int left = toolButtonPadding;
    const int top = (getHeight() - toolButtonSize) / 2;
    const int zoomAreaLeft = left + numToolButtons * (toolButtonSize + toolButtonPadding) + separatorMargin + 1 + separatorMargin;
    const int zInX = zoomAreaLeft + zoomButtonWidth + zoomGap + zoomLabelWidth + zoomGap;
    const int fitLeft = zInX + zoomButtonWidth + zoomGap;
    const int sep2X = fitLeft + zoomButtonWidth + zoomGap + separatorMargin;
    const int undoLeft = sep2X + 1 + separatorMargin;
    const int redoLeft = undoLeft + zoomButtonWidth + zoomGap;
    undoButton.setBounds (undoLeft, top, zoomButtonWidth, toolButtonSize);
    redoButton.setBounds (redoLeft, top, zoomButtonWidth, toolButtonSize);
}

int MainComponent::SecondaryToolBar::getToolButtonIndexAt (int x, int y) const
{
    const int left = toolButtonPadding;
    for (int i = 0; i < numToolButtons; ++i)
    {
        int bx = left + i * (toolButtonSize + toolButtonPadding);
        if (x >= bx && x < bx + toolButtonSize && y >= (getHeight() - toolButtonSize) / 2 && y < (getHeight() + toolButtonSize) / 2)
            return i;
    }
    return -1;
}

int MainComponent::SecondaryToolBar::getZoomControlAt (int x, int y) const
{
    const int left = toolButtonPadding;
    const int top = (getHeight() - toolButtonSize) / 2;
    const int zoomAreaLeft = left + numToolButtons * (toolButtonSize + toolButtonPadding) + separatorMargin + 1 + separatorMargin;
    if (x < zoomAreaLeft || y < top || y >= top + toolButtonSize) return -1;
    if (x < zoomAreaLeft + zoomButtonWidth) return 0;
    if (x < zoomAreaLeft + zoomButtonWidth + zoomGap + zoomLabelWidth + zoomGap) return -1;
    if (x < zoomAreaLeft + zoomButtonWidth + zoomGap + zoomLabelWidth + zoomGap + zoomButtonWidth) return 1;
    return -1;
}

int MainComponent::SecondaryToolBar::getFitOrUndoRedoAt (int x, int y) const
{
    const int left = toolButtonPadding;
    const int top = (getHeight() - toolButtonSize) / 2;
    const int zoomAreaLeft = left + numToolButtons * (toolButtonSize + toolButtonPadding) + separatorMargin + 1 + separatorMargin;
    const int zInX = zoomAreaLeft + zoomButtonWidth + zoomGap + zoomLabelWidth + zoomGap;
    const int fitLeft = zInX + zoomButtonWidth + zoomGap;
    const int sep2X = fitLeft + zoomButtonWidth + zoomGap + separatorMargin;
    const int undoLeft = sep2X + 1 + separatorMargin;
    const int redoLeft = undoLeft + zoomButtonWidth + zoomGap;
    juce::Rectangle<int> fitRect (fitLeft, top, zoomButtonWidth, toolButtonSize);
    juce::Rectangle<int> undoRect (undoLeft, top, zoomButtonWidth, toolButtonSize);
    juce::Rectangle<int> redoRect (redoLeft, top, zoomButtonWidth, toolButtonSize);
    juce::Point<int> p (x, y);
    if (fitRect.contains (p)) return 0;
    if (undoRect.contains (p)) return 1;
    if (redoRect.contains (p)) return 2;
    return -1;
}

void MainComponent::SecondaryToolBar::drawToolIcon (juce::Graphics& g, int index, juce::Rectangle<float> area, bool selected) const
{
    const float stroke = 1.6f;
    const float pad = area.getWidth() * 0.22f;
    auto inner = area.reduced (pad);
    g.setColour (selected ? juce::Colours::white : juce::Colours::white.withAlpha (0.45f));

    if (index == 0) // Flèche diagonale vers haut-gauche (sélection / pointeur)
    {
        juce::Path p;
        p.addArrow (juce::Line<float> (inner.getRight(), inner.getBottom(), inner.getX(), inner.getY()), stroke, 5.0f, 5.0f);
        g.fillPath (p);
    }
    else if (index == 1) // Quatre flèches (pan / déplacer)
    {
        float cx = inner.getCentreX();
        float cy = inner.getCentreY();
        float len = inner.getWidth() * 0.32f;
        g.drawLine (cx, cy - len, cx, cy - 2.0f, stroke);
        g.drawLine (cx, cy + 2.0f, cx, cy + len, stroke);
        g.drawLine (cx - len, cy, cx - 2.0f, cy, stroke);
        g.drawLine (cx + 2.0f, cy, cx + len, cy, stroke);
        // Petites pointes
        g.drawLine (cx - 2, cy - len, cx, cy - len + 4, stroke);
        g.drawLine (cx + 2, cy - len, cx, cy - len + 4, stroke);
        g.drawLine (cx - 2, cy + len, cx, cy + len - 4, stroke);
        g.drawLine (cx + 2, cy + len, cx, cy + len - 4, stroke);
        g.drawLine (cx - len, cy - 2, cx - len + 4, cy, stroke);
        g.drawLine (cx - len, cy + 2, cx - len + 4, cy, stroke);
        g.drawLine (cx + len - 4, cy, cx + len, cy - 2, stroke);
        g.drawLine (cx + len - 4, cy, cx + len, cy + 2, stroke);
    }
    else if (index == 2) // Zigzag / signal
    {
        float w = inner.getWidth();
        float h = inner.getHeight();
        juce::Path p;
        p.startNewSubPath (inner.getX(), inner.getY() + h * 0.2f);
        p.lineTo (inner.getX() + w * 0.35f, inner.getY() + h * 0.2f);
        p.lineTo (inner.getX() + w * 0.25f, inner.getCentreY());
        p.lineTo (inner.getX() + w * 0.6f, inner.getCentreY());
        p.lineTo (inner.getX() + w * 0.5f, inner.getY() + h * 0.8f);
        p.lineTo (inner.getRight(), inner.getY() + h * 0.8f);
        g.strokePath (p, juce::PathStrokeType (stroke));
    }
    else if (index == 3) // Lien coupé : ligne avec trou au centre (mode "couper un lien")
    {
        float w = inner.getWidth();
        float cy = inner.getCentreY();
        float gap = w * 0.2f;
        float seg = (w - gap) * 0.5f;
        g.drawLine (inner.getX(), cy, inner.getX() + seg, cy, stroke);
        g.drawLine (inner.getX() + seg + gap, cy, inner.getRight(), cy, stroke);
    }
    else if (index == 4) // Chaînon / lien : deux cercles reliés (mode "tracer un lien")
    {
        float w = inner.getWidth();
        float h = inner.getHeight();
        float r = juce::jmin(w, h) * 0.18f;
        float cx1 = inner.getX() + w * 0.28f;
        float cx2 = inner.getRight() - w * 0.28f;
        float cy = inner.getCentreY();
        g.drawEllipse (cx1 - r, cy - r, r * 2.0f, r * 2.0f, stroke);
        g.drawEllipse (cx2 - r, cy - r, r * 2.0f, r * 2.0f, stroke);
        g.drawLine (cx1 + r, cy, cx2 - r, cy, stroke);
    }
}

void MainComponent::SecondaryToolBar::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff16161a));
    g.fillRect (bounds);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.fillRect (bounds.removeFromBottom (1.0f));

    const int left = toolButtonPadding;
    const int top = (getHeight() - toolButtonSize) / 2;
    const juce::Colour selectedBg (0xff2a2d36);
    const juce::Colour unselectedBg (juce::Colours::transparentBlack);

    for (int i = 0; i < numToolButtons; ++i)
    {
        int x = left + i * (toolButtonSize + toolButtonPadding);
        auto r = juce::Rectangle<float> ((float) x, (float) top, (float) toolButtonSize, (float) toolButtonSize);
        bool selected = (i == selectedToolIndex);
        bool hover = (i == hoverToolIndex && !selected);

        if (selected)
        {
            g.setColour (selectedBg);
            g.fillRoundedRectangle (r, 5.0f);
        }
        else if (hover)
        {
            g.setColour (selectedBg.withAlpha (0.5f));
            g.fillRoundedRectangle (r, 5.0f);
        }

        drawToolIcon (g, i, r, selected);
    }

    // Séparateur vertical discret après les boutons
    const int sepX = left + numToolButtons * (toolButtonSize + toolButtonPadding) + separatorMargin;
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawLine ((float)sepX, (float)top - 2.0f, (float)sepX, (float)(top + toolButtonSize + 2), 0.8f);

    // Zone zoom : [-] [100%] [+]
    const int zoomAreaLeft = sepX + 1 + separatorMargin;
    const int zOutX = zoomAreaLeft;
    const int zLabelX = zoomAreaLeft + zoomButtonWidth + zoomGap;
    const int zInX = zLabelX + zoomLabelWidth + zoomGap;
    auto* main = dynamic_cast<MainComponent*>(getParentComponent());
    float zoomPct = main ? main->getActive2DViewZoom() * 100.0f : 100.0f;

    auto drawZoomButton = [&](int bx, bool isPlus, bool isHover) {
        auto r = juce::Rectangle<float>((float)bx, (float)top, (float)zoomButtonWidth, (float)toolButtonSize);
        if (isHover) {
            g.setColour (selectedBg.withAlpha (0.5f));
            g.fillRoundedRectangle (r, 4.0f);
        }
        g.setColour (juce::Colours::white.withAlpha (isHover ? 0.9f : 0.5f));
        float cx = r.getCentreX(), cy = r.getCentreY();
        g.drawLine (cx - 4.0f, cy, cx + 4.0f, cy, 1.2f);
        if (isPlus) g.drawLine (cx, cy - 4.0f, cx, cy + 4.0f, 1.2f);
    };
    drawZoomButton (zOutX, false, hoverZoomControl == 0);
    drawZoomButton (zInX, true, hoverZoomControl == 1);

    g.setColour (juce::Colours::white.withAlpha (0.6f));
    g.setFont (juce::FontOptions (11.0f));
    g.drawText (juce::String (static_cast<int>(zoomPct + 0.5f)) + "%",
                zLabelX, top, zoomLabelWidth, toolButtonSize, juce::Justification::centred, true);

    // Bouton Fit (carré extérieur + carré intérieur centré)
    const int fitLeft = zInX + zoomButtonWidth + zoomGap;
    {
        auto r = juce::Rectangle<float>((float)fitLeft, (float)top, (float)zoomButtonWidth, (float)toolButtonSize);
        if (hoverFitUndoRedo == 0) {
            g.setColour (selectedBg.withAlpha (0.5f));
            g.fillRoundedRectangle (r, 4.0f);
        }
        g.setColour (juce::Colours::white.withAlpha (hoverFitUndoRedo == 0 ? 0.9f : 0.5f));
        float pad = r.getWidth() * 0.2f;
        auto outer = r.reduced (pad);
        g.drawRoundedRectangle (outer, 2.0f, 1.2f);
        float innerPad = outer.getWidth() * 0.35f;
        auto inner = outer.reduced (innerPad);
        g.drawRoundedRectangle (inner, 1.5f, 1.0f);
    }

    // Séparateur vertical avant Undo/Redo
    const int sep2X = fitLeft + zoomButtonWidth + zoomGap + separatorMargin;
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawLine ((float)sep2X, (float)top - 2.0f, (float)sep2X, (float)(top + toolButtonSize + 2), 0.8f);

    // Undo (flèche courbée vers la gauche)
    const int undoLeft = sep2X + 1 + separatorMargin;
    {
        auto r = juce::Rectangle<float>((float)undoLeft, (float)top, (float)zoomButtonWidth, (float)toolButtonSize);
        bool isHover = (hoverFitUndoRedo == 1);
        const bool builderView = main && main->getActive2DViewport() == Active2DViewport::Builder;
        bool canUndo = main && (builderView ? main->canUndoBuilderCanvas() : main->canUndoCanvas());
        if (isHover && canUndo) {
            g.setColour (selectedBg.withAlpha (0.5f));
            g.fillRoundedRectangle (r, 4.0f);
        }
        g.setColour (juce::Colours::white.withAlpha (canUndo ? (isHover ? 0.95f : 0.8f) : 0.2f));
        juce::Path undoPath;
        float cx = r.getCentreX(), cy = r.getCentreY();
        float rad = juce::jmin(r.getWidth(), r.getHeight()) * 0.28f;
        undoPath.addCentredArc (cx - 1, cy, rad, rad, 0, -0.6f * juce::MathConstants<float>::pi, 0.6f * juce::MathConstants<float>::pi, true);
        g.strokePath (undoPath, juce::PathStrokeType (1.4f));
        float ax = cx - rad - 2, ay = cy - rad * 0.6f;
        g.drawLine (ax, ay, ax - 4, ay - 3, 1.2f);
        g.drawLine (ax, ay, ax + 2, ay + 4, 1.2f);
    }

    // Redo (flèche courbée vers la droite)
    const int redoLeft = undoLeft + zoomButtonWidth + zoomGap;
    {
        auto r = juce::Rectangle<float>((float)redoLeft, (float)top, (float)zoomButtonWidth, (float)toolButtonSize);
        bool isHover = (hoverFitUndoRedo == 2);
        const bool builderViewRedo = main && main->getActive2DViewport() == Active2DViewport::Builder;
        bool canRedo = main && (builderViewRedo ? main->canRedoBuilderCanvas() : main->canRedoCanvas());
        if (isHover && canRedo) {
            g.setColour (selectedBg.withAlpha (0.5f));
            g.fillRoundedRectangle (r, 4.0f);
        }
        g.setColour (juce::Colours::white.withAlpha (canRedo ? (isHover ? 0.95f : 0.8f) : 0.2f));
        juce::Path redoPath;
        float cx = r.getCentreX(), cy = r.getCentreY();
        float rad = juce::jmin(r.getWidth(), r.getHeight()) * 0.28f;
        redoPath.addCentredArc (cx + 1, cy, rad, rad, 0, 0.4f * juce::MathConstants<float>::pi, 1.6f * juce::MathConstants<float>::pi, true);
        g.strokePath (redoPath, juce::PathStrokeType (1.4f));
        float bx = cx + rad + 2, by = cy - rad * 0.6f;
        g.drawLine (bx, by, bx + 4, by - 3, 1.2f);
        g.drawLine (bx, by, bx - 2, by + 4, 1.2f);
    }
}

void MainComponent::SecondaryToolBar::mouseMove (const juce::MouseEvent& e)
{
    int idx = getToolButtonIndexAt (e.x, e.y);
    int zoomIdx = getZoomControlAt (e.x, e.y);
    int fitUndoRedoIdx = getFitOrUndoRedoAt (e.x, e.y);
    if (idx != hoverToolIndex || zoomIdx != hoverZoomControl || fitUndoRedoIdx != hoverFitUndoRedo) {
        hoverToolIndex = idx;
        hoverZoomControl = zoomIdx;
        hoverFitUndoRedo = fitUndoRedoIdx;
        repaint();
    }
}

void MainComponent::SecondaryToolBar::mouseExit (const juce::MouseEvent&)
{
    if (hoverToolIndex != -1 || hoverZoomControl != -1 || hoverFitUndoRedo != -1) {
        hoverToolIndex = -1;
        hoverZoomControl = -1;
        hoverFitUndoRedo = -1;
        repaint();
    }
}

void MainComponent::SecondaryToolBar::mouseDown (const juce::MouseEvent& e)
{
    juce::Point<int> pos = e.getEventRelativeTo (this).getPosition();
    int fitUndoRedoIdx = getFitOrUndoRedoAt (pos.x, pos.y);
    if (fitUndoRedoIdx >= 0)
    {
        if (auto* main = dynamic_cast<MainComponent*>(getParentComponent())) {
            if (fitUndoRedoIdx == 0)
                main->fitActive2DView();
            else if (fitUndoRedoIdx == 1)
            {
                if (main->getActive2DViewport() == Active2DViewport::Builder)
                {
                    if (main->canUndoBuilderCanvas())
                        main->undoBuilderCanvas();
                }
                else if (main->canUndoCanvas())
                    main->undoCanvas();
            }
            else if (fitUndoRedoIdx == 2)
            {
                if (main->getActive2DViewport() == Active2DViewport::Builder)
                {
                    if (main->canRedoBuilderCanvas())
                        main->redoBuilderCanvas();
                }
                else if (main->canRedoCanvas())
                    main->redoCanvas();
            }
        }
        repaint();
        return;
    }
    int zoomIdx = getZoomControlAt (pos.x, pos.y);
    if (zoomIdx >= 0)
    {
        if (auto* main = dynamic_cast<MainComponent*>(getParentComponent())) {
            const float z = main->getActive2DViewZoom();
            const float factor = main->getZoomButtonFactor();
            if (zoomIdx == 0)
                main->animateActive2DZoomTo (z / factor);
            else
                main->animateActive2DZoomTo (z * factor);
        }
        repaint();
        return;
    }
    int idx = getToolButtonIndexAt (pos.x, pos.y);
    if (idx >= 0 && idx != selectedToolIndex)
    {
        selectedToolIndex = idx;
        repaint();
        if (auto* main = dynamic_cast<MainComponent*>(getParentComponent()))
        {
            main->homeCanvas.canvasContent.pendingLinkOutputNode_ = -2;
            main->relationCanvas.canvasContent.pendingLinkOutputNode_ = -2;
            main->builderCanvas.clearTransientInteractionState();
            main->repaintBothHomeCanvases();
            main->builderCanvas.repaint();
        }
    }
}

//==============================================================================
// BrowserStyleTabBar : onglets type navigateur (fermeture, glisser-déposer)
//==============================================================================
juce::Component* MainComponent::BrowserStyleTabBar::getTabContent (int index) const noexcept
{
    if (index < 0 || index >= (int) tabs_.size())
        return nullptr;
    return tabs_[(size_t) index].content;
}

void MainComponent::BrowserStyleTabBar::addTab (const juce::String& name, juce::Component* content)
{
    if (content == nullptr) return;
    tabs_.push_back ({ name, content });
    addChildComponent (content);
    tabRects_.clear();
    closeRects_.clear();
    updateContentVisibility();
    repaint();
}

bool MainComponent::BrowserStyleTabBar::reopenLastClosedTab()
{
    if (closedTabs_.empty())
        return false;
    auto tab = closedTabs_.back();
    closedTabs_.pop_back();
    addTab (tab.name, tab.content);
    setSelectedIndex (getNumTabs() - 1);
    return true;
}

void MainComponent::BrowserStyleTabBar::removeTab (int index)
{
    if (index < 0 || index >= getNumTabs() || getNumTabs() <= 1) return;
    closedTabs_.push_back (tabs_[(size_t) index]);
    if (closedTabs_.size() > 20)
        closedTabs_.erase (closedTabs_.begin());
    tabs_.erase (tabs_.begin() + index);
    if (selectedIndex_ >= getNumTabs()) selectedIndex_ = getNumTabs() - 1;
    if (selectedIndex_ < 0) selectedIndex_ = 0;
    if (index == splitPaneLeftIndex_)
        splitPaneLeftIndex_ = juce::jmin (index, getNumTabs() - 1);
    else if (index < splitPaneLeftIndex_)
        --splitPaneLeftIndex_;
    if (index == splitPaneRightIndex_)
        splitPaneRightIndex_ = juce::jmin (index, getNumTabs() - 1);
    else if (index < splitPaneRightIndex_)
        --splitPaneRightIndex_;
    for (int q = 0; q < 4; ++q)
    {
        if (index == quadPaneTabIdx_[q])
            quadPaneTabIdx_[q] = juce::jmin (index, getNumTabs() - 1);
        else if (index < quadPaneTabIdx_[q])
            --quadPaneTabIdx_[q];
    }
    const int nAfter = getNumTabs();
    if (nAfter < 2)
        layoutMode_ = LayoutMode::alone;
    else if (nAfter < 4 && layoutMode_ == LayoutMode::quadFour)
    {
        layoutMode_ = LayoutMode::splitTwo;
        splitPaneLeftIndex_ = juce::jlimit (0, nAfter - 1, quadPaneTabIdx_[0]);
        splitPaneRightIndex_ = juce::jlimit (0, nAfter - 1, quadPaneTabIdx_[1]);
        ensureSplitPaneIndicesDistinct();
    }
    tabRects_.clear();
    closeRects_.clear();
    splitRow0TabRects_.clear();
    splitRow0CloseRects_.clear();
    splitRow1TabRects_.clear();
    splitRow1CloseRects_.clear();
    for (int q = 0; q < 4; ++q)
    {
        quadRowTabRects_[(size_t) q].clear();
        quadRowCloseRects_[(size_t) q].clear();
    }
    resized();
    if (onTabChanged) onTabChanged (selectedIndex_);
    repaint();
}

void MainComponent::BrowserStyleTabBar::setSelectedIndex (int i)
{
    if (i == selectedIndex_ || i < 0 || i >= getNumTabs()) return;
    selectedIndex_ = i;
    updateContentVisibility();
    if (onTabChanged) onTabChanged (selectedIndex_);
    repaint();
}

void MainComponent::BrowserStyleTabBar::ensureSplitPaneIndicesDistinct()
{
    const int n = getNumTabs();
    if (n <= 0)
        return;
    splitPaneLeftIndex_ = juce::jlimit (0, n - 1, splitPaneLeftIndex_);
    splitPaneRightIndex_ = juce::jlimit (0, n - 1, splitPaneRightIndex_);
    if (splitPaneLeftIndex_ == splitPaneRightIndex_ && n > 1)
        splitPaneRightIndex_ = (splitPaneLeftIndex_ + 1) % n;
}

void MainComponent::BrowserStyleTabBar::ensureQuadPaneIndicesDistinct()
{
    const int n = getNumTabs();
    if (n <= 0)
        return;
    for (int q = 0; q < 4; ++q)
        quadPaneTabIdx_[q] = juce::jlimit (0, n - 1, quadPaneTabIdx_[q]);
    if (n < 4)
        return;
    bool used[64] = {};
    const int cap = juce::jmin (n, 64);
    for (int q = 0; q < 4; ++q)
    {
        int idx = quadPaneTabIdx_[q];
        if (idx < cap && ! used[idx])
        {
            used[idx] = true;
            continue;
        }
        for (int t = 0; t < n; ++t)
        {
            if (! used[t])
            {
                quadPaneTabIdx_[q] = t;
                used[t] = true;
                break;
            }
        }
    }
}

int MainComponent::BrowserStyleTabBar::getQuadPaneTabIndex (int quadrant) const noexcept
{
    const int q = juce::jlimit (0, 3, quadrant);
    return quadPaneTabIdx_[q];
}

void MainComponent::BrowserStyleTabBar::finishPaneTabMenuAsync (int paneSlot, int menuResultId)
{
    if (menuResultId <= 0) return;
    const int pick = menuResultId - 1;
    if (pick < 0 || pick >= getNumTabs()) return;
    if (layoutMode_ == LayoutMode::splitTwo)
    {
        if (paneSlot == 0)
            splitPaneLeftIndex_ = pick;
        else if (paneSlot == 1)
            splitPaneRightIndex_ = pick;
        ensureSplitPaneIndicesDistinct();
    }
    else if (layoutMode_ == LayoutMode::quadFour)
    {
        const int q = juce::jlimit (0, 3, paneSlot);
        quadPaneTabIdx_[q] = pick;
        ensureQuadPaneIndicesDistinct();
    }
    if (auto* main = findParentComponentOfClass<MainComponent>())
        if (pick >= 0 && pick < getNumTabs())
            main->noteMainAreaContentFocused (getTabContent (pick));
    updateContentVisibility();
    resized();
    repaint();
    if (onTabChanged != nullptr)
        onTabChanged (selectedIndex_);
}

void MainComponent::BrowserStyleTabBar::showPaneTabMenu (int paneSlot)
{
    const int n = getNumTabs();
    if (n <= 0) return;

    int currentIdx = -1;
    juce::Rectangle<int> target (0, 0, 1, tabBarHeight_);

    if (layoutMode_ == LayoutMode::splitTwo)
    {
        const bool left = (paneSlot == 0);
        currentIdx = left ? splitPaneLeftIndex_ : splitPaneRightIndex_;
        if (currentIdx >= 0 && currentIdx < n)
        {
            const auto& r = left ? splitRow0TabRects_[(size_t) currentIdx] : splitRow1TabRects_[(size_t) currentIdx];
            if (! r.isEmpty())
                target = r;
        }
        if (target.getWidth() <= 1)
        {
            const int mid = getWidth() / 2;
            target = left ? juce::Rectangle<int> (2, 0, juce::jmax (1, mid - 4), tabBarHeight_)
                          : juce::Rectangle<int> (mid + 2, 0, juce::jmax (1, getWidth() - mid - 4), tabBarHeight_);
        }
    }
    else if (layoutMode_ == LayoutMode::quadFour)
    {
        const int q = juce::jlimit (0, 3, paneSlot);
        currentIdx = quadPaneTabIdx_[q];
        if (currentIdx >= 0 && currentIdx < n)
        {
            const auto& r = quadRowTabRects_[(size_t) q][(size_t) currentIdx];
            if (! r.isEmpty())
                target = r;
        }
        if (target.getWidth() <= 1)
        {
            const int w = getWidth();
            const int H = getHeight();
            const int tH = tabBarHeight_;
            const int innerH = H - 2 * tH;
            const int hTopCont = juce::jmax (1, innerH / 2);
            const int yBotTabs = tH + hTopCont;
            const int mid = w / 2;
            const int topY = (q < 2 ? 0 : yBotTabs);
            const int left = (q % 2 == 0 ? 0 : mid);
            const int bw = (q % 2 == 0 ? mid : w - mid);
            target = { left, topY, bw, tH };
        }
    }
    else
        return;

    juce::PopupMenu m;
    for (int i = 0; i < n; ++i)
        m.addItem (i + 1, tabs_[(size_t) i].name, true, i == currentIdx);

    juce::Component::SafePointer<BrowserStyleTabBar> safe (this);
    const int slotCopy = paneSlot;
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this)
                         .withTargetScreenArea (localAreaToGlobal (target)),
                     [safe, slotCopy] (int result)
                     {
                         if (safe != nullptr)
                             safe->finishPaneTabMenuAsync (slotCopy, result);
                     });
}

void MainComponent::BrowserStyleTabBar::setLayoutMode (LayoutMode m)
{
    if (layoutMode_ == m)
        return;
    const int n = getNumTabs();
    if (m == LayoutMode::splitTwo && n < 2)
        return;
    if (m == LayoutMode::quadFour && n < 4)
        return;

    const LayoutMode prev = layoutMode_;

    if (m == LayoutMode::splitTwo)
    {
        splitPaneLeftIndex_ = juce::jlimit (0, n - 1, selectedIndex_);
        splitPaneRightIndex_ = (splitPaneLeftIndex_ + 1) % n;
        ensureSplitPaneIndicesDistinct();
    }
    else if (m == LayoutMode::quadFour)
    {
        int s = juce::jlimit (0, n - 1, selectedIndex_);
        for (int q = 0; q < 4; ++q)
            quadPaneTabIdx_[q] = (s + q) % n;
        ensureQuadPaneIndicesDistinct();
    }
    else
    {
        if (n > 0)
        {
            if (prev == LayoutMode::quadFour)
                selectedIndex_ = juce::jlimit (0, n - 1, quadPaneTabIdx_[0]);
            else if (prev == LayoutMode::splitTwo)
                selectedIndex_ = juce::jlimit (0, n - 1, splitPaneLeftIndex_);
        }
    }

    layoutMode_ = m;
    dragSourceIndex_ = -1;
    tabRects_.clear();
    closeRects_.clear();
    splitRow0TabRects_.clear();
    splitRow0CloseRects_.clear();
    splitRow1TabRects_.clear();
    splitRow1CloseRects_.clear();
    for (int q = 0; q < 4; ++q)
    {
        quadRowTabRects_[(size_t) q].clear();
        quadRowCloseRects_[(size_t) q].clear();
    }
    resized();
    if (onTabChanged != nullptr)
        onTabChanged (selectedIndex_);
}

void MainComponent::BrowserStyleTabBar::setSplitLayout (bool split)
{
    setLayoutMode (split ? LayoutMode::splitTwo : LayoutMode::alone);
}

void MainComponent::BrowserStyleTabBar::updateContentVisibility()
{
    if (layoutMode_ == LayoutMode::quadFour)
    {
        ensureQuadPaneIndicesDistinct();
        const int W = getWidth();
        const int H = getHeight();
        const int tH = tabBarHeight_;
        const int innerH = H - 2 * tH;
        const int hTopCont = juce::jmax (1, innerH / 2);
        const int yBotTabs = tH + hTopCont;
        const int yBotCont = yBotTabs + tH;
        const int hw = juce::jmax (1, W / 2);
        const int wR = W - hw;
        juce::Rectangle<int> quadAreas[4] = {
            { 0, tH, hw, hTopCont },
            { hw, tH, wR, hTopCont },
            { 0, yBotCont, hw, H - yBotCont },
            { hw, yBotCont, wR, H - yBotCont } };

        for (int i = 0; i < getNumTabs(); ++i)
        {
            auto* c = tabs_[i].content;
            if (c == nullptr)
                continue;
            int slot = -1;
            for (int q = 0; q < 4; ++q)
                if (quadPaneTabIdx_[q] == i)
                {
                    slot = q;
                    break;
                }
            if (slot >= 0)
            {
                c->setBounds (quadAreas[slot]);
                c->setVisible (true);
            }
            else
            {
                c->setVisible (false);
                c->setBounds (0, 0, 0, 0);
            }
        }
        return;
    }

    const int barH = getTotalTabBarHeight();
    auto contentArea = getLocalBounds().withTrimmedTop (barH);

    if (layoutMode_ == LayoutMode::alone)
    {
        for (int i = 0; i < getNumTabs(); ++i)
        {
            if (tabs_[i].content != nullptr)
            {
                tabs_[i].content->setBounds (contentArea);
                tabs_[i].content->setVisible (i == selectedIndex_);
            }
        }
        return;
    }

    if (layoutMode_ == LayoutMode::splitTwo)
    {
        ensureSplitPaneIndicesDistinct();
        const int halfW = juce::jmax (1, contentArea.getWidth() / 2);
        auto leftArea = contentArea.withWidth (halfW);
        auto rightArea = contentArea.withTrimmedLeft (halfW);

        for (int i = 0; i < getNumTabs(); ++i)
        {
            auto* c = tabs_[i].content;
            if (c == nullptr)
                continue;
            if (i == splitPaneLeftIndex_)
            {
                c->setBounds (leftArea);
                c->setVisible (true);
            }
            else if (i == splitPaneRightIndex_)
            {
                c->setBounds (rightArea);
                c->setVisible (true);
            }
            else
            {
                c->setVisible (false);
                c->setBounds (0, 0, 0, 0);
            }
        }
        return;
    }
}

void MainComponent::BrowserStyleTabBar::paint (juce::Graphics& g)
{
    const juce::Colour bgBar (0xff0f0f11);
    const juce::Colour tabBg (0xff1a1a1e);
    const juce::Colour tabSelected (0xff2a2a30);
    const juce::Colour textColour (juce::Colours::white.withAlpha (0.9f));
    const juce::Colour textDim (juce::Colours::white.withAlpha (0.55f));
    juce::Font font (juce::FontOptions (10.5f));

    if (layoutMode_ != LayoutMode::alone)
        g.fillAll (tabBg);
    else
        g.fillAll (bgBar);

    const int pad = 2;
    const int tabTop = 1;
    const int tabH = tabBarHeight_ - 2;

    auto paintBand = [&] (int bandLeft, int bandRight, int selectedIdx)
    {
        int x = bandLeft + pad;
        for (int i = 0; i < getNumTabs(); ++i)
        {
            int labelW = tabLabelTextWidthPx (font, tabs_[i].name) + 12;
            int tabW = juce::jmax (minTabWidth_, labelW + closeButtonSize_ + 8);
            if (x + tabW > bandRight - pad)
                break;

            auto tabR = juce::Rectangle<int> (x, tabTop, tabW, tabH);
            auto closeR = tabR.withLeft (tabR.getRight() - closeButtonSize_).reduced (2);
            auto labelR = tabR.withRight (tabR.getRight() - closeButtonSize_).reduced (6, 0);

            bool selected = (i == selectedIdx);
            g.setColour (selected ? tabSelected : tabBg);
            g.fillRoundedRectangle (tabR.toFloat(), 3.0f);
            if (! selected)
            {
                g.setColour (juce::Colours::white.withAlpha (0.06f));
                g.drawRoundedRectangle (tabR.toFloat(), 3.0f, 1.0f);
            }

            g.setFont (font);
            g.setColour (selected ? textColour : textDim);
            g.drawText (tabs_[i].name, labelR.toFloat(), juce::Justification::centredLeft, true);

            auto cr = closeR.toFloat();
            float cx = cr.getCentreX();
            float cy = cr.getCentreY();
            float rad = juce::jmin (cr.getWidth(), cr.getHeight()) * 0.35f;
            g.setColour (juce::Colours::white.withAlpha (0.7f));
            g.drawLine (cx - rad, cy - rad, cx + rad, cy + rad, 1.2f);
            g.drawLine (cx + rad, cy - rad, cx - rad, cy + rad, 1.2f);

            x += tabW + 1;
        }
    };

    auto paintSinglePaneTab = [&] (int bandLeft, int bandRight, int tabIdx, int bandTopY)
    {
        if (tabIdx < 0 || tabIdx >= getNumTabs()) return;
        int x = bandLeft + pad;
        int labelW = tabLabelTextWidthPx (font, tabs_[tabIdx].name) + 12;
        // Largeur = libellé + fermer uniquement (pas minTabWidth_, pour n’afficher que l’en-tête du volet)
        int tabW = juce::jmax (labelW + closeButtonSize_ + 8, closeButtonSize_ + 10);
        const int maxW = bandRight - pad - x;
        if (maxW < 40) return;
        tabW = juce::jmin (tabW, maxW);

        const int pillTop = bandTopY + 1;
        auto tabR = juce::Rectangle<int> (x, pillTop, tabW, tabH);
        auto closeR = tabR.withLeft (tabR.getRight() - closeButtonSize_).reduced (2);
        auto labelR = tabR.withRight (tabR.getRight() - closeButtonSize_).reduced (6, 0);

        g.setColour (tabSelected);
        g.fillRoundedRectangle (tabR.toFloat(), 3.0f);

        g.setFont (font);
        g.setColour (textColour);
        g.drawText (tabs_[tabIdx].name, labelR.toFloat(), juce::Justification::centredLeft, true);

        auto cr = closeR.toFloat();
        float cx = cr.getCentreX();
        float cy = cr.getCentreY();
        float rad = juce::jmin (cr.getWidth(), cr.getHeight()) * 0.35f;
        g.setColour (juce::Colours::white.withAlpha (0.7f));
        g.drawLine (cx - rad, cy - rad, cx + rad, cy + rad, 1.2f);
        g.drawLine (cx + rad, cy - rad, cx - rad, cy + rad, 1.2f);
    };

    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.fillRect (0, tabBarHeight_ - 1, getWidth(), 1);
    if (layoutMode_ == LayoutMode::quadFour)
    {
        const int H = getHeight();
        const int innerH = H - 2 * tabBarHeight_;
        const int hTopCont = juce::jmax (1, innerH / 2);
        const int yBotTabs = tabBarHeight_ + hTopCont;
        g.fillRect (0, yBotTabs + tabBarHeight_ - 1, getWidth(), 1);
    }

    if (layoutMode_ == LayoutMode::alone)
        paintBand (0, getWidth(), selectedIndex_);
    else if (layoutMode_ == LayoutMode::splitTwo)
    {
        const int mid = getWidth() / 2;
        paintSinglePaneTab (0, mid, splitPaneLeftIndex_, 0);
        paintSinglePaneTab (mid, getWidth(), splitPaneRightIndex_, 0);
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.drawLine ((float) mid, 0.0f, (float) mid, (float) tabBarHeight_, 1.0f);
    }
    else
    {
        // Deux rangées d’en-têtes : TL|TR au-dessus du haut, BL|BR au-dessus du bas.
        const int W = getWidth();
        const int H = getHeight();
        const int innerH = H - 2 * tabBarHeight_;
        const int hTopCont = juce::jmax (1, innerH / 2);
        const int yBotTabs = tabBarHeight_ + hTopCont;
        const int mid = W / 2;
        paintSinglePaneTab (0, mid, quadPaneTabIdx_[0], 0);
        paintSinglePaneTab (mid, W, quadPaneTabIdx_[1], 0);
        paintSinglePaneTab (0, mid, quadPaneTabIdx_[2], yBotTabs);
        paintSinglePaneTab (mid, W, quadPaneTabIdx_[3], yBotTabs);
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.drawLine ((float) mid, 0.0f, (float) mid, (float) tabBarHeight_, 1.0f);
        g.drawLine ((float) mid, (float) yBotTabs, (float) mid, (float) (yBotTabs + tabBarHeight_), 1.0f);
    }
}

void MainComponent::BrowserStyleTabBar::paintOverChildren (juce::Graphics& g)
{
    if (layoutMode_ == LayoutMode::alone)
        return;
    const int barH = getTotalTabBarHeight();
    const float H = (float) getHeight();
    const float W = (float) getWidth();
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    if (layoutMode_ == LayoutMode::splitTwo)
    {
        const float cx = W * 0.5f;
        g.drawLine (cx, (float) barH, cx, H, 1.0f);
    }
    else
    {
        const int tH = tabBarHeight_;
        const int innerH = (int) H - 2 * tH;
        const int hTopCont = juce::jmax (1, innerH / 2);
        const float yBotTabs = (float) (tH + hTopCont);
        const float yBotCont = yBotTabs + (float) tH;
        const float cx = W * 0.5f;
        g.drawLine (cx, (float) tH, cx, H, 1.0f);
        g.drawLine (0.0f, yBotTabs, W, yBotTabs, 1.0f);
        g.drawLine (0.0f, yBotCont, W, yBotCont, 1.0f);
    }
}

void MainComponent::BrowserStyleTabBar::resized()
{
    tabRects_.clear();
    closeRects_.clear();
    splitRow0TabRects_.clear();
    splitRow0CloseRects_.clear();
    splitRow1TabRects_.clear();
    splitRow1CloseRects_.clear();
    for (int q = 0; q < 4; ++q)
    {
        quadRowTabRects_[(size_t) q].clear();
        quadRowCloseRects_[(size_t) q].clear();
    }
    if (getNumTabs() == 0)
    {
        updateContentVisibility();
        return;
    }

    const int pad = 2;
    const int tabTop = 1;
    const int tabH = tabBarHeight_ - 2;
    juce::Font font (juce::FontOptions (10.5f));

    if (layoutMode_ == LayoutMode::alone)
    {
        int x = pad;
        for (int i = 0; i < getNumTabs(); ++i)
        {
            int labelW = tabLabelTextWidthPx (font, tabs_[i].name) + 12;
            int tabW = juce::jmax (minTabWidth_, labelW + closeButtonSize_ + 8);
            if (x + tabW > getWidth() - pad)
                break;
            auto tabR = juce::Rectangle<int> (x, tabTop, tabW, tabH);
            tabRects_.push_back (tabR);
            auto cr = tabR;
            closeRects_.push_back (cr.removeFromRight (closeButtonSize_).reduced (2));
            x += tabW + 1;
        }
    }
    else if (layoutMode_ == LayoutMode::splitTwo)
    {
        const int mid = getWidth() / 2;
        const int n = getNumTabs();

        auto layoutOnePaneTab = [&] (int bandLeft, int bandRight, int tabIdx,
                                     std::vector<juce::Rectangle<int>>& tabOut,
                                     std::vector<juce::Rectangle<int>>& closeOut)
        {
            tabOut.assign ((size_t) n, {});
            closeOut.assign ((size_t) n, {});
            if (tabIdx < 0 || tabIdx >= n) return;
            int x = bandLeft + pad;
            int labelW = tabLabelTextWidthPx (font, tabs_[tabIdx].name) + 12;
            int tabW = juce::jmax (labelW + closeButtonSize_ + 8, closeButtonSize_ + 10);
            const int maxW = bandRight - pad - x;
            if (maxW < 40) return;
            tabW = juce::jmin (tabW, maxW);
            auto tabR = juce::Rectangle<int> (x, tabTop, tabW, tabH);
            tabOut[(size_t) tabIdx] = tabR;
            auto cr = tabR;
            closeOut[(size_t) tabIdx] = cr.removeFromRight (closeButtonSize_).reduced (2);
        };

        layoutOnePaneTab (0, mid, splitPaneLeftIndex_, splitRow0TabRects_, splitRow0CloseRects_);
        layoutOnePaneTab (mid, getWidth(), splitPaneRightIndex_, splitRow1TabRects_, splitRow1CloseRects_);
    }
    else
    {
        const int n = getNumTabs();
        const int w = getWidth();
        const int H = getHeight();
        const int tH = tabBarHeight_;
        const int innerH = H - 2 * tH;
        const int hTopCont = juce::jmax (1, innerH / 2);
        const int yBotTabs = tH + hTopCont;
        const int mid = w / 2;

        auto layoutQuadPaneTab = [&] (int bandLeft, int bandRight, int tabIdx, int q, int bandTopY)
        {
            auto& tabOut = quadRowTabRects_[(size_t) q];
            auto& closeOut = quadRowCloseRects_[(size_t) q];
            tabOut.assign ((size_t) n, {});
            closeOut.assign ((size_t) n, {});
            if (tabIdx < 0 || tabIdx >= n) return;
            int x = bandLeft + pad;
            int labelW = tabLabelTextWidthPx (font, tabs_[tabIdx].name) + 12;
            int tabW = juce::jmax (labelW + closeButtonSize_ + 8, closeButtonSize_ + 10);
            const int maxW = bandRight - pad - x;
            if (maxW < 40) return;
            tabW = juce::jmin (tabW, maxW);
            auto tabR = juce::Rectangle<int> (x, bandTopY + 1, tabW, tabH);
            tabOut[(size_t) tabIdx] = tabR;
            auto cr = tabR;
            closeOut[(size_t) tabIdx] = cr.removeFromRight (closeButtonSize_).reduced (2);
        };

        layoutQuadPaneTab (0, mid, quadPaneTabIdx_[0], 0, 0);
        layoutQuadPaneTab (mid, w, quadPaneTabIdx_[1], 1, 0);
        layoutQuadPaneTab (0, mid, quadPaneTabIdx_[2], 2, yBotTabs);
        layoutQuadPaneTab (mid, w, quadPaneTabIdx_[3], 3, yBotTabs);
    }

    updateContentVisibility();
}

void MainComponent::BrowserStyleTabBar::mouseDown (const juce::MouseEvent& e)
{
    juce::Point<int> p (e.getPosition());

    if (layoutMode_ == LayoutMode::quadFour)
    {
        const int tH = tabBarHeight_;
        const int H = getHeight();
        const int W = getWidth();
        const int innerH = H - 2 * tH;
        const int hTopCont = juce::jmax (1, innerH / 2);
        const int yBotTabs = tH + hTopCont;
        int row = -1;
        if (e.y >= 0 && e.y < tH)
            row = 0;
        else if (e.y >= yBotTabs && e.y < yBotTabs + tH)
            row = 1;
        else
            return;

        const int mid = W / 2;
        const int slot = (row == 0 ? (p.x < mid ? 0 : 1) : (p.x < mid ? 2 : 3));
        const int n = getNumTabs();
        const int tIdx = quadPaneTabIdx_[slot];
        if (tIdx >= 0 && tIdx < n)
        {
            if (! quadRowCloseRects_[(size_t) slot][(size_t) tIdx].isEmpty()
                && quadRowCloseRects_[(size_t) slot][(size_t) tIdx].contains (p))
            {
                removeTab (tIdx);
                return;
            }
            if (! quadRowTabRects_[(size_t) slot][(size_t) tIdx].isEmpty()
                && quadRowTabRects_[(size_t) slot][(size_t) tIdx].contains (p))
            {
                showPaneTabMenu (slot);
                dragSourceIndex_ = tIdx;
                return;
            }
        }
        return;
    }

    if (e.y >= tabBarHeight_)
        return;

    if (layoutMode_ == LayoutMode::splitTwo)
    {
        const int mid = getWidth() / 2;
        const int n = getNumTabs();

        if (p.x < mid)
        {
            const int L = splitPaneLeftIndex_;
            if (L >= 0 && L < n && ! splitRow0CloseRects_[(size_t) L].isEmpty()
                && splitRow0CloseRects_[(size_t) L].contains (p))
            {
                removeTab (L);
                return;
            }
            if (L >= 0 && L < n && ! splitRow0TabRects_[(size_t) L].isEmpty()
                && splitRow0TabRects_[(size_t) L].contains (p))
            {
                showPaneTabMenu (0);
                dragSourceIndex_ = L;
                return;
            }
        }
        else
        {
            const int R = splitPaneRightIndex_;
            if (R >= 0 && R < n && ! splitRow1CloseRects_[(size_t) R].isEmpty()
                && splitRow1CloseRects_[(size_t) R].contains (p))
            {
                removeTab (R);
                return;
            }
            if (R >= 0 && R < n && ! splitRow1TabRects_[(size_t) R].isEmpty()
                && splitRow1TabRects_[(size_t) R].contains (p))
            {
                showPaneTabMenu (1);
                dragSourceIndex_ = R;
                return;
            }
        }
        return;
    }

    for (size_t i = 0; i < closeRects_.size(); ++i)
    {
        if (closeRects_[i].contains (p))
        {
            removeTab (static_cast<int> (i));
            return;
        }
    }
    for (size_t i = 0; i < tabRects_.size(); ++i)
    {
        if (tabRects_[i].contains (p))
        {
            setSelectedIndex (static_cast<int> (i));
            dragSourceIndex_ = static_cast<int> (i);
            return;
        }
    }
}

void MainComponent::BrowserStyleTabBar::mouseDrag (const juce::MouseEvent& e)
{
    if (layoutMode_ != LayoutMode::alone)
        return;
    if (dragSourceIndex_ < 0 || e.y < 0 || e.y >= tabBarHeight_)
        return;
    juce::Point<int> p (e.getPosition());

    int newIndex = -1;
    for (size_t i = 0; i < tabRects_.size(); ++i)
    {
        if (tabRects_[i].contains (p))
        {
            newIndex = static_cast<int>(i);
            break;
        }
    }
    if (newIndex >= 0 && newIndex != dragSourceIndex_)
    {
        Tab t = tabs_[static_cast<size_t>(dragSourceIndex_)];
        tabs_.erase (tabs_.begin() + dragSourceIndex_);
        if (newIndex > dragSourceIndex_) --newIndex;
        tabs_.insert (tabs_.begin() + newIndex, t);
        if (selectedIndex_ == dragSourceIndex_)
            selectedIndex_ = newIndex;
        else if (selectedIndex_ == newIndex)
            selectedIndex_ = dragSourceIndex_;
        else if (selectedIndex_ > dragSourceIndex_ && selectedIndex_ <= newIndex)
            --selectedIndex_;
        else if (selectedIndex_ >= newIndex && selectedIndex_ < dragSourceIndex_)
            ++selectedIndex_;
        dragSourceIndex_ = newIndex;
        tabRects_.clear();
        closeRects_.clear();
        resized();
        repaint();
    }
}

void MainComponent::BrowserStyleTabBar::mouseUp (const juce::MouseEvent&)
{
    dragSourceIndex_ = -1;
}

//==============================================================================
bool MainComponent::isMainAreaShowingComponent (const juce::Component* c) const noexcept
{
    if (c == nullptr)
        return false;
    const int n = browserTabs.getNumTabs();
    const auto lay = browserTabs.getLayoutMode();
    if (lay == BrowserStyleTabBar::LayoutMode::alone)
    {
        const int i = browserTabs.getSelectedIndex();
        if (i < 0 || i >= n)
            return false;
        return browserTabs.getTabContent (i) == c;
    }
    if (lay == BrowserStyleTabBar::LayoutMode::splitTwo)
    {
        const int L = browserTabs.getSplitLeftTabIndex();
        const int R = browserTabs.getSplitRightTabIndex();
        if (L >= 0 && L < n && browserTabs.getTabContent (L) == c)
            return true;
        if (R >= 0 && R < n && browserTabs.getTabContent (R) == c)
            return true;
        return false;
    }
    for (int q = 0; q < 4; ++q)
    {
        const int idx = browserTabs.getQuadPaneTabIndex (q);
        if (idx >= 0 && idx < n && browserTabs.getTabContent (idx) == c)
            return true;
    }
    return false;
}

bool MainComponent::shouldShowVisualizerBottomChrome() const noexcept
{
    if (visualizer.channels.empty())
        return false;
    const auto lay = browserTabs.getLayoutMode();
    if (lay == BrowserStyleTabBar::LayoutMode::alone)
    {
        const int i = browserTabs.getSelectedIndex();
        const int n = browserTabs.getNumTabs();
        if (i < 0 || i >= n)
            return false;
        return browserTabs.getTabContent (i) == &visualizer;
    }
    return lastInteractedMainAreaContent_ == &visualizer;
}

bool MainComponent::isRelationTabActive() const noexcept
{
    return isMainAreaShowingComponent (&relationCanvas);
}

MainComponent::Active2DViewport MainComponent::getActive2DViewport() const noexcept
{
    if (browserTabs.isSplitLayout())
    {
        if (lastInteracted2DView_ == &builderCanvas)
            return Active2DViewport::Builder;
        if (lastInteracted2DView_ == &relationCanvas)
            return Active2DViewport::Relation;
        return Active2DViewport::Home;
    }
    if (isBuilderTabActive())
        return Active2DViewport::Builder;
    if (isRelationTabActive())
        return Active2DViewport::Relation;
    return Active2DViewport::Home;
}

bool MainComponent::isBuilderTabActive() const noexcept
{
    return isMainAreaShowingComponent (&builderCanvas);
}

bool MainComponent::usesBuilderLeftChrome() const noexcept
{
    if (browserTabs.getLayoutMode() != MainComponent::BrowserStyleTabBar::LayoutMode::alone)
        return false;
    const int i = browserTabs.getSelectedIndex();
    const int n = browserTabs.getNumTabs();
    return i >= 0 && i < n && browserTabs.getTabContent (i) == &builderCanvas;
}

float MainComponent::getActive2DViewZoom() const noexcept
{
    switch (getActive2DViewport())
    {
        case Active2DViewport::Builder: return builderCanvas.getViewZoom();
        case Active2DViewport::Relation:  return relationCanvas.getViewZoom();
        default:                        return homeCanvas.getViewZoom();
    }
}

void MainComponent::animateActive2DZoomTo (float targetZoom)
{
    switch (getActive2DViewport())
    {
        case Active2DViewport::Builder: builderCanvas.animateZoomTo (targetZoom); break;
        case Active2DViewport::Relation:  relationCanvas.animateZoomTo (targetZoom); break;
        default:                        homeCanvas.animateZoomTo (targetZoom); break;
    }
    secondaryToolBar.repaint();
}

void MainComponent::fitActive2DView()
{
    switch (getActive2DViewport())
    {
        case Active2DViewport::Builder: builderCanvas.fitViewToDefault(); break;
        case Active2DViewport::Relation:  relationCanvas.fitViewToDefault(); break;
        default:                        homeCanvas.fitViewToDefault(); break;
    }
}

MainComponent::HomeCanvas& MainComponent::getActiveHomeCanvasForToolBar() noexcept
{
    if (browserTabs.isSplitLayout())
    {
        if (lastInteracted2DView_ == &homeCanvas || lastInteracted2DView_ == &relationCanvas)
            return *static_cast<HomeCanvas*> (lastInteracted2DView_);
        return homeCanvas;
    }
    if (isRelationTabActive())
        return relationCanvas;
    return homeCanvas;
}

void MainComponent::repaintBothHomeCanvases()
{
    homeCanvas.repaint();
    relationCanvas.repaint();
    builderCanvas.repaint();
}

void MainComponent::updateBuilderChromeLayout()
{
    const bool builderChrome = usesBuilderLeftChrome();
    sideBar.setVisible (! builderChrome);
    builderSideRail.setVisible (builderChrome);
    builderSidePanel.setVisible (builderChrome && builderSidePanel.isOpen());
    builderNodeInspector_.setVisible (builderChrome && builderNodeInspector_.isInspectorOpen());
    builderRailTooltip_.setVisible (builderChrome);
    if (! builderChrome)
    {
        builderSidePanel.closePanel();
        builderLibraryModal_.closeModal();
    }
    if (builderChrome)
    {
        resizableEdge.setVisible (false);
        sideBarToggleButton.setVisible (false);
    }
    else
    {
        resizableEdge.setVisible (sideBarOpen && sideBarWidth > 0);
        sideBarToggleButton.setVisible (true);
        if (sideBarOpen && sideBarWidth <= 0)
            sideBarWidth = lastSideBarWidth > 0 ? lastSideBarWidth : 200;
    }
    layoutBuilderChromeZOrder();
}

void MainComponent::layoutBuilderChromeZOrder()
{
    browserTabs.toFront (false);
    if (usesBuilderLeftChrome())
    {
        builderSideRail.toFront (false);
        if (builderSidePanel.isOpen())
            builderSidePanel.toFront (false);
        if (builderNodeInspector_.isInspectorOpen())
            builderNodeInspector_.toFront (false);
        builderRailTooltip_.toFront (false);
        if (builderLibraryModal_.isModalOpen())
            builderLibraryModal_.toFront (false);
    }
    else
    {
        sideBar.toFront (false);
        resizableEdge.toFront (false);
    }
    secondaryToolBar.toFront (false);
    inContentMenuBar.toFront (false);
    windowControlStrip.toFront (false);
    logoTitleBlock.toFront (false);
}

//==============================================================================
MainComponent::BuilderRailTooltipLayer::BuilderRailTooltipLayer (MainComponent& owner)
    : owner_ (owner)
{
    setInterceptsMouseClicks (false, false);
}

void MainComponent::BuilderRailTooltipLayer::paint (juce::Graphics& g)
{
    if (! owner_.isBuilderTabActive())
        return;

    const auto state = owner_.builderSideRail.getTooltipState();
    if (! state.active || state.alpha < 0.02f || state.text.isEmpty())
        return;

    const juce::Font font (juce::FontOptions (12.0f));
    g.setFont (font);
    const float textW = font.getStringWidth (state.text);
    const float padH = 11.0f;
    const float padV = 5.0f;
    const float arrowW = 6.0f;
    const float bubbleH = 26.0f;
    const float bubbleW = juce::jmin (220.0f, textW + padH * 2.0f);

    const float x0 = state.anchorInParent.x + 5.0f;
    const float y0 = state.anchorInParent.y - bubbleH * 0.5f;
    auto body = juce::Rectangle<float> (x0 + arrowW, y0, bubbleW, bubbleH);

    juce::Path bubble;
    bubble.addRoundedRectangle (body, 5.0f);
    const float midY = body.getCentreY();
    bubble.startNewSubPath (x0 + 1.0f, midY);
    bubble.lineTo (body.getX(), midY - 5.0f);
    bubble.lineTo (body.getX(), midY + 5.0f);
    bubble.closeSubPath();

    g.setColour (juce::Colour (0xff4a4d55).withAlpha (state.alpha * 0.98f));
    g.fillPath (bubble);
    g.setColour (juce::Colours::white.withAlpha (state.alpha * 0.93f));
    g.drawText (state.text, body.reduced (padH, padV), juce::Justification::centredLeft, false);
}

//==============================================================================
void MainComponent::resized() 
{ 
    auto area = getLocalBounds();
    const int menuBarHeight = 36;
    auto topBar = area.removeFromTop (menuBarHeight);
    const int stripW = MainComponent::WindowControlStrip::numButtons * MainComponent::WindowControlStrip::buttonSize;
    windowControlStrip.setBounds (topBar.removeFromRight (stripW));
    logoTitleBlock.setBounds (topBar.removeFromLeft (MainComponent::LogoTitleBlock::preferredWidth));
    inContentMenuBar.setBounds (topBar);

    auto secondBar = area.removeFromTop (MainComponent::SecondaryToolBar::preferredHeight);
    secondaryToolBar.setBounds (secondBar);
    secondaryToolBar.toFront (false);

    auto bottomArea = area.removeFromBottom (30);
    
    const bool builderChrome = usesBuilderLeftChrome();
    if (builderChrome)
    {
        builderSideRail.setBounds (area.removeFromLeft (BuilderSideRail::preferredWidth));
        if (builderSidePanel.isOpen())
            builderSidePanel.setBounds (area.removeFromLeft (BuilderSidePanel::preferredWidth));
        sideBar.setBounds ({});
        resizableEdge.setBounds ({});
        sideBarToggleButton.setVisible (false);
    }
    else
    {
        builderSidePanel.setBounds ({});
        builderSideRail.setBounds ({});
        const int sw = sideBarOpen ? juce::jmax (160, sideBarWidth) : 0;
        sideBar.setBounds (area.removeFromLeft (sw));
        sideBar.setVisible (true);
        resizableEdge.setBounds (sideBar.getRight() - 4, area.getY(), 8, area.getHeight());
        resizableEdge.setVisible (sideBarOpen && sw > 0);
        const int toggleW = 20;
        const int toggleH = 40;
        sideBarToggleButton.setVisible (true);
        sideBarToggleButton.setBounds (sideBar.getRight(), area.getY() + area.getHeight() / 2 - toggleH / 2, toggleW, toggleH);
    }

    // Zone centrale : Visualiseur + Bande de traitement
    auto mainArea = area;
    const int stripHeight = 50;
    if (pipelineStripEnabled_) {
        processingStrip.setVisible(true);
        processingStrip.setBounds(mainArea.removeFromBottom(stripHeight).reduced(10, 5));
    } else {
        processingStrip.setVisible(false);
    }

    const bool showVizChrome = shouldShowVisualizerBottomChrome();
    antiAliasToggle.setVisible (showVizChrome);
    signalColorCombo.setVisible (showVizChrome);
    unloadButton.setVisible (showVizChrome);
    statsToggle.setVisible (showVizChrome);

    statusBar.setBounds (bottomArea);

    if (showVizChrome)
    {
        const juce::Point<int> tl = getLocalPoint (&visualizer, juce::Point<int>());
        const juce::Point<int> br = getLocalPoint (&visualizer,
                                                    juce::Point<int> (visualizer.getWidth(), visualizer.getHeight()));
        juce::Rectangle<int> vizInMain (tl.x, tl.y, br.x - tl.x, br.y - tl.y);
        int x1 = juce::jmax (bottomArea.getX(), vizInMain.getX());
        int x2 = juce::jmin (bottomArea.getRight(), vizInMain.getRight());
        juce::Rectangle<int> controlsArea = bottomArea;
        if (x2 > x1)
            controlsArea = { x1, bottomArea.getY(), x2 - x1, bottomArea.getHeight() };

        constexpr int groupW = 450;
        const int gw = juce::jmin (groupW, controlsArea.getWidth());
        juce::Rectangle<int> group (controlsArea.getRight() - gw, controlsArea.getY(), gw, controlsArea.getHeight());
        unloadButton.setBounds (group.removeFromLeft (80).reduced (2));
        statsToggle.setBounds (group.removeFromLeft (70).reduced (2));
        signalColorCombo.setBounds (group.removeFromLeft (150).reduced (2));
        antiAliasToggle.setBounds (group);
        unloadButton.toFront (false);
        statsToggle.toFront (false);
        signalColorCombo.toFront (false);
        antiAliasToggle.toFront (false);
    }
    
    mainArea.removeFromBottom (1);

    if (builderChrome && builderNodeInspector_.isInspectorOpen())
    {
        const int inspectorW = BuilderNodeInfoPanel::preferredWidth;
        builderNodeInspector_.setBounds (mainArea.removeFromRight (inspectorW));
        builderNodeInspector_.setVisible (true);
    }
    else
    {
        builderNodeInspector_.setBounds ({});
        if (! builderChrome)
            builderNodeInspector_.setVisible (false);
    }

    if (webUiDevPanelEnabled_)
    {
        webComponent.setVisible(true);
        webComponent.toFront(false);
        const int webW = juce::jmin(420, juce::jmax(200, mainArea.getWidth() / 3));
        webComponent.setBounds(mainArea.removeFromRight(webW));
    }
    else
    {
        webComponent.setVisible(false);
        webComponent.setBounds({});
    }

    browserTabs.setBounds (mainArea);
    builderRailTooltip_.setBounds (getLocalBounds());
    builderLibraryModal_.setBounds (getLocalBounds());

    if (isMainAreaShowingComponent (&relationCanvas))
        relationCanvas.startUiTimer();

    layoutBuilderChromeZOrder();
}

juce::StringArray MainComponent::getMenuBarNames() { return { "File", "View", "Visualizer", "Builder", "Window" }; }

juce::PopupMenu MainComponent::getMenuForIndex (int i, const juce::String&) 
{ 
    juce::PopupMenu m; 
    if (i == 0) { 
        m.addItem (1, "Load CSV Dataset..."); 
        m.addItem (9, "Load XDF Dataset (.xdf)...");
        m.addItem (2, "Load EEGLAB Dataset (.set)...");
        m.addItem (23, "Load EEGLAB FDT (.fdt binary)...");
        m.addItem (3, "Load BrainVision Dataset (.vhdr / .eeg)...");
        m.addItem (4, "Load EDF/BDF Dataset (.edf/.bdf)...");
        m.addItem (8, "Load HDF5 Dataset (.h5)...");
        m.addSeparator();
        m.addItem (6, "Export Processed Data (CSV)...", selectedRecordingIdx != -1);
        m.addItem (7, "Export HDF5...", selectedRecordingIdx != -1);
        m.addItem (17, "Export HDF5 Processed Signal...", selectedRecordingIdx != -1);
        m.addSeparator();
        m.addItem (21, "Save Preset...", selectedRecordingIdx != -1);
        m.addItem (22, "Load Preset...", selectedRecordingIdx != -1);
        m.addSeparator();
        m.addItem (5, "Unload Current File", selectedRecordingIdx != -1);
        m.addSeparator();
        m.addItem (101, "Preferences...");
        m.addSeparator();
        m.addItem (100, "Exit");
    } 
    else if (i == 1) {
        juce::PopupMenu gridMenu;
        gridMenu.addItem (10, "None", true, visualizer.gridStyle == 0);
        gridMenu.addSeparator();
        gridMenu.addItem (11, "Classic Dotted", true, visualizer.gridStyle == 1);
        gridMenu.addItem (12, "Fine Mesh", true, visualizer.gridStyle == 2);
        gridMenu.addItem (13, "Technical Graph", true, visualizer.gridStyle == 3);
        gridMenu.addItem (14, "Blueprint", true, visualizer.gridStyle == 4);
        gridMenu.addItem (15, "Crosshairs", true, visualizer.gridStyle == 5);
        gridMenu.addItem (16, "Retro Scanlines", true, visualizer.gridStyle == 6);
        gridMenu.addItem (17, "Isometric Mesh", true, visualizer.gridStyle == 7);
        gridMenu.addItem (18, "Vertical Strips", true, visualizer.gridStyle == 8);
        gridMenu.addItem (19, "Large Blocks", true, visualizer.gridStyle == 9);
        gridMenu.addItem (20, "Radar Concentric", true, visualizer.gridStyle == 10);
        
        m.addSubMenu ("Grid Type", gridMenu);

        juce::PopupMenu groupingMenu;
        groupingMenu.addItem (300, "None", true, visualizer.groupingSize == 0);
        groupingMenu.addSeparator();
        groupingMenu.addItem (301, "Every 2 channels", true, visualizer.groupingSize == 2);
        groupingMenu.addItem (302, "Every 4 channels", true, visualizer.groupingSize == 4);
        groupingMenu.addItem (303, "Every 6 channels", true, visualizer.groupingSize == 6);
        groupingMenu.addItem (304, "Every 8 channels", true, visualizer.groupingSize == 8);
        groupingMenu.addItem (305, "Every 10 channels", true, visualizer.groupingSize == 10);
        
        m.addSubMenu ("Grouping", groupingMenu);
    }
    else if (i == 2) {
        for (int idx = 0; idx < (int)recordings.size(); ++idx) {
            m.addItem (200 + idx, recordings[idx]->fileName, true, idx == selectedRecordingIdx);
        }
        if (recordings.empty()) m.addItem (0, "No Recordings Loaded", false);
    }
    else if (i == 3) {
        m.addItem (5004, "New Card...");
        m.addItem (5002, "Save Graph...", ! builderGraph_.getNodes().empty());
        m.addItem (5003, "Open Graph...");
        m.addSeparator();
        m.addItem (5001, "Empty");
    }
    else if (i == 4) {
        m.addItem (4010, "Reopen Closed Tab", browserTabs.canReopenClosedTab());
        m.addSeparator();
        juce::PopupMenu layoutMenu;
        const auto lay = browserTabs.getLayoutMode();
        layoutMenu.addItem (4001, "Alone", true, lay == MainComponent::BrowserStyleTabBar::LayoutMode::alone);
        layoutMenu.addItem (4002, "Split", browserTabs.getNumTabs() >= 2, lay == MainComponent::BrowserStyleTabBar::LayoutMode::splitTwo);
        layoutMenu.addItem (4003, "Quadri", browserTabs.getNumTabs() >= 4, lay == MainComponent::BrowserStyleTabBar::LayoutMode::quadFour);
        m.addSubMenu ("Layout", layoutMenu);
    }
    return m; 
}

void MainComponent::menuItemSelected (int i, int) 
{ 
    if (i == 1) loadCsvFile(); 
    else if (i == 9) loadXdfFile();
    else if (i == 2) loadEeglabFile();
    else if (i == 23) loadFdtFile();
    else if (i == 3) loadBrainVisionFile();
    else if (i == 4) loadEdfBdfFile();
    else if (i == 8) loadHdf5File();
    else if (i == 6) exportProcessedFile();
    else if (i == 7) exportHdf5File(false);
    else if (i == 17) exportHdf5File(true);
    else if (i == 21) savePresetFile();
    else if (i == 22) loadPresetFile();
    else if (i == 5) deleteRecording(selectedRecordingIdx);
    else if (i >= 10 && i <= 20) {
        visualizer.gridStyle = i - 10;
        visualizer.repaint();
    }
    else if (i >= 300 && i <= 305) {
        if (i == 300) visualizer.groupingSize = 0;
        else visualizer.groupingSize = (i - 300) * 2;
        
        // Mettre à jour les limites du scrollbar vertical car le nombre de "slots" effectifs change
        if (!visualizer.channels.empty()) {
            int numGaps = visualizer.groupingSize > 0 ? (int)(visualizer.channels.size() - 1) / visualizer.groupingSize : 0;
            visualizer.vScrollBar.setRangeLimits(0.0, (double)visualizer.channels.size() + (double)numGaps * 1.5);
        }
        visualizer.repaint();
    }
    else if (i >= 200 && i < 200 + (int)recordings.size()) {
        selectRecording(i - 200);
    }
    else if (i == 4010) {
        browserTabs.reopenLastClosedTab();
        resized();
    }
    else if (i == 4001) {
        browserTabs.setLayoutMode (MainComponent::BrowserStyleTabBar::LayoutMode::alone);
        resized();
    }
    else if (i == 4002) {
        browserTabs.setLayoutMode (MainComponent::BrowserStyleTabBar::LayoutMode::splitTwo);
        resized();
    }
    else if (i == 4003) {
        browserTabs.setLayoutMode (MainComponent::BrowserStyleTabBar::LayoutMode::quadFour);
        resized();
    }
    else if (i == 101) {
        auto* w = new PreferencesWindow(
            getPanSensitivityFactor(),
            getPanButtonSensitivityFactor(),
            getZoomWheelSensitivityPercent(),
            getZoomButtonFactorPercent(),
            getPipelineStripEnabled(),
            [this](int value) { setPanSensitivityFactor(value); },
            [this](int value) { setPanButtonSensitivityFactor(value); },
            [this](int value) { setZoomWheelSensitivityPercent(value); },
            [this](int value) { setZoomButtonFactorPercent(value); },
            [this](bool showBar) { setPipelineStripEnabled(showBar); resized(); });
        w->onClose = [this, w]() {
            juce::MessageManager::callAsync([this, w]() { preferenceWindows.removeObject(w); });
        };
        preferenceWindows.add(w);
    }
    else if (i == 5004)
        promptNewUserCard();
    else if (i == 5002)
        saveBuilderGraphFile();
    else if (i == 5003)
        loadBuilderGraphFile();
    else if (i == 5001) {
        pushBuilderCanvasStateForUndo();
        builderGraph_.clearAllNodes();
        builderCanvas.repaint();
    }
    else if (i == 100) juce::JUCEApplication::getInstance()->systemRequestedQuit();
}

void MainComponent::setPanSensitivityFactor(int level)
{
    panSensitivityFactor_ = juce::jlimit(1, 16, level);  // 1 = faible, 16 = forte
}

void MainComponent::setPanButtonSensitivityFactor(int level)
{
    panButtonSensitivityFactor_ = juce::jlimit(1, 16, level);  // 1 = faible, 16 = forte (bouton pan barre secondaire)
}

void MainComponent::setZoomWheelSensitivityPercent(int percent)
{
    zoomWheelSensitivityPercent_ = juce::jlimit(1, 25, percent);
}

void MainComponent::setZoomButtonFactorPercent(int percent)
{
    zoomButtonFactorPercent_ = juce::jlimit(10, 50, percent);
}

void MainComponent::setPipelineStripEnabled(bool enabled)
{
    pipelineStripEnabled_ = enabled;
}

void MainComponent::setBandB2ThresholdMode(Recording::BandB2ThresholdMode mode)
{
    if (bandB2ThresholdMode_ != mode)
    {
        bandB2ThresholdMode_ = mode;
        if (selectedRecordingIdx >= 0 && selectedRecordingIdx < (int)recordings.size())
            runBackgroundProcessing();
    }
}

bool MainComponent::canvasStateEquals(const CanvasState& a, const CanvasState& b)
{
    if (a.selectedRecordingIdx != b.selectedRecordingIdx) return false;
    if (a.positions != b.positions) return false;
    if (a.inputSources != b.inputSources) return false;
    if (a.appliedToolsByRecording.size() != b.appliedToolsByRecording.size()) return false;
    for (const auto& p : a.appliedToolsByRecording) {
        auto it = b.appliedToolsByRecording.find(p.first);
        if (it == b.appliedToolsByRecording.end()) return false;
        const auto& va = p.second;
        const auto& vb = it->second;
        if (va.size() != vb.size()) return false;
        for (size_t i = 0; i < va.size(); ++i) {
            if (va[i].name != vb[i].name || va[i].value != vb[i].value ||
                va[i].filterType != vb[i].filterType || va[i].order != vb[i].order ||
                va[i].q != vb[i].q || va[i].gain != vb[i].gain || va[i].slope != vb[i].slope)
                return false;
        }
    }
    return true;
}

void MainComponent::pushCanvasStateForUndo()
{
    CanvasState s;
    s.positions = toolPositionsOnCanvas;
    s.inputSources = toolInputSourceByRecording_;
    s.selectedRecordingIdx = selectedRecordingIdx;
    for (size_t i = 0; i < recordings.size(); ++i)
        s.appliedToolsByRecording[(int)i] = recordings[i]->appliedTools;
    // Éviter de pousser un état identique au sommet de la pile (doublons = un seul undo effectif)
    if (!undoCanvasStack_.empty() && canvasStateEquals(s, undoCanvasStack_.back()))
        return;
    if (undoCanvasStack_.size() >= kMaxUndoSteps)
        undoCanvasStack_.erase(undoCanvasStack_.begin());
    undoCanvasStack_.push_back(std::move(s));
    redoCanvasStack_.clear();
}

void MainComponent::undoCanvas()
{
    if (undoCanvasStack_.empty()) return;
    CanvasState current;
    current.positions = toolPositionsOnCanvas;
    current.inputSources = toolInputSourceByRecording_;
    current.selectedRecordingIdx = selectedRecordingIdx;
    for (size_t i = 0; i < recordings.size(); ++i)
        current.appliedToolsByRecording[(int)i] = recordings[i]->appliedTools;
    redoCanvasStack_.push_back(std::move(current));
    CanvasState& prev = undoCanvasStack_.back();
    toolPositionsOnCanvas = prev.positions;
    toolInputSourceByRecording_ = prev.inputSources;
    selectedRecordingIdx = prev.selectedRecordingIdx;
    for (const auto& p : prev.appliedToolsByRecording) {
        int recIdx = p.first;
        if (recIdx < 0 || recIdx >= (int)recordings.size()) continue;
        recordings[recIdx]->appliedTools = p.second;
        size_t count = p.second.size();
        auto it = toolPositionsOnCanvas.begin();
        while (it != toolPositionsOnCanvas.end()) {
            if (it->first.first == recIdx && it->first.second >= (int)count)
                it = toolPositionsOnCanvas.erase(it);
            else
                ++it;
        }
        if (toolInputSourceByRecording_.count(recIdx) && toolInputSourceByRecording_[recIdx].size() != count)
            toolInputSourceByRecording_[recIdx].resize(count);
    }
    undoCanvasStack_.pop_back();
    processingStrip.refreshFromCurrentRecording();
    repaintBothHomeCanvases();
    secondaryToolBar.repaint();
    updateVisualizerProcessing();
}

void MainComponent::redoCanvas()
{
    if (redoCanvasStack_.empty()) return;
    CanvasState current;
    current.positions = toolPositionsOnCanvas;
    current.inputSources = toolInputSourceByRecording_;
    current.selectedRecordingIdx = selectedRecordingIdx;
    for (size_t i = 0; i < recordings.size(); ++i)
        current.appliedToolsByRecording[(int)i] = recordings[i]->appliedTools;
    undoCanvasStack_.push_back(std::move(current));
    CanvasState& next = redoCanvasStack_.back();
    toolPositionsOnCanvas = next.positions;
    toolInputSourceByRecording_ = next.inputSources;
    selectedRecordingIdx = next.selectedRecordingIdx;
    for (const auto& p : next.appliedToolsByRecording) {
        int recIdx = p.first;
        if (recIdx < 0 || recIdx >= (int)recordings.size()) continue;
        recordings[recIdx]->appliedTools = p.second;
        size_t count = p.second.size();
        if (toolInputSourceByRecording_.count(recIdx) && toolInputSourceByRecording_[recIdx].size() != count)
            toolInputSourceByRecording_[recIdx].resize(count);
    }
    redoCanvasStack_.pop_back();
    processingStrip.refreshFromCurrentRecording();
    repaintBothHomeCanvases();
    secondaryToolBar.repaint();
    updateVisualizerProcessing();
}

bool MainComponent::canUndoCanvas() const
{
    return !undoCanvasStack_.empty();
}

bool MainComponent::canRedoCanvas() const
{
    return !redoCanvasStack_.empty();
}

bool MainComponent::builderGraphStateEquals (const BuilderGraphState& a, const BuilderGraphState& b)
{
    const auto& na = a.graph.nodes;
    const auto& nb = b.graph.nodes;
    if (na.size() != nb.size())
        return false;
    for (size_t i = 0; i < na.size(); ++i)
    {
        const auto& x = na[i];
        const auto& y = nb[i];
        if (x.id != y.id || x.kind != y.kind || x.position != y.position || x.title != y.title
            || x.recordingIndex != y.recordingIndex || x.builtinId != y.builtinId
            || x.inputFromNodeId != y.inputFromNodeId || x.secondInputFromNodeId != y.secondInputFromNodeId
            || x.sbuilderPath != y.sbuilderPath
            || x.collapsed != y.collapsed)
            return false;
        const auto& tx = x.toolInstance;
        const auto& ty = y.toolInstance;
        if (tx.name != ty.name || tx.value != ty.value || tx.filterType != ty.filterType
            || tx.order != ty.order || tx.q != ty.q)
            return false;
    }
    return a.graph.nextNodeId == b.graph.nextNodeId;
}

void MainComponent::pushBuilderCanvasStateForUndo()
{
    BuilderGraphState s;
    s.graph = builderGraph_.capture();
    if (! undoBuilderCanvasStack_.empty() && builderGraphStateEquals (s, undoBuilderCanvasStack_.back()))
        return;
    if (undoBuilderCanvasStack_.size() >= kMaxUndoSteps)
        undoBuilderCanvasStack_.erase (undoBuilderCanvasStack_.begin());
    undoBuilderCanvasStack_.push_back (std::move (s));
    redoBuilderCanvasStack_.clear();
    ++builderGraphRevision_;
}

void MainComponent::undoBuilderCanvas()
{
    if (undoBuilderCanvasStack_.empty())
        return;
    BuilderGraphState current;
    current.graph = builderGraph_.capture();
    redoBuilderCanvasStack_.push_back (std::move (current));
    builderGraph_.restore (undoBuilderCanvasStack_.back().graph);
    undoBuilderCanvasStack_.pop_back();
    builderCanvas.repaint();
    secondaryToolBar.repaint();
}

void MainComponent::redoBuilderCanvas()
{
    if (redoBuilderCanvasStack_.empty())
        return;
    BuilderGraphState current;
    current.graph = builderGraph_.capture();
    undoBuilderCanvasStack_.push_back (std::move (current));
    builderGraph_.restore (redoBuilderCanvasStack_.back().graph);
    redoBuilderCanvasStack_.pop_back();
    builderCanvas.repaint();
    secondaryToolBar.repaint();
}

bool MainComponent::canUndoBuilderCanvas() const
{
    return ! undoBuilderCanvasStack_.empty();
}

bool MainComponent::canRedoBuilderCanvas() const
{
    return ! redoBuilderCanvasStack_.empty();
}

const std::vector<std::vector<Recording::Channel>>* MainComponent::getBuilderPipelineStages (int recIdx) const
{
    if (const auto* result = getBuilderRecordingResult (recIdx))
        return &result->stages;
    return nullptr;
}

const MainComponent::BuilderRecordingResult* MainComponent::getBuilderRecordingResult (int recIdx) const
{
    auto it = builderResultsByRec_.find (recIdx);
    return (it != builderResultsByRec_.end()) ? &it->second : nullptr;
}

const std::vector<Recording::Channel>* MainComponent::getBuilderOutputChannels (int recIdx) const
{
    if (const auto* result = getBuilderRecordingResult (recIdx))
        return result->outputChannels.empty() ? nullptr : &result->outputChannels;
    return nullptr;
}

const std::vector<Recording::Marker>& MainComponent::builderMarkersForRecording (const int recIdx) const
{
    static const std::vector<Recording::Marker> kEmpty;
    if (recIdx < 0 || recIdx >= (int) recordings.size())
        return kEmpty;

    if (const auto* result = getBuilderRecordingResult (recIdx))
        if (! result->pipelineMarkers.empty())
            return result->pipelineMarkers;

    const auto* rec = recordings[(size_t) recIdx].get();
    return rec != nullptr ? rec->markers : kEmpty;
}

std::vector<Recording::Marker> MainComponent::builderMarkersUpstreamOfTool (const int toolNodeId) const
{
    const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (toolNodeId);
    if (recIdx < 0 || recIdx >= (int) recordings.size())
        return {};

    const auto* rec = recordings[(size_t) recIdx].get();
    if (rec == nullptr)
        return {};

    std::vector<Recording::Marker> markers = rec->markers;
    const double sampleRate = rec->sampleRate;
    const double totalDurationSec = rec->totalDuration > 0.0 ? rec->totalDuration
                                 : (rec->sampleRate > 0.0 && rec->totalSamples > 0
                                        ? (double) rec->totalSamples / rec->sampleRate
                                        : 0.0);

    const int eegId = builderGraph_.findEegNodeIdUpstream (toolNodeId);
    if (eegId < 0)
        return markers;

    for (const int nodeId : builderGraph_.getToolChainFromEegNode (eegId))
    {
        if (nodeId == toolNodeId)
            break;

        const auto* n = builderGraph_.findNode (nodeId);
        if (n == nullptr || n->bypassed)
            continue;

        if (BuilderGraph::isEventsReadToolNode (*n))
        {
            const bool hasForcedPath = n->externalMarkerFilePath.isNotEmpty();
            const juce::File forcedFile (n->externalMarkerFilePath);
            if (hasForcedPath && forcedFile.existsAsFile())
            {
                auto ev = EventsImporter::importExternalMarkerFile (forcedFile, sampleRate, totalDurationSec);
                if (ev.ok() && ! ev.markers.empty())
                    markers = ev.markers;
            }
            else if (! hasForcedPath && rec->sourceFilePath.isNotEmpty())
            {
                const juce::File src (rec->sourceFilePath);
                auto ev = EventsImporter::importFromEegCompanionFile (src, sampleRate, totalDurationSec);
                if (ev.ok() && ! ev.markers.empty())
                    markers = ev.markers;
            }
        }
        else if (BuilderGraph::isEventMapperToolNode (*n))
        {
            const auto rules = EventMapper::parseRulesJson (n->eventMapperRulesJson);
            markers = EventMapper::applyMapping (
                markers, rules, n->eventMapperKeepUnmapped, n->eventMapperBrainVisionTrim);
        }
        else if (BuilderGraph::isLatencyShifterToolNode (*n))
        {
            markers = LatencyShifter::applyShift (
                markers,
                BuilderGraphLatencyShifter::targetLabel (*n),
                BuilderGraphLatencyShifter::offsetMs (*n),
                sampleRate,
                totalDurationSec);
        }
        else if (BuilderGraph::isBehavioralLinkerToolNode (*n))
        {
            const auto cfg = BuilderGraphBehavioralLinker::ruleConfig (*n);
            auto linked = BehavioralLinker::applySequenceRule (markers, cfg, totalDurationSec);
            if (linked.ok())
                markers = std::move (linked.markers);
        }
    }

    return markers;
}

void MainComponent::onRecordingMarkersSourceChanged (const int recordingIndex)
{
    builderGraph_.invalidateEventMapperSanityForRecording (recordingIndex);

    if (auto it = builderResultsByRec_.find (recordingIndex); it != builderResultsByRec_.end())
        it->second.pipelineMarkers.clear();

    refreshBuilderMonitorPlots();
    builderCanvas.repaint();
}

int MainComponent::getToolInputSource(int recIdx, int toolIdx) const
{
    if (recIdx < 0 || recIdx >= (int)recordings.size()) return -2;
    const int n = (int)recordings[recIdx]->appliedTools.size();
    if (toolIdx < 0 || toolIdx >= n) return -2;
    auto it = toolInputSourceByRecording_.find(recIdx);
    if (it == toolInputSourceByRecording_.end() || (int)it->second.size() != n)
        return (toolIdx == 0) ? -1 : (toolIdx - 1);  // défaut : chaîne linéaire
    return it->second[toolIdx];
}

void MainComponent::setToolInputSource(int recIdx, int toolIdx, int source)
{
    if (recIdx < 0 || recIdx >= (int)recordings.size()) return;
    auto& rec = *recordings[recIdx];
    int n = (int)rec.appliedTools.size();
    if (toolIdx < 0 || toolIdx >= n) return;
    auto& vec = toolInputSourceByRecording_[recIdx];
    if ((int)vec.size() != n) {
        vec.resize(n);
        for (int j = 0; j < n; ++j) vec[j] = (j == 0) ? -1 : (j - 1);
    }
    vec[toolIdx] = source;
    auto key = std::make_pair(recIdx, toolIdx);
    if (source >= -1)
        connectionTimeByRecAndTool_[key] = juce::Time::getMillisecondCounterHiRes() * 0.001;
    else
        connectionTimeByRecAndTool_.erase(key);
    // Pipeline linéaire : une sortie ne peut alimenter qu'une seule entrée.
    if (source == -1) {
        for (int k = 0; k < n; ++k)
            if (k != toolIdx && vec[k] == -1) vec[k] = -2;
    } else if (source >= 0) {
        for (int k = 0; k < n; ++k)
            if (k != toolIdx && vec[k] == source) vec[k] = -2;
    }
}

double MainComponent::getInConnectionTime(int recIdx, int toolIdx) const
{
    auto it = connectionTimeByRecAndTool_.find({recIdx, toolIdx});
    return (it != connectionTimeByRecAndTool_.end()) ? it->second : -1.0;
}

const std::vector<std::vector<Recording::Channel>>* MainComponent::getPipelineStages(int recIdx) const
{
    auto it = pipelineStagesByRec_.find(recIdx);
    return (it != pipelineStagesByRec_.end()) ? &it->second : nullptr;
}

std::vector<int> MainComponent::getEffectiveToolOrder(int recIdx) const
{
    std::vector<int> order;
    if (recIdx < 0 || recIdx >= (int)recordings.size()) return order;
    const int n = (int)recordings[recIdx]->appliedTools.size();
    if (n == 0) return order;
    int j = -1;
    for (int k = 0; k < n; ++k)
        if (getToolInputSource(recIdx, k) == -1) { j = k; break; }
    if (j < 0) return order;
    order.push_back(j);
    while (true) {
        int next = -1;
        for (int k = 0; k < n; ++k)
            if (getToolInputSource(recIdx, k) == j) { next = k; break; }
        if (next < 0) break;
        order.push_back(next);
        j = next;
    }
    return order;
}

int MainComponent::getEffectiveToolCount(int recIdx) const
{
    return (int)getEffectiveToolOrder(recIdx).size();
}

void MainComponent::ensureToolInputSourceSize(int recIdx)
{
    if (recIdx < 0 || recIdx >= (int)recordings.size()) return;
    int n = (int)recordings[recIdx]->appliedTools.size();
    auto& vec = toolInputSourceByRecording_[recIdx];
    int oldSize = (int)vec.size();
    if (oldSize >= n) return;
    vec.resize(n);
    for (int j = oldSize; j < n; ++j)
        vec[j] = (j == 0) ? -1 : (j - 1);
}

void MainComponent::openToolWindowForIndex(int recIdx, int toolIdx)
{
    if (recIdx < 0 || recIdx >= (int)recordings.size()) return;
    auto& rec = *recordings[recIdx];
    if (toolIdx < 0 || toolIdx >= (int)rec.appliedTools.size()) return;
    const juce::String name = rec.appliedTools[toolIdx].name;
    Recording::ToolInstance& tool = rec.appliedTools[toolIdx];

    if (name == "NOTCH") {
        auto* newWindow = new NotchWindow(name, recordings[recIdx].get());
        if (auto* content = dynamic_cast<NotchWindow::ContentComponent*>(newWindow->getContentComponent())) {
            content->setNotchToolIndex(toolIdx);
            content->setRecording(recordings[recIdx].get());
        }
        newWindow->onParameterChanged = [this, newWindow]() {
            if (selectedRecordingIdx >= 0) updateVisualizerProcessing();
            // BAND-MB active band -> topo follows (BandPower)
            if (auto* bandContent = dynamic_cast<BandB1Window::ContentComponent*>(newWindow->getContentComponent()))
            {
                const float low = bandContent->getBandFreqLow();
                const float high = bandContent->getBandFreqHigh();
                for (auto* topoWin : testWindows)
                    if (auto* topoContent = dynamic_cast<TestWindow::ContentComponent*>(topoWin->getContentComponent()))
                        topoContent->setActiveBand(low, high);
            }
        };
        newWindow->onClose = [this, newWindow]() {
            juce::MessageManager::callAsync([this, newWindow]() { notchWindows.removeObject(newWindow); });
        };
        notchWindows.add(newWindow);
    } else if (name == "BAND B1" || name == "BAND B2") {
        auto* newWindow = new BandB1Window(name, recordings[recIdx].get());
        if (auto* content = dynamic_cast<BandB1Window::ContentComponent*>(newWindow->getContentComponent())) {
            content->setBandB1ToolIndex(toolIdx);
            auto* rec = recordings[recIdx].get();
            content->setRecording(rec);
            if (!rec->fftFreqs.empty() && !rec->originalFftDataDb.empty())
                content->setPsdIn(rec->fftFreqs, rec->originalFftDataDb);
            if (!rec->fftFreqs.empty() && !rec->fftDataDb.empty())
                content->setPsdOut(rec->fftFreqs, rec->fftDataDb);
            updateBandB2ZScorePsd(rec, content);
        }
        newWindow->onParameterChanged = [this]() { if (selectedRecordingIdx >= 0) updateVisualizerProcessing(); };
        newWindow->onBandListChanged = [this]() { processingStrip.refreshFromCurrentRecording(); };
        if (name == "BAND B2")
        {
            newWindow->getBandB2ThresholdMode = [this]() { return getBandB2ThresholdMode(); };
            newWindow->onBandB2ThresholdModeChanged = [this](Recording::BandB2ThresholdMode m) {
                setBandB2ThresholdMode(m);
                if (selectedRecordingIdx >= 0) updateVisualizerProcessing();
            };
            newWindow->getBandB2ThresholdPercent = [this](int toolIndex) -> float {
                if (selectedRecordingIdx < 0 || selectedRecordingIdx >= (int)recordings.size()) return -1.0f;
                Recording* rec = recordings[selectedRecordingIdx].get();
                if (!rec || toolIndex < 0 || toolIndex >= (int)rec->appliedTools.size()) return -1.0f;
                if (rec->fftFreqs.empty() || rec->fftDataDb.empty() || rec->fftFreqs.size() != rec->fftDataDb.size()) return -1.0f;
                const float minF = 0.5f, maxF = 80.0f;
                double totalPower = 0.0;
                for (size_t i = 0; i < rec->fftFreqs.size(); ++i)
                    if (rec->fftFreqs[i] >= minF && rec->fftFreqs[i] <= maxF)
                        totalPower += std::pow(10.0, (double)rec->fftDataDb[i] * 0.1);
                if (totalPower <= 0.0) return -1.0f;
                const float thresholdDb = rec->appliedTools[toolIndex].thresholdDb;
                double thresholdPower = std::pow(10.0, (double)thresholdDb * 0.1);
                return (float)(100.0 * thresholdPower / totalPower);
            };
            newWindow->onBandB2ThresholdPercentChanged = [this](int toolIndex, float percent) {
                if (selectedRecordingIdx < 0 || selectedRecordingIdx >= (int)recordings.size()) return;
                Recording* rec = recordings[selectedRecordingIdx].get();
                if (!rec || toolIndex < 0 || toolIndex >= (int)rec->appliedTools.size()) return;
                if (rec->fftFreqs.empty() || rec->fftDataDb.empty() || rec->fftFreqs.size() != rec->fftDataDb.size()) return;
                const float minF = 0.5f, maxF = 80.0f;
                double totalPower = 0.0;
                for (size_t i = 0; i < rec->fftFreqs.size(); ++i)
                    if (rec->fftFreqs[i] >= minF && rec->fftFreqs[i] <= maxF)
                        totalPower += std::pow(10.0, (double)rec->fftDataDb[i] * 0.1);
                if (totalPower <= 0.0) return;
                double thresholdPower = (double)(juce::jlimit(0.0f, 100.0f, percent) / 100.0f) * totalPower;
                float dB = (thresholdPower > 1e-30) ? (float)(10.0 * std::log10(thresholdPower)) : -70.0f;
                rec->appliedTools[toolIndex].thresholdDb = juce::jlimit(-68.0f, 96.0f, dB);  // plafond aligné avec BandB1Window kThresholdDbMax
                if (selectedRecordingIdx >= 0) updateVisualizerProcessing();
            };
            newWindow->onPsdBaselineChanged = [this, newWindow](double startSec, double endSec) {
                if (selectedRecordingIdx < 0 || selectedRecordingIdx >= (int)recordings.size()) return;
                Recording* rec = recordings[selectedRecordingIdx].get();
                if (!rec) return;
                rec->psdBaselineStartSec = startSec;
                rec->psdBaselineEndSec = endSec;
                auto* content = dynamic_cast<BandB1Window::ContentComponent*>(newWindow->getContentComponent());
                if (content) { updateBandB2ZScorePsd(rec, content); content->repaint(); }
            };
        }
        newWindow->onClose = [this, newWindow]() {
            juce::MessageManager::callAsync([this, newWindow]() { bandB1Windows.removeObject(newWindow); });
        };
        bandB1Windows.add(newWindow);
    } else if (name == "LOW PASS" || name == "HIGH PASS" || name == "FILTER PRO") {
        auto* newWindow = new FilterParametersWindow(name);
        if (auto* content = dynamic_cast<FilterParametersWindow::ContentComponent*>(newWindow->getContentComponent())) {
            content->setRecording(recordings[recIdx].get());
            content->settings.filterCutoff = (float)tool.value;
            content->settings.filterOrder = tool.order;
            content->settings.filterQ = tool.q;
            content->settings.filterGain = tool.gain;
            content->settings.filterSlope = tool.slope;
            if (name == "FILTER PRO")
                content->typeSelector.setText(tool.filterType, juce::dontSendNotification);
            content->rightPanel.orderSlider.setValue(tool.order, juce::dontSendNotification);
            content->rightPanel.qSlider.setValue(tool.q, juce::dontSendNotification);
            content->rightPanel.slopeSlider.setValue(tool.slope, juce::dontSendNotification);
        }
        newWindow->onParameterChanged = [this, name, newWindow, toolIdx]() {
            if (selectedRecordingIdx >= 0 && toolIdx < (int)recordings[selectedRecordingIdx]->appliedTools.size()) {
                pushCanvasStateForUndo();
                auto& r = *recordings[selectedRecordingIdx];
                auto& t = r.appliedTools[toolIdx];
                if (auto* content = dynamic_cast<FilterParametersWindow::ContentComponent*>(newWindow->getContentComponent())) {
                    t.filterType = (name == "FILTER PRO") ? content->typeSelector.getText() : name;
                    t.order = content->settings.filterOrder;
                    t.q = content->settings.filterQ;
                    t.gain = content->settings.filterGain;
                    t.slope = content->settings.filterSlope;
                    t.value = content->settings.filterCutoff;
                }
                updateVisualizerProcessing();
            }
        };
        newWindow->onClose = [this, newWindow]() {
            juce::MessageManager::callAsync([this, newWindow]() { filterWindows.removeObject(newWindow); });
        };
        filterWindows.add(newWindow);
    } else if (name == "RE-REF") {
        auto* newWindow = new ReRefWindow(name, recordings[recIdx].get());
        if (auto* content = dynamic_cast<ReRefWindow::ContentComponent*>(newWindow->getContentComponent()))
        {
            content->setRecording(recordings[recIdx].get());
            content->setToolIndex(toolIdx);
        }
        newWindow->onParameterChanged = [this]() { if (selectedRecordingIdx >= 0) updateVisualizerProcessing(); };
        newWindow->onTopoBandSelected = [this](float lowHz, float highHz) {
            for (auto* topoWin : testWindows)
                if (auto* topoContent = dynamic_cast<TestWindow::ContentComponent*>(topoWin->getContentComponent()))
                    topoContent->setActiveBand(lowHz, highHz);
        };
        newWindow->onLinesToggled = [this](bool show) {
            for (auto* topoWin : testWindows)
                if (auto* topoContent = dynamic_cast<TestWindow::ContentComponent*>(topoWin->getContentComponent()))
                    topoContent->setShowContaminationLinesAfter(show);
        };
        newWindow->onDeltaHeadToggled = [this](bool show) {
            for (auto* topoWin : testWindows)
                if (auto* topoContent = dynamic_cast<TestWindow::ContentComponent*>(topoWin->getContentComponent()))
                    topoContent->setShowDeltaHead(show);
        };
        newWindow->onVisualBypassChanged = [this, recIdx, toolIdx](bool enabled) {
            toolVisualBypassByRecAndTool_[{ recIdx, toolIdx }] = enabled;
            if (recIdx >= 0 && recIdx < (int)recordings.size())
                recordings[recIdx]->reRefBypass = enabled;
            if (selectedRecordingIdx >= 0) updateVisualizerProcessing();
        };
        newWindow->onClose = [this, newWindow]() {
            juce::MessageManager::callAsync([this, newWindow]() { reRefWindows.removeObject(newWindow); });
        };
        reRefWindows.add(newWindow);
    } else if (name == "2D MAP") {
        auto* newWindow = new Map2DWindow(name, recordings[recIdx].get());
        newWindow->onClose = [this, newWindow]() {
            juce::MessageManager::callAsync([this, newWindow]() { map2DWindows.removeObject(newWindow); });
        };
        map2DWindows.add(newWindow);
    } else if (name == "TOPOMAP") {
        auto* newWindow = new TopomapWindow(name, recordings[recIdx].get());
        newWindow->onClose = [this, newWindow]() {
            juce::MessageManager::callAsync([this, newWindow]() { topomapWindows.removeObject(newWindow); });
        };
        topomapWindows.add(newWindow);
    } else if (name == "R1 REJECT") {
        auto* newWindow = new R1RejectWindow(name, recordings[recIdx].get());
        newWindow->onClose = [this, newWindow]() {
            juce::MessageManager::callAsync([this, newWindow]() { r1RejectWindows.removeObject(newWindow); });
        };
        r1RejectWindows.add(newWindow);
    } else if (name == "NEURICA") {
        auto* newWindow = new ICAWindow(name, recordings[recIdx].get());
        newWindow->onIcaRunComplete = [this]() { updateVisualizerProcessing(); };
        newWindow->onClose = [this, newWindow]() {
            juce::MessageManager::callAsync([this, newWindow]() { icaWindows.removeObject(newWindow); });
        };
        icaWindows.add(newWindow);
    } else if (name == "SIGNAL PROCESSOR") {
        auto* newWindow = new SignalProcessorWindow(name, recordings[recIdx].get());
        newWindow->onParameterChanged = [this]() { if (selectedRecordingIdx >= 0) updateVisualizerProcessing(); };
        newWindow->onClose = [this, newWindow]() {
            juce::MessageManager::callAsync([this, newWindow]() { signalProcessorWindows.removeObject(newWindow); });
        };
        signalProcessorWindows.add(newWindow);
    } else if (name == "SENSOR HEALTH CHECK") {
        auto* newWindow = new SensorHealthCheckWindow(name, recordings[recIdx].get());
        newWindow->onParameterChanged = [this]() { if (selectedRecordingIdx >= 0) updateVisualizerProcessing(); };
        newWindow->onClose = [this, newWindow]() {
            juce::MessageManager::callAsync([this, newWindow]() { sensorHealthCheckWindows.removeObject(newWindow); });
        };
        sensorHealthCheckWindows.add(newWindow);
    } else if (name == "STATSS") {
        auto* newWindow = new StatsWindow(name, recordings[recIdx].get());
        newWindow->onClose = [this, newWindow]() {
            juce::MessageManager::callAsync([this, newWindow]() { statssWindows.removeObject(newWindow); });
        };
        statssWindows.add(newWindow);
    } else if (name == "TEMPLATE") {
        auto* newWindow = new TemplateWindow(name, recordings[recIdx].get());
        newWindow->onClose = [this, newWindow]() {
            juce::MessageManager::callAsync([this, newWindow]() { templateWindows.removeObject(newWindow); });
        };
        templateWindows.add(newWindow);
    } else if (name == "Exponent") {
        auto* newWindow = new TestWindow(name, recordings[recIdx].get());
        // Click electrode -> set PSD reference channel
        newWindow->setOnElectrodeClicked([this](int channelIndex) {
            if (selectedRecordingIdx < 0 || selectedRecordingIdx >= (int)recordings.size()) return;
            Recording* rec = recordings[selectedRecordingIdx].get();
            if (!rec) return;
            rec->psdReferenceChannelIndex = channelIndex;

            auto computeSpec = [](const std::vector<Recording::Channel>& chs, double sr, int fftSize, int refIdx) -> std::vector<float> {
                if (chs.empty()) return {};
                if (refIdx >= 0 && refIdx < (int)chs.size())
                    return SignalProcessor::calculateFFT(chs[(size_t)refIdx].samples, sr, fftSize);
                // fallback: average across non-excluded channels
                std::vector<float> avg;
                int activeCount = 0;
                for (int i = 0; i < (int)chs.size(); ++i)
                {
                    if (chs[(size_t)i].excluded) continue;
                    auto spec = SignalProcessor::calculateFFT(chs[(size_t)i].samples, sr, fftSize);
                    if (spec.empty()) continue;
                    if (avg.empty()) avg = spec;
                    else for (size_t f = 0; f < spec.size() && f < avg.size(); ++f) avg[f] += spec[f];
                    ++activeCount;
                }
                if (activeCount > 1 && !avg.empty())
                    for (auto& v : avg) v /= (float)activeCount;
                return avg;
            };

            const int fftSize = 4096;
            rec->originalFftDataDb = computeSpec(rec->originalChannels, rec->sampleRate, fftSize, rec->psdReferenceChannelIndex);
            rec->fftDataDb = computeSpec(rec->channels, rec->sampleRate, fftSize, rec->psdReferenceChannelIndex);

            if (!rec->originalFftDataDb.empty())
            {
                rec->fftFreqs.resize(rec->originalFftDataDb.size());
                for (size_t f = 0; f < rec->fftFreqs.size(); ++f)
                    rec->fftFreqs[f] = (float)f * (float)rec->sampleRate / (float)fftSize;
            }

            for (auto* win : bandB1Windows)
            {
                if (auto* content = dynamic_cast<BandB1Window::ContentComponent*>(win->getContentComponent()))
                {
                    if (!rec->fftFreqs.empty() && !rec->originalFftDataDb.empty())
                        content->setPsdIn(rec->fftFreqs, rec->originalFftDataDb);
                    if (!rec->fftFreqs.empty() && !rec->fftDataDb.empty())
                        content->setPsdOut(rec->fftFreqs, rec->fftDataDb);
                    updateBandB2ZScorePsd(rec, content);
                    content->repaint();
                }
            }

            // Re-run processing so OUT spectrum stays consistent with tools
            updateVisualizerProcessing();
        });
        newWindow->onClose = [this, newWindow]() {
            juce::MessageManager::callAsync([this, newWindow]() { testWindows.removeObject(newWindow); });
        };
        testWindows.add(newWindow);
    } else if (name == "Kestrel") {
        auto* newWindow = new KestrelWindow(name, recordings[recIdx].get());
        newWindow->onClose = [this, newWindow]() {
            juce::MessageManager::callAsync([this, newWindow]() { kestrelWindows.removeObject(newWindow); });
        };
        kestrelWindows.add(newWindow);
    } else if (name == "EEGNET") {
        auto* newWindow = new TemplateWindow(name, recordings[recIdx].get());
        newWindow->onClose = [this, newWindow]() {
            juce::MessageManager::callAsync([this, newWindow]() { templateWindows.removeObject(newWindow); });
        };
        templateWindows.add(newWindow);
    } else if (name == "KNOB") {
        auto* newWindow = new KnobWindow();
        newWindow->onClose = [this, newWindow]() {
            juce::MessageManager::callAsync([this, newWindow]() { knobWindows.removeObject(newWindow); });
        };
        knobWindows.add(newWindow);
    } else if (name == NaiveBayesQdaTool::displayName()) {
        auto* newWindow = new NaiveBayesQdaWindow(name, recordings[recIdx].get());
        newWindow->onClose = [this, newWindow]() {
            juce::MessageManager::callAsync([this, newWindow]() { naiveBayesQdaWindows.removeObject(newWindow); });
        };
        naiveBayesQdaWindows.add(newWindow);
    }
}

void MainComponent::selectRecording(int index)
{
    if (index >= 0 && index < (int)recordings.size()) {
        selectedRecordingIdx = index;
        // Position par défaut de la case "Signal" au centre du plan 2D
        if (toolPositionsOnCanvas.find({index, -1}) == toolPositionsOnCanvas.end()) {
            const int cx = MainComponent::HomeCanvas::canvasWidth_  / 2 - 84;  // crate 168/2
            const int cy = MainComponent::HomeCanvas::canvasHeight_ / 2 - 45;  // crate 90/2
            toolPositionsOnCanvas[{index, -1}] = juce::Point<int>(cx, cy);
        }
        auto& rec = *recordings[index];
        
        // Calculer le spectre original UNE SEULE FOIS au chargement (canal ref PSD si défini)
        if (rec.originalFftDataDb.empty() && !rec.originalChannels.empty())
        {
            const int fftSize = 4096;
            auto computeSpec = [](const std::vector<Recording::Channel>& chs, double sr, int fftSize, int refIdx) -> std::vector<float> {
                if (chs.empty()) return {};
                if (refIdx >= 0 && refIdx < (int)chs.size())
                    return SignalProcessor::calculateFFT(chs[(size_t)refIdx].samples, sr, fftSize);
                std::vector<float> avg;
                for (int i = 0; i < (int)chs.size(); ++i)
                {
                    auto spec = SignalProcessor::calculateFFT(chs[(size_t)i].samples, sr, fftSize);
                    if (i == 0) avg = spec;
                    else for (size_t f = 0; f < spec.size() && f < avg.size(); ++f) avg[f] += spec[f];
                }
                if ((int)chs.size() > 1 && !avg.empty())
                    for (auto& v : avg) v /= (float)chs.size();
                return avg;
            };

            rec.originalFftDataDb = computeSpec(rec.originalChannels, rec.sampleRate, fftSize, rec.psdReferenceChannelIndex);
            rec.fftFreqs.resize(rec.originalFftDataDb.size());
            for (size_t f = 0; f < rec.originalFftDataDb.size(); ++f)
                rec.fftFreqs[f] = (float)f * (float)rec.sampleRate / (float)fftSize;
        }

        // Update all open SignalProcessorWindows with the new recording
        for (auto* win : signalProcessorWindows)
        {
            if (auto* content = dynamic_cast<SignalProcessorWindow::ContentComponent*>(win->getContentComponent()))
            {
                content->setRecording(&rec);
            }
        }

        // Update all open StatsWindows with the new recording
        for (auto* win : statssWindows)
        {
            if (auto* content = dynamic_cast<StatsWindow::ContentComponent*>(win->getContentComponent()))
            {
                content->setRecording(&rec);
            }
        }

        // Update all open FilterParametersWindows with the new recording (sampleRate for filter response)
        for (auto* win : filterWindows)
        {
            if (auto* content = dynamic_cast<FilterParametersWindow::ContentComponent*>(win->getContentComponent()))
            {
                content->setRecording(&rec);
            }
        }
        for (auto* win : notchWindows)
        {
            if (auto* content = dynamic_cast<NotchWindow::ContentComponent*>(win->getContentComponent()))
                content->setRecording(&rec);
        }

        // Update all open BandB1Windows with the new recording (FFT IN/OUT)
        for (auto* win : bandB1Windows)
        {
            if (auto* content = dynamic_cast<BandB1Window::ContentComponent*>(win->getContentComponent()))
            {
                content->setRecording(&rec);
                if (!rec.fftFreqs.empty() && !rec.originalFftDataDb.empty())
                    content->setPsdIn(rec.fftFreqs, rec.originalFftDataDb);
                if (!rec.fftFreqs.empty() && !rec.fftDataDb.empty())
                    content->setPsdOut(rec.fftFreqs, rec.fftDataDb);
                updateBandB2ZScorePsd(&rec, content);
            }
        }

        visualizer.loadFromRecording(rec);
        visualizer.currentRecording = recordings[index].get(); // Stocker le pointeur pour le renommage
        updateStatus("ACTIVE: " + recordings[index]->fileName);
        refreshFilesSidebar();
        repaintBothHomeCanvases();
        processingStrip.updateFileSelector();
        processingStrip.refreshFromCurrentRecording();
    }
}

void MainComponent::updateVisualizerProcessing()
{
    repaintBothHomeCanvases();
    if (isBuilderTabActive() || builderProcessingInProgress)
    {
        backgroundProcessingDeferred_ = true;
        return;
    }
    if (selectedRecordingIdx >= 0 && selectedRecordingIdx < (int)recordings.size())
        runBackgroundProcessing();
}

void MainComponent::scheduleDeferredBackgroundProcessing()
{
    if (! backgroundProcessingDeferred_)
        return;
    if (isBuilderTabActive() || builderProcessingInProgress || processingInProgress)
        return;

    backgroundProcessingDeferred_ = false;
    if (selectedRecordingIdx >= 0 && selectedRecordingIdx < (int) recordings.size())
        runBackgroundProcessing();
}

void MainComponent::processBuilderMlMonitorCards()
{
    const int recIdx = juce::jmax (0, builderGraph_.getPrimaryRecordingIndex());
    const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
    if (! workDir.isDirectory())
        return;

    for (const auto& node : builderGraph_.getNodes())
    {
        if (node.bypassed)
            continue;

        if (auto* n = builderGraph_.findNode (node.id))
        {
            if (BuilderGraph::isConfusionMatrixMonitorToolNode (*n)
                || BuilderGraphDl::isDlEvalMonitorToolNode (*n))
            {
                const bool evalOk = BuilderMlEvaluationRunner::ensureEvaluationJson (builderGraph_, *n, workDir);
                if (evalOk)
                    appendBuilderConsole ("  " + node.title + ": evaluation OK\n");
            }
            else if (BuilderGraph::isClassificationReportMonitorToolNode (*n))
            {
                auto r = BuilderClassificationReportRunner::ensureClassificationReportJson (builderGraph_, *n, workDir);
                if (! r.ok && r.error.isNotEmpty())
                    appendBuilderConsole ("  " + node.title + ": " + r.error + "\n");
                else if (r.ok)
                    appendBuilderConsole ("  " + node.title + ": classification report OK\n");
            }
            else if (BuilderGraph::isRocAucMonitorToolNode (*n))
            {
                auto r = BuilderRocAucRunner::ensureRocAucJson (builderGraph_, *n, workDir);
                if (! r.ok && r.error.isNotEmpty())
                    appendBuilderConsole ("  " + node.title + ": " + r.error + "\n");
                else if (r.ok)
                    appendBuilderConsole ("  " + node.title + ": ROC/probability plot OK\n");
            }
        }
    }
}

void MainComponent::processBuilderViewerInspectMonitors()
{
    const int recIdx = juce::jmax (0, builderGraph_.getPrimaryRecordingIndex());
    if (recIdx < 0)
        return;

    for (const auto& node : builderGraph_.getNodes())
    {
        if (node.bypassed)
            continue;
        if (! BuilderGraphViewerInspect::isDualPortInspectMonitor (node))
            continue;
        if (BuilderGraphViewerInspect::activeInputMode (node).isEmpty())
            continue;

        if (auto* n = builderGraph_.findNode (node.id))
        {
            juce::String err;
            const bool ok = BuilderGraphViewerInspect::ensurePlotArtifacts (builderGraph_, *n, recIdx, err);
            if (! ok && err.isNotEmpty())
            {
                n->viewerInspectLastError = err;
                appendBuilderConsole ("  " + node.title + ": " + err + "\n");
            }
            else if (ok)
                appendBuilderConsole ("  " + node.title + ": plot OK\n");
        }
    }
}

namespace
{
void repairEegnetDlMlLinks (BuilderGraph& graph);
void refreshDlMonitorArtifacts (BuilderGraph& graph, int recIdx);

int resolveBuilderPipelineRecordingIndex (const BuilderGraph& graph)
{
    for (const auto& n : graph.getNodes())
    {
        if (n.bypassed)
            continue;
        if (BuilderGraphDl::cardKind (n) == BuilderGraphDl::CardKind::epochsTensorizer)
        {
            const int r = graph.recordingIndexUpstreamOfTool (n.id);
            if (r >= 0)
                return r;
        }
    }
    for (const auto& n : graph.getNodes())
    {
        if (n.bypassed)
            continue;
        if (BuilderGraphMl::cardKind (n) == BuilderGraphMl::CardKind::trainTestSplit)
        {
            const int r = graph.recordingIndexUpstreamOfTool (n.id);
            if (r >= 0)
                return r;
        }
    }
    for (const auto& n : graph.getNodes())
    {
        if (n.bypassed)
            continue;
        if (BuilderGraphReject::isEpochingToolNode (n))
        {
            const int r = graph.recordingIndexUpstreamOfTool (n.id);
            if (r >= 0)
                return r;
        }
    }
    return graph.getPrimaryRecordingIndex();
}
}

void MainComponent::runSchedulerMlDlPipeline()
{
    for (std::size_t i = 0; i < RunPhaseOrder::orderedEntryCount(); ++i)
    {
        const auto& phase = RunPhaseOrder::orderedEntries()[i];

        if (phase.repairEegnetDlMlLinksBefore)
            repairEegnetDlMlLinksOnGraph();

        if (phase.consoleHeader != nullptr)
            appendBuilderConsole (phase.consoleHeader);

#if defined (SIGNALSTUDIO_RUN_PHASE_DEBUG)
        {
            auto& reg = CardRegistry::instance();
            if (! reg.isLoaded())
                reg.reload();

            juce::StringArray lines;
            for (const auto& node : builderGraph_.getNodes())
            {
                if (node.bypassed)
                    continue;
                const CardManifest* manifest = reg.resolveForNode (node);
                if (manifest == nullptr || ! manifest->isValid())
                    continue;
                if (manifest->runPhase != phase.manifestPhase)
                    continue;
                lines.add ("  node " + juce::String (node.id) + " card_id=" + manifest->id
                           + " phase=" + manifest->runPhase);
            }

            appendBuilderConsole ("[RUN_PHASE] " + phase.manifestPhase + " (" + juce::String (lines.size())
                                  + " manifest node(s))\n");
            for (const auto& line : lines)
                appendBuilderConsole (line + "\n");
        }
#endif

        using Id = RunPhaseOrder::Id;
        switch (phase.id)
        {
            case Id::modelSpecSvm:
                processBuilderSvmCards();
                break;
            case Id::modelSpecRiemann:
                processBuilderRiemannCards();
                break;
            case Id::modelSpecFilterBank:
                processBuilderFilterBankExtractorCards();
                break;
            case Id::modelSpecFbcsp:
                processBuilderFbcspClassifierCards();
                break;
            case Id::modelSpecXdawnSpatial:
                processBuilderXdawnSpatialFilterCards();
                break;
            case Id::modelSpecXdawnClassifier:
                processBuilderXdawnClassifierCards();
                break;
            case Id::dlTensorizer:
                processBuilderDlTensorizerCards();
                break;
            case Id::mlPipelinePreDomainSplitter:
                processBuilderDomainSplitterCards();
                break;
            case Id::mlPipelinePreTransferLearning:
                processBuilderTransferLearningCards();
                break;
            case Id::mlPipelinePreGenerative:
                processBuilderGenerativeArchitectureCards();
                break;
            case Id::mlPipelinePreAdversarial:
                processBuilderAdversarialFitCards();
                break;
            case Id::mlPipelinePreSyntheticInjector:
                processBuilderSyntheticInjectorCards();
                break;
            case Id::dlArchitectureAutoencoder:
                processBuilderAutoencoderCards();
                break;
            case Id::dlArchitectureSpikeEncoder:
                processBuilderSpikeEncoderCards();
                break;
            case Id::dlArchitectureSnnBlock:
                processBuilderSnnCards();
                processBuilderEegNetCards();
                break;
            case Id::dlArchitectureDeepConvNet:
                processBuilderDeepConvNetCards();
                break;
            case Id::dlArchitectureShallowConvNet:
                processBuilderShallowConvNetCards();
                break;
            case Id::dlArchitectureEegTcNet:
                processBuilderEegTcNetCards();
                break;
            case Id::dlArchitectureEegConformer:
                processBuilderEegConformerCards();
                break;
            case Id::dlArchitectureTsceptionGnn:
                processBuilderTSCeptionCards();
                processBuilderGnnCards();
                break;
            case Id::dlArchitectureEegTransformer:
                processBuilderEegTransformerCards();
                break;
            case Id::mlPipeline:
                processBuilderMlCardsForRunPhase (RunPhaseOrder::manifestPhase (Id::mlPipeline));
                break;
            case Id::dlFit:
                processBuilderDlCards();
                refreshDlMonitorArtifactsForPipeline();
                break;
            case Id::monitorPreTopo:
                processBuilderMlMonitorCards();
                processBuilderDlMonitorCards();
                break;
            case Id::monitorTopoPsd:
                processBuilderViewerInspectMonitors();
                break;
            case Id::monitorFc:
                processBuilderFcInspectMonitors();
                break;
            case Id::monitorRiemannManifold:
                processBuilderRiemannManifoldMonitors();
                break;
            case Id::monitorFbcspSelection:
                processBuilderFbcspSelectionMonitors();
                break;
            case Id::monitorXdawnErpTail:
                processBuilderXdawnErpViewerMonitors();
                processBuilderGraphStructureViewerMonitors();
                processBuilderReconMonitorMonitors();
                processBuilderLatentExplorerMonitors();
                processBuilderDomainAlignmentMonitors();
                processBuilderSyntheticInspectorMonitors();
                processBuilderSnnRasterMonitors();
                processBuilderMlModelInspectorMonitors();
                break;
            default:
                break;
        }
    }
}

void MainComponent::runBuilderMlPipelineOnWorker()
{
    RunScheduler::runMlDlPipeline (*this);
}

void MainComponent::repairEegnetDlMlLinksOnGraph()
{
    repairEegnetDlMlLinks (builderGraph_);
}

void MainComponent::refreshDlMonitorArtifactsForPipeline()
{
    const int recIdx = juce::jmax (0, builderGraph_.getPrimaryRecordingIndex());
    refreshDlMonitorArtifacts (builderGraph_, recIdx);
}

void MainComponent::resetBuilderConsoleForRun()
{
    {
        const juce::ScopedLock sl (builderConsoleLock_);
        builderConsoleText_ = "=== BUILDER Run "
                              + juce::Time::getCurrentTime().toString (true, true, true, true)
                              + " ===\n\n";
    }
    openBuilderConsolePanel();
    flushBuilderConsoleToUi();
}

void MainComponent::appendBuilderConsole (const juce::String& text)
{
    if (text.isEmpty())
        return;
    {
        const juce::ScopedLock sl (builderConsoleLock_);
        builderConsoleText_ += text;
    }
    flushBuilderConsoleToUi();
}

void MainComponent::flushBuilderConsoleToUi()
{
    juce::MessageManager::callAsync ([this]
    {
        juce::String copy;
        {
            const juce::ScopedLock sl (builderConsoleLock_);
            copy = builderConsoleText_;
        }
        if (usesBuilderLeftChrome())
        {
            builderSidePanel.setConsoleLogText (copy);
            builderSidePanel.openPanel ("console");
        }
    });
}

void MainComponent::openBuilderConsolePanel()
{
    if (! usesBuilderLeftChrome())
        return;
    builderSideRail.selectItemById ("console");
    builderSidePanel.openPanel ("console");
    resized();
    layoutBuilderChromeZOrder();
}

namespace
{
juce::String builderCardLogTitle (const BuilderGraph::Node& node)
{
    if (node.cardId.isNotEmpty())
    {
        auto& reg = CardRegistry::instance();
        if (! reg.isLoaded())
            reg.reload();
        if (const auto* manifest = reg.findById (node.cardId))
            if (manifest->displayName.isNotEmpty())
                return manifest->displayName;
    }
    if (node.toolInstance.name.isNotEmpty())
        return node.toolInstance.name;
    if (node.builtinId.isNotEmpty())
        return node.builtinId;
    return "node " + juce::String (node.id);
}
} // namespace

void MainComponent::logBuilderCardResult (const juce::String& phase,
                                          const BuilderGraph::Node& node,
                                          const bool ok,
                                          const juce::String& message,
                                          const juce::String& processLog,
                                          const juce::String& warning)
{
    juce::String line = "[" + phase + "] " + builderCardLogTitle (node);
    if (node.bypassed)
        line << " (bypassed)";
    line << "\n";
    if (ok)
    {
        if (warning.trim().isNotEmpty())
            line << "  WARNING: " + warning + "\n";
        line << "  OK: " + message + "\n";
    }
    else
        line << "  ERROR: " + message + "\n";
    if (processLog.trim().isNotEmpty())
        line << processLog.trim() + "\n";
    line << "\n";
    appendBuilderConsole (line);
}

void MainComponent::finishBuilderPipelineRun (const juce::uint32 generation)
{
    if (generation != builderProcessingGeneration_)
        return;

    appendBuilderConsole ("=== Run finished ===\n");

    {
        juce::String consoleCopy;
        {
            const juce::ScopedLock sl (builderConsoleLock_);
            consoleCopy = builderConsoleText_;
        }
        BuilderRunGolden::dumpConsoleIfRequested (consoleCopy);
    }

    builderProcessingInProgress = false;
    builderPipelineStartMs_ = 0;
    builderPipelineIterations_.store (0);
    builderCanvas.stopTimer();
    refreshBuilderMonitorPlots();
    builderCanvas.syncRunButtonFromPipeline();
    builderCanvas.repaint();

    if (builderUpdatePending)
    {
        builderUpdatePending = false;
        runBuilderGraphProcessing();
        return;
    }

    if (isBuilderTabActive())
        statusBar.setText ("BUILDER Run - done", juce::dontSendNotification);

    scheduleDeferredBackgroundProcessing();
}

void MainComponent::refreshBuilderMonitorPlots()
{
    builderMonitorPlotByNodeId_.clear();
}

juce::String MainComponent::formatBuilderCanvasHudLine (const float fps) const
{
    double timeSec = 0.0;
    if (builderProcessingInProgress && builderPipelineStartMs_ != 0)
        timeSec = (juce::Time::getMillisecondCounter() - builderPipelineStartMs_) / 1000.0;

    const int iterations = builderProcessingInProgress ? builderPipelineIterations_.load() : 0;

    const auto& nodes = builderGraph_.getNodes();
    const int totalCards = (int) nodes.size();

    const auto visible = builderCanvas.visibleContentBounds();
    const Recording* primaryRec = nullptr;
    const int primaryIdx = builderGraph_.getPrimaryRecordingIndex();
    if (primaryIdx >= 0 && primaryIdx < (int) recordings.size())
        primaryRec = recordings[(size_t) primaryIdx].get();

    int visibleCards = 0;
    for (const auto& node : nodes)
    {
        const int cardH = BuilderGraph::cardHeightForNode (node, primaryRec);
        const juce::Rectangle<float> card ((float) node.position.x,
                                           (float) node.position.y,
                                           (float) BuilderGraph::cardWidth,
                                           (float) cardH);
        if (card.intersects (visible))
            ++visibleCards;
    }

    return "T : " + juce::String (timeSec, 2) + "s"
           + "  I : " + juce::String (iterations)
           + "  C : " + juce::String (totalCards) + " [" + juce::String (visibleCards) + "]"
           + "  V : " + juce::String (builderGraphRevision_)
           + "  FPS : " + juce::String (fps, 2);
}

bool MainComponent::paintBuilderMonitorPlot (juce::Graphics& g,
                                             const float viewZoom,
                                             const BuilderGraph::Node& node,
                                             juce::Rectangle<float> plotBounds)
{
    if (plotBounds.isEmpty())
        return false;

    const auto plotInner = plotBounds.reduced (2.0f);

    auto drawCachedRaster = [&] (const std::function<bool (juce::Image&)>& build) -> bool
    {
        int plotW = 0;
        int plotH = 0;
        BuilderMonitorPlotRender::monitorPlotPixelSize (plotInner.getWidth(), plotInner.getHeight(), viewZoom, g,
                                                        plotW, plotH);
        auto& cached = builderMonitorPlotByNodeId_[node.id];
        if (! cached.isValid() || cached.getWidth() != plotW || cached.getHeight() != plotH)
        {
            juce::Image fresh;
            if (! build (fresh))
                return false;
            cached = std::move (fresh);
        }
        BuilderMonitorPlotRender::drawIntoBounds (g, cached, plotBounds);
        return true;
    };

    if (BuilderGraph::isEventMapperToolNode (node) && BuilderGraphEventMapper::visualizeOpen (node))
    {
        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
        if (recIdx < 0 || recIdx >= (int) recordings.size())
            return false;

        const auto* rec = recordings[(size_t) recIdx].get();
        if (rec == nullptr)
            return false;

        std::vector<Recording::Marker> before = BuilderGraphEventMapper::sanityBeforeMarkers (node);
        if (before.empty())
            before = rec->markers;

        const auto rules = EventMapper::parseRulesJson (node.eventMapperRulesJson);
        const std::vector<Recording::Marker> after = EventMapper::applyMapping (
            before,
            rules,
            node.eventMapperKeepUnmapped,
            node.eventMapperBrainVisionTrim);

        BuilderEventMapperSanityRenderer::paintSanityChart (g,
                                                            plotInner,
                                                            EventMapper::histogramFromMarkers (before),
                                                            EventMapper::histogramFromMarkers (after));
        return true;
    }

    if (BuilderGraph::isLatencyShifterToolNode (node) && BuilderGraphLatencyShifter::visualizeOpen (node))
    {
        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
        if (recIdx < 0 || recIdx >= (int) recordings.size())
            return false;

        const auto* rec = recordings[(size_t) recIdx].get();
        if (rec == nullptr)
            return false;

        const juce::String target = BuilderGraphLatencyShifter::targetLabel (node);
        const float offsetMs = BuilderGraphLatencyShifter::offsetMs (node);
        const double durationSec = rec->totalDuration > 0.0 ? rec->totalDuration
                                 : (rec->sampleRate > 0.0 && rec->totalSamples > 0
                                        ? (double) rec->totalSamples / rec->sampleRate
                                        : 0.0);

        const std::vector<Recording::Marker> before = builderMarkersUpstreamOfTool (node.id);
        const std::vector<Recording::Marker> after = LatencyShifter::applyShift (
            before, target, offsetMs, rec->sampleRate, durationSec);

        BuilderLatencyShifterRenderer::paintShiftTimeline (
            g, plotInner, before, after, target, offsetMs, durationSec);
        return true;
    }

    if (BuilderGraph::isBehavioralLinkerToolNode (node) && BuilderGraphBehavioralLinker::visualizeOpen (node))
    {
        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
        if (recIdx < 0 || recIdx >= (int) recordings.size())
            return false;

        const auto* rec = recordings[(size_t) recIdx].get();
        if (rec == nullptr)
            return false;

        const double durationSec = rec->totalDuration > 0.0 ? rec->totalDuration
                                 : (rec->sampleRate > 0.0 && rec->totalSamples > 0
                                        ? (double) rec->totalSamples / rec->sampleRate
                                        : 0.0);

        const std::vector<Recording::Marker> before = BuilderGraphBehavioralLinker::sanityBeforeMarkers (node);
        const std::vector<Recording::Marker> upstream = before.empty()
                                                            ? builderMarkersUpstreamOfTool (node.id)
                                                            : before;
        const auto cfg = BuilderGraphBehavioralLinker::ruleConfig (node);
        auto linked = BehavioralLinker::applySequenceRule (upstream, cfg, durationSec);
        const std::vector<Recording::Marker>& after = linked.ok() ? linked.markers : upstream;

        BuilderBehavioralLinkerRenderer::paintRulePreview (
            g, plotInner, upstream, after, cfg, durationSec);
        return true;
    }

    if (BuilderGraphViewerInspect::isDualPortInspectMonitor (node))
    {
        const auto mode = BuilderGraphViewerInspect::activeInputMode (node);
        if (mode != "data" && mode != "model")
            return false;

        auto* live = builderGraph_.findNode (node.id);
        if (live == nullptr)
            return false;

        int recIdx = 0;
        if (live->mlDataInputFromNodeId >= 0)
            recIdx = builderGraph_.recordingIndexUpstreamOfTool (live->mlDataInputFromNodeId);
        else if (live->modelInputFromNodeId >= 0)
            recIdx = builderGraph_.recordingIndexUpstreamOfTool (live->modelInputFromNodeId);
        if (recIdx < 0)
            recIdx = 0;

        if (live->viewerInspectLastError.isEmpty() && live->viewerInspectPlotPath.isEmpty())
            live->viewerInspectLastError = "Run pipeline to generate plot (Python runs off UI thread).";

        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            juce::Image src;
            if (! BuilderGraphViewerInspect::loadCachedPlotIntoImage (*live, src))
                return false;
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            out = juce::Image (juce::Image::ARGB, plotW, plotH, true);
            juce::Graphics pg (out);
            pg.fillAll (juce::Colour (0xff141418));
            BuilderMonitorPlotRender::drawAspectFitIntoBounds (
                pg, src, juce::Rectangle<float> (0.0f, 0.0f, (float) plotW, (float) plotH));
            return true;
        });
    }

    if (BuilderGraphRiemannManifold::isRiemannManifoldMonitorToolNode (node))
    {
        auto* live = builderGraph_.findNode (node.id);
        if (live == nullptr)
            return false;
        if (live->viewerInspectLastError.isEmpty() && live->viewerInspectJsonPath.isEmpty())
            live->viewerInspectLastError = "Run pipeline to generate Riemannian manifold view.";

        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            const auto data = BuilderRiemannManifoldRenderer::loadFromJson (
                BuilderGraphRiemannManifold::monitorJsonFile (*live));
            if (! data.valid)
                return false;
            return BuilderRiemannManifoldRenderer::render (data, plotW, plotH, out);
        });
    }

    if (BuilderGraphFcInspect::isDualPortFcMatrixMonitor (node))
    {
        const auto mode = BuilderGraphFcInspect::activeInputMode (node);
        if (mode != "data" && mode != "model")
            return false;

        auto* live = builderGraph_.findNode (node.id);
        if (live == nullptr)
            return false;

        if (live->viewerInspectLastError.isEmpty() && live->viewerInspectPlotPath.isEmpty())
            live->viewerInspectLastError = "Run pipeline to generate connectivity plot.";

        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);

            const auto jsonFile = BuilderGraphFcInspect::monitorJsonFile (*live);
            const auto monData = BuilderRejectRunner::loadFunctionalConnectivityMonitor (jsonFile);
            if (monData.valid && ! monData.matrix.empty())
            {
                BuilderFunctionalConnectivityRenderer::RenderOptions opts;
                opts.viewMode = BuilderGraphFunctionalConnectivity::monitorViewMode (node);
                opts.colormap = node.toolInstance.zeroPhase ? 0 : 1;
                opts.preferCachedPng = false;
                juce::File heatPng = BuilderGraphFcInspect::plotImageFile (*live);
                return BuilderFunctionalConnectivityRenderer::renderFunctionalConnectivity (
                    monData, heatPng, {}, opts, plotW, plotH, out);
            }

            juce::Image src;
            if (! BuilderGraphFcInspect::loadCachedPlotIntoImage (*live, src))
                return false;
            out = juce::Image (juce::Image::ARGB, plotW, plotH, true);
            juce::Graphics pg (out);
            pg.fillAll (juce::Colour (0xff0e0e12));
            BuilderMonitorPlotRender::drawIntoBounds (
                pg, src, juce::Rectangle<float> (0.0f, 0.0f, (float) plotW, (float) plotH));
            return true;
        });
    }

    const int viewSrcId = builderGraph_.viewSourceNodeIdForMonitor (node);

    if (BuilderGraph::isAutoRejectLogMonitorToolNode (node))
    {
        if (viewSrcId < 0)
            return false;
        const auto* src = builderGraph_.findNode (viewSrcId);
        if (src == nullptr || ! BuilderGraphReject::isAutoRejectToolNode (*src))
            return false;
        if (src->rejectLogJsonPath.isEmpty())
            return false;

        const auto log = BuilderRejectRunner::loadRejectLog (juce::File (src->rejectLogJsonPath));
        if (! log.valid)
            return false;

        const auto rlOpts = BuilderGraphAutoRejectMonitor::renderOptionsForNode (node);
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            return BuilderRejectLogRenderer::renderRejectLogMatrix (log, rlOpts, plotW, plotH, out);
        });
    }

    if (BuilderGraph::isAveragingJointMonitorToolNode (node))
    {
        if (viewSrcId < 0)
            return false;
        const auto* src = builderGraph_.findNode (viewSrcId);
        if (src == nullptr || ! BuilderGraphAveraging::isAveragingToolNode (*src))
            return false;
        if (src->rejectAveragingMonitorJsonPath.isEmpty())
            return false;

        const auto monData = BuilderRejectRunner::loadAveragingMonitor (
            juce::File (src->rejectAveragingMonitorJsonPath));
        if (! monData.valid)
            return false;

        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (viewSrcId);
        juce::File jointPng;
        if (src->rejectAveragingJointPngPath.isNotEmpty())
            jointPng = juce::File (src->rejectAveragingJointPngPath);
        if (! jointPng.existsAsFile() && recIdx >= 0)
            jointPng = BuilderRejectRunner::averagingJointPngInCache (recIdx, viewSrcId);

        const auto opts = BuilderGraphAveragingMonitor::renderOptionsForNode (node);
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            return BuilderAveragingJointRenderer::renderAveragingJointPlot (
                monData, jointPng, opts, plotW, plotH, out);
        });
    }

    if (BuilderGraph::isChannelMathJointMonitorToolNode (node))
    {
        if (viewSrcId < 0)
            return false;
        const auto* src = builderGraph_.findNode (viewSrcId);
        if (src == nullptr || ! BuilderGraphChannelMath::isChannelMathToolNode (*src))
            return false;
        if (src->rejectChannelMathMonitorJsonPath.isEmpty())
            return false;

        const auto monData = BuilderRejectRunner::loadChannelMathMonitor (
            juce::File (src->rejectChannelMathMonitorJsonPath));
        if (! monData.valid)
            return false;

        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (viewSrcId);
        juce::File jointPng;
        if (src->rejectChannelMathJointPngPath.isNotEmpty())
            jointPng = juce::File (src->rejectChannelMathJointPngPath);
        if (! jointPng.existsAsFile() && recIdx >= 0)
            jointPng = BuilderRejectRunner::channelMathJointPngInCache (recIdx, viewSrcId);

        const auto opts = BuilderGraphChannelMathMonitor::renderOptionsForNode (node);
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            return BuilderAveragingJointRenderer::renderAveragingJointPlot (
                monData, jointPng, opts, plotW, plotH, out);
        });
    }

    if (BuilderGraph::isPsdWelchPlotMonitorToolNode (node))
    {
        if (viewSrcId < 0)
            return false;
        const auto* src = builderGraph_.findNode (viewSrcId);
        if (src == nullptr || ! BuilderGraphPsdWelch::isPsdWelchToolNode (*src))
            return false;
        if (src->rejectPsdWelchMonitorJsonPath.isEmpty())
            return false;

        const auto monData = BuilderRejectRunner::loadPsdWelchMonitor (
            juce::File (src->rejectPsdWelchMonitorJsonPath));
        if (! monData.valid)
            return false;

        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (viewSrcId);
        juce::File plotPng;
        if (src->rejectPsdWelchPlotPngPath.isNotEmpty())
            plotPng = juce::File (src->rejectPsdWelchPlotPngPath);
        if (! plotPng.existsAsFile() && recIdx >= 0)
            plotPng = BuilderRejectRunner::psdWelchPlotPngInCache (recIdx, viewSrcId);

        const auto opts = BuilderGraphPsdWelchMonitor::renderOptionsForNode (node);
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            return BuilderPsdWelchRenderer::renderPsdWelchPlot (monData, plotPng, opts, plotW, plotH, out);
        });
    }

    if (BuilderGraph::isMorletTfrHeatmapMonitorToolNode (node))
    {
        if (viewSrcId < 0)
            return false;
        const auto* src = builderGraph_.findNode (viewSrcId);
        if (src == nullptr || ! BuilderGraphMorletTfr::isMorletTfrToolNode (*src))
            return false;
        if (src->rejectMorletTfrMonitorJsonPath.isEmpty())
            return false;

        const auto monData = BuilderRejectRunner::loadMorletTfrMonitor (
            juce::File (src->rejectMorletTfrMonitorJsonPath));
        if (! monData.valid)
            return false;

        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (viewSrcId);
        juce::File heatmapPng;
        if (src->rejectMorletTfrHeatmapPngPath.isNotEmpty())
            heatmapPng = juce::File (src->rejectMorletTfrHeatmapPngPath);
        if (! heatmapPng.existsAsFile() && recIdx >= 0)
            heatmapPng = BuilderRejectRunner::morletTfrHeatmapPngInCache (recIdx, viewSrcId);

        const auto opts = BuilderGraphMorletTfrMonitor::renderOptionsForNode (node);
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            return BuilderMorletTfrRenderer::renderMorletTfrHeatmap (monData, heatmapPng, opts, plotW, plotH, out);
        });
    }

    if (BuilderGraph::isResampleSummaryMonitorToolNode (node))
    {
        if (viewSrcId < 0)
            return false;
        const auto* src = builderGraph_.findNode (viewSrcId);
        if (src == nullptr || ! BuilderGraphResample::isResampleToolNode (*src))
            return false;
        if (src->rejectResampleMonitorJsonPath.isEmpty())
            return false;

        const auto monData = BuilderRejectRunner::loadResampleMonitor (
            juce::File (src->rejectResampleMonitorJsonPath));
        if (! monData.valid)
            return false;

        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (viewSrcId);
        juce::File summaryPng;
        if (src->rejectResampleSummaryPngPath.isNotEmpty())
            summaryPng = juce::File (src->rejectResampleSummaryPngPath);
        if (! summaryPng.existsAsFile() && recIdx >= 0)
            summaryPng = BuilderRejectRunner::resampleSummaryPngInCache (recIdx, viewSrcId);

        const auto opts = BuilderGraphResampleMonitor::renderOptionsForNode (node);
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            return BuilderResampleRenderer::renderResampleSummary (monData, summaryPng, opts, plotW, plotH, out);
        });
    }

    if (BuilderGraph::isDropChannelsSummaryMonitorToolNode (node))
    {
        if (viewSrcId < 0)
            return false;
        const auto* src = builderGraph_.findNode (viewSrcId);
        if (src == nullptr || ! BuilderGraphDropChannels::isDropChannelsToolNode (*src))
            return false;
        if (src->rejectDropChannelsMonitorJsonPath.isEmpty())
            return false;

        const auto monData = BuilderRejectRunner::loadDropChannelsMonitor (
            juce::File (src->rejectDropChannelsMonitorJsonPath));
        if (! monData.valid)
            return false;

        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (viewSrcId);
        juce::File summaryPng;
        if (src->rejectDropChannelsSummaryPngPath.isNotEmpty())
            summaryPng = juce::File (src->rejectDropChannelsSummaryPngPath);
        if (! summaryPng.existsAsFile() && recIdx >= 0)
            summaryPng = BuilderRejectRunner::dropChannelsSummaryPngInCache (recIdx, viewSrcId);

        const auto opts = BuilderGraphDropChannelsMonitor::renderOptionsForNode (node);
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            return BuilderDropChannelsRenderer::renderDropChannelsSummary (monData, summaryPng, opts, plotW, plotH, out);
        });
    }

    if (BuilderGraph::isExportSummaryMonitorToolNode (node))
    {
        if (viewSrcId < 0)
            return false;
        const auto* src = builderGraph_.findNode (viewSrcId);
        if (src == nullptr || ! BuilderGraphExportData::isExportDataToolNode (*src))
            return false;
        if (src->rejectExportMonitorJsonPath.isEmpty())
            return false;

        const auto monData = BuilderRejectRunner::loadExportDataMonitor (
            juce::File (src->rejectExportMonitorJsonPath));
        if (! monData.valid)
            return false;

        const auto opts = BuilderGraphExportMonitor::renderOptionsForNode (node);
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            return BuilderExportRenderer::renderExportSummary (monData, opts, plotW, plotH, out);
        });
    }

    if (BuilderGraph::isBasicStatsReportMonitorToolNode (node))
    {
        if (viewSrcId < 0)
            return false;
        const auto* src = builderGraph_.findNode (viewSrcId);
        if (src == nullptr || ! BuilderGraphBasicStats::isBasicStatsTtestToolNode (*src))
            return false;
        if (src->rejectBasicStatsMonitorJsonPath.isEmpty())
            return false;

        const auto monData = BuilderRejectRunner::loadBasicStatsMonitor (
            juce::File (src->rejectBasicStatsMonitorJsonPath));
        if (! monData.valid)
            return false;

        const auto opts = BuilderGraphBasicStatsMonitor::renderOptionsForNode (node);
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            return BuilderBasicStatsReportRenderer::renderBasicStatsReport (monData, opts, plotW, plotH, out);
        });
    }

    if (BuilderGraphReconMonitor::isSignalReconstructionMonitorToolNode (node))
    {
        auto* live = builderGraph_.findNode (node.id);
        if (live == nullptr || live->mlPredInputFromNodeId < 0 || live->mlTargetInputFromNodeId < 0)
            return false;
        const auto jsonFile = BuilderGraphReconMonitor::monitorJsonFile (*live);
        if (! jsonFile.existsAsFile())
            return false;
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            int plotW = 0, plotH = 0;
            BuilderMonitorPlotRender::monitorPlotPixelSize (plotInner.getWidth(), plotInner.getHeight(), viewZoom, g,
                                                            plotW, plotH);
            const auto data = BuilderReconMonitorRenderer::loadFromJson (jsonFile);
            return data.valid && BuilderReconMonitorRenderer::render (data, plotW, plotH, out);
        });
    }

    if (BuilderGraphLatentExplorer::isLatentSpaceExplorerToolNode (node))
    {
        auto* live = builderGraph_.findNode (node.id);
        if (live == nullptr || live->modelInputFromNodeId < 0)
            return false;
        const auto jsonFile = BuilderGraphLatentExplorer::monitorJsonFile (*live);
        if (! jsonFile.existsAsFile())
            return false;
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            int plotW = 0, plotH = 0;
            BuilderMonitorPlotRender::monitorPlotPixelSize (plotInner.getWidth(), plotInner.getHeight(), viewZoom, g,
                                                            plotW, plotH);
            const auto data = BuilderLatentExplorerRenderer::loadFromJson (jsonFile);
            return data.valid && BuilderLatentExplorerRenderer::render (data, plotW, plotH, out);
        });
    }

    if (BuilderGraphDomainAlignmentMonitor::isDomainAlignmentMonitorToolNode (node))
    {
        auto* live = builderGraph_.findNode (node.id);
        if (live == nullptr)
            return false;
        const auto jsonFile = BuilderGraphDomainAlignmentMonitor::monitorJsonFile (*live);
        if (! jsonFile.existsAsFile())
            return false;
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            int plotW = 0, plotH = 0;
            BuilderMonitorPlotRender::monitorPlotPixelSize (plotInner.getWidth(), plotInner.getHeight(), viewZoom, g,
                                                            plotW, plotH);
            const auto data = BuilderDomainAlignmentRenderer::loadFromJson (jsonFile);
            return data.valid && BuilderDomainAlignmentRenderer::render (data, plotW, plotH, out);
        });
    }

    if (BuilderGraphFbcspSelectionViewer::isFbcspSelectionViewerToolNode (node))
    {
        auto* live = builderGraph_.findNode (node.id);
        if (live == nullptr)
            return false;
        if (live->viewerInspectLastError.isEmpty() && live->fbcspSelectionJsonPath.isEmpty())
            live->viewerInspectLastError = "Run pipeline after Model Fit to generate FBCSP selection view.";

        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            const auto data = BuilderFbcspSelectionRenderer::loadFromJson (
                BuilderGraphFbcspSelectionViewer::monitorJsonFile (*live));
            if (! data.valid)
                return false;
            return BuilderFbcspSelectionRenderer::render (data, plotW, plotH, out);
        });
    }

    if (BuilderGraphXdawnErpViewer::isXdawnErpViewerToolNode (node))
    {
        auto* live = builderGraph_.findNode (node.id);
        if (live == nullptr)
            return false;
        if (live->viewerInspectLastError.isEmpty() && live->xdawnErpJsonPath.isEmpty())
            live->viewerInspectLastError = "Run pipeline after xDAWN Spatial Filter for ERP curves.";

        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            const auto data = BuilderXdawnErpViewerRenderer::loadFromJson (
                BuilderGraphXdawnErpViewer::monitorJsonFile (*live));
            if (! data.valid)
                return false;
            return BuilderXdawnErpViewerRenderer::render (data, plotW, plotH, out);
        });
    }

    if (BuilderGraphSyntheticInspector::isSyntheticInspectorToolNode (node))
    {
        auto* live = builderGraph_.findNode (node.id);
        if (live == nullptr)
            return false;
        const auto jsonFile = BuilderGraphSyntheticInspector::monitorJsonFile (*live);
        if (! jsonFile.existsAsFile())
            return false;
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            int plotW = 0, plotH = 0;
            BuilderMonitorPlotRender::monitorPlotPixelSize (plotInner.getWidth(), plotInner.getHeight(), viewZoom, g,
                                                            plotW, plotH);
            const auto data = BuilderSyntheticInspectorRenderer::loadFromJson (jsonFile);
            return data.valid && BuilderSyntheticInspectorRenderer::render (data, plotW, plotH, out);
        });
    }

    if (BuilderGraphSnnRasterMonitor::isSnnRasterMonitorToolNode (node))
    {
        auto* live = builderGraph_.findNode (node.id);
        if (live == nullptr)
            return false;
        const auto jsonFile = BuilderGraphSnnRasterMonitor::monitorJsonFile (*live);
        if (! jsonFile.existsAsFile())
            return false;
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            int plotW = 0, plotH = 0;
            BuilderMonitorPlotRender::monitorPlotPixelSize (plotInner.getWidth(), plotInner.getHeight(), viewZoom, g,
                                                            plotW, plotH);
            const auto data = BuilderSnnRasterRenderer::loadFromJson (jsonFile);
            return data.valid && BuilderSnnRasterRenderer::render (data, plotW, plotH, out);
        });
    }

    if (BuilderGraphReconMonitor::isSignalReconstructionMonitorToolNode (node))
    {
        auto* live = builderGraph_.findNode (node.id);
        if (live == nullptr || live->mlPredInputFromNodeId < 0 || live->mlTargetInputFromNodeId < 0)
            return false;
        const auto jsonFile = BuilderGraphReconMonitor::monitorJsonFile (*live);
        if (! jsonFile.existsAsFile())
            return false;
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            int plotW = 0, plotH = 0;
            BuilderMonitorPlotRender::monitorPlotPixelSize (plotInner.getWidth(), plotInner.getHeight(), viewZoom, g,
                                                            plotW, plotH);
            const auto data = BuilderReconMonitorRenderer::loadFromJson (jsonFile);
            return data.valid && BuilderReconMonitorRenderer::render (data, plotW, plotH, out);
        });
    }

    if (BuilderGraphLatentExplorer::isLatentSpaceExplorerToolNode (node))
    {
        auto* live = builderGraph_.findNode (node.id);
        if (live == nullptr || live->modelInputFromNodeId < 0)
            return false;
        const auto jsonFile = BuilderGraphLatentExplorer::monitorJsonFile (*live);
        if (! jsonFile.existsAsFile())
            return false;
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            int plotW = 0, plotH = 0;
            BuilderMonitorPlotRender::monitorPlotPixelSize (plotInner.getWidth(), plotInner.getHeight(), viewZoom, g,
                                                            plotW, plotH);
            const auto data = BuilderLatentExplorerRenderer::loadFromJson (jsonFile);
            return data.valid && BuilderLatentExplorerRenderer::render (data, plotW, plotH, out);
        });
    }

    if (BuilderGraphGraphStructureViewer::isGraphStructureViewerToolNode (node))
    {
        auto* live = builderGraph_.findNode (node.id);
        if (live == nullptr)
            return false;
        if (live->mlGraphInputFromNodeId < 0)
            return false;
        if (live->viewerInspectLastError.isEmpty() && live->gnnGraphStructureJsonPath.isEmpty())
            live->viewerInspectLastError = "Run pipeline to generate graph structure view.";

        const auto jsonFile = BuilderGraphGraphStructureViewer::monitorJsonFile (*live);
        if (! jsonFile.existsAsFile())
            return false;

        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            int plotW = 0;
            int plotH = 0;
            BuilderMonitorPlotRender::monitorPlotPixelSize (plotInner.getWidth(), plotInner.getHeight(), viewZoom, g,
                                                            plotW, plotH);
            const auto payload = BuilderGraphStructureRenderer::loadFromJson (jsonFile);
            if (! payload.valid)
                return false;
            return BuilderGraphStructureRenderer::render (payload, plotW, plotH, out);
        });
    }

    if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (node))
    {
        auto* live = builderGraph_.findNode (node.id);
        if (live == nullptr)
            return false;
        if (live->modelInputFromNodeId < 0)
        {
            g.setFont (juce::FontOptions (12.0f * BuilderMonitorPlotRender::layoutScaleForWidth ((int) plotBounds.getWidth())));
            g.setColour (juce::Colour (0xffc8c8d0));
            g.drawText ("Connect MODEL IN (SVM, Riemann, EEGNet, or trained Model Fit).",
                        plotInner,
                        juce::Justification::centred,
                        true);
            return true;
        }
        const auto jsonFile = BuilderGraphMlModelInspector::monitorJsonFile (*live);
        if (! jsonFile.existsAsFile())
        {
            if (live->viewerInspectLastError.isEmpty())
                live->viewerInspectLastError = "Run pipeline to generate model inspector view.";
            g.setFont (juce::FontOptions (12.0f * BuilderMonitorPlotRender::layoutScaleForWidth ((int) plotBounds.getWidth())));
            g.setColour (juce::Colour (0xffc8c8d0));
            g.drawText (live->viewerInspectLastError.isNotEmpty() ? live->viewerInspectLastError
                                                                  : "Run pipeline to generate model inspector view.",
                        plotInner,
                        juce::Justification::centred,
                        true);
            return true;
        }

        live->viewerInspectLastError.clear();
        const auto data = BuilderMlModelInspectorRenderer::loadFromJson (jsonFile);
        if (! data.valid)
        {
            g.setFont (juce::FontOptions (12.0f));
            g.setColour (juce::Colour (0xffc8c8d0));
            g.drawText (data.error.isNotEmpty() ? data.error : "Inspector JSON invalid.",
                        plotInner,
                        juce::Justification::centred,
                        true);
            return true;
        }

        if (data.mode.equalsIgnoreCase ("gnn") && live->gnnPulseAnimation)
        {
            int plotW = 0;
            int plotH = 0;
            BuilderMonitorPlotRender::monitorPlotPixelSize (plotInner.getWidth(), plotInner.getHeight(), viewZoom, g,
                                                            plotW, plotH);
            juce::Image fresh;
            const double phase = juce::Time::getMillisecondCounterHiRes() * 0.001 * 0.5;
            if (! BuilderMlModelInspectorRenderer::render (data, plotW, plotH, fresh, phase, true))
                return false;
            BuilderMonitorPlotRender::drawIntoBounds (g, fresh, plotBounds);
            return true;
        }

        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            int plotW = 0;
            int plotH = 0;
            BuilderMonitorPlotRender::monitorPlotPixelSize (plotInner.getWidth(), plotInner.getHeight(), viewZoom, g,
                                                            plotW, plotH);
            return BuilderMlModelInspectorRenderer::render (data, plotW, plotH, out);
        });
    }

    if (BuilderGraph::isDlHistoryMonitorToolNode (node))
    {
        const auto historyApplicable = [&] () -> bool
        {
            if (node.mlHistoryInputFromNodeId < 0)
                return false;
            const auto* src = builderGraph_.findNode (node.mlHistoryInputFromNodeId);
            if (src == nullptr)
                return false;
            if (BuilderGraphSvm::isSvmToolNode (*src) || BuilderGraphSvm::isSvmTrainToolNode (*src))
                return false;
            if (BuilderGraphRiemann::isRiemannClassifierToolNode (*src))
                return false;
            if (BuilderGraphMl::cardKind (*src) == BuilderGraphMl::CardKind::modelFit)
                return false;
            return true;
        };

        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            int plotW = 0;
            int plotH = 0;
            BuilderMonitorPlotRender::monitorPlotPixelSize (plotInner.getWidth(), plotInner.getHeight(), viewZoom, g,
                                                            plotW, plotH);
            if (! historyApplicable())
                return BuilderDlHistoryRenderer::renderNotApplicable (plotW, plotH, out);
            if (node.dlHistoryJsonPath.isEmpty())
                return BuilderDlHistoryRenderer::renderNotApplicable (plotW, plotH, out);
            const juce::File hist (node.dlHistoryJsonPath);
            if (! hist.existsAsFile())
                return BuilderDlHistoryRenderer::renderNotApplicable (plotW, plotH, out);
            BuilderDlHistoryRenderer::RenderOptions hOpts;
            hOpts.curveDisplay = node.dlHistCurveDisplay;
            hOpts.smoothing = node.dlHistSmoothing;
            hOpts.logScale = node.dlHistLogScale;
            if (node.mlHistoryInputFromNodeId >= 0)
            {
                if (const auto* fitNode = builderGraph_.findNode (node.mlHistoryInputFromNodeId))
                    hOpts.batchSize = fitNode->dlBatchSize > 0 ? fitNode->dlBatchSize : 32;
            }
            return BuilderDlHistoryRenderer::renderHistoryPlot (hist, plotW, plotH, out, hOpts);
        });
    }

    if (BuilderGraph::isDlEvalMonitorToolNode (node) || BuilderGraph::isConfusionMatrixMonitorToolNode (node))
    {
        if (node.mlPredInputFromNodeId < 0 || node.mlTargetInputFromNodeId < 0)
            return false;

        juce::File evalJson;
        if (node.dlEvalMonitorJsonPath.isNotEmpty())
            evalJson = juce::File (node.dlEvalMonitorJsonPath);
        else if (node.confusionMatrixMonitorJsonPath.isNotEmpty())
            evalJson = juce::File (node.confusionMatrixMonitorJsonPath);
        if (! evalJson.existsAsFile())
            return false;

        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            int plotW = 0;
            int plotH = 0;
            BuilderMonitorPlotRender::monitorPlotPixelSize (plotInner.getWidth(), plotInner.getHeight(), viewZoom, g,
                                                            plotW, plotH);
            BuilderDlEvalRenderer::RenderOptions eOpts;
            eOpts.showPercent = node.dlEvalShowPercent;
            eOpts.showF1 = node.dlEvalShowF1;
            eOpts.showAccuracy = node.dlEvalShowAccuracy;
            eOpts.showKappa = node.dlEvalShowKappa;
            return BuilderDlEvalRenderer::renderEvalPanel (evalJson, plotW, plotH, out, eOpts);
        });
    }

    if (BuilderGraph::isClassificationReportMonitorToolNode (node))
    {
        if (node.mlPredInputFromNodeId < 0 || node.mlTargetInputFromNodeId < 0)
            return false;

        const auto paintFromJson = [&] (const juce::File& jsonFile) -> bool
        {
            const auto monData = BuilderClassificationReportMonitorData::fromJsonFile (jsonFile);
            if (! monData.valid)
                return false;
            return drawCachedRaster ([&] (juce::Image& out) -> bool
            {
                int plotW = 0;
                int plotH = 0;
                BuilderMonitorPlotRender::monitorPlotPixelSize (plotInner.getWidth(), plotInner.getHeight(),
                                                                viewZoom, g, plotW, plotH);
                return BuilderClassificationReportRenderer::renderClassificationReport (monData, plotW, plotH, out);
            });
        };

        if (node.classificationReportMonitorJsonPath.isNotEmpty())
        {
            const juce::File cached (node.classificationReportMonitorJsonPath);
            if (cached.existsAsFile())
                return paintFromJson (cached);
        }
        return false;
    }

    if (BuilderGraph::isRocAucMonitorToolNode (node))
    {
        if (node.mlPredInputFromNodeId < 0 || node.mlTargetInputFromNodeId < 0)
            return false;

        const auto paintFromJson = [&] (const juce::File& jsonFile) -> bool
        {
            const auto monData = BuilderRocAucMonitorData::fromJsonFile (jsonFile);
            if (! monData.valid)
                return false;
            return drawCachedRaster ([&] (juce::Image& out) -> bool
            {
                int plotW = 0;
                int plotH = 0;
                BuilderMonitorPlotRender::monitorPlotPixelSize (plotInner.getWidth(), plotInner.getHeight(),
                                                                viewZoom, g, plotW, plotH);
                const auto graphRocOpts = BuilderGraphRocAucMonitor::renderOptionsForNode (node);
                BuilderRocAucRenderer::RenderOptions rocOpts;
                rocOpts.curveKind = graphRocOpts.curveKind;
                rocOpts.confidenceBand = graphRocOpts.confidenceBand;
                return BuilderRocAucRenderer::renderRocPlot (monData, plotW, plotH, out, rocOpts);
            });
        };

        if (node.rocAucMonitorJsonPath.isNotEmpty())
        {
            const juce::File cached (node.rocAucMonitorJsonPath);
            if (cached.existsAsFile())
                return paintFromJson (cached);
        }
        return false;
    }

    if (BuilderGraph::isFunctionalConnectivityMatrixMonitorToolNode (node))
    {
        if (BuilderGraphFcInspect::isDualPortFcMatrixMonitor (node)
            && ! BuilderGraphFcInspect::activeInputMode (node).isEmpty())
            return false;
        if (viewSrcId < 0)
            return false;
        const auto* src = builderGraph_.findNode (viewSrcId);
        if (src == nullptr || ! BuilderGraphFunctionalConnectivity::isFunctionalConnectivityToolNode (*src))
            return false;
        if (src->rejectFunctionalConnectivityMonitorJsonPath.isEmpty())
            return false;

        const auto monData = BuilderRejectRunner::loadFunctionalConnectivityMonitor (
            juce::File (src->rejectFunctionalConnectivityMonitorJsonPath));
        if (! monData.valid)
            return false;

        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (viewSrcId);
        juce::File heatPng;
        juce::File chordPng;
        if (src->rejectFunctionalConnectivityHeatmapPngPath.isNotEmpty())
            heatPng = juce::File (src->rejectFunctionalConnectivityHeatmapPngPath);
        if (src->rejectFunctionalConnectivityChordPngPath.isNotEmpty())
            chordPng = juce::File (src->rejectFunctionalConnectivityChordPngPath);
        if (! heatPng.existsAsFile() && recIdx >= 0)
            heatPng = BuilderRejectRunner::functionalConnectivityHeatmapPngInCache (recIdx, viewSrcId);
        if (! chordPng.existsAsFile() && recIdx >= 0)
            chordPng = BuilderRejectRunner::functionalConnectivityChordPngInCache (recIdx, viewSrcId);

        const auto opts = BuilderGraphFunctionalConnectivityMonitor::renderOptionsForNode (node);
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            return BuilderFunctionalConnectivityRenderer::renderFunctionalConnectivity (
                monData, heatPng, chordPng, opts, plotW, plotH, out);
        });
    }

    if (BuilderGraph::isManualInterpolationTopoMonitorToolNode (node))
    {
        if (viewSrcId < 0)
            return false;
        const auto* src = builderGraph_.findNode (viewSrcId);
        if (src == nullptr || ! BuilderGraphManualInterpolation::isManualInterpolationToolNode (*src))
            return false;
        if (src->rejectManualInterpolationMonitorJsonPath.isEmpty())
            return false;

        const auto monData = BuilderRejectRunner::loadManualInterpolationMonitor (
            juce::File (src->rejectManualInterpolationMonitorJsonPath));
        if (! monData.valid)
            return false;

        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (viewSrcId);
        juce::File topoPng;
        if (src->rejectManualInterpolationTopoPngPath.isNotEmpty())
            topoPng = juce::File (src->rejectManualInterpolationTopoPngPath);
        if (! topoPng.existsAsFile() && recIdx >= 0)
            topoPng = BuilderRejectRunner::manualInterpolationTopoPngInCache (recIdx, viewSrcId);

        const auto opts = BuilderGraphManualInterpolationMonitor::renderOptionsForNode (node);
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            return BuilderManualInterpolationRenderer::renderManualInterpolationTopo (
                monData, topoPng, opts, plotW, plotH, out);
        });
    }

    if (BuilderGraph::isBaselineCorrectionSummaryMonitorToolNode (node))
    {
        if (viewSrcId < 0)
            return false;
        const auto* src = builderGraph_.findNode (viewSrcId);
        if (src == nullptr || ! BuilderGraphBaseline::isBaselineCorrectionToolNode (*src))
            return false;
        if (src->rejectBaselineCorrectionMonitorJsonPath.isEmpty())
            return false;

        const auto monData = BuilderRejectRunner::loadBaselineCorrectionMonitor (
            juce::File (src->rejectBaselineCorrectionMonitorJsonPath));
        if (! monData.valid)
            return false;

        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (viewSrcId);
        juce::File summaryPng;
        if (src->rejectBaselineCorrectionSummaryPngPath.isNotEmpty())
            summaryPng = juce::File (src->rejectBaselineCorrectionSummaryPngPath);
        if (! summaryPng.existsAsFile() && recIdx >= 0)
            summaryPng = BuilderRejectRunner::baselineCorrectionSummaryPngInCache (recIdx, viewSrcId);

        const auto opts = BuilderGraphBaselineMonitor::renderOptionsForNode (node);
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            return BuilderBaselineRenderer::renderBaselineCorrectionSummary (monData, summaryPng, opts, plotW, plotH, out);
        });
    }

    if (BuilderGraph::isForwardModelSummaryMonitorToolNode (node))
    {
        if (viewSrcId < 0)
            return false;
        const auto* src = builderGraph_.findNode (viewSrcId);
        if (src == nullptr || ! BuilderGraphForwardModel::isForwardModelToolNode (*src))
            return false;
        if (src->rejectForwardModelMonitorJsonPath.isEmpty())
            return false;

        const auto monData = BuilderRejectRunner::loadForwardModelMonitor (
            juce::File (src->rejectForwardModelMonitorJsonPath));
        if (! monData.valid)
            return false;

        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (viewSrcId);
        juce::File summaryPng;
        if (src->rejectForwardModelSummaryPngPath.isNotEmpty())
            summaryPng = juce::File (src->rejectForwardModelSummaryPngPath);
        if (! summaryPng.existsAsFile() && recIdx >= 0)
            summaryPng = BuilderRejectRunner::forwardModelSummaryPngInCache (recIdx, viewSrcId);

        const auto opts = BuilderGraphForwardModelMonitor::renderOptionsForNode (node);
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            return BuilderForwardModelRenderer::renderForwardModelSummary (monData, summaryPng, opts, plotW, plotH, out);
        });
    }

    if (BuilderGraph::isGnnBrainMonitorToolNode (node))
    {
        if (node.gnnBrainMonitorJsonPath.isEmpty())
            return false;
        BuilderGnnBrainRenderer::GnnBrainPayload payload;
        if (! BuilderGnnBrainRenderer::loadFromJson (juce::File (node.gnnBrainMonitorJsonPath), payload))
            return false;
        const double phase = node.gnnPulseAnimation
                                 ? juce::Time::getMillisecondCounterHiRes() * 0.001 * 0.5
                                 : 0.0;
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            int plotW = 0;
            int plotH = 0;
            BuilderMonitorPlotRender::monitorPlotPixelSize (plotInner.getWidth(), plotInner.getHeight(), viewZoom, g,
                                                            plotW, plotH);
            return BuilderGnnBrainRenderer::renderGnnBrain (
                payload, juce::File (node.gnnBrainMonitorPngPath), plotW, plotH, out, phase);
        });
    }

    if (BuilderGraph::isSourceEstimateBrainMonitorToolNode (node))
    {
        if (viewSrcId < 0)
            return false;
        const auto* src = builderGraph_.findNode (viewSrcId);
        if (src == nullptr || ! BuilderGraphSourceEstimate::isSourceEstimateToolNode (*src))
            return false;
        if (src->rejectSourceEstimateMonitorJsonPath.isEmpty())
            return false;

        const auto monData = BuilderRejectRunner::loadSourceEstimateMonitor (
            juce::File (src->rejectSourceEstimateMonitorJsonPath));
        if (! monData.valid)
            return false;

        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (viewSrcId);
        juce::File brainPng;
        if (src->rejectSourceEstimateBrainPngPath.isNotEmpty())
            brainPng = juce::File (src->rejectSourceEstimateBrainPngPath);
        if (! brainPng.existsAsFile() && recIdx >= 0)
            brainPng = BuilderRejectRunner::sourceEstimateBrainPngInCache (recIdx, viewSrcId);

        const auto opts = BuilderGraphSourceEstimateMonitor::renderOptionsForNode (node);
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            return BuilderSourceEstimateBrainRenderer::renderSourceEstimateBrain (monData, brainPng, opts, plotW, plotH, out);
        });
    }

    if (BuilderGraph::isConcatenateSummaryMonitorToolNode (node))
    {
        if (viewSrcId < 0)
            return false;
        const auto* src = builderGraph_.findNode (viewSrcId);
        if (src == nullptr || ! BuilderGraphConcatenate::isConcatenateEpochsToolNode (*src))
            return false;
        if (src->rejectConcatenateMonitorJsonPath.isEmpty())
            return false;

        const auto monData = BuilderRejectRunner::loadConcatenateMonitor (
            juce::File (src->rejectConcatenateMonitorJsonPath));
        if (! monData.valid)
            return false;

        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (viewSrcId);
        juce::File summaryPng;
        if (src->rejectConcatenateSummaryPngPath.isNotEmpty())
            summaryPng = juce::File (src->rejectConcatenateSummaryPngPath);
        if (! summaryPng.existsAsFile() && recIdx >= 0)
            summaryPng = BuilderRejectRunner::concatenateSummaryPngInCache (recIdx, viewSrcId);

        const auto opts = BuilderGraphConcatenateMonitor::renderOptionsForNode (node);
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            return BuilderConcatenateRenderer::renderConcatenateSummary (monData, summaryPng, opts, plotW, plotH, out);
        });
    }

    if (BuilderGraph::isMneThresholdMonitorToolNode (node))
    {
        if (viewSrcId < 0)
            return false;
        const auto* src = builderGraph_.findNode (viewSrcId);
        if (src == nullptr || ! BuilderGraphReject::isMneThresholdRejectToolNode (*src))
            return false;
        if (src->rejectThresholdMonitorJsonPath.isEmpty())
            return false;

        const auto monData = BuilderRejectRunner::loadThresholdMonitor (
            juce::File (src->rejectThresholdMonitorJsonPath));
        if (! monData.valid)
            return false;

        const int eegId = builderGraph_.findEegNodeIdUpstream (viewSrcId);
        if (eegId < 0)
            return false;
        const auto* eegNode = builderGraph_.findNode (eegId);
        if (eegNode == nullptr || eegNode->recordingIndex < 0)
            return false;
        const int recIdx = eegNode->recordingIndex;
        const auto* result = getBuilderRecordingResult (recIdx);
        if (result == nullptr || recIdx >= (int) recordings.size())
            return false;
        const Recording* rec = recordings[(size_t) recIdx].get();
        if (rec == nullptr)
            return false;
        const auto chain = builderGraph_.getToolChainFromEegNode (eegId);
        const auto* channels = builderGraph_.channelsAtNodeForViewSource (
            viewSrcId,
            chain,
            result->stages.empty() ? nullptr : &result->stages,
            &rec->originalChannels);
        if (channels == nullptr || channels->empty())
            if (const auto* out = getBuilderOutputChannels (recIdx))
                channels = out;

        const std::vector<Recording::Channel>* plotChannels = nullptr;
        if (! rec->originalChannels.empty())
            plotChannels = &rec->originalChannels;
        else if (channels != nullptr && ! channels->empty())
            plotChannels = channels;
        if (plotChannels == nullptr || plotChannels->empty())
            return false;

        const auto thOpts = BuilderGraphMneThresholdMonitor::renderOptionsForNode (node, &builderGraph_, monData);
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            return BuilderMneThresholdMonitorRenderer::renderThresholdMonitor (
                *plotChannels, rec->sampleRate, monData, thOpts, plotW, plotH, out);
        });
    }

    if (! BuilderGraph::acceptsViewInput (node) || viewSrcId < 0)
        return false;

    if (BuilderGraph::isEventsStemMonitorToolNode (node))
    {
        const auto* viewSrc = builderGraph_.findNode (viewSrcId);
        if (viewSrc == nullptr || ! BuilderGraph::isEventsMarkerProviderNode (*viewSrc))
            return false;

        const int eegId = builderGraph_.findEegNodeIdUpstream (viewSrc->id);
        if (eegId < 0)
            return false;

        const auto* eegNode = builderGraph_.findNode (eegId);
        if (eegNode == nullptr || eegNode->recordingIndex < 0)
            return false;

        if (eegNode->recordingIndex >= (int) recordings.size())
            return false;

        const Recording* rec = recordings[(size_t) eegNode->recordingIndex].get();
        if (rec == nullptr)
            return false;

        const double durationSec = rec->totalDuration > 0.0 ? rec->totalDuration
                                   : (rec->sampleRate > 0.0 && rec->totalSamples > 0
                                          ? (double) rec->totalSamples / rec->sampleRate
                                          : 0.0);

        const auto stemOpts = BuilderGraphEventsStem::renderOptionsForNode (node);
        const auto& stemMarkers = builderMarkersForRecording (eegNode->recordingIndex);
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            return BuilderEventsStemRenderer::renderEventsStemPlot (
                stemMarkers, durationSec, stemOpts, plotW, plotH, out);
        });
    }

    const int eegId = builderGraph_.findEegNodeIdUpstream (viewSrcId);
    if (eegId < 0)
        return false;

    const auto* eegNode = builderGraph_.findNode (eegId);
    if (eegNode == nullptr || eegNode->recordingIndex < 0)
        return false;

    const int recIdx = eegNode->recordingIndex;
    const auto* result = getBuilderRecordingResult (recIdx);
    if (result == nullptr)
        return false;

    if (recIdx >= (int) recordings.size())
        return false;

    const Recording* rec = recordings[(size_t) recIdx].get();
    if (rec == nullptr || rec->originalChannels.empty())
        return false;

    const auto& viewMarkers = builderMarkersForRecording (recIdx);
    const auto chain = builderGraph_.getToolChainFromEegNode (eegId);
    const auto* channels = builderGraph_.channelsAtNodeForViewSource (
        viewSrcId,
        chain,
        result->stages.empty() ? nullptr : &result->stages,
        &rec->originalChannels);

    if (channels == nullptr || channels->empty())
        if (const auto* out = getBuilderOutputChannels (recIdx))
            channels = out;

    if (channels == nullptr || channels->empty())
        return false;

    if (BuilderGraph::isSpectrogramMonitorToolNode (node))
    {
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            return BuilderSpectrogramRenderer::renderErspSpectrogram (
                *channels, rec->sampleRate, plotW, plotH, out);
        });
    }

    if (BuilderGraph::isPsdMonitorToolNode (node))
    {
        if (BuilderGraphViewerInspect::isDualPortInspectMonitor (node))
            return false;
        const auto psdOpts = BuilderGraphPsd::renderOptionsForNode (node);
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            return BuilderPsdRenderer::renderPsdPlot (*channels, rec->sampleRate, psdOpts, plotW, plotH, out);
        });
    }

    if (BuilderGraph::isErpMonitorToolNode (node))
    {
        if (viewSrcId >= 0)
        {
            const auto* src = builderGraph_.findNode (viewSrcId);
            if (src != nullptr && BuilderGraphClusterPermutation::isClusterPermutationToolNode (*src))
            {
                juce::File monPath;
                if (src->rejectClusterPermutationMonitorJsonPath.isNotEmpty())
                    monPath = juce::File (src->rejectClusterPermutationMonitorJsonPath);
                if (! monPath.existsAsFile())
                {
                    const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (viewSrcId);
                    monPath = BuilderRejectRunner::clusterPermutationMonitorInCache (recIdx, viewSrcId);
                }
                if (monPath.existsAsFile())
                {
                    const auto monData = BuilderRejectRunner::loadClusterPermutationMonitor (monPath);
                    if (monData.valid())
                    {
                        const auto erpOpts = BuilderGraphErp::renderOptionsForNode (node);
                        return drawCachedRaster ([&] (juce::Image& out) -> bool
                        {
                            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (
                                plotInner.getWidth(), viewZoom, g);
                            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (
                                plotInner.getHeight(), viewZoom, g);
                            return BuilderClusterPermutationErpRenderer::renderMaskedErpPlot (
                                monData, erpOpts, plotW, plotH, out);
                        });
                    }
                }
            }
        }

        const auto erpOpts = BuilderGraphErp::renderOptionsForNode (node);
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            return BuilderErpRenderer::renderErpWaveform (
                *channels, rec->sampleRate, viewMarkers, erpOpts, plotW, plotH, out);
        });
    }

    if (BuilderGraph::isTrialMapMonitorToolNode (node))
    {
        const auto tmOpts = BuilderGraphTrialMap::renderOptionsForNode (node);
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            return BuilderTrialMapRenderer::renderTrialHeatmap (
                *channels, rec->sampleRate, viewMarkers, tmOpts, plotW, plotH, out);
        });
    }

    if (BuilderGraph::isEpochingMonitorToolNode (node))
    {
        const auto eiOpts = BuilderGraphEpochingMonitor::renderOptionsForNode (node, &builderGraph_);
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            return BuilderEpochsImageRenderer::renderEpochsImage (
                *channels, rec->sampleRate, viewMarkers, eiOpts, plotW, plotH, out);
        });
    }

    if (BuilderGraph::isScatterMonitorToolNode (node))
    {
        const auto cspParams = BuilderGraphScatter::cspParamsForMonitor (node, builderGraph_, chain);
        const auto scatterOpts = BuilderGraphScatter::buildRenderOptions (node, *channels, cspParams);
        const double durationSec = rec->totalDuration > 0.0
                                       ? rec->totalDuration
                                       : (rec->sampleRate > 0.0 && rec->totalSamples > 0
                                              ? (double) rec->totalSamples / rec->sampleRate
                                              : 0.0);
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            return BuilderScatterRenderer::renderScatterPlot (
                *channels, rec->sampleRate, viewMarkers, durationSec, scatterOpts, plotW, plotH, out);
        });
    }

    if (BuilderGraph::isTopoMonitorToolNode (node))
    {
        if (BuilderGraphViewerInspect::isDualPortInspectMonitor (node))
            return false;
        return drawCachedRaster ([&] (juce::Image& out) -> bool
        {
            const int plotW = BuilderMonitorPlotRender::plotPixelWidth (plotInner.getWidth(), viewZoom, g);
            const int plotH = BuilderMonitorPlotRender::plotPixelHeight (plotInner.getHeight(), viewZoom, g);
            return BuilderTopoRenderer::renderSnapshotTopo (*channels, plotW, plotH, out);
        });
    }

    return false;
}

void MainComponent::processBuilderRiemannCards()
{
    for (const auto& node : builderGraph_.getNodes())
    {
        if (! BuilderGraphRiemann::isRiemannClassifierToolNode (node))
            continue;
        BuilderRiemannClassifier::Params params;
        params.algorithm = BuilderGraphRiemann::algorithmLabel (BuilderGraphRiemann::algorithmIndex (node));
        static const char* kMetricKeys[] = { "riemann", "logeuclid", "kullback" };
        params.metric = kMetricKeys[juce::jlimit (0, 2, BuilderGraphRiemann::metricIndex (node))];
        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
        const auto workDir = BuilderRejectRunner::createPipelineWorkDir (juce::jmax (0, recIdx));
        const auto spec = BuilderRiemannClassifier::exportUntrainedSpec (params, workDir, node.id);
        if (auto* n = builderGraph_.findNode (node.id))
        {
            if (spec.ok)
            {
                BuilderGraphRiemann::setModelSpecPath (*n, spec.modelSpecPath);
                BuilderGraphRiemann::setRunStatus (*n, spec.summary);
            }
            else
                BuilderGraphRiemann::setRunError (*n, spec.error);
        }
    }
}

void MainComponent::processBuilderFilterBankExtractorCards()
{
    for (const auto& node : builderGraph_.getNodes())
    {
        if (! BuilderGraphFilterBankExtractor::isFilterBankExtractorToolNode (node) || node.bypassed)
            continue;
        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
        if (recIdx < 0)
        {
            if (auto* n = builderGraph_.findNode (node.id))
                BuilderGraphMl::setRunError (*n, "No EEG recording upstream — connect Epoching on the EEG chain.");
            continue;
        }
        if (auto* n = builderGraph_.findNode (node.id))
        {
            juce::String err;
            const bool ok = BuilderFilterBankExtractorRunner::runExtractor (builderGraph_, *n, recIdx, err);
            logBuilderCardResult ("Filter Bank", *n, ok, ok ? "Filter bank 4D tensor ready." : err, {});
            if (ok)
                BuilderGraphMl::setRunStatus (*n, "Filter bank ready");
            else
                BuilderGraphMl::setRunError (*n, err);
        }
    }
}

void MainComponent::processBuilderXdawnSpatialFilterCards()
{
    for (const auto& node : builderGraph_.getNodes())
    {
        if (! BuilderGraphXdawnSpatialFilter::isXdawnSpatialFilterToolNode (node) || node.bypassed)
            continue;
        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
        if (recIdx < 0)
        {
            if (auto* n = builderGraph_.findNode (node.id))
                BuilderGraphMl::setRunError (*n, "No EEG recording upstream.");
            continue;
        }
        if (auto* n = builderGraph_.findNode (node.id))
        {
            juce::String err;
            const bool ok = BuilderXdawnSpatialFilterRunner::runSpatialFilter (builderGraph_, *n, recIdx, err);
            logBuilderCardResult ("xDAWN", *n, ok, ok ? "xDAWN spatial filter ready." : err, {});
            if (ok)
                BuilderGraphXdawnSpatialFilter::setRunStatus (*n, "xDAWN filter ready");
            else
                BuilderGraphXdawnSpatialFilter::setRunError (*n, err);
        }
    }
}

void MainComponent::processBuilderXdawnClassifierCards()
{
    for (const auto& node : builderGraph_.getNodes())
    {
        if (! BuilderGraphXdawnClassifier::isXdawnClassifierToolNode (node) || node.bypassed)
            continue;
        BuilderXdawnClassifier::Params params;
        params.classifier = BuilderGraphXdawnClassifier::classifierKeyForNode (node);
        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
        const auto workDir = BuilderRejectRunner::createPipelineWorkDir (juce::jmax (0, recIdx));
        const auto spec = BuilderXdawnClassifier::exportUntrainedSpec (params, workDir, node.id);
        if (auto* n = builderGraph_.findNode (node.id))
        {
            if (spec.ok)
            {
                BuilderGraphXdawnClassifier::setModelSpecPath (*n, spec.modelSpecPath);
                BuilderGraphXdawnClassifier::setRunStatus (*n, spec.summary);
            }
            else
                BuilderGraphXdawnClassifier::setRunError (*n, spec.error);
        }
    }
}

void MainComponent::processBuilderFbcspClassifierCards()
{
    for (const auto& node : builderGraph_.getNodes())
    {
        if (! BuilderGraphFbcspClassifier::isFbcspClassifierToolNode (node) || node.bypassed)
            continue;
        BuilderFbcspClassifier::Params params;
        params.mComponents = node.fbcspMComponents;
        params.selectionMethod = BuilderGraphFbcspClassifier::selectionKeyForNode (node);
        params.kFeatures = node.fbcspFeaturesToKeep;
        params.finalClassifier = BuilderGraphFbcspClassifier::classifierKeyForNode (node);
        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
        const auto workDir = BuilderRejectRunner::createPipelineWorkDir (juce::jmax (0, recIdx));
        const auto spec = BuilderFbcspClassifier::exportUntrainedSpec (params, workDir, node.id);
        if (auto* n = builderGraph_.findNode (node.id))
        {
            if (spec.ok)
            {
                BuilderGraphFbcspClassifier::setModelSpecPath (*n, spec.modelSpecPath);
                BuilderGraphFbcspClassifier::setRunStatus (*n, spec.summary);
            }
            else
                BuilderGraphFbcspClassifier::setRunError (*n, spec.error);
        }
    }
}

void MainComponent::processBuilderSvmCards()
{
    for (const auto& node : builderGraph_.getNodes())
    {
        if (BuilderGraphSvm::isSvmToolNode (node))
        {
            BuilderSvmClassifier::Params params;
            params.kernel = BuilderGraphSvm::kernelLabel (BuilderGraphSvm::kernelIndex (node)).toLowerCase();
            params.C = BuilderGraphSvm::penaltyC (node);
            const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
            const auto workDir = BuilderRejectRunner::createPipelineWorkDir (juce::jmax (0, recIdx));
            const auto spec = BuilderSvmClassifier::exportUntrainedSpec (params, workDir, node.id);
            if (auto* n = builderGraph_.findNode (node.id))
            {
                if (spec.ok)
                {
                    BuilderGraphSvm::setModelSpecPath (*n, spec.modelSpecPath);
                    BuilderGraphSvm::setRunStatus (*n, spec.summary);
                }
                else
                    BuilderGraphSvm::setRunError (*n, spec.error);
            }
        }
        else if (BuilderGraphSvm::isSvmTrainToolNode (node))
        {
            if (auto* n = builderGraph_.findNode (node.id))
            {
                if (node.modelInputFromNodeId < 0)
                {
                    BuilderGraphSvm::setRunError (*n, "Connect MODEL IN from SVM card.");
                    continue;
                }
                if (node.inputFromNodeId < 0)
                {
                    BuilderGraphSvm::setRunError (*n, "Connect IN to EEG/features upstream.");
                    continue;
                }
                const auto* svmSrc = builderGraph_.findNode (node.modelInputFromNodeId);
                if (svmSrc == nullptr || ! BuilderGraphSvm::isSvmToolNode (*svmSrc))
                {
                    BuilderGraphSvm::setRunError (*n, "MODEL IN must come from SVM card.");
                    continue;
                }
                const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
                if (recIdx < 0 || recIdx >= (int) recordings.size())
                {
                    BuilderGraphSvm::setRunError (*n, "No recording upstream for SVM Train.");
                    continue;
                }
                auto& rec = *recordings[(size_t) recIdx];
                BuilderSvmClassifier::Params params;
                params.kernel = BuilderGraphSvm::kernelLabel (BuilderGraphSvm::kernelIndex (*svmSrc)).toLowerCase();
                params.C = BuilderGraphSvm::penaltyC (*svmSrc);
                const auto modelDir = BuilderSvmClassifier::defaultModelDirectory();
                modelDir.createDirectory();
                const auto outModel = modelDir.getChildFile ("svm_rec" + juce::String (recIdx)
                                                               + "_node" + juce::String (node.id) + ".joblib");
                juce::File specPath (svmSrc->svmModelSpecJsonPath);
                if (! specPath.existsAsFile())
                {
                    const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
                    const auto spec = BuilderSvmClassifier::exportUntrainedSpec (params, workDir, svmSrc->id);
                    if (! spec.ok)
                    {
                        BuilderGraphSvm::setRunError (*n, spec.error);
                        continue;
                    }
                    specPath = spec.modelSpecPath;
                    if (auto* svmNode = builderGraph_.findNode (svmSrc->id))
                        BuilderGraphSvm::setModelSpecPath (*svmNode, specPath);
                }
                const auto trainResult = BuilderSvmClassifier::train (rec, params, specPath, outModel);
                if (trainResult.ok)
                {
                    BuilderGraphSvm::setTrainedModelPath (*n, trainResult.trainedModelPath);
                    BuilderGraphSvm::setRunStatus (*n, trainResult.summary);
                }
                else
                    BuilderGraphSvm::setRunError (*n, trainResult.error);
            }
        }
    }
}

void MainComponent::processBuilderMlCards()
{
    processBuilderMlCardsForRunPhase ("ml_pipeline");
}

void MainComponent::processBuilderMlCardsForRunPhase (const juce::String& runPhase)
{
    const auto ordered = BuilderMlRunner::orderedMlNodeIdsForRunPhase (builderGraph_, runPhase);
    if (ordered.empty())
        return;

    juce::String prepErr;
    const auto recordingAt = [this] (const int recIdx) -> const Recording*
    {
        if (recIdx < 0 || recIdx >= (int) recordings.size())
            return nullptr;
        return recordings[(size_t) recIdx].get();
    };
    if (! BuilderMlRunner::ensureEpochsBundlesForMlGraph (builderGraph_, recordingAt, prepErr))
    {
        appendBuilderConsole ("ERROR (epochs prep): " + prepErr + "\n\n");
        for (const auto& node : builderGraph_.getNodes())
        {
            if (BuilderGraphMl::isMlPipelineNode (node) && BuilderGraphMl::acceptsEpochsInput (node))
                if (auto* n = builderGraph_.findNode (node.id))
                    BuilderGraphMl::setRunError (*n, prepErr);
        }
        updateStatus ("BUILDER - " + prepErr);
        builderCanvas.repaint();
        return;
    }

    std::set<int> syncedRec;
    for (const int nodeId : ordered)
    {
        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (nodeId);
        if (recIdx >= 0 && syncedRec.count (recIdx) == 0)
        {
            syncedRec.insert (recIdx);
            const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
            BuilderGraphMl::syncMlNodesFromEpochsBundle (builderGraph_, recIdx, workDir);
        }
    }

    for (const int nodeId : ordered)
    {
        const auto* node = builderGraph_.findNode (nodeId);
        if (node == nullptr || node->bypassed)
            continue;

        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (nodeId);
        if (recIdx < 0)
        {
            if (auto* n = builderGraph_.findNode (nodeId))
                BuilderGraphMl::setRunError (*n,
                    "No EEG recording upstream — place an EEG card and connect Epoching on the EEG chain.");
            continue;
        }

        const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);

        if (BuilderGraphMl::cardKind (*node) == BuilderGraphMl::CardKind::labelExtractor)
        {
            if (! BuilderGraphMl::ensureResolvableLabelClassesBeforeRun (builderGraph_, nodeId, workDir))
            {
                if (auto* n = builderGraph_.findNode (nodeId))
                    BuilderGraphMl::setRunError (*n,
                        "Manual classes not found in pooled epochs_meta — check 769/770 in "
                        "epochs_meta marker_to_global_code, or enable Auto from file.");
                continue;
            }
        }

        const auto result = BuilderMlRunner::runMlNode (builderGraph_, *node, workDir);
        logBuilderCardResult ("ML",
                              *node,
                              result.ok,
                              result.ok ? result.summary : result.error,
                              result.processLog,
                              result.warning);
        if (auto* n = builderGraph_.findNode (nodeId))
        {
            if (result.ok)
            {
                if (BuilderGraphGnn::isGraphAdjacencyBuilderToolNode (*n))
                    BuilderGraphGnn::setGraphArtifactPath (*n, result.manifestPath);
                else if (BuilderGraphLeakageAuditor::isLeakageAuditorToolNode (*n))
                {
                    BuilderGraphLeakageAuditor::setArtifactPath (*n, result.manifestPath);
                    const auto nodeWork = BuilderMlRunner::workDirForMlNode (workDir, nodeId);
                    BuilderGraphLeakageAuditor::applyAuditResult (
                        *n, juce::JSON::parse (nodeWork.getChildFile ("result.json")));
                }
                else
                    BuilderGraphMl::setArtifactPath (*n, result.manifestPath);
                const bool skipStatus = BuilderGraphLeakageAuditor::isLeakageAuditorToolNode (*n);
                if (BuilderGraphMl::isBinaryClassPipelineNode (*n))
                {
                    BuilderGraphMl::BinaryClassRunOutcome outcome;
                    outcome.summary = result.summary;
                    outcome.warning = result.warning;
                    outcome.resolvedClass0 = result.resolvedClass0;
                    outcome.resolvedClass1 = result.resolvedClass1;
                    outcome.nSamples = result.nSamples;
                    outcome.nFeatures = result.nFeatures;
                    BuilderGraphMl::applyBinaryClassRunOutcome (builderGraph_, *n, outcome, skipStatus);
                }
                else if (! skipStatus)
                    BuilderGraphMl::setRunStatus (*n, result.summary, result.nSamples, result.nFeatures);
                if (result.eventLabels.size() > 0)
                {
                    juce::Array<juce::var> arr;
                    for (const auto& lbl : result.eventLabels)
                        arr.add (lbl);
                    n->mlEventLabelsJson = juce::JSON::toString (juce::var (arr), false);
                }
            }
            else
                BuilderGraphMl::setRunError (*n, result.error);
        }
    }
}

namespace
{
struct MlToolFileSpec
{
    const char* sbuilderFile;
    const char* builtinId;
    const char* filterType;
    const char* defaultTitle;
};

bool loadMlToolFromLibrary (BuilderToolLibrary& lib,
                            const MlToolFileSpec& spec,
                            juce::File& outFile,
                            juce::String& outDisplayName,
                            Recording::ToolInstance& defaults)
{
    outDisplayName = spec.defaultTitle;
    for (const auto& tool : lib.getAllTools())
    {
        if (tool.file.getFileName().equalsIgnoreCase (spec.sbuilderFile))
        {
            outFile = tool.file;
            if (tool.displayName.isNotEmpty())
                outDisplayName = tool.displayName;
            break;
        }
    }
    defaults.name = spec.builtinId;
    juce::String builtinId = spec.builtinId;
    if (outFile.existsAsFile())
        BuilderDrag::loadToolDefaultsFromSbuilder (outFile, builtinId, outDisplayName, defaults);
    defaults.filterType = spec.filterType;
    return true;
}

int resolveEegNodeIdForMlWorkflow (const BuilderGraph& graph)
{
    for (const auto& n : graph.getNodes())
        if (n.kind == BuilderGraph::NodeKind::dataset)
            return n.id;

    const int primaryIdx = graph.getPrimaryRecordingIndex();
    if (primaryIdx >= 0)
    {
        const int id = graph.findEegNodeIdForRecording (primaryIdx);
        if (id >= 0)
            return id;
    }

    for (const auto& n : graph.getNodes())
        if (n.kind == BuilderGraph::NodeKind::eeg)
            return n.id;

    return -1;
}

std::vector<int> recordingIndicesFromPipelineRuns (const std::vector<BuilderGraph::ConnectedPipeline>& runs)
{
    std::vector<int> ordered;
    std::set<int> seen;
    for (const auto& run : runs)
    {
        if (run.recordingIndex < 0)
            continue;
        if (seen.insert (run.recordingIndex).second)
            ordered.push_back (run.recordingIndex);
    }
    return ordered;
}

bool mlNodeCoherentWithEpoching (const BuilderGraph& graph,
                                 const BuilderGraph::Node& node,
                                 const int epochingId)
{
    if (epochingId < 0)
        return true;

    if (BuilderGraphMl::acceptsEpochsInput (node)
        || BuilderGraphFilterBankExtractor::acceptsEpochsInput (node)
        || BuilderGraphXdawnSpatialFilter::acceptsEpochsInput (node))
    {
        if (node.mlEpochingSourceNodeId >= 0)
            return node.mlEpochingSourceNodeId == epochingId;
        return true;
    }

    const int resolved = BuilderGraphMl::findEpochingNodeIdForMlNode (graph, node.id);
    if (resolved < 0)
        return true;
    return resolved == epochingId;
}

int findCoherentEpochingOnPlan (const BuilderGraph& graph, const int eegNodeId)
{
    if (eegNodeId < 0)
        return -1;

    const int inChain = graph.findEpochingNodeIdInEegChain (eegNodeId);
    if (inChain >= 0)
        return inChain;

    const auto* eeg = graph.findNode (eegNodeId);
    if (eeg == nullptr || eeg->recordingIndex < 0)
        return -1;

    for (const auto& n : graph.getNodes())
    {
        if (n.kind != BuilderGraph::NodeKind::tool)
            continue;
        if (! BuilderGraphReject::isEpochingToolNode (n))
            continue;
        if (n.recordingIndex == eeg->recordingIndex)
            return n.id;
    }

    for (const auto& n : graph.getNodes())
    {
        if (n.kind != BuilderGraph::NodeKind::tool || ! BuilderGraphMl::acceptsEpochsInput (n))
            continue;
        if (n.mlEpochingSourceNodeId < 0)
            continue;
        if (const auto* ep = graph.findNode (n.mlEpochingSourceNodeId))
            if (BuilderGraphReject::isEpochingToolNode (*ep)
                && (ep->recordingIndex < 0 || ep->recordingIndex == eeg->recordingIndex))
                return n.mlEpochingSourceNodeId;
    }

    return -1;
}

int findCoherentMlCard (const BuilderGraph& graph,
                        const BuilderGraphMl::CardKind kind,
                        const int epochingId)
{
    int bestId = -1;
    int bestScore = -1;

    for (const auto& n : graph.getNodes())
    {
        if (n.kind != BuilderGraph::NodeKind::tool || n.bypassed)
            continue;
        if (BuilderGraphMl::cardKind (n) != kind)
            continue;
        if (! mlNodeCoherentWithEpoching (graph, n, epochingId))
            continue;

        int score = 1;
        if (epochingId >= 0 && n.mlEpochingSourceNodeId == epochingId)
            score += 10;

        if (score > bestScore)
        {
            bestScore = score;
            bestId = n.id;
        }
    }

    return bestId;
}

int findCoherentSplit (const BuilderGraph& graph,
                       const int epochingId,
                       const int bandpowerId,
                       const int labelId)
{
    int bestId = -1;
    int bestScore = -1;

    for (const auto& n : graph.getNodes())
    {
        if (n.kind != BuilderGraph::NodeKind::tool || n.bypassed)
            continue;
        if (BuilderGraphMl::cardKind (n) != BuilderGraphMl::CardKind::trainTestSplit)
            continue;
        if (! mlNodeCoherentWithEpoching (graph, n, epochingId))
            continue;

        if (bandpowerId >= 0 && n.mlDataInputFromNodeId >= 0 && n.mlDataInputFromNodeId != bandpowerId)
            continue;
        if (labelId >= 0 && n.mlTargetInputFromNodeId >= 0 && n.mlTargetInputFromNodeId != labelId)
            continue;

        int score = 1;
        if (bandpowerId >= 0 && n.mlDataInputFromNodeId == bandpowerId)
            score += 5;
        if (labelId >= 0 && n.mlTargetInputFromNodeId == labelId)
            score += 5;
        if (epochingId >= 0 && n.mlEpochingSourceNodeId == epochingId)
            score += 10;

        if (score > bestScore)
        {
            bestScore = score;
            bestId = n.id;
        }
    }

    return bestId;
}

int findCoherentScaler (const BuilderGraph& graph, const int epochingId, const int splitId)
{
    int bestId = -1;
    int bestScore = -1;

    for (const auto& n : graph.getNodes())
    {
        if (n.kind != BuilderGraph::NodeKind::tool || n.bypassed)
            continue;
        if (BuilderGraphMl::cardKind (n) != BuilderGraphMl::CardKind::standardScaler)
            continue;
        if (! mlNodeCoherentWithEpoching (graph, n, epochingId))
            continue;

        if (splitId >= 0 && n.mlDataInputFromNodeId >= 0 && n.mlDataInputFromNodeId != splitId)
            continue;

        int score = 1;
        if (splitId >= 0 && n.mlDataInputFromNodeId == splitId)
            score += 5;
        if (epochingId >= 0 && n.mlEpochingSourceNodeId == epochingId)
            score += 10;

        if (score > bestScore)
        {
            bestScore = score;
            bestId = n.id;
        }
    }

    return bestId;
}

int resolveEpochingForSvmWorkflow (BuilderGraph& graph, BuilderToolLibrary& lib, const int eegNodeId)
{
    const int existing = findCoherentEpochingOnPlan (graph, eegNodeId);
    if (existing >= 0)
        return existing;

    if (eegNodeId < 0)
        return -1;

    juce::File file;
    juce::String title;
    Recording::ToolInstance defaults;
    static const MlToolFileSpec kEpochingSpec {
        "epoching.sbuilder", "EPOCHING", "Epoching", "Epoching"
    };
    if (! loadMlToolFromLibrary (lib, kEpochingSpec, file, title, defaults))
        return -1;

    int attachAfter = eegNodeId;
    const auto chain = graph.getToolChainFromEegNode (eegNodeId);
    if (! chain.empty())
        attachAfter = chain.back();

    const auto* afterNode = graph.findNode (attachAfter);
    juce::Point pos (120, 80);
    if (afterNode != nullptr)
    {
        pos = afterNode->position;
        pos.x += BuilderGraph::cardWidth + 120;
    }

    const int newId = graph.addToolNode (pos, title, kEpochingSpec.builtinId, file.getFullPathName(), defaults, -2);
    if (newId < 0)
        return -1;

    graph.setNodeInput (newId, attachAfter);
    if (auto* ep = graph.findNode (newId))
        BuilderGraphReject::syncEpochingNodeState (*ep);

    return newId;
}

void refreshDlMonitorArtifacts (BuilderGraph& graph, const int recIdx)
{
    if (recIdx < 0)
        return;

    const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
    if (! workDir.isDirectory())
        return;

    for (const auto& n : graph.getNodes())
    {
        if (n.bypassed || ! BuilderGraphDl::isDlHistoryMonitorToolNode (n))
            continue;
        if (n.mlHistoryInputFromNodeId < 0)
            continue;
        const auto hist = workDir.getChildFile ("dl_node_" + juce::String (n.mlHistoryInputFromNodeId))
                              .getChildFile ("history.json");
        if (hist.existsAsFile())
            if (auto* live = graph.findNode (n.id))
                live->dlHistoryJsonPath = hist.getFullPathName();
    }

    for (auto& n : graph.getNodes())
    {
        if (n.bypassed)
            continue;
        if (auto* live = graph.findNode (n.id))
            if (BuilderGraphDl::isDlEvalMonitorToolNode (*live))
                BuilderMlEvaluationRunner::ensureEvaluationJson (graph, *live, workDir);
    }
}

void repairEegnetDlMlLinks (BuilderGraph& graph)
{
    for (const auto& n : graph.getNodes())
    {
        if (BuilderGraphMl::cardKind (n) != BuilderGraphMl::CardKind::trainTestSplit || n.bypassed)
            continue;

        const int epochingId = n.mlEpochingSourceNodeId >= 0
                                   ? n.mlEpochingSourceNodeId
                                   : BuilderGraphMl::findEpochingNodeIdForMlNode (graph, n.id);
        if (epochingId < 0)
            continue;

        int tensorizerId = -1;
        int labelId = -1;
        for (const auto& o : graph.getNodes())
        {
            if (o.bypassed)
                continue;
            const int ep = o.mlEpochingSourceNodeId >= 0
                                 ? o.mlEpochingSourceNodeId
                                 : BuilderGraphMl::findEpochingNodeIdForMlNode (graph, o.id);
            if (ep != epochingId)
                continue;
            if (BuilderGraphDl::cardKind (o) == BuilderGraphDl::CardKind::epochsTensorizer)
                tensorizerId = o.id;
            if (BuilderGraphMl::cardKind (o) == BuilderGraphMl::CardKind::labelExtractor)
                labelId = o.id;
        }

        if (tensorizerId >= 0 && n.mlDataInputFromNodeId != tensorizerId)
            graph.setNodeMlDataInput (n.id, tensorizerId, 0);
        if (labelId >= 0 && n.mlTargetInputFromNodeId != labelId)
            graph.setNodeMlTargetInput (n.id, labelId, 0);
    }

    int fitId = -1;
    int eegnetId = -1;
    int lossMonId = -1;
    int predictId = -1;
    int evalMonId = -1;
    int splitId = -1;
    for (const auto& n : graph.getNodes())
    {
        if (n.bypassed)
            continue;
        if (BuilderGraphEegNet::isEegNetToolNode (n))
            eegnetId = n.id;
        if (BuilderGraphDl::cardKind (n) == BuilderGraphDl::CardKind::neuralNetFit)
            fitId = n.id;
        if (BuilderGraphDl::isDlHistoryMonitorToolNode (n))
            lossMonId = n.id;
        if (BuilderGraphDl::cardKind (n) == BuilderGraphDl::CardKind::neuralNetPredict)
            predictId = n.id;
        if (BuilderGraphDl::isDlEvalMonitorToolNode (n))
            evalMonId = n.id;
        if (BuilderGraphMl::cardKind (n) == BuilderGraphMl::CardKind::trainTestSplit)
            splitId = n.id;
    }

    if (fitId >= 0 && eegnetId >= 0 && splitId >= 0 && predictId >= 0)
        BuilderWorkflowWiring::wireSupervisedSplitPredictChain (graph, fitId, eegnetId, splitId, predictId);

    if (eegnetId >= 0)
    {
        for (const auto& n : graph.getNodes())
        {
            if (n.bypassed)
                continue;
            if (! BuilderGraph::isTopoMonitorToolNode (n) && ! BuilderGraph::isPsdMonitorToolNode (n))
                continue;
            if (n.modelInputFromNodeId < 0 && n.mlDataInputFromNodeId < 0)
                graph.setNodeModelInput (n.id, eegnetId, 0);
        }
    }

    if (fitId >= 0 && lossMonId >= 0)
    {
        if (const auto* mon = graph.findNode (lossMonId))
            if (mon->mlHistoryInputFromNodeId != fitId)
                graph.setNodeMlHistoryInput (lossMonId, fitId, 0);
    }
    if (predictId >= 0 && evalMonId >= 0)
    {
        if (const auto* mon = graph.findNode (evalMonId))
        {
            if (mon->mlPredInputFromNodeId != predictId)
                graph.setNodeMlPredInput (evalMonId, predictId, 0);
            if (splitId >= 0 && mon->mlTargetInputFromNodeId != splitId)
                graph.setNodeMlTargetInput (evalMonId, splitId, 1);
        }
    }
}

void bindMlEpochingSource (BuilderGraph& graph, const int mlNodeId, const int epochingId)
{
    if (mlNodeId < 0 || epochingId < 0)
        return;

    if (auto* n = graph.findNode (mlNodeId))
        if (BuilderGraphMl::acceptsEpochsInput (*n))
            graph.setMlEpochingSource (mlNodeId, epochingId);
}
} // namespace

void MainComponent::placeBuilderSvmMlWorkflowFromLibrary()
{
    BuilderToolLibrary lib;
    lib.setRootDirectory (BuilderToolLibrary::getDefaultRootDirectory());
    lib.refresh();

    static const MlToolFileSpec kTools[] = {
        { "bandpower-extractor.sbuilder", "BANDPOWER EXTRACTOR", "MlBandpowerExtractor", "Bandpower Extractor" },
        { "label-extractor.sbuilder", "LABEL EXTRACTOR", "MlLabelExtractor", "Label Extractor" },
        { "standard-scaler.sbuilder", "STANDARD SCALER", "MlStandardScaler", "Standard Scaler" },
        { "train-test-split.sbuilder", "TRAIN TEST SPLIT", "MlTrainTestSplit", "Train / Test Split" },
        { "svm.sbuilder", "SVM", "SvmClassifier", "SVM (Support Vector Machine)" },
        { "model-fit.sbuilder", "MODEL FIT", "MlModelFit", "Model Fit" },
        { "model-predict.sbuilder", "MODEL PREDICT", "MlModelPredict", "Model Predict" },
    };
    static const MlToolFileSpec kEvalTools[] = {
        { "evaluation-monitor.sbuilder", "EVALUATION MONITOR", "MlEvaluationMonitor", "Evaluation Monitor" },
        { "probability-monitor.sbuilder", "PROBABILITY MONITOR", "MlProbabilityMonitor", "Probability Monitor" },
        { "model-inspector.sbuilder", "UNIVERSAL MODEL INSPECTOR", "MlModelInspector",
          "Universal Model Inspector" },
        { "classification-report-monitor.sbuilder", "CLASSIFICATION REPORT", "ClassificationReportMonitor",
          "Classification Report" },
    };

    constexpr int kColGap = 120;
    constexpr int kRowGap = 40;

    const int eegNodeId = resolveEegNodeIdForMlWorkflow (builderGraph_);
    const int priorEpochingId = findCoherentEpochingOnPlan (builderGraph_, eegNodeId);
    const int epochingId = resolveEpochingForSvmWorkflow (builderGraph_, lib, eegNodeId);

    int ax = 0;
    int ay = 0;
    if (const auto* epoching = builderGraph_.findNode (epochingId))
    {
        ax = epoching->position.x + BuilderGraph::cardWidth + kColGap;
        ay = epoching->position.y;
    }
    else if (const auto* eeg = builderGraph_.findNode (eegNodeId))
    {
        ax = eeg->position.x + BuilderGraph::cardWidth + kColGap;
        ay = eeg->position.y;
    }
    else
    {
        const auto visible = builderCanvas.visibleContentBounds();
        ax = (int) visible.getCentreX() - BuilderGraph::cardWidth - kColGap / 2;
        ay = (int) visible.getCentreY() - 280;
    }

    const Recording* primaryRec = nullptr;
    const int primaryIdx = builderGraph_.getPrimaryRecordingIndex();
    if (primaryIdx >= 0 && primaryIdx < (int) recordings.size())
        primaryRec = recordings[(size_t) primaryIdx].get();

    auto cardHForId = [&] (const int nodeId, const int paramRowsFallback) -> int
    {
        if (const auto* n = builderGraph_.findNode (nodeId))
            return BuilderGraph::cardHeightForNode (*n, primaryRec);
        return BuilderGraph::cardHeightForParamCount (paramRowsFallback, false);
    };

    const int colLeft = ax;
    const int colRight = ax + BuilderGraph::cardWidth + kColGap;
    const int colEval = colLeft + BuilderGraph::cardWidth + kColGap;

    int leftY = ay;
    int rightY = ay;
    auto reserveLeft = [&] () -> juce::Point<int>
    {
        return { colLeft, leftY };
    };
    auto reserveRight = [&] () -> juce::Point<int>
    {
        return { colRight, rightY };
    };
    auto advanceLeft = [&] (const int nodeId, const int paramRowsFallback)
    {
        leftY += cardHForId (nodeId, paramRowsFallback) + kRowGap;
    };
    auto advanceRight = [&] (const int nodeId, const int paramRowsFallback)
    {
        rightY += cardHForId (nodeId, paramRowsFallback) + kRowGap;
    };

    pushBuilderCanvasStateForUndo();

    auto placeOne = [&] (const MlToolFileSpec& spec, juce::Point<int> pos,
                         std::function<void (Recording::ToolInstance&)> tuneDefaults) -> int
    {
        juce::File file;
        juce::String title;
        Recording::ToolInstance defaults;
        loadMlToolFromLibrary (lib, spec, file, title, defaults);
        if (tuneDefaults)
            tuneDefaults (defaults);
        const int id = builderGraph_.addToolNode (pos, title, spec.builtinId, file.getFullPathName(), defaults, -2);
        if (auto* n = builderGraph_.findNode (id))
        {
            if (BuilderGraphMl::isMlPipelineNode (*n))
                BuilderGraphMl::syncNodeState (*n);
            else if (BuilderGraphSvm::isSvmToolNode (*n))
                BuilderGraphSvm::syncSvmNodeState (*n);
        }
        return id;
    };

    juce::StringArray reusedCards;
    if (priorEpochingId == epochingId && epochingId >= 0)
        reusedCards.add ("Epoching");

    auto bumpColumnY = [&] (const int nodeId, int& columnY, const int paramRowsFallback)
    {
        if (const auto* n = builderGraph_.findNode (nodeId))
            columnY = juce::jmax (columnY, n->position.y + cardHForId (nodeId, paramRowsFallback) + kRowGap);
    };

    int bandpowerId = findCoherentMlCard (builderGraph_, BuilderGraphMl::CardKind::bandpowerExtractor, epochingId);
    if (bandpowerId < 0)
        bandpowerId = placeOne (kTools[0], reserveLeft(), nullptr);
    else
        reusedCards.add ("Bandpower");
    bumpColumnY (bandpowerId, leftY, 1);

    int labelId = findCoherentMlCard (builderGraph_, BuilderGraphMl::CardKind::labelExtractor, epochingId);
    if (labelId < 0)
        labelId = placeOne (kTools[1], reserveRight(), nullptr);
    else
        reusedCards.add ("Label");
    bumpColumnY (labelId, rightY, 4);
    if (auto* labelNode = builderGraph_.findNode (labelId))
        BuilderGraphMl::syncNodeState (*labelNode);
    if (auto* featNode = builderGraph_.findNode (bandpowerId))
        BuilderGraphMl::syncNodeState (*featNode);

    const auto splitPos = reserveLeft();
    int splitId = findCoherentSplit (builderGraph_, epochingId, bandpowerId, labelId);
    if (splitId < 0)
    {
        splitId = placeOne (kTools[3], splitPos, [] (Recording::ToolInstance& d)
        {
            d.gain = 0.2f;
        });
    }
    else
        reusedCards.add ("Split");

    if (auto* splitNode = builderGraph_.findNode (splitId))
    {
        splitNode->mlTestSize = 0.2f;
        splitNode->mlShuffle = true;
        BuilderGraphMl::syncNodeState (*splitNode);
    }
    bumpColumnY (splitId, leftY, 2);
    const int splitCardH = cardHForId (splitId, 2);

    int scalerId = findCoherentScaler (builderGraph_, epochingId, splitId);
    if (scalerId < 0)
        scalerId = placeOne (kTools[2], reserveLeft(), nullptr);
    else
        reusedCards.add ("Scaler");
    bumpColumnY (scalerId, leftY, 2);

    const int svmId = placeOne (kTools[4], juce::Point<int> (colRight, splitPos.y), [] (Recording::ToolInstance& d)
    {
        d.orderLow = 0;
        d.gain = 1.0f;
    });
    rightY = juce::jmax (rightY, splitPos.y + splitCardH + kRowGap);
    const int fitId = placeOne (kTools[5], reserveLeft(), nullptr);
    advanceLeft (fitId, 3);
    const int predictId = placeOne (kTools[6], reserveLeft(), nullptr);
    advanceLeft (predictId, 2);

    const auto* predictNode = builderGraph_.findNode (predictId);
    const int evalColX = predictNode != nullptr ? predictNode->position.x + BuilderGraph::cardWidth + kColGap
                                                : colEval;
    const int monitorRowY = predictNode != nullptr ? predictNode->position.y : ay;
    int monitorX = evalColX;
    constexpr int kMonitorHBoxGap = 28;
    int cmId = -1;
    int reportId = -1;
    int rocId = -1;
    int inspectorId = -1;
    for (const auto& evalSpec : kEvalTools)
    {
        const int evalId = placeOne (evalSpec, { monitorX, monitorRowY }, nullptr);
        monitorX += BuilderGraph::cardWidth + kMonitorHBoxGap;
        const juce::String evalFile = evalSpec.sbuilderFile;
        if (evalFile.containsIgnoreCase ("evaluation-monitor")
            || evalFile.containsIgnoreCase ("confusion-matrix"))
            cmId = evalId;
        else if (evalFile.containsIgnoreCase ("probability-monitor")
                 || evalFile.containsIgnoreCase ("roc-auc"))
            rocId = evalId;
        else if (evalFile.containsIgnoreCase ("model-inspector"))
            inspectorId = evalId;
        else if (evalFile.containsIgnoreCase ("classification-report"))
            reportId = evalId;
        if (auto* n = builderGraph_.findNode (evalId))
        {
            if (BuilderGraphConfusionMatrixMonitor::isConfusionMatrixMonitorToolNode (*n))
                BuilderGraphConfusionMatrixMonitor::syncConfusionMatrixMonitorNodeState (*n);
            else if (BuilderGraphClassificationReportMonitor::isClassificationReportMonitorToolNode (*n))
                BuilderGraphClassificationReportMonitor::syncClassificationReportMonitorNodeState (*n);
            else if (BuilderGraphRocAucMonitor::isRocAucMonitorToolNode (*n))
                BuilderGraphRocAucMonitor::syncRocAucMonitorNodeState (*n);
            else if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (*n))
                BuilderGraphMlModelInspector::syncMlModelInspectorNodeState (*n);
        }
    }

    // ML branch: cyan DATA / magenta TGT / yellow MODEL only (never green IN from Epoching to Split).
    builderGraph_.clearInput (splitId);
    builderGraph_.clearInput (bandpowerId);
    builderGraph_.clearInput (labelId);

    if (epochingId >= 0)
    {
        bindMlEpochingSource (builderGraph_, bandpowerId, epochingId);
        bindMlEpochingSource (builderGraph_, labelId, epochingId);
        bindMlEpochingSource (builderGraph_, splitId, epochingId);
    }

    builderGraph_.setNodeMlDataInput (splitId, bandpowerId, 0);
    builderGraph_.setNodeMlTargetInput (splitId, labelId, 0);

    juce::StringArray wiringErrors;
    BuilderWorkflowWiring::wireSupervisedScalerSplitPredictChain (
        builderGraph_, fitId, svmId, splitId, scalerId, predictId, &wiringErrors);

    BuilderWorkflowWiring::wireEvalMonitorsFromSplitTruth (
        builderGraph_, predictId, splitId, cmId, reportId, rocId);

    if (inspectorId >= 0)
    {
        builderGraph_.setNodeModelInput (inspectorId, fitId, 0);
        builderGraph_.setNodeMlDataInput (inspectorId, splitId, 0);
    }

    builderCanvas.repaint();

    juce::String msg =
        "BUILDER - SVM workflow placed: Bandpower + Label -> Split (DATA/TGT) -> Scaler -> Fit <- SVM; "
        "Predict -> monitors (PRED/TRUTH). ";
    msg += BuilderWorkflowWiring::formatWiringErrors (wiringErrors);
    if (! reusedCards.isEmpty())
        msg += "Reused from plan: " + reusedCards.joinIntoString (", ") + ". ";
    if (epochingId >= 0 && eegNodeId >= 0)
    {
        if (builderGraph_.findEpochingNodeIdInEegChain (eegNodeId) == epochingId)
            msg += "Uses Epoching on your EEG chain (epochs.fif). Run after Read/events are set.";
        else
            msg += "Uses existing Epoching on this recording (epochs.fif). Run after Read/events are set.";
    }
    else if (eegNodeId >= 0)
        msg += "Epoching card added on EEG chain — connect Read/events, then Run.";
    else
        msg += "Place an EEG file on the canvas, then Run.";

    if (epochingId >= 0)
    {
        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (epochingId);
        if (recIdx >= 0)
        {
            const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
            if (BuilderRejectRunner::hasEpochsBundle (workDir))
                BuilderGraphMl::syncMlNodesFromEpochsBundle (builderGraph_, recIdx, workDir);
        }
    }

    updateStatus (msg);
}

void MainComponent::placeBuilderRiemannMlWorkflowFromLibrary()
{
    BuilderToolLibrary lib;
    lib.setRootDirectory (BuilderToolLibrary::getDefaultRootDirectory());
    lib.refresh();

    static const MlToolFileSpec kTools[] = {
        { "covariance-estimator.sbuilder", "COVARIANCE ESTIMATOR", "MlCovarianceEstimator", "Covariance Estimator" },
        { "label-extractor.sbuilder", "LABEL EXTRACTOR", "MlLabelExtractor", "Label Extractor" },
        { "train-test-split.sbuilder", "TRAIN TEST SPLIT", "MlTrainTestSplit", "Train / Test Split" },
        { "riemannian-classifier.sbuilder", "RIEMANNIAN CLASSIFIER", "RiemannClassifier", "Riemannian Classifier" },
        { "model-fit.sbuilder", "MODEL FIT", "MlModelFit", "Model Fit" },
        { "model-predict.sbuilder", "MODEL PREDICT", "MlModelPredict", "Model Predict" },
    };
    static const MlToolFileSpec kEvalTools[] = {
        { "evaluation-monitor.sbuilder", "EVALUATION MONITOR", "MlEvaluationMonitor", "Evaluation Monitor" },
        { "probability-monitor.sbuilder", "PROBABILITY MONITOR", "MlProbabilityMonitor", "Probability Monitor" },
        { "model-inspector.sbuilder", "UNIVERSAL MODEL INSPECTOR", "MlModelInspector",
          "Universal Model Inspector" },
        { "classification-report-monitor.sbuilder", "CLASSIFICATION REPORT", "ClassificationReportMonitor",
          "Classification Report" },
        { "riemannian-manifold-viewer.sbuilder", "RIEMANNIAN MANIFOLD VIEWER", "RiemannManifoldMonitor",
          "Riemannian Manifold Viewer" },
    };

    constexpr int kColGap = 120;
    constexpr int kRowGap = 40;

    const int eegNodeId = resolveEegNodeIdForMlWorkflow (builderGraph_);
    const int priorEpochingId = findCoherentEpochingOnPlan (builderGraph_, eegNodeId);
    const int epochingId = resolveEpochingForSvmWorkflow (builderGraph_, lib, eegNodeId);

    int ax = 0;
    int ay = 0;
    if (const auto* epoching = builderGraph_.findNode (epochingId))
    {
        ax = epoching->position.x + BuilderGraph::cardWidth + kColGap;
        ay = epoching->position.y;
    }
    else if (const auto* eeg = builderGraph_.findNode (eegNodeId))
    {
        ax = eeg->position.x + BuilderGraph::cardWidth + kColGap;
        ay = eeg->position.y;
    }
    else
    {
        const auto visible = builderCanvas.visibleContentBounds();
        ax = (int) visible.getCentreX() - BuilderGraph::cardWidth - kColGap / 2;
        ay = (int) visible.getCentreY() - 280;
    }

    const Recording* primaryRec = nullptr;
    const int primaryIdx = builderGraph_.getPrimaryRecordingIndex();
    if (primaryIdx >= 0 && primaryIdx < (int) recordings.size())
        primaryRec = recordings[(size_t) primaryIdx].get();

    auto cardHForId = [&] (const int nodeId, const int paramRowsFallback) -> int
    {
        if (const auto* n = builderGraph_.findNode (nodeId))
            return BuilderGraph::cardHeightForNode (*n, primaryRec);
        return BuilderGraph::cardHeightForParamCount (paramRowsFallback, false);
    };

    const int colLeft = ax;
    const int colRight = ax + BuilderGraph::cardWidth + kColGap;
    const int colEval = colLeft + BuilderGraph::cardWidth + kColGap;

    int leftY = ay;
    int rightY = ay;
    auto reserveLeft = [&] () -> juce::Point<int> { return { colLeft, leftY }; };
    auto reserveRight = [&] () -> juce::Point<int> { return { colRight, rightY }; };
    auto advanceLeft = [&] (const int nodeId, const int paramRowsFallback)
    {
        leftY += cardHForId (nodeId, paramRowsFallback) + kRowGap;
    };
    auto advanceRight = [&] (const int nodeId, const int paramRowsFallback)
    {
        rightY += cardHForId (nodeId, paramRowsFallback) + kRowGap;
    };

    pushBuilderCanvasStateForUndo();

    auto placeOne = [&] (const MlToolFileSpec& spec, juce::Point<int> pos,
                         std::function<void (Recording::ToolInstance&)> tuneDefaults) -> int
    {
        juce::File file;
        juce::String title;
        Recording::ToolInstance defaults;
        loadMlToolFromLibrary (lib, spec, file, title, defaults);
        if (tuneDefaults)
            tuneDefaults (defaults);
        const int id = builderGraph_.addToolNode (pos, title, spec.builtinId, file.getFullPathName(), defaults, -2);
        if (auto* n = builderGraph_.findNode (id))
        {
            if (BuilderGraphMl::isMlPipelineNode (*n))
                BuilderGraphMl::syncNodeState (*n);
            else if (BuilderGraphRiemann::isRiemannClassifierToolNode (*n))
                BuilderGraphRiemann::syncRiemannNodeState (*n);
            else if (BuilderGraphRiemannManifold::isRiemannManifoldMonitorToolNode (*n))
                BuilderGraphRiemannManifold::syncRiemannManifoldNodeState (*n);
        }
        return id;
    };

    juce::StringArray reusedCards;
    if (priorEpochingId == epochingId && epochingId >= 0)
        reusedCards.add ("Epoching");

    auto bumpColumnY = [&] (const int nodeId, int& columnY, const int paramRowsFallback)
    {
        if (const auto* n = builderGraph_.findNode (nodeId))
            columnY = juce::jmax (columnY, n->position.y + cardHForId (nodeId, paramRowsFallback) + kRowGap);
    };

    int covId = findCoherentMlCard (builderGraph_, BuilderGraphMl::CardKind::covarianceEstimator, epochingId);
    if (covId < 0)
        covId = placeOne (kTools[0], reserveLeft(), [] (Recording::ToolInstance& d)
        {
            d.orderLow = 1;
            d.zeroPhase = false;
        });
    else
        reusedCards.add ("Covariance");
    bumpColumnY (covId, leftY, 2);

    int labelId = findCoherentMlCard (builderGraph_, BuilderGraphMl::CardKind::labelExtractor, epochingId);
    if (labelId < 0)
        labelId = placeOne (kTools[1], reserveRight(), nullptr);
    else
        reusedCards.add ("Label");
    bumpColumnY (labelId, rightY, 4);

    const auto splitPos = reserveLeft();
    int splitId = findCoherentSplit (builderGraph_, epochingId, covId, labelId);
    if (splitId < 0)
    {
        splitId = placeOne (kTools[2], splitPos, [] (Recording::ToolInstance& d) { d.gain = 0.2f; });
    }
    else
        reusedCards.add ("Split");

    if (auto* splitNode = builderGraph_.findNode (splitId))
    {
        splitNode->mlTestSize = 0.2f;
        splitNode->mlShuffle = true;
        BuilderGraphMl::syncNodeState (*splitNode);
    }
    bumpColumnY (splitId, leftY, 2);
    const int splitCardH = cardHForId (splitId, 2);

    const int riemannId = placeOne (kTools[3], juce::Point<int> (colRight, splitPos.y), [] (Recording::ToolInstance& d)
    {
        d.orderLow = 1;
        d.gain = 0.0f;
    });
    if (auto* riemannNode = builderGraph_.findNode (riemannId))
    {
        riemannNode->riemannAlgorithm = 1;
        riemannNode->riemannMetric = 0;
        BuilderGraphRiemann::syncRiemannNodeState (*riemannNode);
    }
    rightY = juce::jmax (rightY, splitPos.y + splitCardH + kRowGap);

    const int fitId = placeOne (kTools[4], reserveLeft(), nullptr);
    advanceLeft (fitId, 3);
    const int predictId = placeOne (kTools[5], reserveLeft(), nullptr);
    advanceLeft (predictId, 2);

    const auto* predictNode = builderGraph_.findNode (predictId);
    const int evalColX = predictNode != nullptr ? predictNode->position.x + BuilderGraph::cardWidth + kColGap : colEval;
    const int monitorRowY = predictNode != nullptr ? predictNode->position.y : ay;
    int monitorX = evalColX;
    constexpr int kMonitorHBoxGap = 28;
    int cmId = -1;
    int reportId = -1;
    int rocId = -1;
    int inspectorId = -1;
    int manifoldId = -1;
    for (const auto& evalSpec : kEvalTools)
    {
        const int evalId = placeOne (evalSpec, { monitorX, monitorRowY }, nullptr);
        monitorX += BuilderGraph::cardWidth + kMonitorHBoxGap;
        const juce::String evalFile = evalSpec.sbuilderFile;
        if (evalFile.containsIgnoreCase ("evaluation-monitor")
            || evalFile.containsIgnoreCase ("confusion-matrix"))
            cmId = evalId;
        else if (evalFile.containsIgnoreCase ("probability-monitor")
                 || evalFile.containsIgnoreCase ("roc-auc"))
            rocId = evalId;
        else if (evalFile.containsIgnoreCase ("model-inspector"))
            inspectorId = evalId;
        else if (evalFile.containsIgnoreCase ("classification-report"))
            reportId = evalId;
        else if (evalFile.containsIgnoreCase ("manifold"))
            manifoldId = evalId;
        if (auto* n = builderGraph_.findNode (evalId))
        {
            if (BuilderGraphConfusionMatrixMonitor::isConfusionMatrixMonitorToolNode (*n))
                BuilderGraphConfusionMatrixMonitor::syncConfusionMatrixMonitorNodeState (*n);
            else if (BuilderGraphClassificationReportMonitor::isClassificationReportMonitorToolNode (*n))
                BuilderGraphClassificationReportMonitor::syncClassificationReportMonitorNodeState (*n);
            else if (BuilderGraphRocAucMonitor::isRocAucMonitorToolNode (*n))
                BuilderGraphRocAucMonitor::syncRocAucMonitorNodeState (*n);
            else if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (*n))
                BuilderGraphMlModelInspector::syncMlModelInspectorNodeState (*n);
            else if (BuilderGraphGraphStructureViewer::isGraphStructureViewerToolNode (*n))
                BuilderGraphGraphStructureViewer::syncNodeState (*n);
            else if (BuilderGraphRiemannManifold::isRiemannManifoldMonitorToolNode (*n))
                BuilderGraphRiemannManifold::syncRiemannManifoldNodeState (*n);
        }
    }

    builderGraph_.clearInput (splitId);
    builderGraph_.clearInput (covId);
    builderGraph_.clearInput (labelId);

    if (epochingId >= 0)
    {
        bindMlEpochingSource (builderGraph_, covId, epochingId);
        bindMlEpochingSource (builderGraph_, labelId, epochingId);
        bindMlEpochingSource (builderGraph_, splitId, epochingId);
    }

    builderGraph_.setNodeMlDataInput (splitId, covId, 0);
    builderGraph_.setNodeMlTargetInput (splitId, labelId, 0);

    juce::StringArray wiringErrors;
    BuilderWorkflowWiring::wireSupervisedSplitPredictChain (
        builderGraph_, fitId, riemannId, splitId, predictId, &wiringErrors);

    BuilderWorkflowWiring::wireEvalMonitorsFromSplitTruth (
        builderGraph_, predictId, splitId, cmId, reportId, rocId);

    const int kTruthTestPort = 1;
    if (manifoldId >= 0)
    {
        builderGraph_.setNodeMlDataInput (manifoldId, splitId, 0);
        builderGraph_.setNodeModelInput (manifoldId, fitId, 0);
    }
    if (inspectorId >= 0)
    {
        builderGraph_.setNodeModelInput (inspectorId, fitId, 0);
        builderGraph_.setNodeMlDataInput (inspectorId, splitId, 0);
    }

    builderCanvas.repaint();

    juce::String msg =
        "BUILDER - Riemann workflow: Covariance + Label -> Split -> Fit <- Riemannian Classifier; "
        "Predict -> Evaluation/Probability; Manifold + Model Inspector on fitted model. ";
    msg += BuilderWorkflowWiring::formatWiringErrors (wiringErrors);
    if (! reusedCards.isEmpty())
        msg += "Reused: " + reusedCards.joinIntoString (", ") + ". ";
    if (epochingId >= 0)
        msg += "Run after Epoching/events are ready (epochs.fif).";
    else
        msg += "Add EEG + Epoching, then Run.";

    if (epochingId >= 0)
    {
        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (epochingId);
        if (recIdx >= 0)
        {
            const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
            if (BuilderRejectRunner::hasEpochsBundle (workDir))
                BuilderGraphMl::syncMlNodesFromEpochsBundle (builderGraph_, recIdx, workDir);
        }
    }
    updateStatus (msg);
}

void MainComponent::placeBuilderFbcspWorkflowFromLibrary()
{
    BuilderToolLibrary lib;
    lib.setRootDirectory (BuilderToolLibrary::getDefaultRootDirectory());
    lib.refresh();

    static const MlToolFileSpec kTools[] = {
        { "filter-bank-extractor.sbuilder", "FILTER BANK EXTRACTOR", "MlFilterBankExtractor", "Filter Bank Extractor" },
        { "label-extractor.sbuilder", "LABEL EXTRACTOR", "MlLabelExtractor", "Label Extractor" },
        { "train-test-split.sbuilder", "TRAIN TEST SPLIT", "MlTrainTestSplit", "Train / Test Split" },
        { "fbcsp-classifier.sbuilder", "FBCSP CLASSIFIER", "FbcspClassifier", "FBCSP Classifier" },
        { "model-fit.sbuilder", "MODEL FIT", "MlModelFit", "Model Fit" },
        { "model-predict.sbuilder", "MODEL PREDICT", "MlModelPredict", "Model Predict" },
    };
    static const MlToolFileSpec kEvalTools[] = {
        { "evaluation-monitor.sbuilder", "EVALUATION MONITOR", "MlEvaluationMonitor", "Evaluation Monitor" },
        { "probability-monitor.sbuilder", "PROBABILITY MONITOR", "MlProbabilityMonitor", "Probability Monitor" },
        { "model-inspector.sbuilder", "UNIVERSAL MODEL INSPECTOR", "MlModelInspector", "Universal Model Inspector" },
        { "classification-report-monitor.sbuilder", "CLASSIFICATION REPORT", "ClassificationReportMonitor",
          "Classification Report" },
        { "fbcsp-selection-viewer.sbuilder", "FBCSP SELECTION VIEWER", "FbcspSelectionViewer",
          "FBCSP Selection Viewer" },
    };

    constexpr int kColGap = 120;
    constexpr int kRowGap = 40;

    const int eegNodeId = resolveEegNodeIdForMlWorkflow (builderGraph_);
    const int priorEpochingId = findCoherentEpochingOnPlan (builderGraph_, eegNodeId);
    const int epochingId = resolveEpochingForSvmWorkflow (builderGraph_, lib, eegNodeId);

    int ax = 0;
    int ay = 0;
    if (const auto* epoching = builderGraph_.findNode (epochingId))
    {
        ax = epoching->position.x + BuilderGraph::cardWidth + kColGap;
        ay = epoching->position.y;
    }
    else if (const auto* eeg = builderGraph_.findNode (eegNodeId))
    {
        ax = eeg->position.x + BuilderGraph::cardWidth + kColGap;
        ay = eeg->position.y;
    }
    else
    {
        const auto visible = builderCanvas.visibleContentBounds();
        ax = (int) visible.getCentreX() - BuilderGraph::cardWidth - kColGap / 2;
        ay = (int) visible.getCentreY() - 280;
    }

    const Recording* primaryRec = nullptr;
    const int primaryIdx = builderGraph_.getPrimaryRecordingIndex();
    if (primaryIdx >= 0 && primaryIdx < (int) recordings.size())
        primaryRec = recordings[(size_t) primaryIdx].get();

    auto cardHForId = [&] (const int nodeId, const int paramRowsFallback) -> int
    {
        if (const auto* n = builderGraph_.findNode (nodeId))
            return BuilderGraph::cardHeightForNode (*n, primaryRec);
        return BuilderGraph::cardHeightForParamCount (paramRowsFallback, false);
    };

    const int colLeft = ax;
    const int colRight = ax + BuilderGraph::cardWidth + kColGap;
    const int colEval = colLeft + BuilderGraph::cardWidth + kColGap;

    int leftY = ay;
    int rightY = ay;
    auto reserveLeft = [&] () -> juce::Point<int> { return { colLeft, leftY }; };
    auto reserveRight = [&] () -> juce::Point<int> { return { colRight, rightY }; };
    auto advanceLeft = [&] (const int nodeId, const int paramRowsFallback)
    {
        leftY += cardHForId (nodeId, paramRowsFallback) + kRowGap;
    };
    auto advanceRight = [&] (const int nodeId, const int paramRowsFallback)
    {
        rightY += cardHForId (nodeId, paramRowsFallback) + kRowGap;
    };

    pushBuilderCanvasStateForUndo();

    auto placeOne = [&] (const MlToolFileSpec& spec, juce::Point<int> pos,
                         std::function<void (Recording::ToolInstance&)> tuneDefaults) -> int
    {
        juce::File file;
        juce::String title;
        Recording::ToolInstance defaults;
        loadMlToolFromLibrary (lib, spec, file, title, defaults);
        if (tuneDefaults)
            tuneDefaults (defaults);
        const int id = builderGraph_.addToolNode (pos, title, spec.builtinId, file.getFullPathName(), defaults, -2);
        if (auto* n = builderGraph_.findNode (id))
        {
            if (BuilderGraphMl::isMlPipelineNode (*n))
                BuilderGraphMl::syncNodeState (*n);
            else if (BuilderGraphFilterBankExtractor::isFilterBankExtractorToolNode (*n))
                BuilderGraphFilterBankExtractor::syncNodeState (*n);
            else if (BuilderGraphFbcspClassifier::isFbcspClassifierToolNode (*n))
                BuilderGraphFbcspClassifier::syncNodeState (*n);
            else if (BuilderGraphFbcspSelectionViewer::isFbcspSelectionViewerToolNode (*n))
                BuilderGraphFbcspSelectionViewer::syncNodeState (*n);
        }
        return id;
    };

    juce::StringArray reusedCards;
    if (priorEpochingId == epochingId && epochingId >= 0)
        reusedCards.add ("Epoching");

    auto bumpColumnY = [&] (const int nodeId, int& columnY, const int paramRowsFallback)
    {
        if (const auto* n = builderGraph_.findNode (nodeId))
            columnY = juce::jmax (columnY, n->position.y + cardHForId (nodeId, paramRowsFallback) + kRowGap);
    };

    int fbId = -1;
    for (const auto& n : builderGraph_.getNodes())
    {
        if (BuilderGraphFilterBankExtractor::isFilterBankExtractorToolNode (n) && ! n.bypassed)
        {
            fbId = n.id;
            break;
        }
    }
    if (fbId < 0)
        fbId = placeOne (kTools[0], reserveLeft(), nullptr);
    else
        reusedCards.add ("Filter Bank");
    bumpColumnY (fbId, leftY, 3);

    int labelId = findCoherentMlCard (builderGraph_, BuilderGraphMl::CardKind::labelExtractor, epochingId);
    if (labelId < 0)
        labelId = placeOne (kTools[1], reserveRight(), nullptr);
    else
        reusedCards.add ("Label");
    bumpColumnY (labelId, rightY, 4);

    const auto splitPos = reserveLeft();
    int splitId = findCoherentSplit (builderGraph_, epochingId, fbId, labelId);
    if (splitId < 0)
        splitId = placeOne (kTools[2], splitPos, [] (Recording::ToolInstance& d) { d.gain = 0.2f; });
    else
        reusedCards.add ("Split");

    if (auto* splitNode = builderGraph_.findNode (splitId))
    {
        splitNode->mlTestSize = 0.2f;
        splitNode->mlShuffle = true;
        BuilderGraphMl::syncNodeState (*splitNode);
    }
    bumpColumnY (splitId, leftY, 2);
    const int splitCardH = cardHForId (splitId, 2);

    const int fbcspId = placeOne (kTools[3], juce::Point<int> (colRight, splitPos.y), nullptr);
    if (auto* fbcspNode = builderGraph_.findNode (fbcspId))
        BuilderGraphFbcspClassifier::syncNodeState (*fbcspNode);
    rightY = juce::jmax (rightY, splitPos.y + splitCardH + kRowGap);

    const int fitId = placeOne (kTools[4], reserveLeft(), nullptr);
    advanceLeft (fitId, 3);
    const int predictId = placeOne (kTools[5], reserveLeft(), nullptr);
    advanceLeft (predictId, 2);

    const auto* predictNode = builderGraph_.findNode (predictId);
    const int evalColX = predictNode != nullptr ? predictNode->position.x + BuilderGraph::cardWidth + kColGap : colEval;
    const int monitorRowY = predictNode != nullptr ? predictNode->position.y : ay;
    int monitorX = evalColX;
    constexpr int kMonitorHBoxGap = 28;
    int cmId = -1;
    int reportId = -1;
    int rocId = -1;
    int inspectorId = -1;
    int fbcspViewId = -1;
    for (const auto& evalSpec : kEvalTools)
    {
        const int evalId = placeOne (evalSpec, { monitorX, monitorRowY }, nullptr);
        monitorX += BuilderGraph::cardWidth + kMonitorHBoxGap;
        const juce::String evalFile = evalSpec.sbuilderFile;
        if (evalFile.containsIgnoreCase ("evaluation-monitor")
            || evalFile.containsIgnoreCase ("confusion-matrix"))
            cmId = evalId;
        else if (evalFile.containsIgnoreCase ("probability-monitor")
                 || evalFile.containsIgnoreCase ("roc-auc"))
            rocId = evalId;
        else if (evalFile.containsIgnoreCase ("model-inspector"))
            inspectorId = evalId;
        else if (evalFile.containsIgnoreCase ("classification-report"))
            reportId = evalId;
        else if (evalFile.containsIgnoreCase ("fbcsp-selection"))
            fbcspViewId = evalId;
        if (auto* n = builderGraph_.findNode (evalId))
        {
            if (BuilderGraphConfusionMatrixMonitor::isConfusionMatrixMonitorToolNode (*n))
                BuilderGraphConfusionMatrixMonitor::syncConfusionMatrixMonitorNodeState (*n);
            else if (BuilderGraphClassificationReportMonitor::isClassificationReportMonitorToolNode (*n))
                BuilderGraphClassificationReportMonitor::syncClassificationReportMonitorNodeState (*n);
            else if (BuilderGraphRocAucMonitor::isRocAucMonitorToolNode (*n))
                BuilderGraphRocAucMonitor::syncRocAucMonitorNodeState (*n);
            else if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (*n))
                BuilderGraphMlModelInspector::syncMlModelInspectorNodeState (*n);
            else if (BuilderGraphFbcspSelectionViewer::isFbcspSelectionViewerToolNode (*n))
                BuilderGraphFbcspSelectionViewer::syncNodeState (*n);
        }
    }

    builderGraph_.clearInput (splitId);
    builderGraph_.clearInput (fbId);
    builderGraph_.clearInput (labelId);

    if (epochingId >= 0)
    {
        bindMlEpochingSource (builderGraph_, fbId, epochingId);
        bindMlEpochingSource (builderGraph_, labelId, epochingId);
        bindMlEpochingSource (builderGraph_, splitId, epochingId);
    }

    builderGraph_.setNodeMlDataInput (splitId, fbId, 0);
    builderGraph_.setNodeMlTargetInput (splitId, labelId, 0);

    juce::StringArray wiringErrors;
    BuilderWorkflowWiring::wireSupervisedSplitPredictChain (
        builderGraph_, fitId, fbcspId, splitId, predictId, &wiringErrors);

    BuilderWorkflowWiring::wireEvalMonitorsFromSplitTruth (
        builderGraph_, predictId, splitId, cmId, reportId, rocId);

    if (inspectorId >= 0)
    {
        builderGraph_.setNodeModelInput (inspectorId, fitId, 0);
        builderGraph_.setNodeMlDataInput (inspectorId, splitId, 0);
    }
    if (fbcspViewId >= 0)
        builderGraph_.setNodeModelInput (fbcspViewId, fitId, 0);

    builderCanvas.repaint();

    juce::String msg =
        "BUILDER - FBCSP workflow: Filter Bank + Label -> Split -> Fit <- FBCSP Classifier; "
        "Predict -> Evaluation; FBCSP Selection Viewer on fitted model. ";
    msg += BuilderWorkflowWiring::formatWiringErrors (wiringErrors);
    if (! reusedCards.isEmpty())
        msg += "Reused: " + reusedCards.joinIntoString (", ") + ". ";
    if (epochingId >= 0)
        msg += "Run after Epoching/events are ready (epochs.fif).";
    else
        msg += "Add EEG + Epoching, then Run.";

    if (epochingId >= 0)
    {
        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (epochingId);
        if (recIdx >= 0)
        {
            const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
            if (BuilderRejectRunner::hasEpochsBundle (workDir))
                BuilderGraphMl::syncMlNodesFromEpochsBundle (builderGraph_, recIdx, workDir);
        }
    }
    updateStatus (msg);
}

void MainComponent::placeBuilderXdawnWorkflowFromLibrary()
{
    BuilderToolLibrary lib;
    lib.setRootDirectory (BuilderToolLibrary::getDefaultRootDirectory());
    lib.refresh();

    static const MlToolFileSpec kTools[] = {
        { "xdawn-spatial-filter.sbuilder", "XDAWN SPATIAL FILTER", "XdawnSpatialFilter", "xDAWN Spatial Filter" },
        { "label-extractor.sbuilder", "LABEL EXTRACTOR", "MlLabelExtractor", "Label Extractor" },
        { "epochs-vectorizer.sbuilder", "EPOCHS VECTORIZER", "MlEpochsVectorizer", "Epochs Vectorizer" },
        { "train-test-split.sbuilder", "TRAIN TEST SPLIT", "MlTrainTestSplit", "Train / Test Split" },
        { "xdawn-classifier.sbuilder", "XDAWN CLASSIFIER", "XdawnClassifier", "xDAWN Classifier" },
        { "model-fit.sbuilder", "MODEL FIT", "MlModelFit", "Model Fit" },
        { "model-predict.sbuilder", "MODEL PREDICT", "MlModelPredict", "Model Predict" },
    };
    static const MlToolFileSpec kEvalTools[] = {
        { "evaluation-monitor.sbuilder", "EVALUATION MONITOR", "MlEvaluationMonitor", "Evaluation Monitor" },
        { "probability-monitor.sbuilder", "PROBABILITY MONITOR", "MlProbabilityMonitor", "Probability Monitor" },
        { "classification-report-monitor.sbuilder", "CLASSIFICATION REPORT", "ClassificationReportMonitor",
          "Classification Report" },
        { "xdawn-erp-viewer.sbuilder", "XDAWN ERP VIEWER", "XdawnErpViewer", "ERP / xDAWN Enhancer Viewer" },
    };

    constexpr int kColGap = 120;
    constexpr int kRowGap = 40;

    const int eegNodeId = resolveEegNodeIdForMlWorkflow (builderGraph_);
    const int epochingId = resolveEpochingForSvmWorkflow (builderGraph_, lib, eegNodeId);

    int ax = 0;
    int ay = 0;
    if (const auto* epoching = builderGraph_.findNode (epochingId))
    {
        ax = epoching->position.x + BuilderGraph::cardWidth + kColGap;
        ay = epoching->position.y;
        if (auto* ep = builderGraph_.findNode (epochingId))
        {
            ep->rejectEpochTmin = -0.1f;
            ep->rejectEpochTmax = 0.7f;
            BuilderGraphReject::syncEpochingNodeState (*ep);
        }
    }
    else if (const auto* eeg = builderGraph_.findNode (eegNodeId))
    {
        ax = eeg->position.x + BuilderGraph::cardWidth + kColGap;
        ay = eeg->position.y;
    }
    else
    {
        const auto visible = builderCanvas.visibleContentBounds();
        ax = (int) visible.getCentreX() - BuilderGraph::cardWidth - kColGap / 2;
        ay = (int) visible.getCentreY() - 280;
    }

    const Recording* primaryRec = nullptr;
    const int primaryIdx = builderGraph_.getPrimaryRecordingIndex();
    if (primaryIdx >= 0 && primaryIdx < (int) recordings.size())
        primaryRec = recordings[(size_t) primaryIdx].get();

    auto cardHForId = [&] (const int nodeId, const int paramRowsFallback) -> int
    {
        if (const auto* n = builderGraph_.findNode (nodeId))
            return BuilderGraph::cardHeightForNode (*n, primaryRec);
        return BuilderGraph::cardHeightForParamCount (paramRowsFallback, false);
    };

    const int colLeft = ax;
    const int colMid = ax + BuilderGraph::cardWidth + kColGap;
    const int colRight = colMid + BuilderGraph::cardWidth + kColGap;

    int leftY = ay;
    int midY = ay;
    int rightY = ay;
    auto reserveLeft = [&] () -> juce::Point<int> { return { colLeft, leftY }; };
    auto reserveMid = [&] () -> juce::Point<int> { return { colMid, midY }; };
    auto reserveRight = [&] () -> juce::Point<int> { return { colRight, rightY }; };
    auto advanceLeft = [&] (const int nodeId, const int rows)
    {
        leftY += cardHForId (nodeId, rows) + kRowGap;
    };
    auto advanceMid = [&] (const int nodeId, const int rows)
    {
        midY += cardHForId (nodeId, rows) + kRowGap;
    };
    auto advanceRight = [&] (const int nodeId, const int rows)
    {
        rightY += cardHForId (nodeId, rows) + kRowGap;
    };

    pushBuilderCanvasStateForUndo();

    auto placeOne = [&] (const MlToolFileSpec& spec, juce::Point<int> pos) -> int
    {
        juce::File file;
        juce::String title;
        Recording::ToolInstance defaults;
        loadMlToolFromLibrary (lib, spec, file, title, defaults);
        const int id = builderGraph_.addToolNode (pos, title, spec.builtinId, file.getFullPathName(), defaults, -2);
        if (auto* n = builderGraph_.findNode (id))
        {
            if (BuilderGraphMl::isMlPipelineNode (*n))
                BuilderGraphMl::syncNodeState (*n);
            else if (BuilderGraphXdawnSpatialFilter::isXdawnSpatialFilterToolNode (*n))
                BuilderGraphXdawnSpatialFilter::syncNodeState (*n);
            else if (BuilderGraphXdawnClassifier::isXdawnClassifierToolNode (*n))
                BuilderGraphXdawnClassifier::syncNodeState (*n);
            else if (BuilderGraphXdawnErpViewer::isXdawnErpViewerToolNode (*n))
                BuilderGraphXdawnErpViewer::syncNodeState (*n);
        }
        return id;
    };

    const int xdawnId = placeOne (kTools[0], reserveLeft());
    advanceLeft (xdawnId, 2);
    const int labelId = placeOne (kTools[1], reserveRight());
    advanceRight (labelId, 4);
    const int vecId = placeOne (kTools[2], reserveMid());
    advanceMid (vecId, 1);
    const int splitId = placeOne (kTools[3], reserveLeft());
    if (auto* splitNode = builderGraph_.findNode (splitId))
    {
        splitNode->mlTestSize = 0.2f;
        splitNode->mlShuffle = true;
        BuilderGraphMl::syncNodeState (*splitNode);
    }
    advanceLeft (splitId, 2);
    const int clfId = placeOne (kTools[4], reserveRight());
    advanceRight (clfId, 1);
    const int fitId = placeOne (kTools[5], reserveLeft());
    advanceLeft (fitId, 3);
    const int predictId = placeOne (kTools[6], reserveLeft());
    advanceLeft (predictId, 2);

    const auto* predictNode = builderGraph_.findNode (predictId);
    const int evalX = predictNode != nullptr ? predictNode->position.x + BuilderGraph::cardWidth + kColGap : colRight;
    const int evalY = predictNode != nullptr ? predictNode->position.y : ay;
    int monitorX = evalX;
    int cmId = -1;
    int rocId = -1;
    int reportId = -1;
    int erpViewId = -1;
    for (const auto& evalSpec : kEvalTools)
    {
        const int evalId = placeOne (evalSpec, { monitorX, evalY });
        monitorX += BuilderGraph::cardWidth + 28;
        const juce::String evalFile = evalSpec.sbuilderFile;
        if (evalFile.containsIgnoreCase ("evaluation"))
            cmId = evalId;
        else if (evalFile.containsIgnoreCase ("probability"))
            rocId = evalId;
        else if (evalFile.containsIgnoreCase ("classification-report"))
            reportId = evalId;
        else if (evalFile.containsIgnoreCase ("erp"))
            erpViewId = evalId;
        if (auto* n = builderGraph_.findNode (evalId))
            BuilderGraphXdawnErpViewer::syncNodeState (*n);
    }

    if (epochingId >= 0)
    {
        bindMlEpochingSource (builderGraph_, xdawnId, epochingId);
        bindMlEpochingSource (builderGraph_, labelId, epochingId);
        bindMlEpochingSource (builderGraph_, splitId, epochingId);
    }

    builderGraph_.setNodeMlTargetInput (xdawnId, labelId, 0);
    builderGraph_.setNodeMlDataInput (vecId, xdawnId, 0);
    builderGraph_.setNodeMlDataInput (splitId, vecId, 0);
    builderGraph_.setNodeMlTargetInput (splitId, labelId, 0);

    juce::StringArray wiringErrors;
    BuilderWorkflowWiring::wireSupervisedSplitPredictChain (
        builderGraph_, fitId, clfId, splitId, predictId, &wiringErrors);

    if (erpViewId >= 0)
    {
        builderGraph_.setNodeModelInput (erpViewId, xdawnId, 0);
        builderGraph_.setNodeMlDataInput (erpViewId, xdawnId, 0);
    }
    BuilderWorkflowWiring::wireEvalMonitorsFromSplitTruth (
        builderGraph_, predictId, splitId, cmId, reportId, rocId);

    builderCanvas.repaint();
    juce::String xdawnMsg =
        "BUILDER - xDAWN P300 workflow: Epoching (-0.1..0.7 s) -> xDAWN + Labels -> Vectorizer -> Split -> "
        "BLDA/SVM Fit; ERP Viewer on xDAWN MODEL+DATA. Run pipeline after events are ready.";
    xdawnMsg += BuilderWorkflowWiring::formatWiringErrors (wiringErrors);
    updateStatus (xdawnMsg);
}

void MainComponent::placeBuilderRiemannAutoencoderWorkflowFromLibrary()
{
    BuilderToolLibrary lib;
    lib.setRootDirectory (BuilderToolLibrary::getDefaultRootDirectory());
    lib.refresh();

    static const MlToolFileSpec kAeTools[] = {
        { "epochs-tensorizer.sbuilder", "EPOCHS TENSORIZER", "DlEpochsTensorizer", "Epochs Vectorizer" },
        { "label-extractor.sbuilder", "LABEL EXTRACTOR", "MlLabelExtractor", "Label Extractor" },
        { "autoencoder-architecture.sbuilder", "AUTOENCODER ARCHITECTURE", "DlAutoencoderArchitecture",
          "Autoencoder Architecture" },
        { "neural-net-fit.sbuilder", "NEURAL NET FIT", "DlNeuralNetFit", "Neural Net Fit" },
        { "neural-net-predict.sbuilder", "NEURAL NET PREDICT", "DlNeuralNetPredict", "Neural Net Predict" },
        { "signal-reconstruction-monitor.sbuilder", "SIGNAL RECONSTRUCTION MONITOR", "SignalReconstructionMonitor",
          "Signal Reconstruction Monitor" },
        { "latent-space-explorer.sbuilder", "LATENT SPACE EXPLORER", "LatentSpaceExplorer", "Latent Space Explorer" },
        { "training-history.sbuilder", "TRAINING HISTORY", "MlTrainingHistoryMonitor", "Training History" },
    };

    constexpr int kColGap = 120;
    constexpr int kRowGap = 40;
    const int eegNodeId = resolveEegNodeIdForMlWorkflow (builderGraph_);
    const int epochingId = resolveEpochingForSvmWorkflow (builderGraph_, lib, eegNodeId);

    int ax = 0, ay = 0;
    if (const auto* epoching = builderGraph_.findNode (epochingId))
    {
        ax = epoching->position.x + BuilderGraph::cardWidth + kColGap;
        ay = epoching->position.y;
    }

    const Recording* primaryRec = nullptr;
    const int primaryIdx = builderGraph_.getPrimaryRecordingIndex();
    if (primaryIdx >= 0 && primaryIdx < (int) recordings.size())
        primaryRec = recordings[(size_t) primaryIdx].get();

    pushBuilderCanvasStateForUndo();

    auto placeOne = [&] (const MlToolFileSpec& spec, juce::Point<int> pos) -> int
    {
        juce::File file;
        juce::String title;
        Recording::ToolInstance defaults;
        loadMlToolFromLibrary (lib, spec, file, title, defaults);
        const int id = builderGraph_.addToolNode (pos, title, spec.builtinId, file.getFullPathName(), defaults, -2);
        if (auto* n = builderGraph_.findNode (id))
        {
            if (BuilderGraphAutoencoder::isAutoencoderArchitectureToolNode (*n))
                BuilderGraphAutoencoder::syncAutoencoderNodeState (*n);
            else if (BuilderGraphDl::isDlPipelineNode (*n))
                BuilderGraphDl::syncNodeState (*n);
            else if (BuilderGraphReconMonitor::isSignalReconstructionMonitorToolNode (*n))
                BuilderGraphReconMonitor::syncNodeState (*n);
            else if (BuilderGraphLatentExplorer::isLatentSpaceExplorerToolNode (*n))
                BuilderGraphLatentExplorer::syncNodeState (*n);
            else if (BuilderGraphMl::isMlPipelineNode (*n))
                BuilderGraphMl::syncNodeState (*n);
        }
        return id;
    };

    auto cardH = [&] (const int id, const int rows) -> int
    {
        if (const auto* n = builderGraph_.findNode (id))
            return BuilderGraph::cardHeightForNode (*n, primaryRec);
        return BuilderGraph::cardHeightForParamCount (rows, false);
    };

    const int colA = ax;
    const int colB = ax + BuilderGraph::cardWidth + kColGap;
    const int colC = colB + BuilderGraph::cardWidth + kColGap;
    int y = ay;

    const int tensorizerId = placeOne (kAeTools[0], { colA, y });
    y += cardH (tensorizerId, 3) + kRowGap;
    const int labelId = placeOne (kAeTools[1], { colC, ay });
    const int archId = placeOne (kAeTools[2], { colA, y });
    y += cardH (archId, 3) + kRowGap;
    const int fitId = placeOne (kAeTools[3], { colA, y });
    const int predId = placeOne (kAeTools[4], { colB, ay });
    const int reconId = placeOne (kAeTools[5], { colC, ay + cardH (predId, 4) + kRowGap });
    const int latentId = placeOne (kAeTools[6], { colC, ay });
    const int histId = placeOne (kAeTools[7], { colB, ay + cardH (predId, 4) + kRowGap });

    if (epochingId >= 0)
    {
        builderGraph_.setNodeInput (tensorizerId, epochingId);
        bindMlEpochingSource (builderGraph_, labelId, epochingId);
    }
    if (auto* labelNode = builderGraph_.findNode (labelId))
    builderGraph_.setNodeModelInput (fitId, archId, 0);
    builderGraph_.setNodeMlDataInput (fitId, tensorizerId, 0);

    builderGraph_.setNodeModelInput (predId, fitId, 0);
    builderGraph_.setNodeMlDataInput (predId, tensorizerId, 0);

    builderGraph_.setNodeMlPredInput (reconId, predId, 0);
    builderGraph_.setNodeMlTargetInput (reconId, predId, 0);

    builderGraph_.setNodeModelInput (latentId, fitId, 0);
    builderGraph_.setNodeMlDataInput (latentId, predId, 0);
    builderGraph_.setNodeMlTargetInput (latentId, labelId, 0);

    builderGraph_.setNodeMlHistoryInput (histId, fitId, 0);

    if (epochingId >= 0)
    {
        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (epochingId);
        if (recIdx >= 0)
        {
            const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
            if (BuilderRejectRunner::hasEpochsBundle (workDir))
                BuilderGraphMl::syncMlNodesFromEpochsBundle (builderGraph_, recIdx, workDir);
        }
    }

    builderCanvas.repaint();
    updateStatus ("BUILDER - Riemann Autoencoder workflow (unsupervised MSE Fit, Reconstruction + Latent viewers)");
}

void MainComponent::placeBuilderSnnWorkflowFromLibrary()
{
    BuilderToolLibrary lib;
    lib.setRootDirectory (BuilderToolLibrary::getDefaultRootDirectory());
    lib.refresh();

    static const MlToolFileSpec kSnnTools[] = {
        { "epochs-tensorizer.sbuilder", "EPOCHS TENSORIZER", "DlEpochsTensorizer", "Epochs Tensorizer" },
        { "spike-encoder.sbuilder", "SPIKE ENCODER", "DlSpikeEncoder", "Spike Encoder" },
        { "label-extractor.sbuilder", "LABEL EXTRACTOR", "MlLabelExtractor", "Label Extractor" },
        { "train-test-split.sbuilder", "TRAIN TEST SPLIT", "MlTrainTestSplit", "Train / Test Split" },
        { "snn-architecture.sbuilder", "SNN ARCHITECTURE", "DlSnnArchitecture", "SNN Architecture" },
        { "neural-net-fit.sbuilder", "NEURAL NET FIT", "DlNeuralNetFit", "Neural Net Fit" },
        { "neural-net-predict.sbuilder", "NEURAL NET PREDICT", "DlNeuralNetPredict", "Neural Net Predict" },
        { "snn-raster-monitor.sbuilder", "SNN RASTER MONITOR", "SnnRasterMonitor", "Raster Plot & Membrane Viewer" },
        { "training-history.sbuilder", "TRAINING HISTORY", "MlTrainingHistoryMonitor", "Training History" },
    };

    constexpr int kColGap = 120;
    constexpr int kRowGap = 40;
    const int eegNodeId = resolveEegNodeIdForMlWorkflow (builderGraph_);
    const int epochingId = resolveEpochingForSvmWorkflow (builderGraph_, lib, eegNodeId);

    int ax = 0, ay = 0;
    if (const auto* epoching = builderGraph_.findNode (epochingId))
    {
        ax = epoching->position.x + BuilderGraph::cardWidth + kColGap;
        ay = epoching->position.y;
    }

    const Recording* primaryRec = nullptr;
    const int primaryIdx = builderGraph_.getPrimaryRecordingIndex();
    if (primaryIdx >= 0 && primaryIdx < (int) recordings.size())
        primaryRec = recordings[(size_t) primaryIdx].get();

    pushBuilderCanvasStateForUndo();

    auto placeOne = [&] (const MlToolFileSpec& spec, juce::Point<int> pos) -> int
    {
        juce::File file;
        juce::String title;
        Recording::ToolInstance defaults;
        loadMlToolFromLibrary (lib, spec, file, title, defaults);
        const int id = builderGraph_.addToolNode (pos, title, spec.builtinId, file.getFullPathName(), defaults, -2);
        if (auto* n = builderGraph_.findNode (id))
        {
            if (BuilderGraphSpikeEncoder::isSpikeEncoderToolNode (*n))
                BuilderGraphSpikeEncoder::syncSpikeEncoderNodeState (*n);
            else if (BuilderGraphSnn::isSnnArchitectureToolNode (*n))
                BuilderGraphSnn::syncSnnNodeState (*n);
            else if (BuilderGraphSnnRasterMonitor::isSnnRasterMonitorToolNode (*n))
                BuilderGraphSnnRasterMonitor::syncNodeState (*n);
            else if (BuilderGraphDl::isDlPipelineNode (*n))
                BuilderGraphDl::syncNodeState (*n);
            else if (BuilderGraphMl::isMlPipelineNode (*n))
                BuilderGraphMl::syncNodeState (*n);
            else if (BuilderGraphDl::isDlHistoryMonitorToolNode (*n))
                BuilderGraphDl::syncDlHistoryMonitorNodeState (*n);
        }
        return id;
    };

    auto cardH = [&] (const int id, const int rows) -> int
    {
        if (const auto* n = builderGraph_.findNode (id))
            return BuilderGraph::cardHeightForNode (*n, primaryRec);
        return BuilderGraph::cardHeightForParamCount (rows, false);
    };

    const int colA = ax;
    const int colB = ax + BuilderGraph::cardWidth + kColGap;
    const int colC = colB + BuilderGraph::cardWidth + kColGap;
    int y = ay;

    const int tensorizerId = placeOne (kSnnTools[0], { colA, y });
    y += cardH (tensorizerId, 3) + kRowGap;
    const int encoderId = placeOne (kSnnTools[1], { colA, y });
    y += cardH (encoderId, 3) + kRowGap;
    const int labelId = placeOne (kSnnTools[2], { colC, ay });
    const int splitId = placeOne (kSnnTools[3], { colC, ay + cardH (labelId, 4) + kRowGap });
    const int archId = placeOne (kSnnTools[4], { colA, y });
    const int fitId = placeOne (kSnnTools[5], { colA, y + cardH (archId, 3) + kRowGap });
    const int predId = placeOne (kSnnTools[6], { colB, ay });
    const int rasterId = placeOne (kSnnTools[7], { colB, ay + cardH (predId, 4) + kRowGap });
    const int histId = placeOne (kSnnTools[8], { colC, ay + cardH (labelId, 4) + cardH (splitId, 3) + kRowGap });

    if (epochingId >= 0)
    {
        builderGraph_.setNodeInput (tensorizerId, epochingId);
        bindMlEpochingSource (builderGraph_, labelId, epochingId);
        bindMlEpochingSource (builderGraph_, splitId, epochingId);
    }
    if (auto* labelNode = builderGraph_.findNode (labelId))
    if (auto* splitNode = builderGraph_.findNode (splitId))
    {
        splitNode->mlTestSize = 0.2f;
        splitNode->mlShuffle = true;
        BuilderGraphMl::syncNodeState (*splitNode);
    }

    builderGraph_.setNodeMlDataInput (encoderId, tensorizerId, 0);
    builderGraph_.setNodeModelInput (fitId, archId, 0);
    builderGraph_.setNodeMlSpikesInput (fitId, encoderId, 0);
    builderGraph_.setNodeMlDataInput (splitId, tensorizerId, 0);
    builderGraph_.setNodeMlTargetInput (splitId, labelId, 0);
    builderGraph_.setNodeMlTargetInput (fitId, splitId, 0);

    builderGraph_.setNodeModelInput (predId, fitId, 0);
    builderGraph_.setNodeMlSpikesInput (predId, encoderId, 0);

    builderGraph_.setNodeModelInput (rasterId, predId, 0);
    builderGraph_.setNodeMlSpikesInput (rasterId, predId, 0);

    builderGraph_.setNodeMlHistoryInput (histId, fitId, 0);

    if (epochingId >= 0)
    {
        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (epochingId);
        if (recIdx >= 0)
        {
            const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
            if (BuilderRejectRunner::hasEpochsBundle (workDir))
                BuilderGraphMl::syncMlNodesFromEpochsBundle (builderGraph_, recIdx, workDir);
        }
    }

    builderCanvas.repaint();
    updateStatus ("BUILDER - SNN workflow (Spike Encoder -> surrogate-gradient Fit -> Raster/Membrane viewer)");
}

void MainComponent::placeBuilderDomainAdaptationWorkflowFromLibrary()
{
    BuilderToolLibrary lib;
    lib.setRootDirectory (BuilderToolLibrary::getDefaultRootDirectory());
    lib.refresh();

    static const MlToolFileSpec kDaTools[] = {
        { "epochs-tensorizer.sbuilder", "EPOCHS TENSORIZER", "DlEpochsTensorizer", "Epochs Tensorizer" },
        { "label-extractor.sbuilder", "LABEL EXTRACTOR", "MlLabelExtractor", "Label Extractor" },
        { "domain-splitter.sbuilder", "DOMAIN SPLITTER", "DlDomainSplitter", "Domain Splitter" },
        { "transfer-learning-architecture.sbuilder", "TRANSFER LEARNING ARCHITECTURE", "DlTransferLearningArchitecture",
          "Transfer Learning Architecture" },
        { "neural-net-fit.sbuilder", "NEURAL NET FIT", "DlNeuralNetFit", "Neural Net Fit" },
        { "domain-alignment-monitor.sbuilder", "DOMAIN ALIGNMENT MONITOR", "DlDomainAlignmentMonitor",
          "Domain Alignment Monitor" },
        { "training-history.sbuilder", "TRAINING HISTORY", "MlTrainingHistoryMonitor", "Training History" },
    };

    constexpr int kColGap = 120;
    constexpr int kRowGap = 40;
    const int eegNodeId = resolveEegNodeIdForMlWorkflow (builderGraph_);
    const int epochingId = resolveEpochingForSvmWorkflow (builderGraph_, lib, eegNodeId);

    int ax = 0, ay = 0;
    if (const auto* epoching = builderGraph_.findNode (epochingId))
    {
        ax = epoching->position.x + BuilderGraph::cardWidth + kColGap;
        ay = epoching->position.y;
    }

    const Recording* primaryRec = nullptr;
    const int primaryIdx = builderGraph_.getPrimaryRecordingIndex();
    if (primaryIdx >= 0 && primaryIdx < (int) recordings.size())
        primaryRec = recordings[(size_t) primaryIdx].get();

    pushBuilderCanvasStateForUndo();

    auto placeOne = [&] (const MlToolFileSpec& spec, juce::Point<int> pos) -> int
    {
        juce::File file;
        juce::String title;
        Recording::ToolInstance defaults;
        loadMlToolFromLibrary (lib, spec, file, title, defaults);
        const int id = builderGraph_.addToolNode (pos, title, spec.builtinId, file.getFullPathName(), defaults, -2);
        if (auto* n = builderGraph_.findNode (id))
        {
            if (BuilderGraphDomainSplitter::isDomainSplitterToolNode (*n))
                BuilderGraphDomainSplitter::syncDomainSplitterNodeState (*n);
            else if (BuilderGraphTransferLearning::isTransferLearningArchitectureToolNode (*n))
                BuilderGraphTransferLearning::syncTransferLearningNodeState (*n);
            else if (BuilderGraphDomainAlignmentMonitor::isDomainAlignmentMonitorToolNode (*n))
                BuilderGraphDomainAlignmentMonitor::syncNodeState (*n);
            else if (BuilderGraphDl::isDlPipelineNode (*n))
                BuilderGraphDl::syncNodeState (*n);
            else if (BuilderGraphMl::isMlPipelineNode (*n))
                BuilderGraphMl::syncNodeState (*n);
        }
        return id;
    };

    auto cardH = [&] (const int id, const int rows) -> int
    {
        if (const auto* n = builderGraph_.findNode (id))
            return BuilderGraph::cardHeightForNode (*n, primaryRec);
        return BuilderGraph::cardHeightForParamCount (rows, false);
    };

    const int colA = ax;
    const int colB = ax + BuilderGraph::cardWidth + kColGap;
    const int colC = colB + BuilderGraph::cardWidth + kColGap;
    int y = ay;

    const int tensorizerId = placeOne (kDaTools[0], { colA, y });
    y += cardH (tensorizerId, 3) + kRowGap;
    const int splitterId = placeOne (kDaTools[2], { colA, y });
    y += cardH (splitterId, 2) + kRowGap;
    const int archId = placeOne (kDaTools[3], { colA, y });
    const int fitId = placeOne (kDaTools[4], { colA, y + cardH (archId, 2) + kRowGap });
    const int labelId = placeOne (kDaTools[1], { colC, ay });
    const int monitorId = placeOne (kDaTools[5], { colB, ay });
    const int histId = placeOne (kDaTools[6], { colB, ay + cardH (monitorId, 5) + kRowGap });

    if (epochingId >= 0)
    {
        builderGraph_.setNodeInput (tensorizerId, epochingId);
        bindMlEpochingSource (builderGraph_, labelId, epochingId);
        bindMlEpochingSource (builderGraph_, splitterId, epochingId);
    }
    if (auto* labelNode = builderGraph_.findNode (labelId))
    builderGraph_.setNodeMlDataInput (splitterId, tensorizerId, 0);
    builderGraph_.setNodeMlTargetInput (splitterId, labelId, 0);

    builderGraph_.setNodeModelInput (fitId, archId, 0);
    builderGraph_.setNodeMlDataInput (fitId, splitterId, 0);
    builderGraph_.setNodeMlDomainTargetDataInput (fitId, splitterId, 1);
    builderGraph_.setNodeMlTargetInput (fitId, labelId, 0);

    builderGraph_.setNodeModelInput (monitorId, fitId, 0);
    builderGraph_.setNodeMlDataInput (monitorId, splitterId, 0);
    builderGraph_.setNodeMlDomainTargetDataInput (monitorId, splitterId, 1);

    builderGraph_.setNodeMlHistoryInput (histId, fitId, 0);

    if (epochingId >= 0)
    {
        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (epochingId);
        if (recIdx >= 0)
        {
            const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
            if (BuilderRejectRunner::hasEpochsBundle (workDir))
                BuilderGraphMl::syncMlNodesFromEpochsBundle (builderGraph_, recIdx, workDir);
        }
    }

    builderCanvas.repaint();
    updateStatus ("BUILDER - Domain Adaptation workflow (DANN/CORAL/Procrustes, dual-domain Fit, alignment monitor)");
}

void MainComponent::placeBuilderGnnWorkflowFromLibrary()
{
    BuilderToolLibrary lib;
    lib.setRootDirectory (BuilderToolLibrary::getDefaultRootDirectory());
    lib.refresh();

    static const MlToolFileSpec kGnnTools[] = {
        { "graph-adjacency-builder.sbuilder", "GRAPH ADJACENCY BUILDER", "MlGraphAdjacencyBuilder", "Graph Adjacency Builder" },
        { "epochs-tensorizer.sbuilder", "EPOCHS TENSORIZER", "DlEpochsTensorizer", "Epochs Tensorizer" },
        { "label-extractor.sbuilder", "LABEL EXTRACTOR", "MlLabelExtractor", "Label Extractor" },
        { "train-test-split.sbuilder", "TRAIN TEST SPLIT", "MlTrainTestSplit", "Train / Test Split" },
        { "gnn-architecture.sbuilder", "GNN ARCHITECTURE", "DlGnnArchitecture", "GNN Architecture" },
        { "neural-net-fit.sbuilder", "NEURAL NET FIT", "DlNeuralNetFit", "Neural Net Fit" },
        { "neural-net-predict.sbuilder", "NEURAL NET PREDICT", "DlNeuralNetPredict", "Neural Net Predict" },
        { "graph-structure-viewer.sbuilder", "GRAPH STRUCTURE VIEWER", "GraphStructureViewer", "Graph Structure Viewer" },
        { "model-inspector.sbuilder", "UNIVERSAL MODEL INSPECTOR", "MlModelInspector", "Universal Model Inspector" },
        { "training-history.sbuilder", "TRAINING HISTORY", "MlTrainingHistoryMonitor", "Training History" },
        { "evaluation-monitor.sbuilder", "EVALUATION MONITOR", "MlEvaluationMonitor", "Evaluation Monitor" },
    };

    constexpr int kColGap = 120;
    constexpr int kRowGap = 40;
    const int eegNodeId = resolveEegNodeIdForMlWorkflow (builderGraph_);
    const int epochingId = resolveEpochingForSvmWorkflow (builderGraph_, lib, eegNodeId);

    int ax = 0;
    int ay = 0;
    if (const auto* epoching = builderGraph_.findNode (epochingId))
    {
        ax = epoching->position.x + BuilderGraph::cardWidth + kColGap;
        ay = epoching->position.y;
    }
    else if (const auto* eeg = builderGraph_.findNode (eegNodeId))
    {
        ax = eeg->position.x + BuilderGraph::cardWidth + kColGap;
        ay = eeg->position.y;
    }
    else
    {
        const auto visible = builderCanvas.visibleContentBounds();
        ax = (int) visible.getCentreX() - BuilderGraph::cardWidth - kColGap / 2;
        ay = (int) visible.getCentreY() - 280;
    }

    const Recording* primaryRec = nullptr;
    const int primaryIdx = builderGraph_.getPrimaryRecordingIndex();
    if (primaryIdx >= 0 && primaryIdx < (int) recordings.size())
        primaryRec = recordings[(size_t) primaryIdx].get();

    pushBuilderCanvasStateForUndo();

    auto placeOne = [&] (const MlToolFileSpec& spec, juce::Point<int> pos) -> int
    {
        juce::File file;
        juce::String title;
        Recording::ToolInstance defaults;
        loadMlToolFromLibrary (lib, spec, file, title, defaults);
        const int id = builderGraph_.addToolNode (pos, title, spec.builtinId, file.getFullPathName(), defaults, -2);
        if (auto* n = builderGraph_.findNode (id))
        {
            if (BuilderGraphGnn::isGraphAdjacencyBuilderToolNode (*n))
                BuilderGraphGnn::syncGraphAdjacencyBuilderNodeState (*n);
            else if (BuilderGraphGnn::isGnnArchitectureToolNode (*n))
                BuilderGraphGnn::syncGnnArchitectureNodeState (*n);
            else if (BuilderGraphGraphStructureViewer::isGraphStructureViewerToolNode (*n))
                BuilderGraphGraphStructureViewer::syncNodeState (*n);
            else if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (*n))
                BuilderGraphMlModelInspector::syncMlModelInspectorNodeState (*n);
            else if (BuilderGraphDl::isDlPipelineNode (*n))
                BuilderGraphDl::syncNodeState (*n);
            else if (BuilderGraphMl::isMlPipelineNode (*n))
                BuilderGraphMl::syncNodeState (*n);
        }
        return id;
    };

    auto cardH = [&] (const int id, const int paramRows) -> int
    {
        if (const auto* n = builderGraph_.findNode (id))
            return BuilderGraph::cardHeightForNode (*n, primaryRec);
        return BuilderGraph::cardHeightForParamCount (paramRows, false);
    };

    const int colLeft = ax;
    const int colMid = ax + BuilderGraph::cardWidth + kColGap;
    const int colRight = colMid + BuilderGraph::cardWidth + kColGap;
    const int colFar = colRight + BuilderGraph::cardWidth + kColGap;
    int leftY = ay;

    const int graphId = placeOne (kGnnTools[0], { colLeft, leftY });
    leftY += cardH (graphId, 2) + kRowGap;

    const int tensorizerId = placeOne (kGnnTools[1], { colMid, ay });
    const int labelId = placeOne (kGnnTools[2], { colRight, ay });
    const int splitId = placeOne (kGnnTools[3], { colFar, ay });

    builderGraph_.setNodeInput (graphId, epochingId);
    builderGraph_.setNodeInput (tensorizerId, epochingId);
    if (epochingId >= 0)
    {
        bindMlEpochingSource (builderGraph_, labelId, epochingId);
        bindMlEpochingSource (builderGraph_, splitId, epochingId);
    }
    BuilderWorkflowWiring::configureDefaultSplitNode (builderGraph_, splitId);
    builderGraph_.setNodeMlDataInput (splitId, tensorizerId, 0);
    builderGraph_.setNodeMlTargetInput (splitId, labelId, 0);

    const int archId = placeOne (kGnnTools[4], { colLeft, leftY });
    const int fitY = leftY;
    leftY += cardH (archId, 3) + kRowGap;
    const int fitId = placeOne (kGnnTools[5], { colMid, fitY });
    const int predId = placeOne (kGnnTools[6], { colRight, fitY });

    builderGraph_.setNodeMlGraphInput (fitId, graphId, 0);
    juce::StringArray wiringErrors;
    BuilderWorkflowWiring::wireSupervisedSplitPredictChain (
        builderGraph_, fitId, archId, splitId, predId, &wiringErrors);

    const int graphViewerId = placeOne (kGnnTools[7], { colLeft, leftY });
    builderGraph_.setNodeMlGraphInput (graphViewerId, graphId, 0);
    leftY += cardH (graphViewerId, 4) + kRowGap;

    const int inspectorId = placeOne (kGnnTools[8], { colFar, ay });
    builderGraph_.setNodeModelInput (inspectorId, fitId, 0);
    builderGraph_.setNodeMlGraphInput (inspectorId, graphId, 0);
    builderGraph_.setNodeMlDataInput (inspectorId, splitId, 0);

    const int histId = placeOne (kGnnTools[9], { colFar, ay + cardH (inspectorId, 6) + kRowGap });
    builderGraph_.setNodeMlHistoryInput (histId, fitId, 0);

    const int evalId = placeOne (kGnnTools[10], { colFar, ay + cardH (inspectorId, 6) + cardH (histId, 2) + kRowGap * 2 });
    builderGraph_.setNodeMlPredInput (evalId, predId, 0);
    builderGraph_.setNodeMlTargetInput (evalId, splitId, 1);

    builderCanvas.repaint();
    juce::String gnnMsg =
        "BUILDER - GNN workflow placed (Graph → Structure Viewer → Fit → Model Inspector XAI)";
    gnnMsg += BuilderWorkflowWiring::formatWiringErrors (wiringErrors);
    updateStatus (gnnMsg);
}

void MainComponent::placeBuilderEegnetDlWorkflowFromLibrary()
{
    BuilderToolLibrary lib;
    lib.setRootDirectory (BuilderToolLibrary::getDefaultRootDirectory());
    lib.refresh();

    static const MlToolFileSpec kDlTools[] = {
        { "epochs-tensorizer.sbuilder", "EPOCHS TENSORIZER", "DlEpochsTensorizer", "Epochs Tensorizer" },
        { "label-extractor.sbuilder", "LABEL EXTRACTOR", "MlLabelExtractor", "Label Extractor" },
        { "train-test-split.sbuilder", "TRAIN TEST SPLIT", "MlTrainTestSplit", "Train / Test Split" },
        { "eegnet-architecture.sbuilder", "EEGNET", "DlEegNetArchitecture", "EEGNet (Architecture)" },
        { "neural-net-fit.sbuilder", "NEURAL NET FIT", "DlNeuralNetFit", "Neural Net Fit" },
        { "neural-net-predict.sbuilder", "NEURAL NET PREDICT", "DlNeuralNetPredict", "Neural Net Predict" },
        { "training-history.sbuilder", "TRAINING HISTORY", "MlTrainingHistoryMonitor", "Training History" },
        { "evaluation-monitor.sbuilder", "EVALUATION MONITOR", "MlEvaluationMonitor", "Evaluation Monitor" },
        { "probability-monitor.sbuilder", "PROBABILITY MONITOR", "MlProbabilityMonitor", "Probability Monitor" },
        { "model-inspector.sbuilder", "UNIVERSAL MODEL INSPECTOR", "MlModelInspector",
          "Universal Model Inspector" },
        { "topo-monitor.sbuilder", "TOPO MONITOR", "TopoMonitor", "Topo Monitor" },
        { "psd-monitor.sbuilder", "PSD MONITOR", "PsdMonitor", "PSD Monitor" },
    };

    constexpr int kColGap = 120;
    constexpr int kRowGap = 40;

    const int eegNodeId = resolveEegNodeIdForMlWorkflow (builderGraph_);
    const int priorEpochingId = findCoherentEpochingOnPlan (builderGraph_, eegNodeId);
    const int epochingId = resolveEpochingForSvmWorkflow (builderGraph_, lib, eegNodeId);

    int ax = 0;
    int ay = 0;
    if (const auto* epoching = builderGraph_.findNode (epochingId))
    {
        ax = epoching->position.x + BuilderGraph::cardWidth + kColGap;
        ay = epoching->position.y;
    }
    else if (const auto* eeg = builderGraph_.findNode (eegNodeId))
    {
        ax = eeg->position.x + BuilderGraph::cardWidth + kColGap;
        ay = eeg->position.y;
    }
    else
    {
        const auto visible = builderCanvas.visibleContentBounds();
        ax = (int) visible.getCentreX() - BuilderGraph::cardWidth - kColGap / 2;
        ay = (int) visible.getCentreY() - 280;
    }

    const Recording* primaryRec = nullptr;
    const int primaryIdx = builderGraph_.getPrimaryRecordingIndex();
    if (primaryIdx >= 0 && primaryIdx < (int) recordings.size())
        primaryRec = recordings[(size_t) primaryIdx].get();

    auto cardHForId = [&] (const int nodeId, const int paramRowsFallback) -> int
    {
        if (const auto* n = builderGraph_.findNode (nodeId))
            return BuilderGraph::cardHeightForNode (*n, primaryRec);
        return BuilderGraph::cardHeightForParamCount (paramRowsFallback, false);
    };

    const int colLeft = ax;
    const int colRight = ax + BuilderGraph::cardWidth + kColGap;
    int leftY = ay;
    int rightY = ay;
    auto reserveLeft = [&] () -> juce::Point<int> { return { colLeft, leftY }; };
    auto reserveRight = [&] () -> juce::Point<int> { return { colRight, rightY }; };

    pushBuilderCanvasStateForUndo();

    auto placeOne = [&] (const MlToolFileSpec& spec, juce::Point<int> pos) -> int
    {
        juce::File file;
        juce::String title;
        Recording::ToolInstance defaults;
        loadMlToolFromLibrary (lib, spec, file, title, defaults);
        const int id = builderGraph_.addToolNode (pos, title, spec.builtinId, file.getFullPathName(), defaults, -2);
        if (auto* n = builderGraph_.findNode (id))
        {
            if (BuilderGraphMl::isMlPipelineNode (*n))
                BuilderGraphMl::syncNodeState (*n);
            else if (BuilderGraphDl::isDlPipelineNode (*n))
                BuilderGraphDl::syncNodeState (*n);
            else if (BuilderGraphEegNet::isEegNetToolNode (*n))
                BuilderGraphEegNet::syncEegNetNodeState (*n);
            else if (BuilderGraphDl::isDlHistoryMonitorToolNode (*n))
                BuilderGraphDl::syncDlHistoryMonitorNodeState (*n);
            else if (BuilderGraphDl::isDlEvalMonitorToolNode (*n))
                BuilderGraphDl::syncDlEvalMonitorNodeState (*n);
            else if (BuilderGraphViewerInspect::isDualPortInspectMonitor (*n))
                BuilderGraphViewerInspectMonitor::syncInspectMonitorNodeState (*n);
        }
        return id;
    };

    int tensorizerId = -1;
    for (const auto& n : builderGraph_.getNodes())
    {
        if (BuilderGraphDl::cardKind (n) == BuilderGraphDl::CardKind::epochsTensorizer
            && mlNodeCoherentWithEpoching (builderGraph_, n, epochingId))
        {
            tensorizerId = n.id;
            break;
        }
    }
    if (tensorizerId < 0)
        tensorizerId = placeOne (kDlTools[0], reserveLeft());
    leftY += cardHForId (tensorizerId, 1) + kRowGap;

    int labelId = findCoherentMlCard (builderGraph_, BuilderGraphMl::CardKind::labelExtractor, epochingId);
    if (labelId < 0)
        labelId = placeOne (kDlTools[1], reserveRight());
    if (auto* labelNode = builderGraph_.findNode (labelId))
    {
        BuilderGraphMl::syncNodeState (*labelNode);
    }
    rightY += cardHForId (labelId, 4) + kRowGap;

    const auto splitPos = reserveLeft();
    int splitId = findCoherentSplit (builderGraph_, epochingId, tensorizerId, labelId);
    if (splitId < 0)
        splitId = placeOne (kDlTools[2], splitPos);
    if (auto* splitNode = builderGraph_.findNode (splitId))
    {
        splitNode->mlTestSize = 0.2f;
        splitNode->mlShuffle = true;
        BuilderGraphMl::syncNodeState (*splitNode);
    }
    leftY = juce::jmax (leftY, splitPos.y + cardHForId (splitId, 2) + kRowGap);

    const int eegnetId = placeOne (kDlTools[3], juce::Point<int> (colRight, splitPos.y));
    rightY = juce::jmax (rightY, splitPos.y + cardHForId (eegnetId, 3) + kRowGap);

    const int inspectColX = colRight + BuilderGraph::cardWidth + kColGap;
    const int topoMonId = placeOne (kDlTools[8], { inspectColX, splitPos.y });
    int inspectY = splitPos.y + cardHForId (topoMonId, 0) + kRowGap;
    const int psdMonId = placeOne (kDlTools[9], { inspectColX, inspectY });
    inspectY += cardHForId (psdMonId, 0) + kRowGap;
    rightY = juce::jmax (rightY, inspectY);

    const int fitId = placeOne (kDlTools[4], reserveLeft());
    leftY += cardHForId (fitId, 3) + kRowGap;
    const int predictId = placeOne (kDlTools[5], reserveLeft());
    leftY += cardHForId (predictId, 2) + kRowGap;

    const auto* predictNode = builderGraph_.findNode (predictId);
    const int evalColX = predictNode != nullptr ? predictNode->position.x + BuilderGraph::cardWidth + kColGap : colRight;
    const int monitorRowY = predictNode != nullptr ? predictNode->position.y : ay;
    constexpr int kMonitorHBoxGap = 28;
    int monitorX = evalColX;
    const int lossMonId = placeOne (kDlTools[6], { monitorX, monitorRowY });
    monitorX += BuilderGraph::cardWidth + kMonitorHBoxGap;
    const int evalMonId = placeOne (kDlTools[7], { monitorX, monitorRowY });
    monitorX += BuilderGraph::cardWidth + kMonitorHBoxGap;
    const int probMonId = placeOne (kDlTools[8], { monitorX, monitorRowY });
    monitorX += BuilderGraph::cardWidth + kMonitorHBoxGap;
    const int inspectorMonId = placeOne (kDlTools[9], { monitorX, monitorRowY });

    builderGraph_.clearInput (splitId);
    if (epochingId >= 0)
    {
        bindMlEpochingSource (builderGraph_, tensorizerId, epochingId);
        bindMlEpochingSource (builderGraph_, labelId, epochingId);
        bindMlEpochingSource (builderGraph_, splitId, epochingId);
    }

    builderGraph_.setNodeMlDataInput (splitId, tensorizerId, 0);
    builderGraph_.setNodeMlTargetInput (splitId, labelId, 0);
    repairEegnetDlMlLinks (builderGraph_);
    juce::StringArray wiringErrors;
    BuilderWorkflowWiring::wireSupervisedSplitPredictChain (
        builderGraph_, fitId, eegnetId, splitId, predictId, &wiringErrors);
    builderGraph_.setNodeMlHistoryInput (lossMonId, fitId, 0);
    builderGraph_.setNodeMlPredInput (evalMonId, predictId, 0);
    builderGraph_.setNodeMlTargetInput (evalMonId, splitId, 1);
    builderGraph_.setNodeMlPredInput (probMonId, predictId, 0);
    builderGraph_.setNodeMlTargetInput (probMonId, splitId, 1);
    builderGraph_.setNodeModelInput (inspectorMonId, fitId, 0);
    builderGraph_.setNodeModelInput (topoMonId, eegnetId, 0);
    builderGraph_.setNodeModelInput (psdMonId, eegnetId, 0);

    builderCanvas.repaint();
    refreshBuilderMonitorPlots();

    juce::String msg =
        "BUILDER - EEGNet workflow: Tensorizer + Label -> Split -> Fit <- EEGNet; Predict -> DL Evaluation; "
        "Topo/PSD monitors <- EEGNet (MODEL). ";
    msg += BuilderWorkflowWiring::formatWiringErrors (wiringErrors);
    if (epochingId >= 0)
        msg += "Uses Epoching (epochs.fif). Run after Read/events are set.";
    else
        msg += "Place EEG + Epoching, then Run.";
    updateStatus (msg);

    if (epochingId >= 0)
    {
        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (epochingId);
        if (recIdx >= 0)
        {
            const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
            if (BuilderRejectRunner::hasEpochsBundle (workDir))
                BuilderGraphMl::syncMlNodesFromEpochsBundle (builderGraph_, recIdx, workDir);
        }
    }
}

void MainComponent::placeBuilderEegTransformerDlWorkflowFromLibrary()
{
    BuilderToolLibrary lib;
    lib.setRootDirectory (BuilderToolLibrary::getDefaultRootDirectory());
    lib.refresh();

    // Same DL cards as EEGNet (08_Deep_Learning/eegnet); only architecture + XAI monitor differ.
    static const MlToolFileSpec kDlTools[] = {
        { "epochs-tensorizer.sbuilder", "EPOCHS TENSORIZER", "DlEpochsTensorizer", "Epochs Tensorizer" },
        { "label-extractor.sbuilder", "LABEL EXTRACTOR", "MlLabelExtractor", "Label Extractor" },
        { "train-test-split.sbuilder", "TRAIN TEST SPLIT", "MlTrainTestSplit", "Train / Test Split" },
        { "eeg-transformer-architecture.sbuilder", "EEG TRANSFORMER", "DlEegTransformerArchitecture", "EEG-Transformer" },
        { "neural-net-fit.sbuilder", "NEURAL NET FIT", "DlNeuralNetFit", "Neural Net Fit" },
        { "neural-net-predict.sbuilder", "NEURAL NET PREDICT", "DlNeuralNetPredict", "Neural Net Predict" },
        { "training-history.sbuilder", "TRAINING HISTORY", "MlTrainingHistoryMonitor", "Training History" },
        { "evaluation-monitor.sbuilder", "EVALUATION MONITOR", "MlEvaluationMonitor", "Evaluation Monitor" },
        { "probability-monitor.sbuilder", "PROBABILITY MONITOR", "MlProbabilityMonitor", "Probability Monitor" },
        { "model-inspector.sbuilder", "UNIVERSAL MODEL INSPECTOR", "MlModelInspector",
          "Universal Model Inspector" },
        { "functional-connectivity-monitor.sbuilder", "FUNCTIONAL CONNECTIVITY MATRIX", "FunctionalConnectivityMonitor", "FC Matrix" },
    };

    constexpr int kColGap = 120;
    constexpr int kRowGap = 40;

    const int eegNodeId = resolveEegNodeIdForMlWorkflow (builderGraph_);
    const int epochingId = resolveEpochingForSvmWorkflow (builderGraph_, lib, eegNodeId);

    int ax = 0;
    int ay = 0;
    if (const auto* epoching = builderGraph_.findNode (epochingId))
    {
        ax = epoching->position.x + BuilderGraph::cardWidth + kColGap;
        ay = epoching->position.y;
    }
    else if (const auto* eeg = builderGraph_.findNode (eegNodeId))
    {
        ax = eeg->position.x + BuilderGraph::cardWidth + kColGap;
        ay = eeg->position.y;
    }
    else
    {
        const auto visible = builderCanvas.visibleContentBounds();
        ax = (int) visible.getCentreX() - BuilderGraph::cardWidth - kColGap / 2;
        ay = (int) visible.getCentreY() - 280;
    }

    const Recording* primaryRec = nullptr;
    const int primaryIdx = builderGraph_.getPrimaryRecordingIndex();
    if (primaryIdx >= 0 && primaryIdx < (int) recordings.size())
        primaryRec = recordings[(size_t) primaryIdx].get();

    auto cardHForId = [&] (const int nodeId, const int paramRowsFallback) -> int
    {
        if (const auto* n = builderGraph_.findNode (nodeId))
            return BuilderGraph::cardHeightForNode (*n, primaryRec);
        return BuilderGraph::cardHeightForParamCount (paramRowsFallback, false);
    };

    const int colLeft = ax;
    const int colRight = ax + BuilderGraph::cardWidth + kColGap;
    int leftY = ay;
    int rightY = ay;
    auto reserveLeft = [&] () -> juce::Point<int> { return { colLeft, leftY }; };
    auto reserveRight = [&] () -> juce::Point<int> { return { colRight, rightY }; };

    pushBuilderCanvasStateForUndo();

    auto placeOne = [&] (const MlToolFileSpec& spec, juce::Point<int> pos) -> int
    {
        juce::File file;
        juce::String title;
        Recording::ToolInstance defaults;
        loadMlToolFromLibrary (lib, spec, file, title, defaults);
        const int id = builderGraph_.addToolNode (pos, title, spec.builtinId, file.getFullPathName(), defaults, -2);
        if (auto* n = builderGraph_.findNode (id))
        {
            if (BuilderGraphMl::isMlPipelineNode (*n))
                BuilderGraphMl::syncNodeState (*n);
            else if (BuilderGraphDl::isDlPipelineNode (*n))
                BuilderGraphDl::syncNodeState (*n);
            else if (BuilderGraphEegTransformer::isEegTransformerToolNode (*n))
                BuilderGraphEegTransformer::syncEegTransformerNodeState (*n);
            else if (BuilderGraphDl::isDlHistoryMonitorToolNode (*n))
                BuilderGraphDl::syncDlHistoryMonitorNodeState (*n);
            else if (BuilderGraphDl::isDlEvalMonitorToolNode (*n))
                BuilderGraphDl::syncDlEvalMonitorNodeState (*n);
            else if (BuilderGraphFunctionalConnectivityMonitor::isFunctionalConnectivityMatrixMonitorToolNode (*n))
                BuilderGraphFunctionalConnectivityMonitor::syncFunctionalConnectivityMatrixMonitorNodeState (*n);
            else if (BuilderGraphRocAucMonitor::isRocAucMonitorToolNode (*n))
                BuilderGraphRocAucMonitor::syncRocAucMonitorNodeState (*n);
        }
        return id;
    };

    int tensorizerId = -1;
    for (const auto& n : builderGraph_.getNodes())
    {
        if (BuilderGraphDl::cardKind (n) == BuilderGraphDl::CardKind::epochsTensorizer
            && mlNodeCoherentWithEpoching (builderGraph_, n, epochingId))
        {
            tensorizerId = n.id;
            break;
        }
    }
    if (tensorizerId < 0)
        tensorizerId = placeOne (kDlTools[0], reserveLeft());
    if (auto* tensorNode = builderGraph_.findNode (tensorizerId))
    {
        tensorNode->dlTensorMode = 1;
        tensorNode->dlPatchSizeMs = 50.0f;
        tensorNode->dlPatchOverlapPercent = 25.0f;
        tensorNode->dlPositionalEncoding = true;
    }
    leftY += cardHForId (tensorizerId, 5) + kRowGap;

    int labelId = findCoherentMlCard (builderGraph_, BuilderGraphMl::CardKind::labelExtractor, epochingId);
    if (labelId < 0)
        labelId = placeOne (kDlTools[1], reserveRight());
    if (auto* labelNode = builderGraph_.findNode (labelId))
    {
        BuilderGraphMl::syncNodeState (*labelNode);
    }
    rightY += cardHForId (labelId, 4) + kRowGap;

    const auto splitPos = reserveLeft();
    int splitId = findCoherentSplit (builderGraph_, epochingId, tensorizerId, labelId);
    if (splitId < 0)
        splitId = placeOne (kDlTools[2], splitPos);
    if (auto* splitNode = builderGraph_.findNode (splitId))
    {
        splitNode->mlTestSize = 0.2f;
        splitNode->mlShuffle = true;
        BuilderGraphMl::syncNodeState (*splitNode);
    }
    leftY = juce::jmax (leftY, splitPos.y + cardHForId (splitId, 2) + kRowGap);

    const int transformerId = placeOne (kDlTools[3], juce::Point<int> (colRight, splitPos.y));
    rightY = juce::jmax (rightY, splitPos.y + cardHForId (transformerId, 3) + kRowGap);

    const int inspectColX = colRight + BuilderGraph::cardWidth + kColGap;
    const int fcMonId = placeOne (kDlTools[9], { inspectColX, splitPos.y });
    rightY = juce::jmax (rightY, splitPos.y + cardHForId (fcMonId, 3) + kRowGap);

    const int fitId = placeOne (kDlTools[4], reserveLeft());
    leftY += cardHForId (fitId, 3) + kRowGap;
    const int predictId = placeOne (kDlTools[5], reserveLeft());
    leftY += cardHForId (predictId, 2) + kRowGap;

    const auto* predictNode = builderGraph_.findNode (predictId);
    const int evalColX = predictNode != nullptr ? predictNode->position.x + BuilderGraph::cardWidth + kColGap : colRight;
    const int monitorRowY = predictNode != nullptr ? predictNode->position.y : ay;
    constexpr int kMonitorHBoxGap = 28;
    int monitorX = evalColX;
    const int lossMonId = placeOne (kDlTools[6], { monitorX, monitorRowY });
    monitorX += BuilderGraph::cardWidth + kMonitorHBoxGap;
    const int evalMonId = placeOne (kDlTools[7], { monitorX, monitorRowY });
    monitorX += BuilderGraph::cardWidth + kMonitorHBoxGap;
    const int probMonId = placeOne (kDlTools[8], { monitorX, monitorRowY });
    monitorX += BuilderGraph::cardWidth + kMonitorHBoxGap;
    const int inspectorMonId = placeOne (kDlTools[9], { monitorX, monitorRowY });

    builderGraph_.clearInput (splitId);
    if (epochingId >= 0)
    {
        bindMlEpochingSource (builderGraph_, tensorizerId, epochingId);
        bindMlEpochingSource (builderGraph_, labelId, epochingId);
        bindMlEpochingSource (builderGraph_, splitId, epochingId);
    }

    builderGraph_.setNodeMlDataInput (splitId, tensorizerId, 0);
    builderGraph_.setNodeMlTargetInput (splitId, labelId, 0);
    juce::StringArray wiringErrors;
    BuilderWorkflowWiring::wireSupervisedSplitPredictChain (
        builderGraph_, fitId, transformerId, splitId, predictId, &wiringErrors);
    builderGraph_.setNodeMlHistoryInput (lossMonId, fitId, 0);
    builderGraph_.setNodeMlPredInput (evalMonId, predictId, 0);
    builderGraph_.setNodeMlTargetInput (evalMonId, splitId, 1);
    builderGraph_.setNodeMlPredInput (probMonId, predictId, 0);
    builderGraph_.setNodeMlTargetInput (probMonId, splitId, 1);
    builderGraph_.setNodeModelInput (inspectorMonId, fitId, 0);
    builderGraph_.setNodeModelInput (fcMonId, fitId, 0);
    if (auto* fitNode = builderGraph_.findNode (fitId))
    {
        fitNode->dlBatchSize = 32;
        fitNode->dlMaxEpochs = 150;
        fitNode->dlLearningRate = 0.0003f;
        fitNode->dlLrScheduler = 1;
        fitNode->dlUseAdamW = true;
    }
    if (auto* fcNode = builderGraph_.findNode (fcMonId))
    {
        fcNode->dlFcAttnLayer = -1;
        fcNode->dlFcAttnHead = 0;
        fcNode->dlFcAttnThresholdPct = 15.0f;
    }

    builderCanvas.repaint();
    refreshBuilderMonitorPlots();

    juce::String msg =
        "BUILDER - EEG-Transformer: Tensorizer (Tokens) + Label -> Split -> Fit <- Architecture; "
        "Loss <- Fit; Predict -> DL Eval + ROC; FC Matrix <- Fit (attention). ";
    msg += BuilderWorkflowWiring::formatWiringErrors (wiringErrors);
    if (epochingId >= 0)
        msg += "Uses Epoching (epochs.fif). Run after Read/events are set.";
    else
        msg += "Place EEG + Epoching, then Run.";
    updateStatus (msg);

    if (epochingId >= 0)
    {
        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (epochingId);
        if (recIdx >= 0)
        {
            const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
            if (BuilderRejectRunner::hasEpochsBundle (workDir))
                BuilderGraphMl::syncMlNodesFromEpochsBundle (builderGraph_, recIdx, workDir);
        }
    }
}

void MainComponent::processBuilderAutoencoderCards()
{
    bool ranAny = false;
    for (const auto& node : builderGraph_.getNodes())
    {
        if (! BuilderGraphAutoencoder::isAutoencoderArchitectureToolNode (node) || node.bypassed)
            continue;

        ranAny = true;
        int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
        if (recIdx < 0)
            recIdx = resolveBuilderPipelineRecordingIndex (builderGraph_);
        if (recIdx < 0)
        {
            if (auto* n = builderGraph_.findNode (node.id))
                BuilderGraphAutoencoder::setRunError (*n, "No EEG recording — place an EEG card and Epoching.");
            logBuilderCardResult ("Autoencoder", node, false, "No EEG recording.", {});
            continue;
        }

        int nCh = 0;
        int nTimes = 0;
        for (const auto& n : builderGraph_.getNodes())
        {
            if (BuilderGraphDl::cardKind (n) != BuilderGraphDl::CardKind::epochsTensorizer)
                continue;
            if (n.mlArtifactPath.isEmpty())
                continue;
            const auto man = juce::JSON::parse (juce::File (n.mlArtifactPath));
            if (man.isObject())
            {
                nCh = (int) man.getProperty ("n_channels", 0);
                nTimes = (int) man.getProperty ("n_times", 0);
                if (nCh > 0 && nTimes > 0)
                    break;
            }
        }

        const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
        BuilderAutoencoderExporter::Params params;
        params.nChannels = nCh > 0 ? nCh : 32;
        params.nTimes = nTimes > 0 ? nTimes : 256;
        params.backbone = BuilderGraphAutoencoder::backboneKeyForNode (node);
        params.latentDim = BuilderGraphAutoencoder::latentDimFromIndex (node.aeLatentDimIndex);
        params.denoising = node.aeDenoisingMode;
        params.dropout = 0.25f;

        const auto spec = BuilderAutoencoderExporter::exportUntrainedSpec (params, workDir, node.id);
        logBuilderCardResult ("Autoencoder", node, spec.ok, spec.ok ? spec.summary : spec.error, {});
        if (auto* n = builderGraph_.findNode (node.id))
        {
            if (spec.ok)
            {
                BuilderGraphAutoencoder::setModelExportArtifacts (*n, spec.modelSpecPath, spec.manifestPath);
                BuilderGraphAutoencoder::setRunStatus (*n, spec.summary);
            }
            else
                BuilderGraphAutoencoder::setRunError (*n, spec.error);
        }
    }

    if (! ranAny)
        appendBuilderConsole ("(no Autoencoder Architecture card on canvas)\n");
}

void MainComponent::processBuilderDomainSplitterCards()
{
    bool ranAny = false;
    for (const auto& node : builderGraph_.getNodes())
    {
        if (! BuilderGraphDomainSplitter::isDomainSplitterToolNode (node) || node.bypassed)
            continue;
        ranAny = true;
        int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
        if (recIdx < 0)
            recIdx = resolveBuilderPipelineRecordingIndex (builderGraph_);
        juce::String err;
        bool ok = false;
        if (recIdx >= 0)
            if (auto* live = builderGraph_.findNode (node.id))
                ok = BuilderDomainSplitterRunner::runSplitter (builderGraph_, *live, recIdx, err);
        logBuilderCardResult ("Domain Splitter", node, ok, ok ? "Source/target domains split." : (err.isNotEmpty() ? err : "Failed."), {});
    }
    if (! ranAny)
        appendBuilderConsole ("(no Domain Splitter card on canvas)\n");
}

void MainComponent::processBuilderTransferLearningCards()
{
    bool ranAny = false;
    for (const auto& node : builderGraph_.getNodes())
    {
        if (! BuilderGraphTransferLearning::isTransferLearningArchitectureToolNode (node) || node.bypassed)
            continue;
        ranAny = true;
        int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
        if (recIdx < 0)
            recIdx = resolveBuilderPipelineRecordingIndex (builderGraph_);
        if (recIdx < 0)
        {
            logBuilderCardResult ("Transfer Learning", node, false, "No EEG recording.", {});
            continue;
        }

        int nCh = 32;
        int nTimes = 256;
        for (const auto& n : builderGraph_.getNodes())
        {
            if (BuilderGraphDl::cardKind (n) != BuilderGraphDl::CardKind::epochsTensorizer)
                continue;
            if (n.mlArtifactPath.isEmpty())
                continue;
            const auto man = juce::JSON::parse (juce::File (n.mlArtifactPath));
            if (man.isObject())
            {
                nCh = (int) man.getProperty ("n_channels", nCh);
                nTimes = (int) man.getProperty ("n_times", nTimes);
                if (nCh > 0 && nTimes > 0)
                    break;
            }
        }

        BuilderTransferLearningExporter::Params params;
        params.nChannels = nCh;
        params.nTimes = nTimes;
        params.alignment = BuilderGraphTransferLearning::alignmentKeyForNode (node);
        params.backbone = BuilderGraphTransferLearning::backboneKeyForNode (node);

        const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
        const auto spec = BuilderTransferLearningExporter::exportUntrainedSpec (params, workDir, node.id);
        logBuilderCardResult ("Transfer Learning", node, spec.ok, spec.ok ? spec.summary : spec.error, {});
        if (auto* live = builderGraph_.findNode (node.id))
        {
            if (spec.ok)
            {
                BuilderGraphTransferLearning::setModelExportArtifacts (*live, spec.modelSpecPath, spec.manifestPath);
                BuilderGraphTransferLearning::setRunStatus (*live, spec.summary);
            }
            else
                BuilderGraphTransferLearning::setRunError (*live, spec.error);
        }
    }
    if (! ranAny)
        appendBuilderConsole ("(no Transfer Learning Architecture card on canvas)\n");
}

void MainComponent::processBuilderDomainAlignmentMonitors()
{
    const int recIdx = juce::jmax (0, builderGraph_.getPrimaryRecordingIndex());
    for (auto& node : builderGraph_.getNodes())
    {
        if (! BuilderGraphDomainAlignmentMonitor::isDomainAlignmentMonitorToolNode (node) || node.bypassed)
            continue;
        if (auto* n = builderGraph_.findNode (node.id))
        {
            juce::String err;
            const bool ok = BuilderGraphDomainAlignmentMonitor::ensurePlotArtifacts (builderGraph_, *n, recIdx, err);
            if (! ok && err.isNotEmpty())
                n->viewerInspectLastError = err;
        }
    }
}

void MainComponent::placeBuilderGenerativeWorkflowFromLibrary()
{
    BuilderToolLibrary lib;
    lib.setRootDirectory (BuilderToolLibrary::getDefaultRootDirectory());
    lib.refresh();

    static const MlToolFileSpec kGenTools[] = {
        { "epochs-tensorizer.sbuilder", "EPOCHS TENSORIZER", "DlEpochsTensorizer", "Epochs Tensorizer" },
        { "label-extractor.sbuilder", "LABEL EXTRACTOR", "MlLabelExtractor", "Label Extractor" },
        { "generative-architecture.sbuilder", "GENERATIVE ARCHITECTURE", "DlGenerativeArchitecture",
          "Generative Architecture (GAN / Diffusion)" },
        { "adversarial-fit.sbuilder", "ADVERSARIAL FIT", "DlAdversarialFit", "Adversarial Fit" },
        { "synthetic-injector.sbuilder", "SYNTHETIC DATA INJECTOR", "DlSyntheticInjector", "Synthetic Data Injector" },
        { "synthetic-inspector.sbuilder", "SYNTHETIC EEG INSPECTOR", "DlSyntheticEegInspector",
          "Synthetic EEG Inspector" },
        { "training-history.sbuilder", "TRAINING HISTORY", "MlTrainingHistoryMonitor", "Training History" },
    };

    constexpr int kColGap = 120;
    constexpr int kRowGap = 40;
    const int eegNodeId = resolveEegNodeIdForMlWorkflow (builderGraph_);
    const int epochingId = resolveEpochingForSvmWorkflow (builderGraph_, lib, eegNodeId);

    int ax = 0, ay = 0;
    if (const auto* epoching = builderGraph_.findNode (epochingId))
    {
        ax = epoching->position.x + BuilderGraph::cardWidth + kColGap;
        ay = epoching->position.y;
    }

    const Recording* primaryRec = nullptr;
    const int primaryIdx = builderGraph_.getPrimaryRecordingIndex();
    if (primaryIdx >= 0 && primaryIdx < (int) recordings.size())
        primaryRec = recordings[(size_t) primaryIdx].get();

    pushBuilderCanvasStateForUndo();

    auto placeOne = [&] (const MlToolFileSpec& spec, juce::Point<int> pos) -> int
    {
        juce::File file;
        juce::String title;
        Recording::ToolInstance defaults;
        loadMlToolFromLibrary (lib, spec, file, title, defaults);
        const int id = builderGraph_.addToolNode (pos, title, spec.builtinId, file.getFullPathName(), defaults, -2);
        if (auto* n = builderGraph_.findNode (id))
        {
            if (BuilderGraphGenerativeArchitecture::isGenerativeArchitectureToolNode (*n))
                BuilderGraphGenerativeArchitecture::syncGenerativeArchitectureNodeState (*n);
            else if (BuilderGraphAdversarialFit::isAdversarialFitToolNode (*n))
                BuilderGraphAdversarialFit::syncAdversarialFitNodeState (*n);
            else if (BuilderGraphSyntheticInjector::isSyntheticInjectorToolNode (*n))
                BuilderGraphSyntheticInjector::syncSyntheticInjectorNodeState (*n);
            else if (BuilderGraphSyntheticInspector::isSyntheticInspectorToolNode (*n))
                BuilderGraphSyntheticInspector::syncNodeState (*n);
            else if (BuilderGraphDl::isDlPipelineNode (*n))
                BuilderGraphDl::syncNodeState (*n);
            else if (BuilderGraphMl::isMlPipelineNode (*n))
                BuilderGraphMl::syncNodeState (*n);
        }
        return id;
    };

    auto cardH = [&] (const int id, const int rows) -> int
    {
        if (const auto* n = builderGraph_.findNode (id))
            return BuilderGraph::cardHeightForNode (*n, primaryRec);
        return BuilderGraph::cardHeightForParamCount (rows, false);
    };

    const int colA = ax;
    const int colB = ax + BuilderGraph::cardWidth + kColGap;
    int y = ay;

    const int tensorizerId = placeOne (kGenTools[0], { colA, y });
    y += cardH (tensorizerId, 3) + kRowGap;
    const int archId = placeOne (kGenTools[2], { colA, y });
    const int fitId = placeOne (kGenTools[3], { colA, y + cardH (archId, 4) + kRowGap });
    y += cardH (archId, 4) + cardH (fitId, 5) + kRowGap;
    const int injectorId = placeOne (kGenTools[4], { colA, y });
    const int labelId = placeOne (kGenTools[1], { colB, ay });
    const int inspectorId = placeOne (kGenTools[5], { colB, ay + cardH (injectorId, 3) + kRowGap });
    const int histId = placeOne (kGenTools[6], { colB, ay + cardH (inspectorId, 5) + kRowGap });

    if (epochingId >= 0)
    {
        builderGraph_.setNodeInput (tensorizerId, epochingId);
        bindMlEpochingSource (builderGraph_, labelId, epochingId);
    }
    if (auto* labelNode = builderGraph_.findNode (labelId))
    builderGraph_.setNodeMlDataInput (fitId, tensorizerId, 0);
    builderGraph_.setNodeModelInput (fitId, archId, 0);
    builderGraph_.setNodeModelInput (injectorId, fitId, 0);
    builderGraph_.setNodeMlDataInput (injectorId, tensorizerId, 0);
    builderGraph_.setNodeMlDataInput (inspectorId, tensorizerId, 0);
    builderGraph_.setNodeMlSyntheticDataInput (inspectorId, injectorId, 1);
    builderGraph_.setNodeMlHistoryInput (histId, fitId, 0);

    if (epochingId >= 0)
    {
        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (epochingId);
        if (recIdx >= 0)
        {
            const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
            if (BuilderRejectRunner::hasEpochsBundle (workDir))
                BuilderGraphMl::syncMlNodesFromEpochsBundle (builderGraph_, recIdx, workDir);
        }
    }

    builderCanvas.repaint();
    updateStatus ("BUILDER - Generative workflow (WGAN-GP/DDPM, inject, Turing EEG inspector)");
}

void MainComponent::processBuilderGenerativeArchitectureCards()
{
    bool ranAny = false;
    for (const auto& node : builderGraph_.getNodes())
    {
        if (! BuilderGraphGenerativeArchitecture::isGenerativeArchitectureToolNode (node) || node.bypassed)
            continue;
        ranAny = true;
        int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
        if (recIdx < 0)
            recIdx = resolveBuilderPipelineRecordingIndex (builderGraph_);
        if (recIdx < 0)
        {
            logBuilderCardResult ("Generative Architecture", node, false, "No EEG recording.", {});
            continue;
        }

        int nCh = 32;
        int nTimes = 256;
        for (const auto& n : builderGraph_.getNodes())
        {
            if (BuilderGraphDl::cardKind (n) != BuilderGraphDl::CardKind::epochsTensorizer)
                continue;
            if (n.mlArtifactPath.isEmpty())
                continue;
            const auto man = juce::JSON::parse (juce::File (n.mlArtifactPath));
            if (man.isObject())
            {
                nCh = (int) man.getProperty ("n_channels", nCh);
                nTimes = (int) man.getProperty ("n_times", nTimes);
                if (nCh > 0 && nTimes > 0)
                    break;
            }
        }

        BuilderGenerativeExporter::Params params;
        params.nChannels = nCh;
        params.nTimes = nTimes;
        params.algorithm = BuilderGraphGenerativeArchitecture::algorithmKeyForNode (node);
        params.backbone = BuilderGraphGenerativeArchitecture::backboneKeyForNode (node);
        params.latentDim = BuilderGraphGenerativeArchitecture::latentDimFromIndex (node.genLatentDimIndex);
        params.conditioning = node.genConditioning;

        const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
        const auto spec = BuilderGenerativeExporter::exportUntrainedSpec (params, workDir, node.id);
        logBuilderCardResult ("Generative Architecture", node, spec.ok, spec.ok ? spec.summary : spec.error, {});
        if (auto* live = builderGraph_.findNode (node.id))
        {
            if (spec.ok)
            {
                BuilderGraphGenerativeArchitecture::setModelExportArtifacts (*live, spec.modelSpecPath, spec.manifestPath);
                BuilderGraphGenerativeArchitecture::setRunStatus (*live, spec.summary);
            }
            else
                BuilderGraphGenerativeArchitecture::setRunError (*live, spec.error);
        }
    }
    if (! ranAny)
        appendBuilderConsole ("(no Generative Architecture card on canvas)\n");
}

void MainComponent::processBuilderAdversarialFitCards()
{
    bool ranAny = false;
    for (const auto& node : builderGraph_.getNodes())
    {
        if (! BuilderGraphAdversarialFit::isAdversarialFitToolNode (node) || node.bypassed)
            continue;
        ranAny = true;
        int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
        if (recIdx < 0)
            recIdx = resolveBuilderPipelineRecordingIndex (builderGraph_);
        juce::String err;
        bool ok = false;
        if (recIdx >= 0)
            if (auto* live = builderGraph_.findNode (node.id))
                ok = BuilderAdversarialFitRunner::runFit (builderGraph_, *live, recIdx, err);
        logBuilderCardResult ("Adversarial Fit", node, ok, ok ? "Generator trained (WGAN-GP / diffusion)." : (err.isNotEmpty() ? err : "Failed."), {});
    }
    if (! ranAny)
        appendBuilderConsole ("(no Adversarial Fit card on canvas)\n");
}

void MainComponent::processBuilderSyntheticInjectorCards()
{
    bool ranAny = false;
    for (const auto& node : builderGraph_.getNodes())
    {
        if (! BuilderGraphSyntheticInjector::isSyntheticInjectorToolNode (node) || node.bypassed)
            continue;
        ranAny = true;
        int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
        if (recIdx < 0)
            recIdx = resolveBuilderPipelineRecordingIndex (builderGraph_);
        juce::String err;
        bool ok = false;
        if (recIdx >= 0)
            if (auto* live = builderGraph_.findNode (node.id))
                ok = BuilderSyntheticInjectorRunner::runInjector (builderGraph_, *live, recIdx, err);
        logBuilderCardResult ("Synthetic Injector", node, ok, ok ? "Synthetic and augmented manifests ready." : (err.isNotEmpty() ? err : "Failed."), {});
    }
    if (! ranAny)
        appendBuilderConsole ("(no Synthetic Data Injector card on canvas)\n");
}

void MainComponent::processBuilderSyntheticInspectorMonitors()
{
    const int recIdx = juce::jmax (0, builderGraph_.getPrimaryRecordingIndex());
    for (auto& node : builderGraph_.getNodes())
    {
        if (! BuilderGraphSyntheticInspector::isSyntheticInspectorToolNode (node) || node.bypassed)
            continue;
        if (auto* n = builderGraph_.findNode (node.id))
        {
            juce::String err;
            const bool ok = BuilderGraphSyntheticInspector::ensurePlotArtifacts (builderGraph_, *n, recIdx, err);
            if (! ok && err.isNotEmpty())
                n->viewerInspectLastError = err;
        }
    }
}

void MainComponent::processBuilderSpikeEncoderCards()
{
    bool ranAny = false;
    for (const auto& node : builderGraph_.getNodes())
    {
        if (! BuilderGraphSpikeEncoder::isSpikeEncoderToolNode (node) || node.bypassed)
            continue;
        ranAny = true;
        int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
        if (recIdx < 0)
            recIdx = resolveBuilderPipelineRecordingIndex (builderGraph_);
        juce::String err;
        bool ok = false;
        if (recIdx >= 0)
            if (auto* live = builderGraph_.findNode (node.id))
                ok = BuilderSpikeEncoderRunner::runEncoder (builderGraph_, *live, recIdx, err);
        logBuilderCardResult ("Spike Encoder", node, ok, ok ? "Spike train encoded." : (err.isNotEmpty() ? err : "Failed."), {});
    }
    if (! ranAny)
        appendBuilderConsole ("(no Spike Encoder card on canvas)\n");
}

void MainComponent::processBuilderSnnCards()
{
    bool ranAny = false;
    for (const auto& node : builderGraph_.getNodes())
    {
        if (! BuilderGraphSnn::isSnnArchitectureToolNode (node) || node.bypassed)
            continue;
        ranAny = true;
        int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
        if (recIdx < 0)
            recIdx = resolveBuilderPipelineRecordingIndex (builderGraph_);
        if (recIdx < 0)
        {
            logBuilderCardResult ("SNN", node, false, "No EEG recording.", {});
            continue;
        }

        int nCh = 32;
        int nTimeSteps = 128;
        float timeStepMs = 1.0f;
        for (const auto& n : builderGraph_.getNodes())
        {
            if (! BuilderGraphSpikeEncoder::isSpikeEncoderToolNode (n) || n.snnSpikesManifestPath.isEmpty())
                continue;
            const auto man = juce::JSON::parse (juce::File (n.snnSpikesManifestPath));
            if (man.isObject())
            {
                nCh = (int) man.getProperty ("n_channels", nCh);
                nTimeSteps = (int) man.getProperty ("n_time_steps", nTimeSteps);
                timeStepMs = (float) (double) man.getProperty ("time_step_ms", timeStepMs);
                break;
            }
        }

        BuilderSnnExporter::Params params;
        params.nChannels = nCh;
        params.nTimeSteps = nTimeSteps;
        params.nClasses = 2;
        params.dynamics = BuilderGraphSnn::dynamicsKeyForNode (node);
        params.tauMs = BuilderGraphSnn::tauMsFromIndex (node.snnTauIndex);
        params.timeStepMs = timeStepMs;
        params.softReset = node.snnSoftReset;

        const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
        const auto spec = BuilderSnnExporter::exportUntrainedSpec (params, workDir, node.id);
        logBuilderCardResult ("SNN", node, spec.ok, spec.ok ? spec.summary : spec.error, {});
        if (auto* live = builderGraph_.findNode (node.id))
        {
            if (spec.ok)
            {
                BuilderGraphSnn::setModelExportArtifacts (*live, spec.modelSpecPath, spec.manifestPath);
                BuilderGraphSnn::setRunStatus (*live, spec.summary);
            }
            else
                BuilderGraphSnn::setRunError (*live, spec.error);
        }
    }
    if (! ranAny)
        appendBuilderConsole ("(no SNN Architecture card on canvas)\n");
}

void MainComponent::processBuilderSnnRasterMonitors()
{
    const int recIdx = juce::jmax (0, builderGraph_.getPrimaryRecordingIndex());
    for (auto& node : builderGraph_.getNodes())
    {
        if (! BuilderGraphSnnRasterMonitor::isSnnRasterMonitorToolNode (node) || node.bypassed)
            continue;
        if (auto* n = builderGraph_.findNode (node.id))
        {
            juce::String err;
            const bool ok = BuilderGraphSnnRasterMonitor::ensurePlotArtifacts (builderGraph_, *n, recIdx, err);
            if (! ok && err.isNotEmpty())
                n->viewerInspectLastError = err;
        }
    }
}

void MainComponent::processBuilderEegNetCards()
{
    bool ranAny = false;
    for (const auto& node : builderGraph_.getNodes())
    {
        if (! BuilderGraphEegNet::isEegNetToolNode (node) || node.bypassed)
            continue;

        ranAny = true;
        int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
        if (recIdx < 0)
            recIdx = resolveBuilderPipelineRecordingIndex (builderGraph_);
        if (recIdx < 0)
        {
            if (auto* n = builderGraph_.findNode (node.id))
                BuilderGraphEegNet::setRunError (*n, "No EEG recording — place an EEG card and Epoching.");
            logBuilderCardResult ("EEGNet", node, false, "No EEG recording.", {});
            continue;
        }

        int nCh = 0;
        int nTimes = 0;
        for (const auto& n : builderGraph_.getNodes())
        {
            if (BuilderGraphDl::cardKind (n) != BuilderGraphDl::CardKind::epochsTensorizer)
                continue;
            if (n.mlArtifactPath.isEmpty())
                continue;
            const juce::File manFile (n.mlArtifactPath);
            const auto man = juce::JSON::parse (manFile);
            if (man.isObject())
            {
                nCh = (int) man.getProperty ("n_channels", 0);
                nTimes = (int) man.getProperty ("n_times", 0);
                if (nCh > 0 && nTimes > 0)
                    break;
            }
        }

        const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
        BuilderEegNetExporter::Params params;
        params.F1 = BuilderGraphEegNet::f1 (node);
        params.D = BuilderGraphEegNet::depthMultiplier (node);
        params.dropout = BuilderGraphEegNet::dropout (node);
        params.nChannels = nCh > 0 ? nCh : 32;
        params.nTimes = nTimes > 0 ? nTimes : 256;
        params.nClasses = 2;

        const auto spec = BuilderEegNetExporter::exportUntrainedSpec (params, workDir, node.id);
        juce::String eegLog;
        if (! spec.ok)
        {
            const auto specDir = workDir.getChildFile ("eegnet_spec_" + juce::String (node.id));
            const auto outFile = specDir.getChildFile ("process_output.txt");
            if (outFile.existsAsFile())
                eegLog = outFile.loadFileAsString();
        }
        logBuilderCardResult ("EEGNet",
                              node,
                              spec.ok,
                              spec.ok ? spec.summary : spec.error,
                              eegLog);
        if (auto* n = builderGraph_.findNode (node.id))
        {
            if (spec.ok)
            {
                BuilderGraphEegNet::setModelExportArtifacts (*n, spec.modelSpecPath, spec.manifestPath);
                BuilderGraphEegNet::setRunStatus (*n, spec.summary);
            }
            else
                BuilderGraphEegNet::setRunError (*n, spec.error);
        }
    }

    if (! ranAny)
        appendBuilderConsole ("(no EEGNet Architecture card on canvas)\n");
}

void MainComponent::processBuilderDeepConvNetCards()
{
    bool ranAny = false;
    for (const auto& node : builderGraph_.getNodes())
    {
        if (! BuilderGraphDeepConvNet::isDeepConvNetToolNode (node) || node.bypassed)
            continue;

        ranAny = true;
        int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
        if (recIdx < 0)
            recIdx = resolveBuilderPipelineRecordingIndex (builderGraph_);
        if (recIdx < 0)
        {
            if (auto* n = builderGraph_.findNode (node.id))
                BuilderGraphDeepConvNet::setRunError (*n, "No EEG recording — place an EEG card and Epoching.");
            logBuilderCardResult ("DeepConvNet", node, false, "No EEG recording.", {});
            continue;
        }

        int nCh = 0;
        int nTimes = 0;
        for (const auto& n : builderGraph_.getNodes())
        {
            if (BuilderGraphDl::cardKind (n) != BuilderGraphDl::CardKind::epochsTensorizer)
                continue;
            if (n.mlArtifactPath.isEmpty())
                continue;
            const juce::File manFile (n.mlArtifactPath);
            const auto man = juce::JSON::parse (manFile);
            if (man.isObject())
            {
                nCh = (int) man.getProperty ("n_channels", 0);
                nTimes = (int) man.getProperty ("n_times", 0);
                if (nCh > 0 && nTimes > 0)
                    break;
            }
        }

        const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
        BuilderDeepConvNetExporter::Params params;
        params.temporalKernel = BuilderGraphDeepConvNet::temporalKernel (node);
        params.firstFilters = BuilderGraphDeepConvNet::firstFilters (node);
        params.nDeepBlocks = BuilderGraphDeepConvNet::deepBlocks (node);
        params.activation = BuilderGraphDeepConvNet::activationName (BuilderGraphDeepConvNet::activationIndex (node)).toLowerCase();
        params.pooling = BuilderGraphDeepConvNet::poolingIndex (node) == 0 ? "max" : "average";
        params.dropout = BuilderGraphDeepConvNet::dropout (node);
        params.nChannels = nCh > 0 ? nCh : 32;
        params.nTimes = nTimes > 0 ? nTimes : 256;
        params.nClasses = 2;

        const auto spec = BuilderDeepConvNetExporter::exportUntrainedSpec (params, workDir, node.id);
        juce::String logOutput;
        if (! spec.ok)
        {
            const auto specDir = workDir.getChildFile ("deepconvnet_spec_" + juce::String (node.id));
            const auto outFile = specDir.getChildFile ("process_output.txt");
            if (outFile.existsAsFile())
                logOutput = outFile.loadFileAsString();
        }
        logBuilderCardResult ("DeepConvNet",
                              node,
                              spec.ok,
                              spec.ok ? spec.summary : spec.error,
                              logOutput);
        if (auto* n = builderGraph_.findNode (node.id))
        {
            if (spec.ok)
            {
                BuilderGraphDeepConvNet::setModelExportArtifacts (*n, spec.modelSpecPath, spec.manifestPath);
                BuilderGraphDeepConvNet::setRunStatus (*n, spec.summary);
            }
            else
                BuilderGraphDeepConvNet::setRunError (*n, spec.error);
        }
    }

    if (! ranAny)
        appendBuilderConsole ("(no DeepConvNet Architecture card on canvas)\n");
}

void MainComponent::placeBuilderDeepConvNetWorkflowFromLibrary()
{
    BuilderToolLibrary lib;
    lib.setRootDirectory (BuilderToolLibrary::getDefaultRootDirectory());
    lib.refresh();

    static const MlToolFileSpec kDlTools[] = {
        { "epochs-tensorizer.sbuilder", "EPOCHS TENSORIZER", "DlEpochsTensorizer", "Epochs Tensorizer" },
        { "label-extractor.sbuilder", "LABEL EXTRACTOR", "MlLabelExtractor", "Label Extractor" },
        { "train-test-split.sbuilder", "TRAIN TEST SPLIT", "MlTrainTestSplit", "Train / Test Split" },
        { "deepconvnet-architecture.sbuilder", "DEEPCONVNET", "DlDeepConvNetArchitecture", "DeepConvNet (Architecture)" },
        { "neural-net-fit.sbuilder", "NEURAL NET FIT", "DlNeuralNetFit", "Neural Net Fit" },
        { "neural-net-predict.sbuilder", "NEURAL NET PREDICT", "DlNeuralNetPredict", "Neural Net Predict" },
        { "training-history.sbuilder", "TRAINING HISTORY", "MlTrainingHistoryMonitor", "Training History" },
        { "evaluation-monitor.sbuilder", "EVALUATION MONITOR", "MlEvaluationMonitor", "Evaluation Monitor" },
        { "model-inspector.sbuilder", "UNIVERSAL MODEL INSPECTOR", "MlModelInspector", "Universal Model Inspector" },
    };

    constexpr int kColGap = 120;
    constexpr int kRowGap = 40;

    const int eegNodeId = resolveEegNodeIdForMlWorkflow (builderGraph_);
    const int priorEpochingId = findCoherentEpochingOnPlan (builderGraph_, eegNodeId);
    const int epochingId = resolveEpochingForSvmWorkflow (builderGraph_, lib, eegNodeId);
    juce::ignoreUnused (priorEpochingId);

    int ax = 0;
    int ay = 0;
    if (const auto* epoching = builderGraph_.findNode (epochingId))
    {
        ax = epoching->position.x + BuilderGraph::cardWidth + kColGap;
        ay = epoching->position.y;
    }
    else if (const auto* eeg = builderGraph_.findNode (eegNodeId))
    {
        ax = eeg->position.x + BuilderGraph::cardWidth + kColGap;
        ay = eeg->position.y;
    }
    else
    {
        const auto visible = builderCanvas.visibleContentBounds();
        ax = (int) visible.getCentreX() - BuilderGraph::cardWidth - kColGap / 2;
        ay = (int) visible.getCentreY() - 280;
    }

    const Recording* primaryRec = nullptr;
    const int primaryIdx = builderGraph_.getPrimaryRecordingIndex();
    if (primaryIdx >= 0 && primaryIdx < (int) recordings.size())
        primaryRec = recordings[(size_t) primaryIdx].get();

    auto cardHForId = [&] (const int nodeId, const int paramRowsFallback) -> int
    {
        if (const auto* n = builderGraph_.findNode (nodeId))
            return BuilderGraph::cardHeightForNode (*n, primaryRec);
        return BuilderGraph::cardHeightForParamCount (paramRowsFallback, false);
    };

    const int colLeft = ax;
    const int colRight = ax + BuilderGraph::cardWidth + kColGap;
    int leftY = ay;
    int rightY = ay;
    auto reserveLeft = [&] () -> juce::Point<int> { return { colLeft, leftY }; };
    auto reserveRight = [&] () -> juce::Point<int> { return { colRight, rightY }; };

    pushBuilderCanvasStateForUndo();

    auto placeOne = [&] (const MlToolFileSpec& spec, juce::Point<int> pos) -> int
    {
        juce::File file;
        juce::String title;
        Recording::ToolInstance defaults;
        loadMlToolFromLibrary (lib, spec, file, title, defaults);
        const int id = builderGraph_.addToolNode (pos, title, spec.builtinId, file.getFullPathName(), defaults, -2);
        if (auto* n = builderGraph_.findNode (id))
        {
            if (BuilderGraphMl::isMlPipelineNode (*n))
                BuilderGraphMl::syncNodeState (*n);
            else if (BuilderGraphDl::isDlPipelineNode (*n))
                BuilderGraphDl::syncNodeState (*n);
            else if (BuilderGraphDeepConvNet::isDeepConvNetToolNode (*n))
                BuilderGraphDeepConvNet::syncNodeState (*n);
            else if (BuilderGraphDl::isDlHistoryMonitorToolNode (*n))
                BuilderGraphDl::syncDlHistoryMonitorNodeState (*n);
            else if (BuilderGraphDl::isDlEvalMonitorToolNode (*n))
                BuilderGraphDl::syncDlEvalMonitorNodeState (*n);
            else if (BuilderGraphViewerInspect::isDualPortInspectMonitor (*n))
                BuilderGraphViewerInspectMonitor::syncInspectMonitorNodeState (*n);
        }
        return id;
    };

    int tensorizerId = -1;
    for (const auto& n : builderGraph_.getNodes())
    {
        if (BuilderGraphDl::cardKind (n) == BuilderGraphDl::CardKind::epochsTensorizer
            && mlNodeCoherentWithEpoching (builderGraph_, n, epochingId))
        {
            tensorizerId = n.id;
            break;
        }
    }
    if (tensorizerId < 0)
        tensorizerId = placeOne (kDlTools[0], reserveLeft());
    leftY += cardHForId (tensorizerId, 1) + kRowGap;

    int labelId = findCoherentMlCard (builderGraph_, BuilderGraphMl::CardKind::labelExtractor, epochingId);
    if (labelId < 0)
        labelId = placeOne (kDlTools[1], reserveRight());
    if (auto* labelNode = builderGraph_.findNode (labelId))
    {
        BuilderGraphMl::syncNodeState (*labelNode);
    }
    rightY += cardHForId (labelId, 4) + kRowGap;

    const auto splitPos = reserveLeft();
    int splitId = findCoherentSplit (builderGraph_, epochingId, tensorizerId, labelId);
    if (splitId < 0)
        splitId = placeOne (kDlTools[2], splitPos);
    if (auto* splitNode = builderGraph_.findNode (splitId))
    {
        splitNode->mlTestSize = 0.2f;
        splitNode->mlShuffle = true;
        BuilderGraphMl::syncNodeState (*splitNode);
    }
    leftY = juce::jmax (leftY, splitPos.y + cardHForId (splitId, 2) + kRowGap);

    const int deepConvNetId = placeOne (kDlTools[3], juce::Point<int> (colRight, splitPos.y));
    rightY = juce::jmax (rightY, splitPos.y + cardHForId (deepConvNetId, 6) + kRowGap);

    const int fitId = placeOne (kDlTools[4], reserveLeft());
    leftY += cardHForId (fitId, 3) + kRowGap;
    const int predictId = placeOne (kDlTools[5], reserveLeft());
    leftY += cardHForId (predictId, 2) + kRowGap;

    const auto* predictNode = builderGraph_.findNode (predictId);
    const int evalColX = predictNode != nullptr ? predictNode->position.x + BuilderGraph::cardWidth + kColGap : colRight;
    const int monitorRowY = predictNode != nullptr ? predictNode->position.y : ay;
    constexpr int kMonitorHBoxGap = 28;
    int monitorX = evalColX;
    const int lossMonId = placeOne (kDlTools[6], { monitorX, monitorRowY });
    monitorX += BuilderGraph::cardWidth + kMonitorHBoxGap;
    const int evalMonId = placeOne (kDlTools[7], { monitorX, monitorRowY });
    monitorX += BuilderGraph::cardWidth + kMonitorHBoxGap;
    const int inspectorMonId = placeOne (kDlTools[8], { monitorX, monitorRowY });

    builderGraph_.clearInput (splitId);
    if (epochingId >= 0)
    {
        bindMlEpochingSource (builderGraph_, tensorizerId, epochingId);
        bindMlEpochingSource (builderGraph_, labelId, epochingId);
        bindMlEpochingSource (builderGraph_, splitId, epochingId);
    }

    builderGraph_.setNodeMlDataInput (splitId, tensorizerId, 0);
    builderGraph_.setNodeMlTargetInput (splitId, labelId, 0);
    repairEegnetDlMlLinks (builderGraph_);
    juce::StringArray wiringErrors;
    BuilderWorkflowWiring::wireSupervisedSplitPredictChain (
        builderGraph_, fitId, deepConvNetId, splitId, predictId, &wiringErrors);
    builderGraph_.setNodeMlHistoryInput (lossMonId, fitId, 0);
    builderGraph_.setNodeMlPredInput (evalMonId, predictId, 0);
    builderGraph_.setNodeMlTargetInput (evalMonId, splitId, 1);
    builderGraph_.setNodeModelInput (inspectorMonId, fitId, 0);

    builderCanvas.repaint();
    refreshBuilderMonitorPlots();

    juce::String msg =
        "BUILDER - DeepConvNet workflow: Tensorizer + Label -> Split -> Fit <- DeepConvNet; Predict -> DL Evaluation; "
        "Inspector <- Model. ";
    msg += BuilderWorkflowWiring::formatWiringErrors (wiringErrors);
    if (epochingId >= 0)
        msg += "Uses Epoching (epochs.fif). Run after Read/events are set.";
    else
        msg += "Place EEG + Epoching, then Run.";
    updateStatus (msg);

    if (epochingId >= 0)
    {
        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (epochingId);
        if (recIdx >= 0)
        {
            const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
            if (BuilderRejectRunner::hasEpochsBundle (workDir))
                BuilderGraphMl::syncMlNodesFromEpochsBundle (builderGraph_, recIdx, workDir);
        }
    }
}

void MainComponent::processBuilderShallowConvNetCards()
{
    bool ranAny = false;
    for (const auto& node : builderGraph_.getNodes())
    {
        if (! BuilderGraphShallowConvNet::isShallowConvNetToolNode (node) || node.bypassed)
            continue;

        ranAny = true;
        int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
        if (recIdx < 0)
            recIdx = resolveBuilderPipelineRecordingIndex (builderGraph_);
        if (recIdx < 0)
        {
            if (auto* n = builderGraph_.findNode (node.id))
                BuilderGraphShallowConvNet::setRunError (*n, "No EEG recording.");
            logBuilderCardResult ("ShallowConvNet", node, false, "No EEG recording.", {});
            continue;
        }

        int nCh = 0;
        int nTimes = 0;
        for (const auto& n : builderGraph_.getNodes())
        {
            if (BuilderGraphDl::cardKind (n) != BuilderGraphDl::CardKind::epochsTensorizer)
                continue;
            if (n.mlArtifactPath.isEmpty())
                continue;
            const juce::File manFile (n.mlArtifactPath);
            const auto man = juce::JSON::parse (manFile);
            if (man.isObject())
            {
                nCh = (int) man.getProperty ("n_channels", 0);
                nTimes = (int) man.getProperty ("n_times", 0);
                if (nCh > 0 && nTimes > 0)
                    break;
            }
        }

        const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
        BuilderShallowConvNetExporter::Params params;
        params.temporalKernel = BuilderGraphShallowConvNet::temporalKernel (node);
        params.nFilters = BuilderGraphShallowConvNet::nFilters (node);
        params.poolWindow = BuilderGraphShallowConvNet::poolWindow (node);
        params.poolStride = 15;
        params.dropout = BuilderGraphShallowConvNet::dropout (node);
        params.nChannels = nCh > 0 ? nCh : 32;
        params.nTimes = nTimes > 0 ? nTimes : 256;
        params.nClasses = 2;

        const auto spec = BuilderShallowConvNetExporter::exportUntrainedSpec (params, workDir, node.id);
        juce::String logOutput;
        if (! spec.ok)
        {
            const auto specDir = workDir.getChildFile ("shallowconvnet_spec_" + juce::String (node.id));
            const auto outFile = specDir.getChildFile ("process_output.txt");
            if (outFile.existsAsFile())
                logOutput = outFile.loadFileAsString();
        }
        logBuilderCardResult ("ShallowConvNet", node, spec.ok, spec.ok ? spec.summary : spec.error, logOutput);
        if (auto* n = builderGraph_.findNode (node.id))
        {
            if (spec.ok)
            {
                BuilderGraphShallowConvNet::setModelExportArtifacts (*n, spec.modelSpecPath, spec.manifestPath);
                BuilderGraphShallowConvNet::setRunStatus (*n, spec.summary);
            }
            else
                BuilderGraphShallowConvNet::setRunError (*n, spec.error);
        }
    }

    if (! ranAny)
        appendBuilderConsole ("(no ShallowConvNet Architecture card on canvas)\n");
}

void MainComponent::placeBuilderShallowConvNetWorkflowFromLibrary()
{
    BuilderToolLibrary lib;
    lib.setRootDirectory (BuilderToolLibrary::getDefaultRootDirectory());
    lib.refresh();

    static const MlToolFileSpec kDlTools[] = {
        { "epochs-tensorizer.sbuilder", "EPOCHS TENSORIZER", "DlEpochsTensorizer", "Epochs Tensorizer" },
        { "label-extractor.sbuilder", "LABEL EXTRACTOR", "MlLabelExtractor", "Label Extractor" },
        { "train-test-split.sbuilder", "TRAIN TEST SPLIT", "MlTrainTestSplit", "Train / Test Split" },
        { "shallowconvnet-architecture.sbuilder", "SHALLOWCONVNET", "DlShallowConvNetArchitecture", "ShallowConvNet (Architecture)" },
        { "neural-net-fit.sbuilder", "NEURAL NET FIT", "DlNeuralNetFit", "Neural Net Fit" },
        { "neural-net-predict.sbuilder", "NEURAL NET PREDICT", "DlNeuralNetPredict", "Neural Net Predict" },
        { "training-history.sbuilder", "TRAINING HISTORY", "MlTrainingHistoryMonitor", "Training History" },
        { "evaluation-monitor.sbuilder", "EVALUATION MONITOR", "MlEvaluationMonitor", "Evaluation Monitor" },
        { "model-inspector.sbuilder", "UNIVERSAL MODEL INSPECTOR", "MlModelInspector", "Universal Model Inspector" },
    };

    constexpr int kColGap = 120;
    constexpr int kRowGap = 40;

    const int eegNodeId = resolveEegNodeIdForMlWorkflow (builderGraph_);
    const int priorEpochingId = findCoherentEpochingOnPlan (builderGraph_, eegNodeId);
    const int epochingId = resolveEpochingForSvmWorkflow (builderGraph_, lib, eegNodeId);
    juce::ignoreUnused (priorEpochingId);

    int ax = 0, ay = 0;
    if (const auto* epoching = builderGraph_.findNode (epochingId))
    {
        ax = epoching->position.x + BuilderGraph::cardWidth + kColGap;
        ay = epoching->position.y;
    }
    else if (const auto* eeg = builderGraph_.findNode (eegNodeId))
    {
        ax = eeg->position.x + BuilderGraph::cardWidth + kColGap;
        ay = eeg->position.y;
    }
    else
    {
        const auto visible = builderCanvas.visibleContentBounds();
        ax = (int) visible.getCentreX() - BuilderGraph::cardWidth - kColGap / 2;
        ay = (int) visible.getCentreY() - 280;
    }

    const Recording* primaryRec = nullptr;
    const int primaryIdx = builderGraph_.getPrimaryRecordingIndex();
    if (primaryIdx >= 0 && primaryIdx < (int) recordings.size())
        primaryRec = recordings[(size_t) primaryIdx].get();

    auto cardHForId = [&] (const int nodeId, const int paramRowsFallback) -> int
    {
        if (const auto* n = builderGraph_.findNode (nodeId))
            return BuilderGraph::cardHeightForNode (*n, primaryRec);
        return BuilderGraph::cardHeightForParamCount (paramRowsFallback, false);
    };

    const int colLeft = ax;
    const int colRight = ax + BuilderGraph::cardWidth + kColGap;
    int leftY = ay, rightY = ay;
    auto reserveLeft = [&] () -> juce::Point<int> { return { colLeft, leftY }; };
    auto reserveRight = [&] () -> juce::Point<int> { return { colRight, rightY }; };

    pushBuilderCanvasStateForUndo();

    auto placeOne = [&] (const MlToolFileSpec& spec, juce::Point<int> pos) -> int
    {
        juce::File file;
        juce::String title;
        Recording::ToolInstance defaults;
        loadMlToolFromLibrary (lib, spec, file, title, defaults);
        const int id = builderGraph_.addToolNode (pos, title, spec.builtinId, file.getFullPathName(), defaults, -2);
        if (auto* n = builderGraph_.findNode (id))
        {
            if (BuilderGraphMl::isMlPipelineNode (*n))
                BuilderGraphMl::syncNodeState (*n);
            else if (BuilderGraphDl::isDlPipelineNode (*n))
                BuilderGraphDl::syncNodeState (*n);
            else if (BuilderGraphShallowConvNet::isShallowConvNetToolNode (*n))
                BuilderGraphShallowConvNet::syncNodeState (*n);
            else if (BuilderGraphDl::isDlHistoryMonitorToolNode (*n))
                BuilderGraphDl::syncDlHistoryMonitorNodeState (*n);
            else if (BuilderGraphDl::isDlEvalMonitorToolNode (*n))
                BuilderGraphDl::syncDlEvalMonitorNodeState (*n);
            else if (BuilderGraphViewerInspect::isDualPortInspectMonitor (*n))
                BuilderGraphViewerInspectMonitor::syncInspectMonitorNodeState (*n);
        }
        return id;
    };

    int tensorizerId = -1;
    for (const auto& n : builderGraph_.getNodes())
    {
        if (BuilderGraphDl::cardKind (n) == BuilderGraphDl::CardKind::epochsTensorizer
            && mlNodeCoherentWithEpoching (builderGraph_, n, epochingId))
        {
            tensorizerId = n.id;
            break;
        }
    }
    if (tensorizerId < 0)
        tensorizerId = placeOne (kDlTools[0], reserveLeft());
    leftY += cardHForId (tensorizerId, 1) + kRowGap;

    int labelId = findCoherentMlCard (builderGraph_, BuilderGraphMl::CardKind::labelExtractor, epochingId);
    if (labelId < 0)
        labelId = placeOne (kDlTools[1], reserveRight());
    if (auto* labelNode = builderGraph_.findNode (labelId))
    {
        BuilderGraphMl::syncNodeState (*labelNode);
    }
    rightY += cardHForId (labelId, 4) + kRowGap;

    const auto splitPos = reserveLeft();
    int splitId = findCoherentSplit (builderGraph_, epochingId, tensorizerId, labelId);
    if (splitId < 0)
        splitId = placeOne (kDlTools[2], splitPos);
    if (auto* splitNode = builderGraph_.findNode (splitId))
    {
        splitNode->mlTestSize = 0.2f;
        splitNode->mlShuffle = true;
        BuilderGraphMl::syncNodeState (*splitNode);
    }
    leftY = juce::jmax (leftY, splitPos.y + cardHForId (splitId, 2) + kRowGap);

    const int shallowId = placeOne (kDlTools[3], juce::Point<int> (colRight, splitPos.y));
    rightY = juce::jmax (rightY, splitPos.y + cardHForId (shallowId, 4) + kRowGap);

    const int fitId = placeOne (kDlTools[4], reserveLeft());
    leftY += cardHForId (fitId, 3) + kRowGap;
    const int predictId = placeOne (kDlTools[5], reserveLeft());
    leftY += cardHForId (predictId, 2) + kRowGap;

    const auto* predictNode = builderGraph_.findNode (predictId);
    const int evalColX = predictNode != nullptr ? predictNode->position.x + BuilderGraph::cardWidth + kColGap : colRight;
    const int monitorRowY = predictNode != nullptr ? predictNode->position.y : ay;
    constexpr int kMonitorHBoxGap = 28;
    int monitorX = evalColX;
    const int lossMonId = placeOne (kDlTools[6], { monitorX, monitorRowY });
    monitorX += BuilderGraph::cardWidth + kMonitorHBoxGap;
    const int evalMonId = placeOne (kDlTools[7], { monitorX, monitorRowY });
    monitorX += BuilderGraph::cardWidth + kMonitorHBoxGap;
    const int inspectorMonId = placeOne (kDlTools[8], { monitorX, monitorRowY });

    builderGraph_.clearInput (splitId);
    if (epochingId >= 0)
    {
        bindMlEpochingSource (builderGraph_, tensorizerId, epochingId);
        bindMlEpochingSource (builderGraph_, labelId, epochingId);
        bindMlEpochingSource (builderGraph_, splitId, epochingId);
    }

    builderGraph_.setNodeMlDataInput (splitId, tensorizerId, 0);
    builderGraph_.setNodeMlTargetInput (splitId, labelId, 0);
    repairEegnetDlMlLinks (builderGraph_);
    juce::StringArray wiringErrors;
    BuilderWorkflowWiring::wireSupervisedSplitPredictChain (
        builderGraph_, fitId, shallowId, splitId, predictId, &wiringErrors);
    builderGraph_.setNodeMlHistoryInput (lossMonId, fitId, 0);
    builderGraph_.setNodeMlPredInput (evalMonId, predictId, 0);
    builderGraph_.setNodeMlTargetInput (evalMonId, splitId, 1);
    builderGraph_.setNodeModelInput (inspectorMonId, fitId, 0);

    builderCanvas.repaint();
    refreshBuilderMonitorPlots();

    juce::String msg =
        "BUILDER - ShallowConvNet workflow: Tensorizer + Label -> Split -> Fit <- ShallowConvNet; Predict -> Evaluation; "
        "Inspector <- Model. ";
    msg += BuilderWorkflowWiring::formatWiringErrors (wiringErrors);
    if (epochingId >= 0)
        msg += "Uses Epoching (epochs.fif). Run after Read/events are set.";
    else
        msg += "Place EEG + Epoching, then Run.";
    updateStatus (msg);

    if (epochingId >= 0)
    {
        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (epochingId);
        if (recIdx >= 0)
        {
            const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
            if (BuilderRejectRunner::hasEpochsBundle (workDir))
                BuilderGraphMl::syncMlNodesFromEpochsBundle (builderGraph_, recIdx, workDir);
        }
    }
}

void MainComponent::processBuilderEegTcNetCards()
{
    bool ranAny = false;
    for (const auto& node : builderGraph_.getNodes())
    {
        if (! BuilderGraphEegTcNet::isEegTcNetToolNode (node) || node.bypassed)
            continue;

        ranAny = true;
        int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
        if (recIdx < 0)
            recIdx = resolveBuilderPipelineRecordingIndex (builderGraph_);
        if (recIdx < 0)
        {
            if (auto* n = builderGraph_.findNode (node.id))
                n->mlLastSampleCount = -2;
            logBuilderCardResult ("EEG-TCNet", node, false, "No EEG recording.", {});
            continue;
        }

        int nCh = 0;
        int nTimes = 0;
        for (const auto& n : builderGraph_.getNodes())
        {
            if (BuilderGraphDl::cardKind (n) != BuilderGraphDl::CardKind::epochsTensorizer)
                continue;
            if (n.mlArtifactPath.isEmpty())
                continue;
            const juce::File manFile (n.mlArtifactPath);
            const auto man = juce::JSON::parse (manFile);
            if (man.isObject())
            {
                nCh = (int) man.getProperty ("n_channels", 0);
                nTimes = (int) man.getProperty ("n_times", 0);
                if (nCh > 0 && nTimes > 0)
                    break;
            }
        }

        const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
        BuilderEegTcNetExporter::Params params;
        params.f1 = BuilderGraphEegTcNet::spatialFilters (node);
        params.tcnKernel = BuilderGraphEegTcNet::tcnKernel (node);
        params.tcnBlocks = BuilderGraphEegTcNet::tcnBlocks (node);
        params.dilationMult = BuilderGraphEegTcNet::dilationMultValue (node);
        params.causal = BuilderGraphEegTcNet::causal (node);
        params.dropout = BuilderGraphEegTcNet::dropout (node);
        params.nChannels = nCh > 0 ? nCh : 32;
        params.nTimes = nTimes > 0 ? nTimes : 256;
        params.nClasses = 2;

        const auto spec = BuilderEegTcNetExporter::exportUntrainedSpec (params, workDir, node.id);
        juce::String logOutput;
        if (! spec.ok)
        {
            const auto specDir = workDir.getChildFile ("eeg_tcnet_spec_" + juce::String (node.id));
            const auto outFile = specDir.getChildFile ("process_output.txt");
            if (outFile.existsAsFile())
                logOutput = outFile.loadFileAsString();
        }
        logBuilderCardResult ("EEG-TCNet", node, spec.ok, spec.ok ? spec.summary : spec.error, logOutput);
        if (auto* n = builderGraph_.findNode (node.id))
        {
            if (spec.ok)
            {
                if (spec.modelSpecPath.existsAsFile())
                    n->eegTcNetModelSpecJsonPath = spec.modelSpecPath.getFullPathName();
                if (spec.manifestPath.existsAsFile())
                    n->mlArtifactPath = spec.manifestPath.getFullPathName();
                n->eegTcNetModelTrained = false;
                n->mlLastSampleCount = 1;
            }
            else
            {
                n->mlLastSampleCount = -2;
            }
        }
    }

    if (! ranAny)
        appendBuilderConsole ("(no EEG-TCNet Architecture card on canvas)\n");
}

void MainComponent::placeBuilderEegTcNetWorkflowFromLibrary()
{
    BuilderToolLibrary lib;
    lib.setRootDirectory (BuilderToolLibrary::getDefaultRootDirectory());
    lib.refresh();

    static const MlToolFileSpec kDlTools[] = {
        { "epochs-tensorizer.sbuilder", "EPOCHS TENSORIZER", "DlEpochsTensorizer", "Epochs Tensorizer" },
        { "label-extractor.sbuilder", "LABEL EXTRACTOR", "MlLabelExtractor", "Label Extractor" },
        { "train-test-split.sbuilder", "TRAIN TEST SPLIT", "MlTrainTestSplit", "Train / Test Split" },
        { "eeg-tcnet-architecture.sbuilder", "EEGTCNET", "DlEegTcNetArchitecture", "EEG-TCNet (Architecture)" },
        { "neural-net-fit.sbuilder", "NEURAL NET FIT", "DlNeuralNetFit", "Neural Net Fit" },
        { "neural-net-predict.sbuilder", "NEURAL NET PREDICT", "DlNeuralNetPredict", "Neural Net Predict" },
        { "training-history.sbuilder", "TRAINING HISTORY", "MlTrainingHistoryMonitor", "Training History" },
        { "evaluation-monitor.sbuilder", "EVALUATION MONITOR", "MlEvaluationMonitor", "Evaluation Monitor" },
        { "model-inspector.sbuilder", "UNIVERSAL MODEL INSPECTOR", "MlModelInspector", "Universal Model Inspector" },
    };

    constexpr int kColGap = 120;
    constexpr int kRowGap = 40;

    const int eegNodeId = resolveEegNodeIdForMlWorkflow (builderGraph_);
    const int priorEpochingId = findCoherentEpochingOnPlan (builderGraph_, eegNodeId);
    const int epochingId = resolveEpochingForSvmWorkflow (builderGraph_, lib, eegNodeId);
    juce::ignoreUnused (priorEpochingId);

    int ax = 0, ay = 0;
    if (const auto* epoching = builderGraph_.findNode (epochingId))
    {
        ax = epoching->position.x + BuilderGraph::cardWidth + kColGap;
        ay = epoching->position.y;
    }
    else if (const auto* eeg = builderGraph_.findNode (eegNodeId))
    {
        ax = eeg->position.x + BuilderGraph::cardWidth + kColGap;
        ay = eeg->position.y;
    }
    else
    {
        const auto visible = builderCanvas.visibleContentBounds();
        ax = (int) visible.getCentreX() - BuilderGraph::cardWidth - kColGap / 2;
        ay = (int) visible.getCentreY() - 280;
    }

    const Recording* primaryRec = nullptr;
    const int primaryIdx = builderGraph_.getPrimaryRecordingIndex();
    if (primaryIdx >= 0 && primaryIdx < (int) recordings.size())
        primaryRec = recordings[(size_t) primaryIdx].get();

    auto cardHForId = [&] (const int nodeId, const int paramRowsFallback) -> int
    {
        if (const auto* n = builderGraph_.findNode (nodeId))
            return BuilderGraph::cardHeightForNode (*n, primaryRec);
        return BuilderGraph::cardHeightForParamCount (paramRowsFallback, false);
    };

    const int colLeft = ax;
    const int colRight = ax + BuilderGraph::cardWidth + kColGap;
    int leftY = ay, rightY = ay;
    auto reserveLeft = [&] () -> juce::Point<int> { return { colLeft, leftY }; };
    auto reserveRight = [&] () -> juce::Point<int> { return { colRight, rightY }; };

    pushBuilderCanvasStateForUndo();

    auto placeOne = [&] (const MlToolFileSpec& spec, juce::Point<int> pos) -> int
    {
        juce::File file;
        juce::String title;
        Recording::ToolInstance defaults;
        loadMlToolFromLibrary (lib, spec, file, title, defaults);
        const int id = builderGraph_.addToolNode (pos, title, spec.builtinId, file.getFullPathName(), defaults, -2);
        if (auto* n = builderGraph_.findNode (id))
        {
            if (BuilderGraphMl::isMlPipelineNode (*n))
                BuilderGraphMl::syncNodeState (*n);
            else if (BuilderGraphDl::isDlPipelineNode (*n))
                BuilderGraphDl::syncNodeState (*n);
            else if (BuilderGraphEegTcNet::isEegTcNetToolNode (*n))
                BuilderGraphEegTcNet::syncNodeState (*n);
            else if (BuilderGraphDl::isDlHistoryMonitorToolNode (*n))
                BuilderGraphDl::syncDlHistoryMonitorNodeState (*n);
            else if (BuilderGraphDl::isDlEvalMonitorToolNode (*n))
                BuilderGraphDl::syncDlEvalMonitorNodeState (*n);
            else if (BuilderGraphViewerInspect::isDualPortInspectMonitor (*n))
                BuilderGraphViewerInspectMonitor::syncInspectMonitorNodeState (*n);
        }
        return id;
    };

    int tensorizerId = -1;
    for (const auto& n : builderGraph_.getNodes())
    {
        if (BuilderGraphDl::cardKind (n) == BuilderGraphDl::CardKind::epochsTensorizer
            && mlNodeCoherentWithEpoching (builderGraph_, n, epochingId))
        {
            tensorizerId = n.id;
            break;
        }
    }
    if (tensorizerId < 0)
        tensorizerId = placeOne (kDlTools[0], reserveLeft());
    leftY += cardHForId (tensorizerId, 1) + kRowGap;

    int labelId = findCoherentMlCard (builderGraph_, BuilderGraphMl::CardKind::labelExtractor, epochingId);
    if (labelId < 0)
        labelId = placeOne (kDlTools[1], reserveRight());
    if (auto* labelNode = builderGraph_.findNode (labelId))
    {
        BuilderGraphMl::syncNodeState (*labelNode);
    }
    rightY += cardHForId (labelId, 4) + kRowGap;

    const auto splitPos = reserveLeft();
    int splitId = findCoherentSplit (builderGraph_, epochingId, tensorizerId, labelId);
    if (splitId < 0)
        splitId = placeOne (kDlTools[2], splitPos);
    if (auto* splitNode = builderGraph_.findNode (splitId))
    {
        splitNode->mlTestSize = 0.2f;
        splitNode->mlShuffle = true;
        BuilderGraphMl::syncNodeState (*splitNode);
    }
    leftY = juce::jmax (leftY, splitPos.y + cardHForId (splitId, 2) + kRowGap);

    const int tcnetId = placeOne (kDlTools[3], juce::Point<int> (colRight, splitPos.y));
    rightY = juce::jmax (rightY, splitPos.y + cardHForId (tcnetId, 6) + kRowGap);

    const int fitId = placeOne (kDlTools[4], reserveLeft());
    leftY += cardHForId (fitId, 3) + kRowGap;
    const int predictId = placeOne (kDlTools[5], reserveLeft());
    leftY += cardHForId (predictId, 2) + kRowGap;

    const auto* predictNode = builderGraph_.findNode (predictId);
    const int evalColX = predictNode != nullptr ? predictNode->position.x + BuilderGraph::cardWidth + kColGap : colRight;
    const int monitorRowY = predictNode != nullptr ? predictNode->position.y : ay;
    constexpr int kMonitorHBoxGap = 28;
    int monitorX = evalColX;
    const int lossMonId = placeOne (kDlTools[6], { monitorX, monitorRowY });
    monitorX += BuilderGraph::cardWidth + kMonitorHBoxGap;
    const int evalMonId = placeOne (kDlTools[7], { monitorX, monitorRowY });
    monitorX += BuilderGraph::cardWidth + kMonitorHBoxGap;
    const int inspectorMonId = placeOne (kDlTools[8], { monitorX, monitorRowY });

    builderGraph_.clearInput (splitId);
    if (epochingId >= 0)
    {
        bindMlEpochingSource (builderGraph_, tensorizerId, epochingId);
        bindMlEpochingSource (builderGraph_, labelId, epochingId);
        bindMlEpochingSource (builderGraph_, splitId, epochingId);
    }

    builderGraph_.setNodeMlDataInput (splitId, tensorizerId, 0);
    builderGraph_.setNodeMlTargetInput (splitId, labelId, 0);
    repairEegnetDlMlLinks (builderGraph_);
    juce::StringArray wiringErrors;
    BuilderWorkflowWiring::wireSupervisedSplitPredictChain (
        builderGraph_, fitId, tcnetId, splitId, predictId, &wiringErrors);
    builderGraph_.setNodeMlHistoryInput (lossMonId, fitId, 0);
    builderGraph_.setNodeMlPredInput (evalMonId, predictId, 0);
    builderGraph_.setNodeMlTargetInput (evalMonId, splitId, 1);
    builderGraph_.setNodeModelInput (inspectorMonId, fitId, 0);

    builderCanvas.repaint();
    refreshBuilderMonitorPlots();

    juce::String msg =
        "BUILDER - EEG-TCNet workflow: Tensorizer + Label -> Split -> Fit <- TCNet; Predict -> Evaluation; "
        "Inspector <- Model. ";
    msg += BuilderWorkflowWiring::formatWiringErrors (wiringErrors);
    if (epochingId >= 0)
        msg += "Uses Epoching (epochs.fif). Run after Read/events are set.";
    else
        msg += "Place EEG + Epoching, then Run.";
    updateStatus (msg);

    if (epochingId >= 0)
    {
        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (epochingId);
        if (recIdx >= 0)
        {
            const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
            if (BuilderRejectRunner::hasEpochsBundle (workDir))
                BuilderGraphMl::syncMlNodesFromEpochsBundle (builderGraph_, recIdx, workDir);
        }
    }
}

void MainComponent::processBuilderEegConformerCards()
{
    bool ranAny = false;
    for (const auto& node : builderGraph_.getNodes())
    {
        if (! BuilderGraphEegConformer::isEegConformerToolNode (node) || node.bypassed)
            continue;

        ranAny = true;
        int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
        if (recIdx < 0)
            recIdx = resolveBuilderPipelineRecordingIndex (builderGraph_);
        if (recIdx < 0)
        {
            if (auto* n = builderGraph_.findNode (node.id))
                n->mlLastSampleCount = -2;
            logBuilderCardResult ("EEG-Conformer", node, false, "No EEG recording.", {});
            continue;
        }

        int nCh = 0, nTimes = 0;
        for (const auto& n : builderGraph_.getNodes())
        {
            if (BuilderGraphDl::cardKind (n) != BuilderGraphDl::CardKind::epochsTensorizer)
                continue;
            if (n.mlArtifactPath.isEmpty())
                continue;
            const juce::File manFile (n.mlArtifactPath);
            const auto man = juce::JSON::parse (manFile);
            if (man.isObject())
            {
                nCh = (int) man.getProperty ("n_channels", 0);
                nTimes = (int) man.getProperty ("n_times", 0);
                if (nCh > 0 && nTimes > 0)
                    break;
            }
        }

        const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
        BuilderEegConformerExporter::Params params;
        params.temporalKernel = BuilderGraphEegConformer::temporalKernel (node);
        params.nFilters = BuilderGraphEegConformer::spatialFilters (node);
        params.embedDim = BuilderGraphEegConformer::embedDim (node);
        params.nHeads = BuilderGraphEegConformer::heads (node);
        params.nLayers = BuilderGraphEegConformer::layers (node);
        params.poolKernel = BuilderGraphEegConformer::poolKernel (node);
        params.poolStride = BuilderGraphEegConformer::poolStride (node);
        params.dropout = BuilderGraphEegConformer::dropout (node);
        params.nChannels = nCh > 0 ? nCh : 32;
        params.nTimes = nTimes > 0 ? nTimes : 256;
        params.nClasses = 2;

        const auto spec = BuilderEegConformerExporter::exportUntrainedSpec (params, workDir, node.id);
        juce::String logOutput;
        if (! spec.ok)
        {
            const auto specDir = workDir.getChildFile ("eeg_conformer_spec_" + juce::String (node.id));
            const auto outFile = specDir.getChildFile ("process_output.txt");
            if (outFile.existsAsFile())
                logOutput = outFile.loadFileAsString();
        }
        logBuilderCardResult ("EEG-Conformer", node, spec.ok, spec.ok ? spec.summary : spec.error, logOutput);
        if (auto* n = builderGraph_.findNode (node.id))
        {
            if (spec.ok)
            {
                if (spec.modelSpecPath.existsAsFile())
                    n->eegConformerModelSpecJsonPath = spec.modelSpecPath.getFullPathName();
                if (spec.manifestPath.existsAsFile())
                    n->mlArtifactPath = spec.manifestPath.getFullPathName();
                n->eegConformerModelTrained = false;
                n->mlLastSampleCount = 1;
            }
            else
                n->mlLastSampleCount = -2;
        }
    }
    if (! ranAny)
        appendBuilderConsole ("(no EEG-Conformer Architecture card on canvas)\n");
}

void MainComponent::placeBuilderEegConformerWorkflowFromLibrary()
{
    BuilderToolLibrary lib;
    lib.setRootDirectory (BuilderToolLibrary::getDefaultRootDirectory());
    lib.refresh();

    static const MlToolFileSpec kDlTools[] = {
        { "epochs-tensorizer.sbuilder", "EPOCHS TENSORIZER", "DlEpochsTensorizer", "Epochs Tensorizer" },
        { "label-extractor.sbuilder", "LABEL EXTRACTOR", "MlLabelExtractor", "Label Extractor" },
        { "train-test-split.sbuilder", "TRAIN TEST SPLIT", "MlTrainTestSplit", "Train / Test Split" },
        { "eeg-conformer-architecture.sbuilder", "EEGCONFORMER", "DlEegConformerArchitecture", "EEG-Conformer (Architecture)" },
        { "neural-net-fit.sbuilder", "NEURAL NET FIT", "DlNeuralNetFit", "Neural Net Fit" },
        { "neural-net-predict.sbuilder", "NEURAL NET PREDICT", "DlNeuralNetPredict", "Neural Net Predict" },
        { "training-history.sbuilder", "TRAINING HISTORY", "MlTrainingHistoryMonitor", "Training History" },
        { "evaluation-monitor.sbuilder", "EVALUATION MONITOR", "MlEvaluationMonitor", "Evaluation Monitor" },
        { "model-inspector.sbuilder", "UNIVERSAL MODEL INSPECTOR", "MlModelInspector", "Universal Model Inspector" },
    };

    constexpr int kColGap = 120;
    constexpr int kRowGap = 40;

    const int eegNodeId = resolveEegNodeIdForMlWorkflow (builderGraph_);
    const int priorEpochingId = findCoherentEpochingOnPlan (builderGraph_, eegNodeId);
    const int epochingId = resolveEpochingForSvmWorkflow (builderGraph_, lib, eegNodeId);
    juce::ignoreUnused (priorEpochingId);

    int ax = 0, ay = 0;
    if (const auto* epoching = builderGraph_.findNode (epochingId))
    { ax = epoching->position.x + BuilderGraph::cardWidth + kColGap; ay = epoching->position.y; }
    else if (const auto* eeg = builderGraph_.findNode (eegNodeId))
    { ax = eeg->position.x + BuilderGraph::cardWidth + kColGap; ay = eeg->position.y; }
    else
    { const auto visible = builderCanvas.visibleContentBounds(); ax = (int) visible.getCentreX() - BuilderGraph::cardWidth - kColGap / 2; ay = (int) visible.getCentreY() - 280; }

    const Recording* primaryRec = nullptr;
    const int primaryIdx = builderGraph_.getPrimaryRecordingIndex();
    if (primaryIdx >= 0 && primaryIdx < (int) recordings.size())
        primaryRec = recordings[(size_t) primaryIdx].get();

    auto cardHForId = [&] (const int nodeId, const int paramRowsFallback) -> int
    { if (const auto* n = builderGraph_.findNode (nodeId)) return BuilderGraph::cardHeightForNode (*n, primaryRec); return BuilderGraph::cardHeightForParamCount (paramRowsFallback, false); };

    const int colLeft = ax;
    const int colRight = ax + BuilderGraph::cardWidth + kColGap;
    int leftY = ay, rightY = ay;

    pushBuilderCanvasStateForUndo();

    auto placeOne = [&] (const MlToolFileSpec& spec, juce::Point<int> pos) -> int
    {
        juce::File file; juce::String title; Recording::ToolInstance defaults;
        loadMlToolFromLibrary (lib, spec, file, title, defaults);
        const int id = builderGraph_.addToolNode (pos, title, spec.builtinId, file.getFullPathName(), defaults, -2);
        if (auto* n = builderGraph_.findNode (id))
        {
            if (BuilderGraphMl::isMlPipelineNode (*n)) BuilderGraphMl::syncNodeState (*n);
            else if (BuilderGraphDl::isDlPipelineNode (*n)) BuilderGraphDl::syncNodeState (*n);
            else if (BuilderGraphEegConformer::isEegConformerToolNode (*n)) BuilderGraphEegConformer::syncNodeState (*n);
            else if (BuilderGraphDl::isDlHistoryMonitorToolNode (*n)) BuilderGraphDl::syncDlHistoryMonitorNodeState (*n);
            else if (BuilderGraphDl::isDlEvalMonitorToolNode (*n)) BuilderGraphDl::syncDlEvalMonitorNodeState (*n);
            else if (BuilderGraphViewerInspect::isDualPortInspectMonitor (*n)) BuilderGraphViewerInspectMonitor::syncInspectMonitorNodeState (*n);
        }
        return id;
    };

    int tensorizerId = -1;
    for (const auto& n : builderGraph_.getNodes())
    { if (BuilderGraphDl::cardKind (n) == BuilderGraphDl::CardKind::epochsTensorizer && mlNodeCoherentWithEpoching (builderGraph_, n, epochingId)) { tensorizerId = n.id; break; } }
    if (tensorizerId < 0) tensorizerId = placeOne (kDlTools[0], { colLeft, leftY });
    leftY += cardHForId (tensorizerId, 1) + kRowGap;

    int labelId = findCoherentMlCard (builderGraph_, BuilderGraphMl::CardKind::labelExtractor, epochingId);
    if (labelId < 0) labelId = placeOne (kDlTools[1], { colRight, rightY });
    if (auto* labelNode = builderGraph_.findNode (labelId)) { BuilderGraphMl::syncNodeState (*labelNode); }
    rightY += cardHForId (labelId, 4) + kRowGap;

    const auto splitPos = juce::Point<int> { colLeft, leftY };
    int splitId = findCoherentSplit (builderGraph_, epochingId, tensorizerId, labelId);
    if (splitId < 0) splitId = placeOne (kDlTools[2], splitPos);
    if (auto* splitNode = builderGraph_.findNode (splitId)) { splitNode->mlTestSize = 0.2f; splitNode->mlShuffle = true; BuilderGraphMl::syncNodeState (*splitNode); }
    leftY = juce::jmax (leftY, splitPos.y + cardHForId (splitId, 2) + kRowGap);

    const int conformerId = placeOne (kDlTools[3], juce::Point<int> (colRight, splitPos.y));
    rightY = juce::jmax (rightY, splitPos.y + cardHForId (conformerId, 6) + kRowGap);

    const int fitId = placeOne (kDlTools[4], { colLeft, leftY });
    leftY += cardHForId (fitId, 3) + kRowGap;
    const int predictId = placeOne (kDlTools[5], { colLeft, leftY });
    leftY += cardHForId (predictId, 2) + kRowGap;

    const auto* predictNode = builderGraph_.findNode (predictId);
    const int evalColX = predictNode != nullptr ? predictNode->position.x + BuilderGraph::cardWidth + kColGap : colRight;
    const int monitorRowY = predictNode != nullptr ? predictNode->position.y : ay;
    constexpr int kMonitorHBoxGap = 28;
    int monitorX = evalColX;
    const int lossMonId = placeOne (kDlTools[6], { monitorX, monitorRowY });
    monitorX += BuilderGraph::cardWidth + kMonitorHBoxGap;
    const int evalMonId = placeOne (kDlTools[7], { monitorX, monitorRowY });
    monitorX += BuilderGraph::cardWidth + kMonitorHBoxGap;
    const int inspectorMonId = placeOne (kDlTools[8], { monitorX, monitorRowY });

    builderGraph_.clearInput (splitId);
    if (epochingId >= 0)
    { bindMlEpochingSource (builderGraph_, tensorizerId, epochingId); bindMlEpochingSource (builderGraph_, labelId, epochingId); bindMlEpochingSource (builderGraph_, splitId, epochingId); }

    builderGraph_.setNodeMlDataInput (splitId, tensorizerId, 0);
    builderGraph_.setNodeMlTargetInput (splitId, labelId, 0);
    repairEegnetDlMlLinks (builderGraph_);
    juce::StringArray wiringErrors;
    BuilderWorkflowWiring::wireSupervisedSplitPredictChain (
        builderGraph_, fitId, conformerId, splitId, predictId, &wiringErrors);
    builderGraph_.setNodeMlHistoryInput (lossMonId, fitId, 0);
    builderGraph_.setNodeMlPredInput (evalMonId, predictId, 0);
    builderGraph_.setNodeMlTargetInput (evalMonId, splitId, 1);
    builderGraph_.setNodeModelInput (inspectorMonId, fitId, 0);

    builderCanvas.repaint();
    refreshBuilderMonitorPlots();
    updateStatus ("BUILDER - EEG-Conformer workflow placed. CNN+Transformer hybrid. Run after EEG + Epoching."
                  + BuilderWorkflowWiring::formatWiringErrors (wiringErrors));

    if (epochingId >= 0)
    { const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (epochingId); if (recIdx >= 0) { const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx); if (BuilderRejectRunner::hasEpochsBundle (workDir)) BuilderGraphMl::syncMlNodesFromEpochsBundle (builderGraph_, recIdx, workDir); } }
}

void MainComponent::processBuilderTSCeptionCards()
{
    bool ranAny = false;
    for (const auto& node : builderGraph_.getNodes())
    {
        if (! BuilderGraphTSCeption::isTSCeptionToolNode (node) || node.bypassed)
            continue;

        ranAny = true;
        int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
        if (recIdx < 0)
            recIdx = resolveBuilderPipelineRecordingIndex (builderGraph_);
        if (recIdx < 0)
        {
            if (auto* n = builderGraph_.findNode (node.id))
                n->mlLastSampleCount = -2;
            logBuilderCardResult ("TSCeption", node, false, "No EEG recording.", {});
            continue;
        }

        int nCh = 0, nTimes = 0;
        for (const auto& n : builderGraph_.getNodes())
        {
            if (BuilderGraphDl::cardKind (n) != BuilderGraphDl::CardKind::epochsTensorizer)
                continue;
            if (n.mlArtifactPath.isEmpty())
                continue;
            const juce::File manFile (n.mlArtifactPath);
            const auto man = juce::JSON::parse (manFile);
            if (man.isObject())
            {
                nCh = (int) man.getProperty ("n_channels", 0);
                nTimes = (int) man.getProperty ("n_times", 0);
                if (nCh > 0 && nTimes > 0)
                    break;
            }
        }

        const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
        BuilderTSCeptionExporter::Params params;
        params.nTemporalFilters = BuilderGraphTSCeption::temporalFilters (node);
        params.asymKernels = BuilderGraphTSCeption::asymKernels (node);
        params.globalKernels = BuilderGraphTSCeption::globalKernels (node);
        params.dropout = BuilderGraphTSCeption::dropout (node);
        params.nChannels = nCh > 0 ? nCh : 32;
        params.nTimes = nTimes > 0 ? nTimes : 256;
        params.nClasses = 2;

        const auto spec = BuilderTSCeptionExporter::exportUntrainedSpec (params, workDir, node.id);
        juce::String logOutput;
        if (! spec.ok)
        {
            const auto specDir = workDir.getChildFile ("tsception_spec_" + juce::String (node.id));
            const auto outFile = specDir.getChildFile ("process_output.txt");
            if (outFile.existsAsFile())
                logOutput = outFile.loadFileAsString();
        }
        logBuilderCardResult ("TSCeption", node, spec.ok, spec.ok ? spec.summary : spec.error, logOutput);
        if (auto* n = builderGraph_.findNode (node.id))
        {
            if (spec.ok)
            {
                if (spec.modelSpecPath.existsAsFile())
                    n->tscModelSpecJsonPath = spec.modelSpecPath.getFullPathName();
                if (spec.manifestPath.existsAsFile())
                    n->mlArtifactPath = spec.manifestPath.getFullPathName();
                n->tscModelTrained = false;
                n->mlLastSampleCount = 1;
            }
            else
                n->mlLastSampleCount = -2;
        }
    }
    if (! ranAny)
        appendBuilderConsole ("(no TSCeption Architecture card on canvas)\n");
}

void MainComponent::placeBuilderTSCeptionWorkflowFromLibrary()
{
    BuilderToolLibrary lib;
    lib.setRootDirectory (BuilderToolLibrary::getDefaultRootDirectory());
    lib.refresh();

    static const MlToolFileSpec kDlTools[] = {
        { "epochs-tensorizer.sbuilder", "EPOCHS TENSORIZER", "DlEpochsTensorizer", "Epochs Tensorizer" },
        { "label-extractor.sbuilder", "LABEL EXTRACTOR", "MlLabelExtractor", "Label Extractor" },
        { "train-test-split.sbuilder", "TRAIN TEST SPLIT", "MlTrainTestSplit", "Train / Test Split" },
        { "tsception-architecture.sbuilder", "TSCEPTION", "DlTSCeptionArchitecture", "TSCeption (Architecture)" },
        { "neural-net-fit.sbuilder", "NEURAL NET FIT", "DlNeuralNetFit", "Neural Net Fit" },
        { "neural-net-predict.sbuilder", "NEURAL NET PREDICT", "DlNeuralNetPredict", "Neural Net Predict" },
        { "training-history.sbuilder", "TRAINING HISTORY", "MlTrainingHistoryMonitor", "Training History" },
        { "evaluation-monitor.sbuilder", "EVALUATION MONITOR", "MlEvaluationMonitor", "Evaluation Monitor" },
        { "model-inspector.sbuilder", "UNIVERSAL MODEL INSPECTOR", "MlModelInspector", "Universal Model Inspector" },
    };

    constexpr int kColGap = 120;
    constexpr int kRowGap = 40;

    const int eegNodeId = resolveEegNodeIdForMlWorkflow (builderGraph_);
    const int priorEpochingId = findCoherentEpochingOnPlan (builderGraph_, eegNodeId);
    const int epochingId = resolveEpochingForSvmWorkflow (builderGraph_, lib, eegNodeId);
    juce::ignoreUnused (priorEpochingId);

    int ax = 0, ay = 0;
    if (const auto* epoching = builderGraph_.findNode (epochingId))
    { ax = epoching->position.x + BuilderGraph::cardWidth + kColGap; ay = epoching->position.y; }
    else if (const auto* eeg = builderGraph_.findNode (eegNodeId))
    { ax = eeg->position.x + BuilderGraph::cardWidth + kColGap; ay = eeg->position.y; }
    else
    { const auto visible = builderCanvas.visibleContentBounds(); ax = (int) visible.getCentreX() - BuilderGraph::cardWidth - kColGap / 2; ay = (int) visible.getCentreY() - 280; }

    const Recording* primaryRec = nullptr;
    const int primaryIdx = builderGraph_.getPrimaryRecordingIndex();
    if (primaryIdx >= 0 && primaryIdx < (int) recordings.size())
        primaryRec = recordings[(size_t) primaryIdx].get();

    auto cardHForId = [&] (const int nodeId, const int paramRowsFallback) -> int
    { if (const auto* n = builderGraph_.findNode (nodeId)) return BuilderGraph::cardHeightForNode (*n, primaryRec); return BuilderGraph::cardHeightForParamCount (paramRowsFallback, false); };

    const int colLeft = ax;
    const int colRight = ax + BuilderGraph::cardWidth + kColGap;
    int leftY = ay, rightY = ay;

    pushBuilderCanvasStateForUndo();

    auto placeOne = [&] (const MlToolFileSpec& spec, juce::Point<int> pos) -> int
    {
        juce::File file; juce::String title; Recording::ToolInstance defaults;
        loadMlToolFromLibrary (lib, spec, file, title, defaults);
        const int id = builderGraph_.addToolNode (pos, title, spec.builtinId, file.getFullPathName(), defaults, -2);
        if (auto* n = builderGraph_.findNode (id))
        {
            if (BuilderGraphMl::isMlPipelineNode (*n)) BuilderGraphMl::syncNodeState (*n);
            else if (BuilderGraphDl::isDlPipelineNode (*n)) BuilderGraphDl::syncNodeState (*n);
            else if (BuilderGraphTSCeption::isTSCeptionToolNode (*n)) BuilderGraphTSCeption::syncNodeState (*n);
            else if (BuilderGraphDl::isDlHistoryMonitorToolNode (*n)) BuilderGraphDl::syncDlHistoryMonitorNodeState (*n);
            else if (BuilderGraphDl::isDlEvalMonitorToolNode (*n)) BuilderGraphDl::syncDlEvalMonitorNodeState (*n);
            else if (BuilderGraphViewerInspect::isDualPortInspectMonitor (*n)) BuilderGraphViewerInspectMonitor::syncInspectMonitorNodeState (*n);
        }
        return id;
    };

    int tensorizerId = -1;
    for (const auto& n : builderGraph_.getNodes())
    { if (BuilderGraphDl::cardKind (n) == BuilderGraphDl::CardKind::epochsTensorizer && mlNodeCoherentWithEpoching (builderGraph_, n, epochingId)) { tensorizerId = n.id; break; } }
    if (tensorizerId < 0) tensorizerId = placeOne (kDlTools[0], { colLeft, leftY });
    leftY += cardHForId (tensorizerId, 1) + kRowGap;

    int labelId = findCoherentMlCard (builderGraph_, BuilderGraphMl::CardKind::labelExtractor, epochingId);
    if (labelId < 0) labelId = placeOne (kDlTools[1], { colRight, rightY });
    if (auto* labelNode = builderGraph_.findNode (labelId)) { BuilderGraphMl::syncNodeState (*labelNode); }
    rightY += cardHForId (labelId, 4) + kRowGap;

    const auto splitPos = juce::Point<int> { colLeft, leftY };
    int splitId = findCoherentSplit (builderGraph_, epochingId, tensorizerId, labelId);
    if (splitId < 0) splitId = placeOne (kDlTools[2], splitPos);
    if (auto* splitNode = builderGraph_.findNode (splitId)) { splitNode->mlTestSize = 0.2f; splitNode->mlShuffle = true; BuilderGraphMl::syncNodeState (*splitNode); }
    leftY = juce::jmax (leftY, splitPos.y + cardHForId (splitId, 2) + kRowGap);

    const int tscId = placeOne (kDlTools[3], juce::Point<int> (colRight, splitPos.y));
    rightY = juce::jmax (rightY, splitPos.y + cardHForId (tscId, 4) + kRowGap);

    const int fitId = placeOne (kDlTools[4], { colLeft, leftY });
    leftY += cardHForId (fitId, 3) + kRowGap;
    const int predictId = placeOne (kDlTools[5], { colLeft, leftY });
    leftY += cardHForId (predictId, 2) + kRowGap;

    const auto* predictNode = builderGraph_.findNode (predictId);
    const int evalColX = predictNode != nullptr ? predictNode->position.x + BuilderGraph::cardWidth + kColGap : colRight;
    const int monitorRowY = predictNode != nullptr ? predictNode->position.y : ay;
    constexpr int kMonitorHBoxGap = 28;
    int monitorX = evalColX;
    const int lossMonId = placeOne (kDlTools[6], { monitorX, monitorRowY });
    monitorX += BuilderGraph::cardWidth + kMonitorHBoxGap;
    const int evalMonId = placeOne (kDlTools[7], { monitorX, monitorRowY });
    monitorX += BuilderGraph::cardWidth + kMonitorHBoxGap;
    const int inspectorMonId = placeOne (kDlTools[8], { monitorX, monitorRowY });

    builderGraph_.clearInput (splitId);
    if (epochingId >= 0)
    { bindMlEpochingSource (builderGraph_, tensorizerId, epochingId); bindMlEpochingSource (builderGraph_, labelId, epochingId); bindMlEpochingSource (builderGraph_, splitId, epochingId); }

    builderGraph_.setNodeMlDataInput (splitId, tensorizerId, 0);
    builderGraph_.setNodeMlTargetInput (splitId, labelId, 0);
    repairEegnetDlMlLinks (builderGraph_);
    juce::StringArray wiringErrors;
    BuilderWorkflowWiring::wireSupervisedSplitPredictChain (
        builderGraph_, fitId, tscId, splitId, predictId, &wiringErrors);
    builderGraph_.setNodeMlHistoryInput (lossMonId, fitId, 0);
    builderGraph_.setNodeMlPredInput (evalMonId, predictId, 0);
    builderGraph_.setNodeMlTargetInput (evalMonId, splitId, 1);
    builderGraph_.setNodeModelInput (inspectorMonId, fitId, 0);

    builderCanvas.repaint();
    refreshBuilderMonitorPlots();
    updateStatus ("BUILDER - TSCeption workflow placed. Multi-scale temporal + asymmetric spatial. Run after EEG + Epoching."
                  + BuilderWorkflowWiring::formatWiringErrors (wiringErrors));

    if (epochingId >= 0)
    { const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (epochingId); if (recIdx >= 0) { const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx); if (BuilderRejectRunner::hasEpochsBundle (workDir)) BuilderGraphMl::syncMlNodesFromEpochsBundle (builderGraph_, recIdx, workDir); } }
}

void MainComponent::processBuilderGnnCards()
{
    bool ranAny = false;
    for (const auto& node : builderGraph_.getNodes())
    {
        if (! BuilderGraphGnn::isGnnArchitectureToolNode (node) || node.bypassed)
            continue;

        ranAny = true;
        int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
        if (recIdx < 0)
            recIdx = resolveBuilderPipelineRecordingIndex (builderGraph_);
        if (recIdx < 0)
        {
            if (auto* n = builderGraph_.findNode (node.id))
                BuilderGraphDl::setRunError (*n, "No EEG recording — place an EEG card and Epoching.");
            logBuilderCardResult ("GNN", node, false, "No EEG recording.", {});
            continue;
        }

        int nCh = 32;
        int nFeat = 1;
        for (const auto& n : builderGraph_.getNodes())
        {
            if (BuilderGraphDl::cardKind (n) != BuilderGraphDl::CardKind::epochsTensorizer)
                continue;
            if (n.mlArtifactPath.isEmpty())
                continue;
            const auto man = juce::JSON::parse (juce::File (n.mlArtifactPath));
            if (man.isObject())
            {
                nCh = (int) man.getProperty ("n_channels", 32);
                nFeat = (int) man.getProperty ("n_times", 1);
                if (nCh > 0)
                    break;
            }
        }

        const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
        BuilderGnnExporter::Params params;
        params.layerType = node.gnnLayerType;
        params.hiddenLayers = node.gnnHiddenLayers;
        params.globalPool = node.gnnGlobalPool;
        params.nChannels = nCh;
        params.nFeatures = juce::jmax (1, nFeat);
        params.nClasses = 2;
        params.learnableAdjacency = node.gnnEdgeMethod == 2;

        const auto spec = BuilderGnnExporter::exportUntrainedSpec (params, workDir, node.id);
        juce::String gnnLog;
        if (! spec.ok)
        {
            const auto specDir = workDir.getChildFile ("gnn_spec_" + juce::String (node.id));
            const auto outFile = specDir.getChildFile ("process_output.txt");
            if (outFile.existsAsFile())
                gnnLog = outFile.loadFileAsString();
        }
        logBuilderCardResult ("GNN", node, spec.ok, spec.ok ? spec.summary : spec.error, gnnLog);
        if (auto* n = builderGraph_.findNode (node.id))
        {
            if (spec.ok)
            {
                BuilderGraphGnn::setGnnModelExportArtifacts (*n, spec.modelSpecPath, spec.manifestPath);
                BuilderGraphDl::setRunStatus (*n, spec.summary);
            }
            else
                BuilderGraphDl::setRunError (*n, spec.error);
        }
    }

    if (! ranAny)
        appendBuilderConsole ("(no GNN Architecture card on canvas)\n");
}

void MainComponent::processBuilderEegTransformerCards()
{
    bool ranAny = false;
    for (const auto& node : builderGraph_.getNodes())
    {
        if (! BuilderGraphEegTransformer::isEegTransformerToolNode (node) || node.bypassed)
            continue;

        ranAny = true;
        int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
        if (recIdx < 0)
            recIdx = resolveBuilderPipelineRecordingIndex (builderGraph_);
        if (recIdx < 0)
        {
            if (auto* n = builderGraph_.findNode (node.id))
                BuilderGraphEegTransformer::setRunError (*n, "No EEG recording — place an EEG card and Epoching.");
            logBuilderCardResult ("EEG-Transformer", node, false, "No EEG recording.", {});
            continue;
        }

        int nCh = 0;
        int nPatches = 0;
        int patchLen = 0;
        for (const auto& n : builderGraph_.getNodes())
        {
            if (BuilderGraphDl::cardKind (n) != BuilderGraphDl::CardKind::epochsTensorizer)
                continue;
            if (n.mlArtifactPath.isEmpty())
                continue;
            const auto man = juce::JSON::parse (juce::File (n.mlArtifactPath));
            if (! man.isObject())
                continue;
            nCh = (int) man.getProperty ("n_channels", 0);
            if (juce::String (man.getProperty ("tensor_kind", "")).equalsIgnoreCase ("tensor4d"))
            {
                nPatches = (int) man.getProperty ("n_patches", 0);
                patchLen = (int) man.getProperty ("patch_len", 0);
            }
            else
            {
                const int nTimes = (int) man.getProperty ("n_times", 0);
                patchLen = 32;
                nPatches = nTimes > 0 ? juce::jmax (1, nTimes / patchLen) : 8;
            }
            if (nCh > 0 && nPatches > 0 && patchLen > 0)
                break;
        }

        const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
        BuilderEegTransformerExporter::Params params;
        params.nHeads = BuilderGraphEegTransformer::numHeads (node);
        params.nLayers = BuilderGraphEegTransformer::numLayers (node);
        params.embedDim = BuilderGraphEegTransformer::embedDim (node);
        params.dropout = BuilderGraphEegTransformer::dropout (node);
        params.mlpExpansion = BuilderGraphEegTransformer::mlpExpansion (node);
        params.nChannels = nCh > 0 ? nCh : 32;
        params.nPatches = nPatches > 0 ? nPatches : 8;
        params.patchLen = patchLen > 0 ? patchLen : 32;
        params.nClasses = 2;

        const auto spec = BuilderEegTransformerExporter::exportUntrainedSpec (params, workDir, node.id);
        juce::String logText;
        if (! spec.ok)
        {
            const auto specDir = workDir.getChildFile ("eeg_transformer_spec_" + juce::String (node.id));
            const auto outFile = specDir.getChildFile ("process_output.txt");
            if (outFile.existsAsFile())
                logText = outFile.loadFileAsString();
        }
        logBuilderCardResult ("EEG-Transformer", node, spec.ok, spec.ok ? spec.summary : spec.error, logText);
        if (auto* n = builderGraph_.findNode (node.id))
        {
            if (spec.ok)
            {
                BuilderGraphEegTransformer::setModelExportArtifacts (*n, spec.modelSpecPath, spec.manifestPath);
                BuilderGraphEegTransformer::setRunStatus (*n, spec.summary);
            }
            else
                BuilderGraphEegTransformer::setRunError (*n, spec.error);
        }
    }

    if (! ranAny)
        appendBuilderConsole ("(no EEG-Transformer Architecture card on canvas)\n");
}

void MainComponent::processBuilderRiemannManifoldMonitors()
{
    const int recIdx = juce::jmax (0, builderGraph_.getPrimaryRecordingIndex());
    if (recIdx < 0)
        return;

    for (const auto& node : builderGraph_.getNodes())
    {
        if (node.bypassed)
            continue;
        if (! BuilderGraphRiemannManifold::isRiemannManifoldMonitorToolNode (node))
            continue;
        if (node.mlDataInputFromNodeId < 0)
            continue;

        if (auto* n = builderGraph_.findNode (node.id))
        {
            juce::String err;
            const bool ok = BuilderGraphRiemannManifold::ensurePlotArtifacts (builderGraph_, *n, recIdx, err);
            if (! ok && err.isNotEmpty())
            {
                n->viewerInspectLastError = err;
                appendBuilderConsole ("  " + node.title + ": " + err + "\n");
            }
            else if (ok)
                appendBuilderConsole ("  " + node.title + ": manifold plot OK\n");
        }
    }
    refreshBuilderMonitorPlots();
}

void MainComponent::processBuilderXdawnErpViewerMonitors()
{
    const int recIdx = juce::jmax (0, builderGraph_.getPrimaryRecordingIndex());
    if (recIdx < 0)
        return;

    for (const auto& node : builderGraph_.getNodes())
    {
        if (node.bypassed || ! BuilderGraphXdawnErpViewer::isXdawnErpViewerToolNode (node))
            continue;
        if (node.modelInputFromNodeId < 0 || node.mlDataInputFromNodeId < 0)
            continue;
        if (auto* n = builderGraph_.findNode (node.id))
        {
            juce::String err;
            const bool ok = BuilderGraphXdawnErpViewer::ensurePlotArtifacts (builderGraph_, *n, recIdx, err);
            if (! ok && err.isNotEmpty())
            {
                n->viewerInspectLastError = err;
                appendBuilderConsole ("  " + node.title + ": " + err + "\n");
            }
            else if (ok)
                appendBuilderConsole ("  " + node.title + ": ERP plot OK\n");
        }
    }
    refreshBuilderMonitorPlots();
}

void MainComponent::processBuilderFbcspSelectionMonitors()
{
    const int recIdx = juce::jmax (0, builderGraph_.getPrimaryRecordingIndex());
    if (recIdx < 0)
        return;

    for (const auto& node : builderGraph_.getNodes())
    {
        if (node.bypassed)
            continue;
        if (! BuilderGraphFbcspSelectionViewer::isFbcspSelectionViewerToolNode (node))
            continue;
        if (node.modelInputFromNodeId < 0)
            continue;

        if (auto* n = builderGraph_.findNode (node.id))
        {
            juce::String err;
            const bool ok = BuilderGraphFbcspSelectionViewer::ensurePlotArtifacts (builderGraph_, *n, recIdx, err);
            if (! ok && err.isNotEmpty())
            {
                n->viewerInspectLastError = err;
                appendBuilderConsole ("  " + node.title + ": " + err + "\n");
            }
            else if (ok)
                appendBuilderConsole ("  " + node.title + ": FBCSP selection plot OK\n");
        }
    }
    refreshBuilderMonitorPlots();
}

void MainComponent::processBuilderReconMonitorMonitors()
{
    const int recIdx = juce::jmax (0, builderGraph_.getPrimaryRecordingIndex());
    if (recIdx < 0)
        return;

    for (const auto& node : builderGraph_.getNodes())
    {
        if (node.bypassed)
            continue;
        if (! BuilderGraphReconMonitor::isSignalReconstructionMonitorToolNode (node))
            continue;
        if (node.mlPredInputFromNodeId < 0 || node.mlTargetInputFromNodeId < 0)
            continue;

        if (auto* n = builderGraph_.findNode (node.id))
        {
            juce::String err;
            const bool ok = BuilderGraphReconMonitor::ensurePlotArtifacts (builderGraph_, *n, recIdx, err);
            if (! ok && err.isNotEmpty())
            {
                n->viewerInspectLastError = err;
                appendBuilderConsole ("  " + node.title + ": " + err + "\n");
            }
            else if (ok)
            {
                n->viewerInspectLastError.clear();
                appendBuilderConsole ("  " + node.title + ": reconstruction plot OK\n");
            }
        }
    }
    refreshBuilderMonitorPlots();
}

void MainComponent::processBuilderLatentExplorerMonitors()
{
    const int recIdx = juce::jmax (0, builderGraph_.getPrimaryRecordingIndex());
    if (recIdx < 0)
        return;

    for (const auto& node : builderGraph_.getNodes())
    {
        if (node.bypassed)
            continue;
        if (! BuilderGraphLatentExplorer::isLatentSpaceExplorerToolNode (node))
            continue;
        if (node.modelInputFromNodeId < 0)
            continue;

        if (auto* n = builderGraph_.findNode (node.id))
        {
            juce::String err;
            const bool ok = BuilderGraphLatentExplorer::ensurePlotArtifacts (builderGraph_, *n, recIdx, err);
            if (! ok && err.isNotEmpty())
            {
                n->viewerInspectLastError = err;
                appendBuilderConsole ("  " + node.title + ": " + err + "\n");
            }
            else if (ok)
            {
                n->viewerInspectLastError.clear();
                appendBuilderConsole ("  " + node.title + ": latent space OK\n");
            }
        }
    }
    refreshBuilderMonitorPlots();
}

void MainComponent::processBuilderGraphStructureViewerMonitors()
{
    const int recIdx = juce::jmax (0, builderGraph_.getPrimaryRecordingIndex());
    if (recIdx < 0)
        return;

    for (const auto& node : builderGraph_.getNodes())
    {
        if (node.bypassed)
            continue;
        if (! BuilderGraphGraphStructureViewer::isGraphStructureViewerToolNode (node))
            continue;
        if (node.mlGraphInputFromNodeId < 0)
            continue;

        if (auto* n = builderGraph_.findNode (node.id))
        {
            juce::String err;
            const bool ok = BuilderGraphGraphStructureViewer::ensurePlotArtifacts (builderGraph_, *n, recIdx, err);
            if (! ok && err.isNotEmpty())
            {
                n->viewerInspectLastError = err;
                appendBuilderConsole ("  " + node.title + ": " + err + "\n");
            }
            else if (ok)
            {
                n->viewerInspectLastError.clear();
                appendBuilderConsole ("  " + node.title + ": graph structure OK\n");
            }
        }
    }
    refreshBuilderMonitorPlots();
}

void MainComponent::processBuilderMlModelInspectorMonitors()
{
    const int recIdx = juce::jmax (0, builderGraph_.getPrimaryRecordingIndex());
    if (recIdx < 0)
        return;

    for (const auto& node : builderGraph_.getNodes())
    {
        if (node.bypassed)
            continue;
        if (! BuilderGraphMlModelInspector::isMlModelInspectorToolNode (node))
            continue;
        if (node.modelInputFromNodeId < 0)
            continue;

        if (auto* n = builderGraph_.findNode (node.id))
        {
            juce::String err;
            const bool ok = BuilderGraphMlModelInspector::ensurePlotArtifacts (builderGraph_, *n, recIdx, err);
            if (! ok && err.isNotEmpty())
            {
                n->viewerInspectLastError = err;
                appendBuilderConsole ("  " + node.title + ": " + err + "\n");
            }
            else if (ok)
            {
                n->viewerInspectLastError.clear();
                builderMonitorPlotByNodeId_.erase (node.id);
                appendBuilderConsole ("  " + node.title + ": model inspector OK\n");
            }
        }
    }
    refreshBuilderMonitorPlots();
}

void MainComponent::processBuilderFcInspectMonitors()
{
    const int recIdx = juce::jmax (0, builderGraph_.getPrimaryRecordingIndex());
    if (recIdx < 0)
        return;

    for (const auto& node : builderGraph_.getNodes())
    {
        if (node.bypassed)
            continue;
        if (! BuilderGraphFcInspect::isDualPortFcMatrixMonitor (node))
            continue;
        if (BuilderGraphFcInspect::activeInputMode (node).isEmpty())
            continue;

        if (auto* n = builderGraph_.findNode (node.id))
        {
            juce::String err;
            const bool ok = BuilderGraphFcInspect::ensurePlotArtifacts (builderGraph_, *n, recIdx, err);
            if (! ok && err.isNotEmpty())
            {
                n->viewerInspectLastError = err;
                appendBuilderConsole ("  " + node.title + ": " + err + "\n");
            }
            else if (ok)
                appendBuilderConsole ("  " + node.title + ": connectivity plot OK\n");
        }
    }
}

void MainComponent::processBuilderDlTensorizerCards()
{
    const auto ordered = BuilderDlRunner::orderedDlNodeIds (builderGraph_);
    if (ordered.empty())
        return;

    juce::String prepErr;
    const auto recordingAt = [this] (const int recIdx) -> const Recording*
    {
        if (recIdx < 0 || recIdx >= (int) recordings.size())
            return nullptr;
        return recordings[(size_t) recIdx].get();
    };

    if (! BuilderDlRunner::ensureEpochsBundlesForDlGraph (builderGraph_, recordingAt, prepErr))
    {
        appendBuilderConsole ("ERROR (epochs prep): " + prepErr + "\n\n");
        return;
    }

    std::set<int> syncedRec;
    for (const int nodeId : ordered)
    {
        const auto* node = builderGraph_.findNode (nodeId);
        if (node == nullptr || node->bypassed)
            continue;
        if (BuilderGraphDl::cardKind (*node) != BuilderGraphDl::CardKind::epochsTensorizer)
            continue;

        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (nodeId);
        if (recIdx >= 0 && syncedRec.count (recIdx) == 0)
        {
            syncedRec.insert (recIdx);
            const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
            BuilderGraphMl::syncMlNodesFromEpochsBundle (builderGraph_, recIdx, workDir);
        }

        const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
        if (const auto* lab = BuilderGraphMl::findLinkedLabelExtractorForFeatureNode (builderGraph_, nodeId))
        {
            if (! BuilderGraphMl::ensureResolvableLabelClassesBeforeRun (builderGraph_, lab->id, workDir))
            {
                if (auto* n = builderGraph_.findNode (nodeId))
                    BuilderGraphDl::setRunError (*n,
                        "Could not resolve two classes in epochs — import events on Read, then Run.");
                continue;
            }
        }

        const auto result = BuilderDlRunner::runDlNode (builderGraph_, builderGraph_, *node, workDir, nullptr, nullptr);
        logBuilderCardResult ("DL",
                              *node,
                              result.ok,
                              result.ok ? result.summary : result.error,
                              result.processLog,
                              result.warning);
        if (auto* n = builderGraph_.findNode (nodeId))
        {
            if (result.ok)
            {
                BuilderGraphDl::setArtifactPath (*n, result.manifestPath);
                BuilderGraphMl::BinaryClassRunOutcome outcome;
                outcome.summary = result.summary;
                outcome.warning = result.warning;
                outcome.resolvedClass0 = result.resolvedClass0;
                outcome.resolvedClass1 = result.resolvedClass1;
                outcome.nSamples = result.nSamples;
                outcome.nFeatures = result.nFeatures;
                BuilderGraphMl::applyBinaryClassRunOutcome (builderGraph_, *n, outcome);
            }
            else
                BuilderGraphDl::setRunError (*n, result.error);
        }
    }
}

void MainComponent::processBuilderDlCards()
{
    for (const auto& n : builderGraph_.getNodes())
        if (auto* live = builderGraph_.findNode (n.id))
            live->dlTrainingStopRequested = false;

    const auto ordered = BuilderDlRunner::orderedDlNodeIds (builderGraph_);
    if (ordered.empty())
        return;

    juce::String prepErr;
    const auto recordingAt = [this] (const int recIdx) -> const Recording*
    {
        if (recIdx < 0 || recIdx >= (int) recordings.size())
            return nullptr;
        return recordings[(size_t) recIdx].get();
    };

    if (! BuilderDlRunner::ensureEpochsBundlesForDlGraph (builderGraph_, recordingAt, prepErr))
    {
        appendBuilderConsole ("ERROR (epochs prep): " + prepErr + "\n\n");
        for (const auto& node : builderGraph_.getNodes())
        {
            if (BuilderGraphDl::isDlPipelineNode (node) && BuilderGraphDl::acceptsEpochsInput (node))
                if (auto* n = builderGraph_.findNode (node.id))
                    BuilderGraphDl::setRunError (*n, prepErr);
        }
        updateStatus ("BUILDER - " + prepErr);
        builderCanvas.repaint();
        return;
    }

    std::set<int> syncedRec;
    for (const int nodeId : ordered)
    {
        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (nodeId);
        if (recIdx >= 0 && syncedRec.count (recIdx) == 0)
        {
            syncedRec.insert (recIdx);
            const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
            BuilderGraphMl::syncMlNodesFromEpochsBundle (builderGraph_, recIdx, workDir);
        }
    }

    for (const int nodeId : ordered)
    {
        const auto* node = builderGraph_.findNode (nodeId);
        if (node == nullptr || node->bypassed)
            continue;
        if (! BuilderGraphDl::isDlRunnableStepNode (*node))
            continue;
        if (BuilderGraphDl::cardKind (*node) == BuilderGraphDl::CardKind::epochsTensorizer)
            continue;

        const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (nodeId);
        if (recIdx < 0)
        {
            if (auto* n = builderGraph_.findNode (nodeId))
                BuilderGraphDl::setRunError (*n, "No EEG recording upstream.");
            continue;
        }

        const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
        const auto onHistory = [this]()
        {
            juce::MessageManager::callAsync ([this]()
            {
                builderCanvas.repaint();
            });
        };
        const auto shouldStop = [this]() -> bool
        {
            for (const auto& n : builderGraph_.getNodes())
                if (n.dlTrainingStopRequested)
                    return true;
            return false;
        };

        const auto result = BuilderDlRunner::runDlNode (
            builderGraph_, builderGraph_, *node, workDir, onHistory, shouldStop);
        logBuilderCardResult ("DL",
                              *node,
                              result.ok,
                              result.ok ? result.summary : result.error,
                              result.processLog);

        if (auto* n = builderGraph_.findNode (nodeId))
        {
            if (result.ok)
            {
                BuilderGraphDl::setArtifactPath (*n, result.manifestPath);
                BuilderGraphDl::setRunStatus (*n, result.summary, result.nSamples, result.nFeatures);
                if (result.historyPath.existsAsFile())
                    BuilderGraphDl::setHistoryJsonPath (*n, result.historyPath);
            }
            else
                BuilderGraphDl::setRunError (*n, result.error);
        }
    }
}

void MainComponent::processBuilderDlMonitorCards()
{
    const int recIdx = juce::jmax (0, builderGraph_.getPrimaryRecordingIndex());
    const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
    if (! workDir.isDirectory())
        return;

    const auto python = SignalStudioPython::resolveInterpreter();
    const auto gnnBrainScript = [&]() -> juce::File
    {
        const juce::File fromProject = juce::File::getCurrentWorkingDirectory()
                                           .getChildFile ("scripts/gnn_brain_monitor_run.py");
        if (fromProject.existsAsFile())
            return fromProject;
        auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
#if JUCE_MAC || JUCE_IOS
        const juce::File bundled = exe.getParentDirectory().getParentDirectory()
                                   .getChildFile ("Resources/scripts/gnn_brain_monitor_run.py");
        if (bundled.existsAsFile())
            return bundled;
#endif
        return {};
    }();

    for (const auto& node : builderGraph_.getNodes())
    {
        if (node.bypassed)
            continue;
        if (auto* n = builderGraph_.findNode (node.id))
        {
            if (BuilderGraphDl::isDlEvalMonitorToolNode (*n))
                BuilderMlEvaluationRunner::ensureEvaluationJson (builderGraph_, *n, workDir);

            if (BuilderGraphGnn::isGnnBrainMonitorToolNode (*n)
                && n->modelInputFromNodeId >= 0 && n->mlGraphInputFromNodeId >= 0
                && python.existsAsFile() && gnnBrainScript.existsAsFile())
            {
                const auto graphMan = BuilderMlRunner::manifestForNode (builderGraph_, n->mlGraphInputFromNodeId);
                const auto modelMan = BuilderDlRunner::manifestForNode (builderGraph_, n->modelInputFromNodeId);
                if (! graphMan.existsAsFile() || ! modelMan.existsAsFile())
                    continue;

                const auto nodeWork = workDir.getChildFile ("gnn_brain_" + juce::String (n->id));
                nodeWork.deleteRecursively();
                nodeWork.createDirectory();

                static const char* kPhases[] = { "Layer 1", "Layer 2", "Pooling" };
                juce::DynamicObject::Ptr meta (new juce::DynamicObject());
                juce::DynamicObject::Ptr params (new juce::DynamicObject());
                params->setProperty ("phase", kPhases[juce::jlimit (0, 2, n->gnnVisualizePhase)]);
                params->setProperty ("pulse", n->gnnPulseAnimation);
                meta->setProperty ("params", juce::var (params.get()));
                meta->setProperty ("upstream_graph_manifest", graphMan.getFullPathName());
                meta->setProperty ("upstream_model_manifest", modelMan.getFullPathName());
                nodeWork.getChildFile ("meta.json").replaceWithText (juce::JSON::toString (juce::var (meta.get()), true));

                juce::StringArray args;
                args.add (python.getFullPathName());
                args.add (gnnBrainScript.getFullPathName());
                args.add (nodeWork.getFullPathName());
                juce::ChildProcess proc;
                if (proc.start (args) && proc.waitForProcessToFinish (120000) && proc.getExitCode() == 0)
                {
                    const auto parsed = juce::JSON::parse (nodeWork.getChildFile ("result.json"));
                    if (parsed.isObject() && (bool) parsed.getProperty ("ok", false))
                    {
                        BuilderGraphGnn::setGnnBrainMonitorArtifacts (
                            *n,
                            juce::File (parsed.getProperty ("json_path", "").toString()),
                            juce::File (parsed.getProperty ("png_path", "").toString()));
                    }
                }
            }
        }
    }
    refreshBuilderMonitorPlots();
}

void MainComponent::placeBuilderModelFromLibrary (const juce::String& modelId)
{
    if (modelId == "svm")
    {
        placeBuilderSvmMlWorkflowFromLibrary();
        return;
    }
    if (modelId == "riemann")
    {
        placeBuilderRiemannMlWorkflowFromLibrary();
        return;
    }
    if (modelId == "fbcsp")
    {
        placeBuilderFbcspWorkflowFromLibrary();
        return;
    }
    if (modelId == "xdawn")
    {
        placeBuilderXdawnWorkflowFromLibrary();
        return;
    }
    if (modelId == "riemann_ae")
    {
        placeBuilderRiemannAutoencoderWorkflowFromLibrary();
        return;
    }
    if (modelId == "snn" || modelId == "riemann_snn")
    {
        placeBuilderSnnWorkflowFromLibrary();
        return;
    }
    if (modelId == "domain_adapt" || modelId == "riemann_da")
    {
        placeBuilderDomainAdaptationWorkflowFromLibrary();
        return;
    }
    if (modelId == "generative" || modelId == "riemann_gan")
    {
        placeBuilderGenerativeWorkflowFromLibrary();
        return;
    }
    if (modelId == "eegnet")
    {
        placeBuilderEegnetDlWorkflowFromLibrary();
        return;
    }
    if (modelId == "deepconvnet")
    {
        placeBuilderDeepConvNetWorkflowFromLibrary();
        return;
    }
    if (modelId == "shallowconvnet")
    {
        placeBuilderShallowConvNetWorkflowFromLibrary();
        return;
    }
    if (modelId == "eeg_tcnet")
    {
        placeBuilderEegTcNetWorkflowFromLibrary();
        return;
    }
    if (modelId == "eeg_conformer")
    {
        placeBuilderEegConformerWorkflowFromLibrary();
        return;
    }
    if (modelId == "tsception")
    {
        placeBuilderTSCeptionWorkflowFromLibrary();
        return;
    }
    if (modelId == "eeg_transformer")
    {
        placeBuilderEegTransformerDlWorkflowFromLibrary();
        return;
    }
    if (modelId == "gnn")
    {
        placeBuilderGnnWorkflowFromLibrary();
        return;
    }

    struct ModelPlaceSpec
    {
        const char* id;
        const char* sbuilderFile;
        const char* builtinId;
        const char* filterType;
        const char* defaultTitle;
        int paramRows;
    };

    static const ModelPlaceSpec kSpecs[] = {
        { "svm", "svm.sbuilder", "SVM", "SvmClassifier", "SVM (Support Vector Machine)", 2 },
        { "epochs_vectorizer", "epochs-vectorizer.sbuilder", "EPOCHS VECTORIZER", "MlEpochsVectorizer", "Epochs Vectorizer", 1 },
        { "label_extractor", "label-extractor.sbuilder", "LABEL EXTRACTOR", "MlLabelExtractor", "Label Extractor", 4 },
        { "standard_scaler", "standard-scaler.sbuilder", "STANDARD SCALER", "MlStandardScaler", "Standard Scaler", 1 },
        { "bandpower_extractor", "bandpower-extractor.sbuilder", "BANDPOWER EXTRACTOR", "MlBandpowerExtractor", "Bandpower Extractor", 1 },
        { "train_test_split", "train-test-split.sbuilder", "TRAIN TEST SPLIT", "MlTrainTestSplit", "Train / Test Split", 2 },
        { "leakage_auditor", "leakage-auditor.sbuilder", "LEAKAGE AUDITOR", "MlLeakageAuditor", "Leakage & Integrity Auditor", 12 },
        { "model_fit", "model-fit.sbuilder", "MODEL FIT", "MlModelFit", "Model Fit", 3 },
        { "model_predict", "model-predict.sbuilder", "MODEL PREDICT", "MlModelPredict", "Model Predict", 2 },
    };

    const ModelPlaceSpec* spec = nullptr;
    for (const auto& s : kSpecs)
        if (modelId == s.id)
        {
            spec = &s;
            break;
        }
    if (spec == nullptr)
    {
        updateStatus ("BUILDER - unknown model: " + modelId);
        return;
    }

    BuilderToolLibrary lib;
    lib.setRootDirectory (BuilderToolLibrary::getDefaultRootDirectory());
    lib.refresh();

    juce::File toolFile;
    juce::String displayName = spec->defaultTitle;
    for (const auto& tool : lib.getAllTools())
    {
        if (tool.file.getFileName().equalsIgnoreCase (spec->sbuilderFile))
        {
            toolFile = tool.file;
            if (tool.displayName.isNotEmpty())
                displayName = tool.displayName;
            break;
        }
    }

    Recording::ToolInstance defaults;
    defaults.name = spec->builtinId;
    juce::String builtinId = spec->builtinId;
    if (toolFile.existsAsFile())
        BuilderDrag::loadToolDefaultsFromSbuilder (toolFile, builtinId, displayName, defaults);
    defaults.filterType = spec->filterType;
    if (juce::String (spec->filterType).equalsIgnoreCase ("MlLabelExtractor"))
        defaults.orderLow = 0;
    if (modelId == "svm")
    {
        defaults.orderLow = 0;
        defaults.gain = 1.0f;
    }

    const auto visible = builderCanvas.visibleContentBounds();
    auto dropPos = juce::Point<int> ((int) visible.getCentreX(), (int) visible.getCentreY());
    const int dropH = BuilderGraph::cardHeightForParamCount (spec->paramRows, false);
    dropPos.x -= BuilderGraph::cardWidth / 2;
    dropPos.y -= dropH / 2;

    pushBuilderCanvasStateForUndo();
    builderGraph_.addToolNode (dropPos,
                              displayName,
                              builtinId,
                              toolFile.getFullPathName(),
                              defaults,
                              -2);
    builderCanvas.repaint();
    updateStatus ("BUILDER - placed from Model Library: " + displayName);
}

void MainComponent::runBuilderPipeline()
{
    runBuilderGraphProcessing();
}

void MainComponent::cancelBuilderPipelineRun()
{
    if (! builderProcessingInProgress)
        return;

    ++builderProcessingGeneration_;
    threadPool.removeAllJobs (false, 0);
    builderProcessingInProgress = false;
    builderUpdatePending = false;
    backgroundProcessingDeferred_ = false;
    builderPipelineStartMs_ = 0;
    builderPipelineIterations_.store (0);
    builderCanvas.stopTimer();
    builderCanvas.syncRunButtonFromPipeline();
    builderCanvas.repaint();
    statusBar.setText ("BUILDER Run - stopped", juce::dontSendNotification);
}

void MainComponent::importEventsIntoRecording (Recording& rec, bool replaceAlways)
{
    if (rec.sourceFilePath.isEmpty())
        return;

    const juce::File src (rec.sourceFilePath);
    if (! src.existsAsFile())
        return;

    // Markers already loaded by the import bridge (MNE → HDF5). Do not re-read .vmrk / sidecars
    // unless an explicit replace is requested (e.g. Builder READ EVENTS with replaceAlways).
    if (! rec.markers.empty() && ! replaceAlways)
    {
        if (src.getFileExtension().equalsIgnoreCase (".edf"))
        {
            const juce::File sidecar = EventsImporter::physioNetEdfEventSidecarForEdf (src);
            if (sidecar.existsAsFile())
            {
                auto sidecarResult = EventsImporter::importPhysioNetEdfEventMarkers (sidecar);
                const size_t nRec = rec.markers.size();
                const size_t nSidecar = sidecarResult.markers.size();
                if (sidecarResult.ok() && (nSidecar > nRec || (nRec <= 1 && nSidecar > 0)))
                {
                    rec.markers = std::move (sidecarResult.markers);
                    for (int i = 0; i < (int) recordings.size(); ++i)
                    {
                        if (recordings[(size_t) i].get() == &rec)
                        {
                            onRecordingMarkersSourceChanged (i);
                            break;
                        }
                    }
                    DBG_TO_FILE ("[EventsImport] upgraded markers from PhysioNet .edf.event ("
                                 << (int) rec.markers.size() << ") path=\"" << sidecar.getFullPathName() << "\"");
                    return;
                }
            }
        }

        DBG_TO_FILE ("[EventsImport] skip companion file: recording already has "
                     << (int) rec.markers.size() << " marker(s) from import bridge; path=\""
                     << rec.sourceFilePath << "\"");
        return;
    }

    const double dur = rec.totalDuration > 0.0 ? rec.totalDuration
                       : (rec.sampleRate > 0.0 && rec.totalSamples > 0
                              ? (double) rec.totalSamples / rec.sampleRate
                              : 0.0);

    auto result = EventsImporter::importFromEegCompanionFile (src, rec.sampleRate, dur);
    if (! result.ok())
    {
        DBG_TO_FILE ("[EventsImport] " << result.error << " path=\"" << rec.sourceFilePath << "\"");
        return;
    }

    if (result.markers.empty())
        return;

    rec.markers = std::move (result.markers);

    for (int i = 0; i < (int) recordings.size(); ++i)
    {
        if (recordings[(size_t) i].get() == &rec)
        {
            onRecordingMarkersSourceChanged (i);
            break;
        }
    }
}

void MainComponent::importExternalMarkersForEventsNode (int eventsNodeId)
{
    auto* eventsNode = builderGraph_.findNode (eventsNodeId);
    if (eventsNode == nullptr || ! BuilderGraph::isEventsReadToolNode (*eventsNode))
        return;

    const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (eventsNodeId);
    if (recIdx < 0 || recIdx >= (int) recordings.size())
    {
        updateStatus ("READ EVENTS — connect the card to an EEG file first");
        return;
    }

    auto* rec = recordings[(size_t) recIdx].get();
    if (rec == nullptr)
        return;

    const juce::String wildcard = EventsImporter::externalMarkerFileChooserWildcard();
    fileChooser = std::make_unique<juce::FileChooser> (
        "Import external marker file",
        juce::File::getSpecialLocation (juce::File::userHomeDirectory),
        wildcard);

    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this, eventsNodeId, recIdx] (const juce::FileChooser& fc)
    {
        const juce::File file = fc.getResult();
        if (! file.existsAsFile())
            return;

        auto* rec = recordings[(size_t) recIdx].get();
        if (rec == nullptr)
            return;

        const double dur = rec->totalDuration > 0.0 ? rec->totalDuration
                           : (rec->sampleRate > 0.0 && rec->totalSamples > 0
                                  ? (double) rec->totalSamples / rec->sampleRate
                                  : 0.0);

        auto result = EventsImporter::importExternalMarkerFile (file, rec->sampleRate, dur);
        if (auto* n = builderGraph_.findNode (eventsNodeId))
        {
            if (! result.ok())
                BuilderGraphEvents::clearImportConfirmation (*n);
        }
        if (! result.ok())
        {
            juce::AlertWindow::showMessageBoxAsync (
                juce::AlertWindow::WarningIcon,
                "Marker import refused",
                result.error,
                "OK");
            updateStatus ("READ EVENTS — import refused: " + result.error);
            builderCanvas.repaint();
            return;
        }

        pushBuilderCanvasStateForUndo();
        rec->markers = std::move (result.markers);
        if (auto* n = builderGraph_.findNode (eventsNodeId))
        {
            BuilderGraphEvents::externalMarkerPath (*n) = file.getFullPathName();
            BuilderGraphEvents::setImportSuccess (*n, (int) rec->markers.size());
        }

        onRecordingMarkersSourceChanged (recIdx);

        if (selectedRecordingIdx == recIdx)
        {
            visualizer.loadFromRecording (*rec);
            visualizer.currentRecording = rec;
        }
        updateStatus ("READ EVENTS — imported "
                      + juce::String ((int) rec->markers.size())
                      + " marker(s) from "
                      + file.getFileName());
    });
}

void MainComponent::chooseExportDataOutputPath (const int exportNodeId)
{
    auto* exportNode = builderGraph_.findNode (exportNodeId);
    if (exportNode == nullptr || ! BuilderGraphExportData::isExportDataToolNode (*exportNode))
        return;

    const int fmtIdx = BuilderGraphExportData::formatIndex (*exportNode);
    const auto ext = BuilderGraphExportData::formatExtension (fmtIdx);
    juce::String wildcard = "*";
    if (ext == ".csv")
        wildcard = "*.csv";
    else if (ext == ".edf")
        wildcard = "*.edf";
    else if (ext == ".set")
        wildcard = "*.set";
    else if (ext == ".fif")
        wildcard = "*.fif";

    juce::File startDir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
    juce::String defaultName = "export" + ext;
    const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (exportNodeId);
    if (recIdx >= 0 && recIdx < (int) recordings.size())
    {
        if (auto* rec = recordings[(size_t) recIdx].get())
        {
            if (rec->fileName.isNotEmpty())
                defaultName = juce::File (rec->fileName).getFileNameWithoutExtension() + ext;
            if (rec->sourceFilePath.isNotEmpty())
                startDir = juce::File (rec->sourceFilePath).getParentDirectory();
        }
    }

    const auto existing = BuilderGraphExportData::outputPath (*exportNode);
    if (existing.isNotEmpty())
        startDir = juce::File (existing).getParentDirectory();

    fileChooser = std::make_unique<juce::FileChooser> (
        "Export processed data",
        startDir.getChildFile (defaultName),
        wildcard);

    fileChooser->launchAsync (
        juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
        [this, exportNodeId, ext] (const juce::FileChooser& fc)
    {
        auto file = fc.getResult();
        if (file == juce::File())
            return;
        if (file.getFileExtension().isEmpty())
            file = file.withFileExtension (ext);

        if (auto* n = builderGraph_.findNode (exportNodeId))
        {
            BuilderGraphExportData::setOutputPath (*n, file.getFullPathName());
            builderCanvas.repaint();
            if (builderNodeInspector_.getDisplayedNodeId() == exportNodeId)
                builderNodeInspector_.showNode (exportNodeId);
            updateStatus ("EXPORT DATA — output: " + file.getFileName());
        }
    });
}

void MainComponent::openEventMapperEditorForNode (const int eventMapperNodeId)
{
    auto* node = builderGraph_.findNode (eventMapperNodeId);
    if (node == nullptr || ! BuilderGraph::isEventMapperToolNode (*node))
        return;

    BuilderEventMapperEditor::showDialog (*node, [this, eventMapperNodeId]
    {
        pushBuilderCanvasStateForUndo();
        refreshBuilderMonitorPlots();
        builderCanvas.repaint();
        if (builderNodeInspector_.getDisplayedNodeId() == eventMapperNodeId)
            builderNodeInspector_.showNode (eventMapperNodeId);
        updateStatus ("EVENT MAPPER — mapping table updated");
    });
}

void MainComponent::openBuilderNodeInspector (int nodeId)
{
    if (nodeId < 0)
        return;
    builderNodeInspector_.showNode (nodeId);
    updateBuilderChromeLayout();
    resized();
}

void MainComponent::syncBuilderSecondaryToolToSelection (int selectedNodeId)
{
    juce::ignoreUnused (selectedNodeId);
    // Tool stays under user control: move tool (0) drags cards OR pans empty canvas.
}

void MainComponent::activateBuilderLinkTool()
{
    if (! isMainAreaShowingComponent (&builderCanvas))
        return;

    if (secondaryToolBar.selectedToolIndex == 4)
        return;

    secondaryToolBar.selectedToolIndex = 4;
    secondaryToolBar.repaint();
    builderCanvas.repaint();
}

void MainComponent::closeBuilderNodeInspector()
{
    if (! builderNodeInspector_.isInspectorOpen())
        return;
    builderNodeInspector_.clearNode();
    builderNodeInspector_.setVisible (false);
    updateBuilderChromeLayout();
    resized();
}

void MainComponent::runBuilderGraphProcessing()
{
    if (builderProcessingInProgress)
    {
        builderUpdatePending = true;
        return;
    }

    refreshBuilderDatasetNodes();
    CardGraphSync::syncAllNodes (builderGraph_);
    const auto runs = builderGraph_.getConnectedPipelineRuns();
    if (runs.empty())
    {
        statusBar.setText ("BUILDER Run - place an EEG file or Dataset folder on the canvas",
                           juce::dontSendNotification);
        builderCanvas.syncRunButtonFromPipeline();
        return;
    }

    struct JobRun
    {
        enum class ChainKind
        {
            readEvents,
            eventMapper,
            latencyShifter,
            behavioralLinker,
            epoching,
            autoReject,
            mneThreshold,
            averaging,
            channelMath,
            psdWelch,
            morletTfr,
            resample,
            dropChannels,
            baselineCorrection,
            forwardModel,
            sourceEstimateLoreta,
            concatenateEpochs,
            clusterPermutation,
            exportData,
            manualInterpolation,
            basicStatsTtest,
            functionalConnectivity,
            signalTool
        };

        struct ChainStep
        {
            int nodeId = -1;
            ChainKind kind = ChainKind::signalTool;
            juce::String externalMarkerFilePath;
            juce::String eventMapperRulesJson;
            bool eventMapperKeepUnmapped = true;
            bool eventMapperBrainVisionTrim = false;
            juce::String latencyShifterTarget;
            float latencyShifterOffsetMs = 0.0f;
            BehavioralLinker::RuleConfig behavioralLinkerConfig;
            BuilderRejectRunner::ScriptKind rejectScriptKind = BuilderRejectRunner::ScriptKind::epoching;
            juce::var rejectParamsJson;
            Recording::ToolInstance tool;
        };

        int recordingIndex = -1;
        int eegNodeId = -1;
        std::vector<ChainStep> chain;
        std::vector<Recording::ToolInstance> preRejectTools;
        std::vector<Recording::ToolInstance> postRejectTools;
        std::vector<Recording::Channel> originalChannels;
        std::vector<Recording::Marker> markers;
        double sampleRate = 250.0;
        double totalDurationSec = 0.0;
        int psdReferenceChannelIndex = -1;
        juce::String sourceFilePath;
    };

    std::vector<JobRun> jobs;
    jobs.reserve (runs.size());
    for (const auto& run : runs)
    {
        if (run.recordingIndex < 0 || run.recordingIndex >= (int) recordings.size())
            continue;

        bool hasEventChainWork = false;
        bool hasRejectChainWork = false;
        std::vector<Recording::ToolInstance> preRejectTools;
        std::vector<Recording::ToolInstance> postRejectTools;
        std::vector<JobRun::ChainStep> chain;
        int firstRejectChainIndex = -1;
        for (int chainIdx = 0; chainIdx < (int) run.toolNodeIds.size(); ++chainIdx)
        {
            const int nodeId = run.toolNodeIds[(size_t) chainIdx];
            if (auto* n = builderGraph_.findNode (nodeId))
            {
                if (n->bypassed)
                    continue;

                if (firstRejectChainIndex < 0
                    && (BuilderGraphReject::isEpochingToolNode (*n)
                        || BuilderGraphReject::isAutoRejectToolNode (*n)
                        || BuilderGraphReject::isMneThresholdRejectToolNode (*n)))
                    firstRejectChainIndex = chainIdx;

                if (BuilderGraphReject::isEpochingToolNode (*n))
                {
                    JobRun::ChainStep step;
                    step.nodeId = nodeId;
                    step.kind = JobRun::ChainKind::epoching;
                    step.rejectScriptKind = BuilderRejectRunner::ScriptKind::epoching;
                    step.rejectParamsJson = BuilderGraphReject::buildParamsJson (*n);
                    chain.push_back (step);
                    hasRejectChainWork = true;
                }
                else if (BuilderGraphReject::isAutoRejectToolNode (*n))
                {
                    JobRun::ChainStep step;
                    step.nodeId = nodeId;
                    step.kind = JobRun::ChainKind::autoReject;
                    step.rejectScriptKind = BuilderRejectRunner::ScriptKind::autoReject;
                    step.rejectParamsJson = BuilderGraphReject::buildParamsJson (*n);
                    chain.push_back (step);
                    hasRejectChainWork = true;
                }
                else if (BuilderGraphReject::isMneThresholdRejectToolNode (*n))
                {
                    JobRun::ChainStep step;
                    step.nodeId = nodeId;
                    step.kind = JobRun::ChainKind::mneThreshold;
                    step.rejectScriptKind = BuilderRejectRunner::ScriptKind::mneThreshold;
                    step.rejectParamsJson = BuilderGraphReject::buildParamsJson (*n);
                    chain.push_back (step);
                    hasRejectChainWork = true;
                }
                else if (BuilderGraphAveraging::isAveragingToolNode (*n))
                {
                    JobRun::ChainStep step;
                    step.nodeId = nodeId;
                    step.kind = JobRun::ChainKind::averaging;
                    step.rejectScriptKind = BuilderRejectRunner::ScriptKind::averaging;
                    step.rejectParamsJson = BuilderGraphAveraging::buildParamsJson (*n, &builderGraph_);
                    chain.push_back (step);
                    hasRejectChainWork = true;
                }
                else if (BuilderGraphChannelMath::isChannelMathToolNode (*n))
                {
                    JobRun::ChainStep step;
                    step.nodeId = nodeId;
                    step.kind = JobRun::ChainKind::channelMath;
                    step.rejectScriptKind = BuilderRejectRunner::ScriptKind::channelMath;
                    step.rejectParamsJson = BuilderGraphChannelMath::buildParamsJson (*n, &builderGraph_);
                    chain.push_back (step);
                    hasRejectChainWork = true;
                }
                else if (BuilderGraphPsdWelch::isPsdWelchToolNode (*n))
                {
                    JobRun::ChainStep step;
                    step.nodeId = nodeId;
                    step.kind = JobRun::ChainKind::psdWelch;
                    step.rejectScriptKind = BuilderRejectRunner::ScriptKind::psdWelch;
                    step.rejectParamsJson = BuilderGraphPsdWelch::buildParamsJson (*n, &builderGraph_);
                    chain.push_back (step);
                    hasRejectChainWork = true;
                }
                else if (BuilderGraphMorletTfr::isMorletTfrToolNode (*n))
                {
                    JobRun::ChainStep step;
                    step.nodeId = nodeId;
                    step.kind = JobRun::ChainKind::morletTfr;
                    step.rejectScriptKind = BuilderRejectRunner::ScriptKind::morletTfr;
                    step.rejectParamsJson = BuilderGraphMorletTfr::buildParamsJson (*n, &builderGraph_);
                    chain.push_back (step);
                    hasRejectChainWork = true;
                }
                else if (BuilderGraphFunctionalConnectivity::isFunctionalConnectivityToolNode (*n))
                {
                    JobRun::ChainStep step;
                    step.nodeId = nodeId;
                    step.kind = JobRun::ChainKind::functionalConnectivity;
                    step.rejectScriptKind = BuilderRejectRunner::ScriptKind::functionalConnectivity;
                    step.rejectParamsJson = BuilderGraphFunctionalConnectivity::buildParamsJson (*n, &builderGraph_);
                    chain.push_back (step);
                    hasRejectChainWork = true;
                }
                else if (BuilderGraphResample::isResampleToolNode (*n))
                {
                    JobRun::ChainStep step;
                    step.nodeId = nodeId;
                    step.kind = JobRun::ChainKind::resample;
                    step.rejectScriptKind = BuilderRejectRunner::ScriptKind::resample;
                    step.rejectParamsJson = BuilderGraphResample::buildParamsJson (*n, &builderGraph_);
                    chain.push_back (step);
                    hasRejectChainWork = true;
                }
                else if (BuilderGraphDropChannels::isDropChannelsToolNode (*n))
                {
                    JobRun::ChainStep step;
                    step.nodeId = nodeId;
                    step.kind = JobRun::ChainKind::dropChannels;
                    step.rejectScriptKind = BuilderRejectRunner::ScriptKind::dropChannels;
                    step.rejectParamsJson = BuilderGraphDropChannels::buildParamsJson (*n, &builderGraph_);
                    chain.push_back (step);
                    hasRejectChainWork = true;
                }
                else if (BuilderGraphBaseline::isBaselineCorrectionToolNode (*n))
                {
                    JobRun::ChainStep step;
                    step.nodeId = nodeId;
                    step.kind = JobRun::ChainKind::baselineCorrection;
                    step.rejectScriptKind = BuilderRejectRunner::ScriptKind::baselineCorrection;
                    step.rejectParamsJson = BuilderGraphBaseline::buildParamsJson (*n, &builderGraph_);
                    chain.push_back (step);
                    hasRejectChainWork = true;
                }
                else if (BuilderGraphForwardModel::isForwardModelToolNode (*n))
                {
                    JobRun::ChainStep step;
                    step.nodeId = nodeId;
                    step.kind = JobRun::ChainKind::forwardModel;
                    step.rejectScriptKind = BuilderRejectRunner::ScriptKind::forwardModel;
                    step.rejectParamsJson = BuilderGraphForwardModel::buildParamsJson (*n, &builderGraph_);
                    chain.push_back (step);
                    hasRejectChainWork = true;
                }
                else if (BuilderGraphSourceEstimate::isSourceEstimateToolNode (*n))
                {
                    JobRun::ChainStep step;
                    step.nodeId = nodeId;
                    step.kind = JobRun::ChainKind::sourceEstimateLoreta;
                    step.rejectScriptKind = BuilderRejectRunner::ScriptKind::sourceEstimateLoreta;
                    step.rejectParamsJson = BuilderGraphSourceEstimate::buildParamsJson (*n, &builderGraph_);
                    chain.push_back (step);
                    hasRejectChainWork = true;
                }
                else if (BuilderGraphConcatenate::isConcatenateEpochsToolNode (*n))
                {
                    JobRun::ChainStep step;
                    step.nodeId = nodeId;
                    step.kind = JobRun::ChainKind::concatenateEpochs;
                    step.rejectScriptKind = BuilderRejectRunner::ScriptKind::concatenateEpochs;
                    step.rejectParamsJson = BuilderGraphConcatenate::buildParamsJson (*n, &builderGraph_);
                    chain.push_back (step);
                    hasRejectChainWork = true;
                }
                else if (BuilderGraphClusterPermutation::isClusterPermutationToolNode (*n))
                {
                    JobRun::ChainStep step;
                    step.nodeId = nodeId;
                    step.kind = JobRun::ChainKind::clusterPermutation;
                    step.rejectScriptKind = BuilderRejectRunner::ScriptKind::clusterPermutation;
                    step.rejectParamsJson = BuilderGraphClusterPermutation::buildParamsJson (*n, &builderGraph_);
                    chain.push_back (step);
                    hasRejectChainWork = true;
                }
                else if (BuilderGraphExportData::isExportDataToolNode (*n))
                {
                    JobRun::ChainStep step;
                    step.nodeId = nodeId;
                    step.kind = JobRun::ChainKind::exportData;
                    step.rejectScriptKind = BuilderRejectRunner::ScriptKind::exportData;
                    step.rejectParamsJson = BuilderGraphExportData::buildParamsJson (*n, &builderGraph_);
                    chain.push_back (step);
                    hasRejectChainWork = true;
                }
                else if (BuilderGraphManualInterpolation::isManualInterpolationToolNode (*n))
                {
                    JobRun::ChainStep step;
                    step.nodeId = nodeId;
                    step.kind = JobRun::ChainKind::manualInterpolation;
                    step.rejectScriptKind = BuilderRejectRunner::ScriptKind::manualInterpolation;
                    step.rejectParamsJson = BuilderGraphManualInterpolation::buildParamsJson (*n, &builderGraph_);
                    chain.push_back (step);
                    hasRejectChainWork = true;
                }
                else if (BuilderGraphBasicStats::isBasicStatsTtestToolNode (*n))
                {
                    JobRun::ChainStep step;
                    step.nodeId = nodeId;
                    step.kind = JobRun::ChainKind::basicStatsTtest;
                    step.rejectScriptKind = BuilderRejectRunner::ScriptKind::basicStatsTtest;
                    step.rejectParamsJson = BuilderGraphBasicStats::buildParamsJson (*n, &builderGraph_);
                    chain.push_back (step);
                    hasRejectChainWork = true;
                }
                else if (BuilderGraph::isEventsReadToolNode (*n))
                {
                    JobRun::ChainStep step;
                    step.nodeId = nodeId;
                    step.kind = JobRun::ChainKind::readEvents;
                    step.externalMarkerFilePath = n->externalMarkerFilePath;
                    chain.push_back (step);
                    hasEventChainWork = true;
                }
                else if (BuilderGraph::isEventMapperToolNode (*n))
                {
                    JobRun::ChainStep step;
                    step.nodeId = nodeId;
                    step.kind = JobRun::ChainKind::eventMapper;
                    step.eventMapperRulesJson = n->eventMapperRulesJson;
                    step.eventMapperKeepUnmapped = n->eventMapperKeepUnmapped;
                    step.eventMapperBrainVisionTrim = n->eventMapperBrainVisionTrim;
                    chain.push_back (step);
                    hasEventChainWork = true;
                }
                else if (BuilderGraph::isLatencyShifterToolNode (*n))
                {
                    JobRun::ChainStep step;
                    step.nodeId = nodeId;
                    step.kind = JobRun::ChainKind::latencyShifter;
                    step.latencyShifterTarget = BuilderGraphLatencyShifter::targetLabel (*n);
                    step.latencyShifterOffsetMs = BuilderGraphLatencyShifter::offsetMs (*n);
                    chain.push_back (step);
                    hasEventChainWork = true;
                }
                else if (BuilderGraph::isBehavioralLinkerToolNode (*n))
                {
                    JobRun::ChainStep step;
                    step.nodeId = nodeId;
                    step.kind = JobRun::ChainKind::behavioralLinker;
                    step.behavioralLinkerConfig = BuilderGraphBehavioralLinker::ruleConfig (*n);
                    chain.push_back (step);
                    hasEventChainWork = true;
                }
                else if (BuilderGraphSvm::isSvmToolNode (*n) || BuilderGraphSvm::isSvmTrainToolNode (*n))
                {
                    hasRejectChainWork = true;
                }
                else if (BuilderGraphMl::isMlPipelineNode (*n)
                         || BuilderGraphDl::isDlPipelineNode (*n)
                         || BuilderGraphEegNet::isEegNetToolNode (*n)
                         || BuilderGraphDeepConvNet::isDeepConvNetToolNode (*n)
                         || BuilderGraphShallowConvNet::isShallowConvNetToolNode (*n)
                         || BuilderGraphEegTcNet::isEegTcNetToolNode (*n)
                         || BuilderGraphEegConformer::isEegConformerToolNode (*n)
                         || BuilderGraphTSCeption::isTSCeptionToolNode (*n)
                         || BuilderGraphEegTransformer::isEegTransformerToolNode (*n)
                         || BuilderGraphGnn::isGnnArchitectureToolNode (*n)
                         || BuilderGraphAutoencoder::isAutoencoderArchitectureToolNode (*n)
                         || BuilderGraphSnn::isSnnArchitectureToolNode (*n)
                         || BuilderGraphTransferLearning::isTransferLearningArchitectureToolNode (*n)
                         || BuilderGraphGenerativeArchitecture::isGenerativeArchitectureToolNode (*n)
                         || BuilderGraphAdversarialFit::isAdversarialFitToolNode (*n))
                {
                    hasRejectChainWork = true;
                }
                else if (! BuilderGraph::isViewerToolNode (*n))
                {
                    JobRun::ChainStep step;
                    step.nodeId = nodeId;
                    step.kind = JobRun::ChainKind::signalTool;
                    step.tool = n->toolInstance;
                    chain.push_back (step);
                    if (firstRejectChainIndex < 0 || chainIdx < firstRejectChainIndex)
                        preRejectTools.push_back (n->toolInstance);
                    else
                        postRejectTools.push_back (n->toolInstance);
                }
            }
        }

        if (preRejectTools.empty() && postRejectTools.empty() && ! hasEventChainWork && ! hasRejectChainWork)
            continue;

        if (builderGraph_.pipelineHasFrequencyFilterAfterReject (run.eegNodeId))
            continue;

        const auto* rec = recordings[(size_t) run.recordingIndex].get();
        if (rec == nullptr || rec->originalChannels.empty())
            continue;

        JobRun job;
        job.recordingIndex = run.recordingIndex;
        job.eegNodeId = run.eegNodeId;
        job.chain = std::move (chain);
        job.preRejectTools = std::move (preRejectTools);
        job.postRejectTools = std::move (postRejectTools);
        job.originalChannels = rec->originalChannels;
        job.sampleRate = rec->sampleRate;
        job.psdReferenceChannelIndex = rec->psdReferenceChannelIndex;
        job.markers = rec->markers;
        job.totalDurationSec = rec->totalDuration > 0.0 ? rec->totalDuration
                                                         : (rec->sampleRate > 0.0 && rec->totalSamples > 0
                                                                ? (double) rec->totalSamples / rec->sampleRate
                                                                : 0.0);
        job.sourceFilePath = rec->sourceFilePath;
        jobs.push_back (std::move (job));
    }

    bool anyRejectWorkInJobs = false;
    for (const auto& job : jobs)
        for (const auto& step : job.chain)
            if (step.kind == JobRun::ChainKind::epoching
                || step.kind == JobRun::ChainKind::autoReject
                || step.kind == JobRun::ChainKind::mneThreshold
                || step.kind == JobRun::ChainKind::averaging
                || step.kind == JobRun::ChainKind::channelMath
                || step.kind == JobRun::ChainKind::psdWelch
                || step.kind == JobRun::ChainKind::morletTfr
                || step.kind == JobRun::ChainKind::functionalConnectivity
                || step.kind == JobRun::ChainKind::resample
                || step.kind == JobRun::ChainKind::dropChannels
                || step.kind == JobRun::ChainKind::baselineCorrection
                || step.kind == JobRun::ChainKind::forwardModel
                || step.kind == JobRun::ChainKind::sourceEstimateLoreta
                || step.kind == JobRun::ChainKind::concatenateEpochs
                || step.kind == JobRun::ChainKind::clusterPermutation
                || step.kind == JobRun::ChainKind::basicStatsTtest
                || step.kind == JobRun::ChainKind::functionalConnectivity)
            {
                anyRejectWorkInJobs = true;
                break;
            }

    if (anyRejectWorkInJobs)
    {
        juce::String missingMod;
        if (! BuilderRejectRunner::rejectPythonReady (missingMod))
        {
            const juce::String help = missingMod == "autoreject"
                                          ? "BUILDER Run blocked: autoreject not installed. Run: bash scripts/install_signalstudio_python.sh then rebuild."
                                          : "BUILDER Run blocked: Python reject deps missing (" + missingMod + "). Run: bash scripts/install_signalstudio_python.sh";
            statusBar.setText (help, juce::dontSendNotification);
            builderCanvas.syncRunButtonFromPipeline();
            return;
        }
    }

    bool anySvmCards = false;
    bool anyMlCards = false;
    bool anyDlCards = false;
    for (const auto& node : builderGraph_.getNodes())
    {
        if (BuilderGraphSvm::isSvmToolNode (node) || BuilderGraphSvm::isSvmTrainToolNode (node))
            anySvmCards = true;
        if (BuilderGraphMl::isMlPipelineNode (node))
            anyMlCards = true;
        if (BuilderGraphDl::isDlPipelineNode (node) || BuilderGraphEegNet::isEegNetToolNode (node)
            || BuilderGraphDeepConvNet::isDeepConvNetToolNode (node)
            || BuilderGraphShallowConvNet::isShallowConvNetToolNode (node)
            || BuilderGraphEegTcNet::isEegTcNetToolNode (node)
            || BuilderGraphEegConformer::isEegConformerToolNode (node)
            || BuilderGraphTSCeption::isTSCeptionToolNode (node)
            || BuilderGraphEegTransformer::isEegTransformerToolNode (node)
            || BuilderGraphGnn::isGnnArchitectureToolNode (node)
            || BuilderGraphAutoencoder::isAutoencoderArchitectureToolNode (node)
            || BuilderGraphSnn::isSnnArchitectureToolNode (node)
            || BuilderGraphTransferLearning::isTransferLearningArchitectureToolNode (node)
            || BuilderGraphGenerativeArchitecture::isGenerativeArchitectureToolNode (node)
            || BuilderGraphAdversarialFit::isAdversarialFitToolNode (node))
            anyDlCards = true;
    }

    if (jobs.empty())
    {
        if (anySvmCards || anyMlCards || anyDlCards)
        {
            std::set<int> mlRecIndices;
            for (const auto& node : builderGraph_.getNodes())
            {
                if (! BuilderGraphMl::isMlPipelineNode (node) && ! BuilderGraphSvm::isSvmToolNode (node)
                    && ! BuilderGraphDl::isDlPipelineNode (node) && ! BuilderGraphEegNet::isEegNetToolNode (node)
                    && ! BuilderGraphDeepConvNet::isDeepConvNetToolNode (node)
                    && ! BuilderGraphShallowConvNet::isShallowConvNetToolNode (node)
                    && ! BuilderGraphEegTcNet::isEegTcNetToolNode (node)
                    && ! BuilderGraphEegConformer::isEegConformerToolNode (node)
                    && ! BuilderGraphTSCeption::isTSCeptionToolNode (node)
                    && ! BuilderGraphEegTransformer::isEegTransformerToolNode (node)
                    && ! BuilderGraphGnn::isGnnArchitectureToolNode (node)
                    && ! BuilderGraphAutoencoder::isAutoencoderArchitectureToolNode (node)
                    && ! BuilderGraphSnn::isSnnArchitectureToolNode (node)
                    && ! BuilderGraphTransferLearning::isTransferLearningArchitectureToolNode (node)
                    && ! BuilderGraphGenerativeArchitecture::isGenerativeArchitectureToolNode (node)
                    && ! BuilderGraphAdversarialFit::isAdversarialFitToolNode (node))
                    continue;
                const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
                if (recIdx >= 0)
                    mlRecIndices.insert (recIdx);
            }
            for (const auto& node : builderGraph_.getNodes())
            {
                if (node.kind != BuilderGraph::NodeKind::dataset)
                    continue;
                for (const int recIdx : node.datasetRecordingIndices)
                    if (recIdx >= 0)
                        mlRecIndices.insert (recIdx);
            }
            for (const int recIdx : mlRecIndices)
            {
                if (builderGraph_.findPooledDatasetNodeIdForRecordings ({ recIdx }) < 0)
                    BuilderRejectRunner::resetPipelineWorkDir (recIdx);
            }

            const auto mlRecList = std::vector<int> (mlRecIndices.begin(), mlRecIndices.end());
            const auto generation = ++builderProcessingGeneration_;
            builderProcessingInProgress = true;
            builderPipelineStartMs_ = juce::Time::getMillisecondCounter();
            builderPipelineIterations_.store (0);
            resetBuilderConsoleForRun();
            statusBar.setText ("BUILDER Run - ML pipeline...", juce::dontSendNotification);
            builderCanvas.syncRunButtonFromPipeline();

            threadPool.addJob (std::function<juce::ThreadPoolJob::JobStatus()> ([this, generation, mlRecList]()
            {
                if (generation != builderProcessingGeneration_)
                    return juce::ThreadPoolJob::jobHasFinished;

                runBuilderMlAfterSignalChain (mlRecList);

                juce::MessageManager::callAsync ([this, generation]()
                {
                    finishBuilderPipelineRun (generation);
                });

                return juce::ThreadPoolJob::jobHasFinished;
            }));

            return;
        }

        bool anyRejectOrderViolation = false;
        for (const auto& run : runs)
            if (builderGraph_.pipelineHasFrequencyFilterAfterReject (run.eegNodeId))
            {
                anyRejectOrderViolation = true;
                break;
            }

        statusBar.setText (
            anyRejectOrderViolation
                ? "BUILDER Run blocked: move Notch/Band Pass/High Pass before Epoching and Reject"
                : "BUILDER Run - connect a tool or Events card to an EEG",
            juce::dontSendNotification);
        builderCanvas.syncRunButtonFromPipeline();
        return;
    }

    const auto generation = ++builderProcessingGeneration_;
    const auto bandB2Mode = bandB2ThresholdMode_;
    builderProcessingInProgress = true;
    builderUpdatePending = false;
    builderPipelineStartMs_ = juce::Time::getMillisecondCounter();
    builderPipelineIterations_.store (0);
    resetBuilderConsoleForRun();
    statusBar.setText ("BUILDER Run - processing pipeline...", juce::dontSendNotification);
    builderCanvas.syncRunButtonFromPipeline();

    const auto mlRecordingIndices = recordingIndicesFromPipelineRuns (runs);

    threadPool.addJob (std::function<juce::ThreadPoolJob::JobStatus()> ([this, jobs, generation, bandB2Mode, mlRecordingIndices]()
                                                                        -> juce::ThreadPoolJob::JobStatus
    {
        std::map<int, BuilderRecordingResult> results;
        std::map<int, int> readEventsBannerByRec;
        std::map<int, int> eventMapperBannerByNode;
        std::map<int, std::vector<Recording::Marker>> eventMapperSanityBeforeByNode;
        std::map<int, int> latencyShifterBannerByNode;
        std::map<int, std::vector<Recording::Marker>> latencyShifterSanityBeforeByNode;
        std::map<int, int> behavioralLinkerBannerByNode;
        std::map<int, std::vector<Recording::Marker>> behavioralLinkerSanityBeforeByNode;
        std::map<int, BuilderRejectRunner::RunResult> rejectResultByNode;
        std::map<int, juce::File> rejectLogPathByNode;
        std::map<int, juce::File> thresholdMonitorPathByNode;
        std::map<int, juce::File> averagingMonitorPathByNode;
        std::map<int, juce::File> channelMathMonitorPathByNode;
        std::map<int, juce::File> psdWelchMonitorPathByNode;
        std::map<int, juce::File> morletTfrMonitorPathByNode;
        std::map<int, juce::File> resampleMonitorPathByNode;
        std::map<int, juce::File> dropChannelsMonitorPathByNode;
        std::map<int, juce::File> exportMonitorPathByNode;
        std::map<int, juce::File> manualInterpolationMonitorPathByNode;
        std::map<int, juce::File> basicStatsMonitorPathByNode;
        std::map<int, juce::File> functionalConnectivityMonitorPathByNode;
        std::map<int, juce::File> baselineCorrectionMonitorPathByNode;
        std::map<int, juce::File> forwardModelMonitorPathByNode;
        std::map<int, juce::File> sourceEstimateMonitorPathByNode;
        std::map<int, juce::File> evokedSnapshotByNodeId;
        std::map<int, juce::File> concatenateMonitorPathByNode;
        std::map<int, juce::File> clusterPermutationMonitorPathByNode;
        std::map<int, juce::File> epochsSnapshotByNodeId;

        auto jobHasDualEpochMergeStep = [] (const JobRun& job)
        {
            for (const auto& s : job.chain)
                if (s.kind == JobRun::ChainKind::concatenateEpochs
                    || s.kind == JobRun::ChainKind::clusterPermutation
                    || s.kind == JobRun::ChainKind::basicStatsTtest)
                    return true;
            return false;
        };
        std::vector<size_t> jobOrder (jobs.size());
        std::iota (jobOrder.begin(), jobOrder.end(), size_t (0));
        std::stable_sort (jobOrder.begin(), jobOrder.end(),
                          [&] (const size_t a, const size_t b)
                          {
                              return jobHasDualEpochMergeStep (jobs[a]) < jobHasDualEpochMergeStep (jobs[b]);
                          });

        for (const size_t jobOrd : jobOrder)
        {
            const auto& job = jobs[jobOrd];
            BuilderRejectRunner::resetPipelineWorkDir (job.recordingIndex);
            std::vector<Recording::Marker> markersForPipeline = job.markers;
            std::vector<Recording::Channel> pipelineChannels = job.originalChannels;
            double pipelineSampleRate = job.sampleRate;
            bool pipelineChannelsDirty = false;
            juce::File rejectWorkDir;
            bool rejectWorkDirReady = false;
            bool priorEpochingStepInRun = false;
            std::map<int, std::vector<Recording::Channel>> rejectSnapshots;

            for (const auto& step : job.chain)
            {
                if (step.kind == JobRun::ChainKind::readEvents)
                {
                    const bool hasForcedPath = step.externalMarkerFilePath.isNotEmpty();
                    const juce::File forcedFile (step.externalMarkerFilePath);
                    if (hasForcedPath && forcedFile.existsAsFile())
                    {
                        auto ev = EventsImporter::importExternalMarkerFile (
                            forcedFile, job.sampleRate, job.totalDurationSec);
                        if (ev.ok() && ! ev.markers.empty())
                        {
                            markersForPipeline = ev.markers;
                            readEventsBannerByRec[job.recordingIndex] = (int) markersForPipeline.size();
                        }
                    }
                    else if (hasForcedPath)
                    {
                        if (! markersForPipeline.empty())
                            readEventsBannerByRec[job.recordingIndex] = (int) markersForPipeline.size();
                    }
                    else if (job.sourceFilePath.isNotEmpty())
                    {
                        const juce::File src (job.sourceFilePath);
                        auto ev = EventsImporter::importFromEegCompanionFile (
                            src, job.sampleRate, job.totalDurationSec);
                        if (ev.ok() && ! ev.markers.empty())
                        {
                            markersForPipeline = ev.markers;
                            readEventsBannerByRec[job.recordingIndex] = (int) markersForPipeline.size();
                        }
                    }
                    else if (! markersForPipeline.empty())
                    {
                        readEventsBannerByRec[job.recordingIndex] = (int) markersForPipeline.size();
                    }
                }
                else if (step.kind == JobRun::ChainKind::eventMapper)
                {
                    eventMapperSanityBeforeByNode[step.nodeId] = markersForPipeline;
                    const auto rules = EventMapper::parseRulesJson (step.eventMapperRulesJson);
                    markersForPipeline = EventMapper::applyMapping (
                        markersForPipeline,
                        rules,
                        step.eventMapperKeepUnmapped,
                        step.eventMapperBrainVisionTrim);
                    eventMapperBannerByNode[step.nodeId] = (int) markersForPipeline.size();
                }
                else if (step.kind == JobRun::ChainKind::latencyShifter)
                {
                    latencyShifterSanityBeforeByNode[step.nodeId] = markersForPipeline;
                    const juce::String target = step.latencyShifterTarget.trim().isEmpty()
                                                    ? "All"
                                                    : step.latencyShifterTarget.trim();
                    const int shifted = LatencyShifter::countAffected (markersForPipeline, target);
                    markersForPipeline = LatencyShifter::applyShift (
                        markersForPipeline,
                        target,
                        step.latencyShifterOffsetMs,
                        job.sampleRate,
                        job.totalDurationSec);
                    latencyShifterBannerByNode[step.nodeId] = shifted;
                }
                else if (step.kind == JobRun::ChainKind::behavioralLinker)
                {
                    behavioralLinkerSanityBeforeByNode[step.nodeId] = markersForPipeline;
                    auto linked = BehavioralLinker::applySequenceRule (
                        markersForPipeline, step.behavioralLinkerConfig, job.totalDurationSec);
                    if (linked.ok())
                    {
                        markersForPipeline = std::move (linked.markers);
                        behavioralLinkerBannerByNode[step.nodeId] = linked.metaEventsCreated;
                    }
                    else
                        behavioralLinkerBannerByNode[step.nodeId] = 0;
                }
            }

            if (! job.preRejectTools.empty())
            {
                BuilderPipelineProcessor::Input in;
                in.originalChannels = job.originalChannels;
                in.sampleRate = job.sampleRate;
                in.psdReferenceChannelIndex = job.psdReferenceChannelIndex;
                in.tools = job.preRejectTools;
                in.markers = markersForPipeline;
                in.totalDurationSec = job.totalDurationSec;
                in.bandB2Mode = bandB2Mode;

                auto out = BuilderPipelineProcessor::process (in);
                if (! out.outputChannels.empty())
                {
                    pipelineChannels = out.outputChannels;
                    pipelineChannelsDirty = true;
                }
            }

            int dualEpochMergeStepIndexInJob = -1;
            for (int ci = 0; ci < (int) job.chain.size(); ++ci)
                if (job.chain[(size_t) ci].kind == JobRun::ChainKind::concatenateEpochs
                    || job.chain[(size_t) ci].kind == JobRun::ChainKind::clusterPermutation
                    || job.chain[(size_t) ci].kind == JobRun::ChainKind::basicStatsTtest)
                {
                    dualEpochMergeStepIndexInJob = ci;
                    break;
                }
            const int dualEpochPassCount = dualEpochMergeStepIndexInJob >= 0 ? 2 : 1;

            for (int dualEpochPass = 0; dualEpochPass < dualEpochPassCount; ++dualEpochPass)
            for (int chainStepIndex = 0; chainStepIndex < (int) job.chain.size(); ++chainStepIndex)
            {
                const auto& step = job.chain[(size_t) chainStepIndex];
                if (dualEpochPass == 0 && dualEpochMergeStepIndexInJob >= 0
                    && chainStepIndex >= dualEpochMergeStepIndexInJob)
                    continue;

                if (step.kind != JobRun::ChainKind::epoching
                    && step.kind != JobRun::ChainKind::autoReject
                    && step.kind != JobRun::ChainKind::mneThreshold
                    && step.kind != JobRun::ChainKind::averaging
                    && step.kind != JobRun::ChainKind::channelMath
                    && step.kind != JobRun::ChainKind::psdWelch
                    && step.kind != JobRun::ChainKind::morletTfr
                    && step.kind != JobRun::ChainKind::functionalConnectivity
                    && step.kind != JobRun::ChainKind::resample
                    && step.kind != JobRun::ChainKind::dropChannels
                    && step.kind != JobRun::ChainKind::baselineCorrection
                    && step.kind != JobRun::ChainKind::forwardModel
                    && step.kind != JobRun::ChainKind::sourceEstimateLoreta
                    && step.kind != JobRun::ChainKind::concatenateEpochs
                    && step.kind != JobRun::ChainKind::clusterPermutation
                    && step.kind != JobRun::ChainKind::basicStatsTtest)
                    continue;

                builderPipelineIterations_.fetch_add (1);

                const bool rawTarget = step.kind == JobRun::ChainKind::mneThreshold
                                       && step.rejectParamsJson.getProperty ("target", "epochs")
                                              .toString()
                                              .equalsIgnoreCase ("raw");
                const bool needsFreshWrite = step.kind == JobRun::ChainKind::epoching
                                             || step.kind == JobRun::ChainKind::resample
                                             || step.kind == JobRun::ChainKind::dropChannels
                                             || rawTarget
                                             || ! rejectWorkDirReady;

                const juce::var rejectParamsToRun = step.rejectParamsJson;

                if (needsFreshWrite)
                {
                    if (! rejectWorkDirReady)
                    {
                        rejectWorkDir = BuilderRejectRunner::recordingWorkDir (job.recordingIndex);
                        rejectWorkDirReady = rejectWorkDir.isDirectory();
                    }
                    if (! rejectWorkDirReady
                        || ! BuilderRejectRunner::writeWorkDirFromChannels (
                               rejectWorkDir,
                               pipelineChannels,
                               pipelineSampleRate,
                               markersForPipeline))
                    {
                        BuilderRejectRunner::RunResult fail;
                        fail.error = "Reject workdir I/O failed (channels or markers).";
                        rejectResultByNode[step.nodeId] = fail;
                        continue;
                    }
                }

                if (BuilderRejectRunner::scriptKindRequiresEpochsBundle (step.rejectScriptKind, rejectParamsToRun)
                    && rejectWorkDirReady
                    && ! BuilderRejectRunner::hasEpochsBundle (rejectWorkDir))
                {
                    BuilderRejectRunner::RunResult fail;
                    fail.error = BuilderRejectRunner::missingEpochsUpstreamError();
                    rejectResultByNode[step.nodeId] = fail;
                    continue;
                }

                if (step.kind == JobRun::ChainKind::concatenateEpochs)
                {
                    const auto* catNode = builderGraph_.findNode (step.nodeId);
                    if (catNode == nullptr || catNode->secondInputFromNodeId < 0)
                    {
                        BuilderRejectRunner::RunResult fail;
                        fail.error = "Connect IN A and IN B (Epoching upstream on each).";
                        rejectResultByNode[step.nodeId] = fail;
                        continue;
                    }
                    if (! rejectWorkDirReady || ! BuilderRejectRunner::hasEpochsBundle (rejectWorkDir))
                    {
                        BuilderRejectRunner::RunResult fail;
                        fail.error = "IN A: Epoching required upstream on primary chain.";
                        rejectResultByNode[step.nodeId] = fail;
                        continue;
                    }
                    const int sideId = catNode->secondInputFromNodeId;
                    juce::File sideEpochs;
                    const auto snapIt = epochsSnapshotByNodeId.find (sideId);
                    if (snapIt != epochsSnapshotByNodeId.end())
                        sideEpochs = snapIt->second;
                    else
                    {
                        const int sideRec = builderGraph_.recordingIndexUpstreamOfTool (sideId);
                        sideEpochs = BuilderRejectRunner::epochsSnapshotInCache (sideRec, sideId);
                        if (! sideEpochs.existsAsFile())
                        {
                            const auto upstream = builderGraph_.getUpstreamToolChainToNode (sideId);
                            for (int upId : upstream)
                            {
                                const auto upIt = epochsSnapshotByNodeId.find (upId);
                                if (upIt != epochsSnapshotByNodeId.end() && upIt->second.existsAsFile())
                                {
                                    sideEpochs = upIt->second;
                                    break;
                                }
                            }
                        }
                    }
                    juce::String prepErr;
                    if (! BuilderRejectRunner::prepareConcatenateEpochInputs (
                            rejectWorkDir,
                            rejectWorkDir.getChildFile ("epochs.fif"),
                            sideEpochs,
                            prepErr))
                    {
                        BuilderRejectRunner::RunResult fail;
                        fail.error = prepErr.isNotEmpty()
                                         ? prepErr
                                         : "IN B: Run Epoching on the IN B branch first (other EEG pipeline).";
                        rejectResultByNode[step.nodeId] = fail;
                        continue;
                    }
                }

                if (step.kind == JobRun::ChainKind::clusterPermutation
                    || step.kind == JobRun::ChainKind::basicStatsTtest)
                {
                    const auto* dualNode = builderGraph_.findNode (step.nodeId);
                    if (dualNode == nullptr || dualNode->secondInputFromNodeId < 0)
                    {
                        BuilderRejectRunner::RunResult fail;
                        fail.error = "Connect IN A and IN B (Epoching upstream on each condition).";
                        rejectResultByNode[step.nodeId] = fail;
                        continue;
                    }
                    if (! rejectWorkDirReady || ! BuilderRejectRunner::hasEpochsBundle (rejectWorkDir))
                    {
                        BuilderRejectRunner::RunResult fail;
                        fail.error = step.kind == JobRun::ChainKind::basicStatsTtest
                                         ? "IN A: Epoching required before Basic Stats."
                                         : "IN A: Epoching required upstream on primary chain.";
                        rejectResultByNode[step.nodeId] = fail;
                        continue;
                    }
                    const int sideId = dualNode->secondInputFromNodeId;
                    juce::File sideEpochs;
                    const auto snapIt = epochsSnapshotByNodeId.find (sideId);
                    if (snapIt != epochsSnapshotByNodeId.end())
                        sideEpochs = snapIt->second;
                    else
                    {
                        const int sideRec = builderGraph_.recordingIndexUpstreamOfTool (sideId);
                        sideEpochs = BuilderRejectRunner::epochsSnapshotInCache (sideRec, sideId);
                        if (! sideEpochs.existsAsFile())
                        {
                            const auto upstream = builderGraph_.getUpstreamToolChainToNode (sideId);
                            for (int upId : upstream)
                            {
                                const auto upIt = epochsSnapshotByNodeId.find (upId);
                                if (upIt != epochsSnapshotByNodeId.end() && upIt->second.existsAsFile())
                                {
                                    sideEpochs = upIt->second;
                                    break;
                                }
                            }
                        }
                    }
                    juce::String prepErr;
                    if (! BuilderRejectRunner::prepareConcatenateEpochInputs (
                            rejectWorkDir,
                            rejectWorkDir.getChildFile ("epochs.fif"),
                            sideEpochs,
                            prepErr))
                    {
                        BuilderRejectRunner::RunResult fail;
                        fail.error = prepErr.isNotEmpty()
                                         ? prepErr
                                         : "IN B: Run Epoching on the IN B branch first (other EEG pipeline).";
                        rejectResultByNode[step.nodeId] = fail;
                        continue;
                    }
                }

                if (step.kind == JobRun::ChainKind::sourceEstimateLoreta)
                {
                    const auto* seNode = builderGraph_.findNode (step.nodeId);
                    if (seNode == nullptr || seNode->secondInputFromNodeId < 0)
                    {
                        BuilderRejectRunner::RunResult fail;
                        fail.error = "Connect IN A (Evoked) and IN B (Forward Model).";
                        rejectResultByNode[step.nodeId] = fail;
                        continue;
                    }

                    const int evokedId = seNode->inputFromNodeId;
                    const int forwardId = seNode->secondInputFromNodeId;
                    juce::File evokedFif;
                    const auto evIt = evokedSnapshotByNodeId.find (evokedId);
                    if (evIt != evokedSnapshotByNodeId.end())
                        evokedFif = evIt->second;
                    else
                    {
                        const int evRec = builderGraph_.recordingIndexUpstreamOfTool (evokedId);
                        evokedFif = BuilderRejectRunner::evokedSnapshotInCache (evRec, evokedId);
                    }

                    juce::File forwardFif;
                    if (const auto* fwdNode = builderGraph_.findNode (forwardId))
                    {
                        if (fwdNode->rejectForwardSolutionFifPath.isNotEmpty())
                            forwardFif = juce::File (fwdNode->rejectForwardSolutionFifPath);
                    }
                    if (! forwardFif.existsAsFile())
                    {
                        const int fwdRec = builderGraph_.recordingIndexUpstreamOfTool (forwardId);
                        forwardFif = BuilderRejectRunner::forwardSolutionInCache (fwdRec, forwardId);
                    }

                    juce::String prepErr;
                    if (! BuilderRejectRunner::prepareSourceEstimateInputs (
                            rejectWorkDir, evokedFif, forwardFif, prepErr))
                    {
                        BuilderRejectRunner::RunResult fail;
                        fail.error = prepErr.isNotEmpty() ? prepErr
                                                          : "IN A/IN B: Run Averaging and Forward Model first.";
                        rejectResultByNode[step.nodeId] = fail;
                        continue;
                    }
                }

                if (step.kind == JobRun::ChainKind::exportData)
                {
                    juce::String outPath;
                    if (auto* exportNode = builderGraph_.findNode (step.nodeId))
                        outPath = BuilderGraphExportData::outputPath (*exportNode);
                    if (outPath.isEmpty())
                    {
                        BuilderRejectRunner::RunResult fail;
                        fail.error = "Choose an output file path (Browse) before Run.";
                        rejectResultByNode[step.nodeId] = fail;
                        continue;
                    }
                }

                const auto* rejectNode = builderGraph_.findNode (step.nodeId);
                const auto runRes = rejectNode != nullptr
                                        ? BuilderRejectRunner::runRejectNode (
                                              builderGraph_, *rejectNode, rejectWorkDir, step.rejectScriptKind, rejectParamsToRun)
                                        : BuilderRejectRunner::runScript (
                                              rejectWorkDir, step.rejectScriptKind, rejectParamsToRun);
                rejectResultByNode[step.nodeId] = runRes;

                if (runRes.ok)
                {
                    if (step.kind == JobRun::ChainKind::epoching)
                    {
                        priorEpochingStepInRun = true;
                        BuilderGraphMl::syncMlNodesFromEpochsBundle (
                            builderGraph_, job.recordingIndex, rejectWorkDir);
                    }

                    if (step.kind == JobRun::ChainKind::autoReject)
                    {
                        const auto logPath = BuilderRejectRunner::persistRejectLog (
                            rejectWorkDir, job.recordingIndex, step.nodeId);
                        if (logPath.existsAsFile())
                            rejectLogPathByNode[step.nodeId] = logPath;
                    }
                    if (step.kind == JobRun::ChainKind::mneThreshold)
                    {
                        const auto monPath = BuilderRejectRunner::persistThresholdMonitor (
                            rejectWorkDir, job.recordingIndex, step.nodeId);
                        if (monPath.existsAsFile())
                            thresholdMonitorPathByNode[step.nodeId] = monPath;
                    }
                    if (step.kind == JobRun::ChainKind::averaging)
                    {
                        const auto monPath = BuilderRejectRunner::persistAveragingMonitor (
                            rejectWorkDir, job.recordingIndex, step.nodeId);
                        if (monPath.existsAsFile())
                            averagingMonitorPathByNode[step.nodeId] = monPath;
                        const auto evSnap = BuilderRejectRunner::persistEvokedSnapshot (
                            rejectWorkDir, job.recordingIndex, step.nodeId);
                        if (evSnap.existsAsFile())
                            evokedSnapshotByNodeId[step.nodeId] = evSnap;
                    }
                    if (step.kind == JobRun::ChainKind::channelMath)
                    {
                        const auto monPath = BuilderRejectRunner::persistChannelMathMonitor (
                            rejectWorkDir, job.recordingIndex, step.nodeId);
                        if (monPath.existsAsFile())
                            channelMathMonitorPathByNode[step.nodeId] = monPath;
                        const auto evSnap = BuilderRejectRunner::persistEvokedSnapshot (
                            rejectWorkDir, job.recordingIndex, step.nodeId);
                        if (evSnap.existsAsFile())
                            evokedSnapshotByNodeId[step.nodeId] = evSnap;
                    }
                    if (step.kind == JobRun::ChainKind::psdWelch)
                    {
                        const auto monPath = BuilderRejectRunner::persistPsdWelchMonitor (
                            rejectWorkDir, job.recordingIndex, step.nodeId);
                        if (monPath.existsAsFile())
                            psdWelchMonitorPathByNode[step.nodeId] = monPath;
                    }
                    if (step.kind == JobRun::ChainKind::morletTfr)
                    {
                        const auto monPath = BuilderRejectRunner::persistMorletTfrMonitor (
                            rejectWorkDir, job.recordingIndex, step.nodeId);
                        if (monPath.existsAsFile())
                            morletTfrMonitorPathByNode[step.nodeId] = monPath;
                    }
                    if (step.kind == JobRun::ChainKind::functionalConnectivity)
                    {
                        const auto monPath = BuilderRejectRunner::persistFunctionalConnectivityMonitor (
                            rejectWorkDir, job.recordingIndex, step.nodeId);
                        if (monPath.existsAsFile())
                            functionalConnectivityMonitorPathByNode[step.nodeId] = monPath;
                    }
                    if (step.kind == JobRun::ChainKind::resample)
                    {
                        const auto monPath = BuilderRejectRunner::persistResampleMonitor (
                            rejectWorkDir, job.recordingIndex, step.nodeId);
                        if (monPath.existsAsFile())
                            resampleMonitorPathByNode[step.nodeId] = monPath;
                    }
                    if (step.kind == JobRun::ChainKind::dropChannels)
                    {
                        const auto monPath = BuilderRejectRunner::persistDropChannelsMonitor (
                            rejectWorkDir, job.recordingIndex, step.nodeId);
                        if (monPath.existsAsFile())
                            dropChannelsMonitorPathByNode[step.nodeId] = monPath;
                    }
                    if (step.kind == JobRun::ChainKind::baselineCorrection)
                    {
                        const auto monPath = BuilderRejectRunner::persistBaselineCorrectionMonitor (
                            rejectWorkDir, job.recordingIndex, step.nodeId);
                        if (monPath.existsAsFile())
                            baselineCorrectionMonitorPathByNode[step.nodeId] = monPath;
                    }
                    if (step.kind == JobRun::ChainKind::forwardModel)
                    {
                        const auto monPath = BuilderRejectRunner::persistForwardModelMonitor (
                            rejectWorkDir, job.recordingIndex, step.nodeId);
                        if (monPath.existsAsFile())
                            forwardModelMonitorPathByNode[step.nodeId] = monPath;
                    }
                    if (step.kind == JobRun::ChainKind::sourceEstimateLoreta)
                    {
                        const auto monPath = BuilderRejectRunner::persistSourceEstimateMonitor (
                            rejectWorkDir, job.recordingIndex, step.nodeId);
                        if (monPath.existsAsFile())
                            sourceEstimateMonitorPathByNode[step.nodeId] = monPath;
                    }
                    if (step.kind == JobRun::ChainKind::concatenateEpochs)
                    {
                        const auto monPath = BuilderRejectRunner::persistConcatenateMonitor (
                            rejectWorkDir, job.recordingIndex, step.nodeId);
                        if (monPath.existsAsFile())
                            concatenateMonitorPathByNode[step.nodeId] = monPath;
                    }
                    if (step.kind == JobRun::ChainKind::clusterPermutation)
                    {
                        const auto monPath = BuilderRejectRunner::persistClusterPermutationMonitor (
                            rejectWorkDir, job.recordingIndex, step.nodeId);
                        if (monPath.existsAsFile())
                            clusterPermutationMonitorPathByNode[step.nodeId] = monPath;
                    }
                    if (step.kind == JobRun::ChainKind::exportData)
                    {
                        const auto monPath = BuilderRejectRunner::persistExportDataMonitor (
                            rejectWorkDir, job.recordingIndex, step.nodeId);
                        if (monPath.existsAsFile())
                            exportMonitorPathByNode[step.nodeId] = monPath;
                    }
                    if (step.kind == JobRun::ChainKind::manualInterpolation)
                    {
                        const auto monPath = BuilderRejectRunner::persistManualInterpolationMonitor (
                            rejectWorkDir, job.recordingIndex, step.nodeId);
                        if (monPath.existsAsFile())
                            manualInterpolationMonitorPathByNode[step.nodeId] = monPath;
                    }
                    if (step.kind == JobRun::ChainKind::basicStatsTtest)
                    {
                        const auto monPath = BuilderRejectRunner::persistBasicStatsMonitor (
                            rejectWorkDir, job.recordingIndex, step.nodeId);
                        if (monPath.existsAsFile())
                            basicStatsMonitorPathByNode[step.nodeId] = monPath;
                    }

                    if (BuilderRejectRunner::hasEpochsBundle (rejectWorkDir))
                    {
                        const auto snap = BuilderRejectRunner::persistEpochsSnapshot (
                            rejectWorkDir, job.recordingIndex, step.nodeId);
                        if (snap.existsAsFile())
                            epochsSnapshotByNodeId[step.nodeId] = snap;
                    }

                    if (step.kind != JobRun::ChainKind::averaging
                        && step.kind != JobRun::ChainKind::concatenateEpochs
                        && step.kind != JobRun::ChainKind::clusterPermutation
                        && step.kind != JobRun::ChainKind::baselineCorrection
                        && step.kind != JobRun::ChainKind::forwardModel
                        && step.kind != JobRun::ChainKind::sourceEstimateLoreta
                        && step.kind != JobRun::ChainKind::channelMath
                        && step.kind != JobRun::ChainKind::psdWelch
                        && step.kind != JobRun::ChainKind::morletTfr
                        && step.kind != JobRun::ChainKind::functionalConnectivity
                        && step.kind != JobRun::ChainKind::exportData
                        && step.kind != JobRun::ChainKind::manualInterpolation
                        && step.kind != JobRun::ChainKind::basicStatsTtest
                        && BuilderRejectRunner::readChannelsFromWorkDir (
                            rejectWorkDir, pipelineChannels, pipelineSampleRate))
                    {
                        pipelineChannelsDirty = true;
                        double newSr = pipelineSampleRate;
                        if (BuilderRejectRunner::readWorkDirSampleRate (rejectWorkDir, newSr))
                            pipelineSampleRate = newSr;
                        if (step.kind == JobRun::ChainKind::epoching
                            || step.kind == JobRun::ChainKind::autoReject
                            || step.kind == JobRun::ChainKind::mneThreshold
                            || step.kind == JobRun::ChainKind::resample
                            || step.kind == JobRun::ChainKind::dropChannels
                            || step.kind == JobRun::ChainKind::manualInterpolation)
                            rejectSnapshots[step.nodeId] = pipelineChannels;
                    }
                }
            }

            if (! job.postRejectTools.empty())
            {
                BuilderPipelineProcessor::Input in;
                in.originalChannels = pipelineChannels;
                in.sampleRate = pipelineSampleRate;
                in.psdReferenceChannelIndex = job.psdReferenceChannelIndex;
                in.tools = job.postRejectTools;
                in.markers = markersForPipeline;
                in.totalDurationSec = job.totalDurationSec;
                in.bandB2Mode = bandB2Mode;

                auto out = BuilderPipelineProcessor::process (in);
                if (! out.outputChannels.empty())
                {
                    pipelineChannels = std::move (out.outputChannels);
                    pipelineChannelsDirty = true;
                }
            }

            if (pipelineChannelsDirty || ! markersForPipeline.empty())
            {
                BuilderRecordingResult stored;
                if (pipelineChannelsDirty)
                {
                    stored.outputChannels = pipelineChannels;
                    if (job.eegNodeId >= 0)
                    {
                        stored.stages = buildMonitorStagesForEegChain (
                            builderGraph_,
                            job.eegNodeId,
                            job.originalChannels,
                            pipelineSampleRate,
                            rejectSnapshots);
                    }
                    if (! job.preRejectTools.empty())
                    {
                        BuilderPipelineProcessor::Input stagesIn;
                        stagesIn.originalChannels = job.originalChannels;
                        stagesIn.sampleRate = pipelineSampleRate;
                        stagesIn.psdReferenceChannelIndex = job.psdReferenceChannelIndex;
                        stagesIn.tools = job.preRejectTools;
                        stagesIn.markers = markersForPipeline;
                        stagesIn.totalDurationSec = job.totalDurationSec;
                        stagesIn.bandB2Mode = bandB2Mode;
                        auto staged = BuilderPipelineProcessor::process (stagesIn);
                        stored.fftDataDb = std::move (staged.fftDataDb);
                        stored.bandB2EpochFlags = std::move (staged.bandB2EpochFlags);
                    }
                }
                stored.pipelineMarkers = markersForPipeline;
                results[job.recordingIndex] = std::move (stored);
            }
        }

        juce::MessageManager::callAsync ([this, results, readEventsBannerByRec,
                                          eventMapperBannerByNode, eventMapperSanityBeforeByNode,
                                          latencyShifterBannerByNode, latencyShifterSanityBeforeByNode,
                                          behavioralLinkerBannerByNode, behavioralLinkerSanityBeforeByNode,
                                          rejectResultByNode, rejectLogPathByNode,
                                          thresholdMonitorPathByNode, averagingMonitorPathByNode,
                                          channelMathMonitorPathByNode,
                                          psdWelchMonitorPathByNode,
                                          morletTfrMonitorPathByNode,
                                          resampleMonitorPathByNode,
                                          dropChannelsMonitorPathByNode,
                                          baselineCorrectionMonitorPathByNode,
                                          forwardModelMonitorPathByNode,
                                          sourceEstimateMonitorPathByNode,
                                          concatenateMonitorPathByNode,
                                          clusterPermutationMonitorPathByNode,
                                          exportMonitorPathByNode,
                                          manualInterpolationMonitorPathByNode,
                                          basicStatsMonitorPathByNode,
                                          functionalConnectivityMonitorPathByNode,
                                          generation, mlRecordingIndices]()
        {
            if (generation != builderProcessingGeneration_)
                return;

            for (const auto& node : builderGraph_.getNodes())
            {
                if (BuilderGraph::isEventsReadToolNode (node))
                {
                    const int upstreamRec = builderGraph_.recordingIndexUpstreamOfTool (node.id);
                    const auto it = readEventsBannerByRec.find (upstreamRec);
                    if (it != readEventsBannerByRec.end())
                        if (auto* n = builderGraph_.findNode (node.id))
                            BuilderGraphEvents::setImportSuccess (*n, it->second);
                }
                else if (BuilderGraph::isEventMapperToolNode (node))
                {
                    const auto beforeIt = eventMapperSanityBeforeByNode.find (node.id);
                    if (beforeIt != eventMapperSanityBeforeByNode.end())
                        if (auto* n = builderGraph_.findNode (node.id))
                            BuilderGraphEventMapper::setSanityBeforeMarkers (*n, beforeIt->second);

                    const auto it = eventMapperBannerByNode.find (node.id);
                    if (it != eventMapperBannerByNode.end())
                        if (auto* n = builderGraph_.findNode (node.id))
                            BuilderGraphEventMapper::setLastMappedCount (*n, it->second);
                }
                else if (BuilderGraph::isLatencyShifterToolNode (node))
                {
                    const auto beforeIt = latencyShifterSanityBeforeByNode.find (node.id);
                    if (beforeIt != latencyShifterSanityBeforeByNode.end())
                        if (auto* n = builderGraph_.findNode (node.id))
                            BuilderGraphLatencyShifter::setSanityBeforeMarkers (*n, beforeIt->second);

                    const auto it = latencyShifterBannerByNode.find (node.id);
                    if (it != latencyShifterBannerByNode.end())
                        if (auto* n = builderGraph_.findNode (node.id))
                            BuilderGraphLatencyShifter::setLastShiftedCount (*n, it->second);
                }
                else if (BuilderGraph::isBehavioralLinkerToolNode (node))
                {
                    const auto beforeIt = behavioralLinkerSanityBeforeByNode.find (node.id);
                    if (beforeIt != behavioralLinkerSanityBeforeByNode.end())
                        if (auto* n = builderGraph_.findNode (node.id))
                            BuilderGraphBehavioralLinker::setSanityBeforeMarkers (*n, beforeIt->second);

                    const auto it = behavioralLinkerBannerByNode.find (node.id);
                    if (it != behavioralLinkerBannerByNode.end())
                        if (auto* n = builderGraph_.findNode (node.id))
                            BuilderGraphBehavioralLinker::setLastCreatedCount (*n, it->second);
                }
                else if (BuilderGraphReject::isRejectPipelineToolNode (node))
                {
                    const auto it = rejectResultByNode.find (node.id);
                    if (it == rejectResultByNode.end())
                        continue;
                    if (auto* n = builderGraph_.findNode (node.id))
                    {
                        if (it->second.ok)
                        {
                            if (BuilderGraphAveraging::isAveragingToolNode (*n))
                            {
                                BuilderGraphAveraging::setRunStatus (
                                    *n, it->second.epochsBefore, it->second.epochsAfter, it->second.message);
                                const auto avgIt = averagingMonitorPathByNode.find (node.id);
                                if (avgIt != averagingMonitorPathByNode.end())
                                {
                                    const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
                                    const auto png = BuilderRejectRunner::averagingJointPngInCache (recIdx, node.id);
                                    BuilderGraphAveraging::setAveragingMonitorPath (*n, avgIt->second, png);
                                }
                            }
                            else if (BuilderGraphChannelMath::isChannelMathToolNode (*n))
                            {
                                BuilderGraphChannelMath::setRunStatus (
                                    *n, it->second.epochsBefore, it->second.epochsAfter, it->second.message);
                                const auto cmIt = channelMathMonitorPathByNode.find (node.id);
                                if (cmIt != channelMathMonitorPathByNode.end())
                                {
                                    const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
                                    const auto png = BuilderRejectRunner::channelMathJointPngInCache (recIdx, node.id);
                                    BuilderGraphChannelMath::setChannelMathMonitorPath (*n, cmIt->second, png);
                                }
                            }
                            else if (BuilderGraphPsdWelch::isPsdWelchToolNode (*n))
                            {
                                BuilderGraphPsdWelch::setRunStatus (
                                    *n, it->second.epochsBefore, it->second.epochsAfter, it->second.message);
                                const auto pwIt = psdWelchMonitorPathByNode.find (node.id);
                                if (pwIt != psdWelchMonitorPathByNode.end())
                                {
                                    const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
                                    const auto png = BuilderRejectRunner::psdWelchPlotPngInCache (recIdx, node.id);
                                    BuilderGraphPsdWelch::setPsdWelchMonitorPath (*n, pwIt->second, png);
                                }
                            }
                            else if (BuilderGraphMorletTfr::isMorletTfrToolNode (*n))
                            {
                                BuilderGraphMorletTfr::setRunStatus (
                                    *n, it->second.epochsBefore, it->second.epochsAfter, it->second.message);
                                const auto mtIt = morletTfrMonitorPathByNode.find (node.id);
                                if (mtIt != morletTfrMonitorPathByNode.end())
                                {
                                    const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
                                    const auto png = BuilderRejectRunner::morletTfrHeatmapPngInCache (recIdx, node.id);
                                    BuilderGraphMorletTfr::setMorletTfrMonitorPath (*n, mtIt->second, png);
                                }
                            }
                            else if (BuilderGraphFunctionalConnectivity::isFunctionalConnectivityToolNode (*n))
                            {
                                BuilderGraphFunctionalConnectivity::setRunStatus (
                                    *n, it->second.epochsBefore, it->second.epochsAfter, it->second.message);
                                const auto fcIt = functionalConnectivityMonitorPathByNode.find (node.id);
                                if (fcIt != functionalConnectivityMonitorPathByNode.end())
                                {
                                    const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
                                    const auto heat = BuilderRejectRunner::functionalConnectivityHeatmapPngInCache (recIdx, node.id);
                                    const auto chord = BuilderRejectRunner::functionalConnectivityChordPngInCache (recIdx, node.id);
                                    BuilderGraphFunctionalConnectivity::setFunctionalConnectivityMonitorPath (
                                        *n, fcIt->second, heat, chord);
                                }
                            }
                            else if (BuilderGraphResample::isResampleToolNode (*n))
                            {
                                BuilderGraphResample::setRunStatus (
                                    *n, it->second.epochsBefore, it->second.epochsAfter, it->second.message);
                                const auto rsIt = resampleMonitorPathByNode.find (node.id);
                                if (rsIt != resampleMonitorPathByNode.end())
                                {
                                    const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
                                    const auto png = BuilderRejectRunner::resampleSummaryPngInCache (recIdx, node.id);
                                    BuilderGraphResample::setResampleMonitorPath (*n, rsIt->second, png);
                                }
                            }
                            else if (BuilderGraphDropChannels::isDropChannelsToolNode (*n))
                            {
                                BuilderGraphDropChannels::setRunStatus (
                                    *n, it->second.epochsBefore, it->second.epochsAfter, it->second.message);
                                const auto dcIt = dropChannelsMonitorPathByNode.find (node.id);
                                if (dcIt != dropChannelsMonitorPathByNode.end())
                                {
                                    const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
                                    const auto png = BuilderRejectRunner::dropChannelsSummaryPngInCache (recIdx, node.id);
                                    BuilderGraphDropChannels::setDropChannelsMonitorPath (*n, dcIt->second, png);
                                }
                            }
                            else if (BuilderGraphBaseline::isBaselineCorrectionToolNode (*n))
                            {
                                BuilderGraphBaseline::setRunStatus (
                                    *n, it->second.epochsBefore, it->second.epochsAfter, it->second.message);
                                const auto blIt = baselineCorrectionMonitorPathByNode.find (node.id);
                                if (blIt != baselineCorrectionMonitorPathByNode.end())
                                {
                                    const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
                                    const auto png = BuilderRejectRunner::baselineCorrectionSummaryPngInCache (recIdx, node.id);
                                    BuilderGraphBaseline::setBaselineCorrectionMonitorPath (*n, blIt->second, png);
                                }
                            }
                            else if (BuilderGraphForwardModel::isForwardModelToolNode (*n))
                            {
                                BuilderGraphForwardModel::setRunStatus (
                                    *n, it->second.epochsBefore, it->second.epochsAfter, it->second.message);
                                const auto fmIt = forwardModelMonitorPathByNode.find (node.id);
                                if (fmIt != forwardModelMonitorPathByNode.end())
                                {
                                    const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
                                    const auto png = BuilderRejectRunner::forwardModelSummaryPngInCache (recIdx, node.id);
                                    const auto fwd = BuilderRejectRunner::forwardSolutionInCache (recIdx, node.id);
                                    BuilderGraphForwardModel::setForwardModelMonitorPath (*n, fmIt->second, png, fwd);
                                }
                            }
                            else if (BuilderGraphSourceEstimate::isSourceEstimateToolNode (*n))
                            {
                                BuilderGraphSourceEstimate::setRunStatus (
                                    *n, it->second.epochsBefore, it->second.epochsAfter, it->second.message);
                                const auto seIt = sourceEstimateMonitorPathByNode.find (node.id);
                                if (seIt != sourceEstimateMonitorPathByNode.end())
                                {
                                    const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
                                    const auto png = BuilderRejectRunner::sourceEstimateBrainPngInCache (recIdx, node.id);
                                    const auto stc = BuilderRejectRunner::sourceEstimateStcLhInCache (recIdx, node.id);
                                    BuilderGraphSourceEstimate::setSourceEstimateMonitorPath (*n, seIt->second, png, stc);
                                }
                            }
                            else if (BuilderGraphConcatenate::isConcatenateEpochsToolNode (*n))
                            {
                                BuilderGraphConcatenate::setRunStatus (
                                    *n, it->second.epochsBefore, it->second.epochsAfter, it->second.message);
                                const auto catIt = concatenateMonitorPathByNode.find (node.id);
                                if (catIt != concatenateMonitorPathByNode.end())
                                {
                                    const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
                                    const auto png = BuilderRejectRunner::concatenateSummaryPngInCache (recIdx, node.id);
                                    BuilderGraphConcatenate::setConcatenateMonitorPath (*n, catIt->second, png);
                                }
                            }
                            else if (BuilderGraphClusterPermutation::isClusterPermutationToolNode (*n))
                            {
                                BuilderGraphClusterPermutation::setRunStatus (
                                    *n, it->second.epochsBefore, it->second.epochsAfter, it->second.message);
                                const auto cpIt = clusterPermutationMonitorPathByNode.find (node.id);
                                if (cpIt != clusterPermutationMonitorPathByNode.end())
                                    BuilderGraphClusterPermutation::setClusterPermutationMonitorPath (*n, cpIt->second);
                            }
                            else if (BuilderGraphExportData::isExportDataToolNode (*n))
                            {
                                juce::String banner = it->second.message;
                                if (banner.isEmpty())
                                    banner = "File exported successfully";
                                BuilderGraphExportData::setRunStatus (*n, banner);
                                const auto exIt = exportMonitorPathByNode.find (node.id);
                                if (exIt != exportMonitorPathByNode.end())
                                    BuilderGraphExportData::setExportMonitorPath (*n, exIt->second);
                            }
                            else if (BuilderGraphManualInterpolation::isManualInterpolationToolNode (*n))
                            {
                                BuilderGraphManualInterpolation::setRunStatus (
                                    *n, it->second.epochsBefore, it->second.epochsAfter, it->second.message);
                                const auto miIt = manualInterpolationMonitorPathByNode.find (node.id);
                                if (miIt != manualInterpolationMonitorPathByNode.end())
                                {
                                    const int recIdx = builderGraph_.recordingIndexUpstreamOfTool (node.id);
                                    const auto png = BuilderRejectRunner::manualInterpolationTopoPngInCache (recIdx, node.id);
                                    BuilderGraphManualInterpolation::setManualInterpolationMonitorPath (*n, miIt->second, png);
                                }
                            }
                            else if (BuilderGraphBasicStats::isBasicStatsTtestToolNode (*n))
                            {
                                BuilderGraphBasicStats::setRunStatus (
                                    *n, it->second.epochsBefore, it->second.epochsAfter, it->second.message);
                                const auto bsIt = basicStatsMonitorPathByNode.find (node.id);
                                if (bsIt != basicStatsMonitorPathByNode.end())
                                    BuilderGraphBasicStats::setBasicStatsMonitorPath (*n, bsIt->second);
                            }
                            else
                            {
                                BuilderGraphReject::setRunStatus (
                                    *n, it->second.epochsBefore, it->second.epochsAfter, it->second.message);
                                const auto logIt = rejectLogPathByNode.find (node.id);
                                if (logIt != rejectLogPathByNode.end())
                                    BuilderGraphReject::setRejectLogPath (*n, logIt->second);
                                const auto monIt = thresholdMonitorPathByNode.find (node.id);
                                if (monIt != thresholdMonitorPathByNode.end())
                                    BuilderGraphReject::setThresholdMonitorPath (*n, monIt->second);
                            }
                        }
                        else if (BuilderGraphAveraging::isAveragingToolNode (*n))
                            BuilderGraphAveraging::setRunError (*n, it->second.error);
                        else if (BuilderGraphChannelMath::isChannelMathToolNode (*n))
                            BuilderGraphChannelMath::setRunError (*n, it->second.error);
                        else if (BuilderGraphPsdWelch::isPsdWelchToolNode (*n))
                            BuilderGraphPsdWelch::setRunError (*n, it->second.error);
                        else if (BuilderGraphMorletTfr::isMorletTfrToolNode (*n))
                            BuilderGraphMorletTfr::setRunError (*n, it->second.error);
                        else if (BuilderGraphFunctionalConnectivity::isFunctionalConnectivityToolNode (*n))
                            BuilderGraphFunctionalConnectivity::setRunError (*n, it->second.error);
                        else if (BuilderGraphResample::isResampleToolNode (*n))
                            BuilderGraphResample::setRunError (*n, it->second.error);
                        else if (BuilderGraphDropChannels::isDropChannelsToolNode (*n))
                            BuilderGraphDropChannels::setRunError (*n, it->second.error);
                        else if (BuilderGraphBaseline::isBaselineCorrectionToolNode (*n))
                            BuilderGraphBaseline::setRunError (*n, it->second.error);
                        else if (BuilderGraphForwardModel::isForwardModelToolNode (*n))
                            BuilderGraphForwardModel::setRunError (*n, it->second.error);
                        else if (BuilderGraphSourceEstimate::isSourceEstimateToolNode (*n))
                            BuilderGraphSourceEstimate::setRunError (*n, it->second.error);
                        else if (BuilderGraphConcatenate::isConcatenateEpochsToolNode (*n))
                            BuilderGraphConcatenate::setRunError (*n, it->second.error);
                        else if (BuilderGraphClusterPermutation::isClusterPermutationToolNode (*n))
                            BuilderGraphClusterPermutation::setRunError (*n, it->second.error);
                        else if (BuilderGraphExportData::isExportDataToolNode (*n))
                            BuilderGraphExportData::setRunError (*n, it->second.error);
                        else if (BuilderGraphManualInterpolation::isManualInterpolationToolNode (*n))
                            BuilderGraphManualInterpolation::setRunError (*n, it->second.error);
                        else if (BuilderGraphBasicStats::isBasicStatsTtestToolNode (*n))
                            BuilderGraphBasicStats::setRunError (*n, it->second.error);
                        else
                            BuilderGraphReject::setRunError (*n, it->second.error);
                    }
                }
            }

            for (auto& kv : results)
            {
                auto& dest = builderResultsByRec_[kv.first];
                if (! kv.second.outputChannels.empty())
                    dest = std::move (kv.second);
                else
                    dest.pipelineMarkers = std::move (kv.second.pipelineMarkers);
            }

            updateDatasetBatchSummariesFromResults();

            if (generation == builderProcessingGeneration_)
            {
                appendBuilderConsole ("\n--- ML / DL pipeline (after signal chain) ---\n");
                runBuilderMlAfterSignalChain (mlRecordingIndices);
            }

            juce::MessageManager::callAsync ([this, generation]()
            {
                finishBuilderPipelineRun (generation);
            });
        });

        return juce::ThreadPoolJob::jobHasFinished;
    }));
}

void MainComponent::runBackgroundProcessing()
{
    if (isBuilderTabActive() || builderProcessingInProgress)
    {
        backgroundProcessingDeferred_ = true;
        return;
    }

    if (processingInProgress)
    {
        updatePending = true;
        return;
    }

    auto now = juce::Time::getMillisecondCounter();
    if (now - lastUpdateTime < 50)
    {
        updatePending = true;
        return;
    }

    if (selectedRecordingIdx < 0 || selectedRecordingIdx >= (int)recordings.size())
        return;

    processingInProgress = true;
    updatePending = false;
    lastUpdateTime = now;

    auto* recPtr = recordings[selectedRecordingIdx].get();
    int recIdxForStages = selectedRecordingIdx;
    std::vector<Recording::ToolInstance> tools;
    std::vector<int> order = getEffectiveToolOrder (selectedRecordingIdx);
    for (int idx : order)
        if (idx >= 0 && idx < (int) recPtr->appliedTools.size())
        {
            const auto& t = recPtr->appliedTools[(size_t) idx];
            const bool visualBypass = [&]() -> bool
            {
                auto it = toolVisualBypassByRecAndTool_.find ({ selectedRecordingIdx, idx });
                return it != toolVisualBypassByRecAndTool_.end() && it->second;
            }();
            if (visualBypass && t.name.equalsIgnoreCase ("RE-REF"))
                continue;
            tools.push_back (t);
        }
    auto sampleRate = recPtr->sampleRate;
    auto originalChannels = recPtr->originalChannels;
    const auto bandB2Mode = bandB2ThresholdMode_;

    threadPool.addJob (std::function<juce::ThreadPoolJob::JobStatus()> ([this, recPtr, recIdxForStages, tools, sampleRate,
                                                                        originalChannels, bandB2Mode]()
                                                                        -> juce::ThreadPoolJob::JobStatus
    {
        if (originalChannels.empty()) return juce::ThreadPoolJob::jobHasFinished;

        int numChannels = (int)originalChannels.size();
        std::vector<Recording::Channel> processedChannels = originalChannels;
        std::vector<std::vector<Recording::Channel>> stages;

        // 1. Filtrage + construction des étapes intermédiaires (signal après chaque outil)
        for (int k = 0; k < (int)tools.size(); ++k)
        {
            std::vector<Recording::ToolInstance> subset(tools.begin(), tools.begin() + k + 1);
            auto stageChannels = originalChannels;
            SignalProcessor::processChannelsInPlace(stageChannels, sampleRate, subset);
            stages.push_back(std::move(stageChannels));
        }

        // 2. Dernier état = sortie complète (pour recPtr->channels)
        processedChannels = originalChannels;
        SignalProcessor::processChannelsInPlace(processedChannels, sampleRate, tools);

        // 2b. Calcul des flags de dépassement de threshold pour les bandes B2
        std::vector<Recording::BandB2EpochThresholdFlags> bandB2Flags;
        int epochSize = 0;
        int numEpochs = 0;
        if (sampleRate > 0.0)
        {
            const float epochDurationSeconds = 5.0f;
            epochSize = (int)std::round(sampleRate * epochDurationSeconds);

            if (epochSize > 0 && !processedChannels.empty() && !processedChannels[0].samples.empty())
            {
                const int totalSamples = (int)processedChannels[0].samples.size();
                numEpochs = totalSamples / epochSize;

                if (numEpochs > 0)
                {
                    for (int toolIdx = 0; toolIdx < (int)recPtr->appliedTools.size(); ++toolIdx)
                    {
                        const auto& t = recPtr->appliedTools[(size_t)toolIdx];
                        if (!t.name.equalsIgnoreCase("BAND B2"))
                            continue;
                        if (!(t.freqLow > 0.0f && t.freqHigh > t.freqLow))
                            continue;

                        Recording::BandB2EpochThresholdFlags flags;
                        flags.toolIndex = toolIdx;
                        flags.freqLow = t.freqLow;
                        flags.freqHigh = t.freqHigh;
                        flags.thresholdDb = t.thresholdDb;
                        flags.epochDurationSeconds = epochDurationSeconds;
                        flags.epochsAboveThreshold.assign((size_t)numEpochs, false);

                        for (int e = 0; e < numEpochs; ++e)
                        {
                            const int startSample = e * epochSize;
                            const int endSample = startSample + epochSize;

                            float bandPowerSum = 0.0f;
                            int bandBinsTotal = 0;

                for (int ch = 0; ch < numChannels; ++ch)
                            {
                                // Skip channels marked Bad / excluded entirely.
                                if (originalChannels[ch].excluded)
                                    continue;
                                // Pour la détection de dépassement de threshold, on calcule la puissance de bande
                                // sur le signal brut (même référentiel que fftDataDb / threshold en REL), pas sur le
                                // signal déjà filtré par tous les outils.
                                const auto& samples = originalChannels[ch].samples;
                                if (endSample > (int)samples.size())
                                    break;

                                std::vector<float> windowSamples(samples.begin() + startSample, samples.begin() + endSample);
                                auto spec = SignalProcessor::calculateFFT(windowSamples, sampleRate, epochSize);
                                if (spec.empty())
                                    continue;

                                const int n = (int)spec.size() * 2;
                                for (int bin = 0; bin < (int)spec.size(); ++bin)
                                {
                                    const float f = (float)bin * (float)sampleRate / (float)n;
                                    if (f >= flags.freqLow && f <= flags.freqHigh)
                                    {
                                        bandPowerSum += spec[(size_t)bin];
                                        ++bandBinsTotal;
                                    }
                                }
                            }

                            if (bandBinsTotal > 0)
                            {
                                const float avgBandPower = bandPowerSum / (float)bandBinsTotal;
                                if (avgBandPower > flags.thresholdDb)
                                    flags.epochsAboveThreshold[(size_t)e] = true;
                            }
                        }

                        bandB2Flags.push_back(std::move(flags));
                    }
                }
            }

            // REJECT ou INTERPOLATE : remplacer les époques où au moins une bande B2 dépasse le threshold
            if ((bandB2Mode == Recording::BandB2ThresholdMode::Reject || bandB2Mode == Recording::BandB2ThresholdMode::Interpolate)
                && !bandB2Flags.empty() && epochSize > 0 && numEpochs > 0)
            {
                std::vector<bool> epochAnyAbove((size_t)numEpochs, false);
                for (const auto& f : bandB2Flags)
                    for (int e = 0; e < numEpochs; ++e)
                        if (f.epochsAboveThreshold[(size_t)e])
                            epochAnyAbove[(size_t)e] = true;

                if (bandB2Mode == Recording::BandB2ThresholdMode::Reject)
                {
                    std::vector<Recording::ToolInstance> toolsWithoutB2;
                    for (const auto& t : tools)
                        if (!t.name.equalsIgnoreCase("BAND B2"))
                            toolsWithoutB2.push_back(t);
                    std::vector<Recording::Channel> processedWithoutB2 = originalChannels;
                    for (int i = 0; i < numChannels; ++i)
                        processedWithoutB2[i].samples = SignalProcessor::processChannel(originalChannels[i].samples, sampleRate, toolsWithoutB2);

                    for (int e = 0; e < numEpochs; ++e)
                    {
                        if (!epochAnyAbove[(size_t)e]) continue;
                        const int start = e * epochSize;
                        const int end = start + epochSize;
                        for (int ch = 0; ch < numChannels; ++ch)
                        {
                            const auto& src = processedWithoutB2[ch].samples;
                            auto& dst = processedChannels[ch].samples;
                            for (int j = start; j < end && j < (int)src.size() && j < (int)dst.size(); ++j)
                                dst[(size_t)j] = src[(size_t)j];
                        }
                    }
                }
                else if (bandB2Mode == Recording::BandB2ThresholdMode::Interpolate)
                {
                    for (int ch = 0; ch < numChannels; ++ch)
                    {
                        auto& smp = processedChannels[ch].samples;
                        const int totalSamples = (int)smp.size();
                        for (int e = 0; e < numEpochs; ++e)
                        {
                            if (!epochAnyAbove[(size_t)e]) continue;
                            const int start = e * epochSize;
                            const int end = std::min(start + epochSize, totalSamples);
                            if (start >= end) continue;

                            int prevValid = -1;
                            for (int e0 = e - 1; e0 >= 0; --e0)
                                if (!epochAnyAbove[(size_t)e0]) { prevValid = e0; break; }
                            int nextValid = -1;
                            for (int e1 = e + 1; e1 < numEpochs; ++e1)
                                if (!epochAnyAbove[(size_t)e1]) { nextValid = e1; break; }

                            const int prevEnd = (prevValid >= 0) ? (prevValid + 1) * epochSize : start;
                            const int nextStart = (nextValid >= 0) ? nextValid * epochSize : end;
                            const int prevSampleIdx = prevEnd - 1;
                            const int nextSampleIdx = nextStart;

                            if (prevValid >= 0 && nextValid >= 0 && prevSampleIdx >= 0 && nextSampleIdx < totalSamples)
                            {
                                const float vPrev = smp[(size_t)prevSampleIdx];
                                const float vNext = smp[(size_t)nextSampleIdx];
                                for (int s = start; s < end; ++s)
                                {
                                    const float t = (end - start) > 1 ? (float)(s - start) / (float)(end - start - 1) : 0.0f;
                                    smp[(size_t)s] = (1.0f - t) * vPrev + t * vNext;
                                }
                            }
                            else if (nextValid >= 0 && nextSampleIdx < totalSamples)
                            {
                                const float v = smp[(size_t)nextSampleIdx];
                                for (int s = start; s < end; ++s)
                                    smp[(size_t)s] = v;
                            }
                            else if (prevValid >= 0 && prevSampleIdx >= 0)
                            {
                                const float v = smp[(size_t)prevSampleIdx];
                                for (int s = start; s < end; ++s)
                                    smp[(size_t)s] = v;
                            }
                        }
                    }
                }
            }
        }

        // 3. Spectre filtré (canal ref PSD si défini)
        int fftSize = 4096;
        std::vector<float> avgFilteredSpectrum;
        const int refIdx = recPtr->psdReferenceChannelIndex;
        if (refIdx >= 0 && refIdx < (int)processedChannels.size())
        {
            avgFilteredSpectrum = SignalProcessor::calculateFFT(processedChannels[(size_t)refIdx].samples, sampleRate, fftSize);
        }
        else
        {
            for (int i = 0; i < numChannels; ++i)
            {
                auto spec = SignalProcessor::calculateFFT(processedChannels[(size_t)i].samples, sampleRate, fftSize);
                if (i == 0) avgFilteredSpectrum = spec;
                else { for (size_t f = 0; f < spec.size() && f < avgFilteredSpectrum.size(); ++f) avgFilteredSpectrum[f] += spec[f]; }
            }
            if (numChannels > 1 && !avgFilteredSpectrum.empty()) {
                for (auto& s : avgFilteredSpectrum) s /= (float)numChannels;
            }
        }

        // 4. Mise à jour UI (dont étapes pour les crates)
        juce::MessageManager::callAsync ([this, recPtr, recIdxForStages, processedChannels, avgFilteredSpectrum, stages,
                                          bandB2Flags]()
        {
            if (selectedRecordingIdx >= 0 && recordings[selectedRecordingIdx].get() == recPtr)
            {
                recPtr->channels = processedChannels;
                recPtr->fftDataDb = avgFilteredSpectrum;
                pipelineStagesByRec_[recIdxForStages] = stages;
                recPtr->bandB2EpochFlags = bandB2Flags;

                visualizer.updateChannelsOnly(recPtr->channels);
                
                for (auto* win : filterWindows)
                {
                    if (auto* content = dynamic_cast<FilterParametersWindow::ContentComponent*>(win->getContentComponent()))
                    {
                        content->updateActualSpectrum(recPtr->fftFreqs, recPtr->fftDataDb, recPtr->originalFftDataDb);
                    }
                }

                // Update all open BandB1Windows with current PSD IN / OUT
                for (auto* win : bandB1Windows)
                {
                    if (auto* content = dynamic_cast<BandB1Window::ContentComponent*>(win->getContentComponent()))
                    {
                        if (!recPtr->fftFreqs.empty() && !recPtr->originalFftDataDb.empty())
                            content->setPsdIn(recPtr->fftFreqs, recPtr->originalFftDataDb);
                        if (!recPtr->fftFreqs.empty() && !recPtr->fftDataDb.empty())
                            content->setPsdOut(recPtr->fftFreqs, recPtr->fftDataDb);
                        updateBandB2ZScorePsd(recPtr, content);
                    }
                }
                repaintBothHomeCanvases();
            }

            processingInProgress = false;
            if (updatePending)
                runBackgroundProcessing();
            else
                scheduleDeferredBackgroundProcessing();
        });

        return juce::ThreadPoolJob::jobHasFinished;
    }));
}

