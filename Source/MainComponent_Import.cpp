#include "MainComponent.h"
#include "MainComponentFileImport.h"
#include "RunScheduler.h"
#include "DebugLog.h"
#include "Import/EegImportFacade.h"
#include "Tools/HDF5Serializer.h"
#include "Tools/PresetManager.h"
#include "Tools/EventsImporter.h"
#include "MontageResolver.h"
#include "BuilderRejectRunner.h"
#include "BuilderGraphMl.h"
#include "BuilderGraphPersistence.h"
#include "UserCardCreator.h"
#include "CardGraphSync.h"
#include "BuilderGraphDataset.h"
#include "BuilderMlRunner.h"
#include "SignalStudioPython.h"
#include "Utf8Literal.h"
#include <algorithm>
#include <functional>
#include <set>

namespace
{
bool isImportableDirectoryFileEntry (const juce::File& f)
{
    if (! f.existsAsFile())
        return false;

    juce::String ext = f.getFileExtension().toLowerCase();
    ext = normalizeBrainVisionExtensionFromFileName (f, ext);

    if (ext == ".eeg" || ext == ".vmrk" || ext == ".dat")
        return false;

    const bool byExt = isAcceptedSignalFileForFolderScan (ext);
    const bool byName = f.getFileName().endsWithIgnoreCase (".vhdr")
                        || f.getFileName().endsWithIgnoreCase (".vhdr.txt");
    return byExt || byName;
}

std::vector<juce::File> collectImportableFilesInDirectory (const juce::File& directory)
{
    juce::Array<juce::File> found;
    directory.findChildFiles (found, juce::File::findFiles, false);

    std::vector<juce::File> files;
    files.reserve ((size_t) found.size());
    for (int i = 0; i < found.size(); ++i)
    {
        const juce::File f (found[i]);
        if (isImportableDirectoryFileEntry (f))
            files.push_back (f);
    }

    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b)
    {
        return a.getFullPathName().compareIgnoreCase (b.getFullPathName()) < 0;
    });
    return files;
}

std::vector<juce::File> collectImmediateSubdirectories (const juce::File& directory)
{
    juce::Array<juce::File> found;
    directory.findChildFiles (found, juce::File::findDirectories, false);

    std::vector<juce::File> dirs;
    dirs.reserve ((size_t) found.size());
    for (int i = 0; i < found.size(); ++i)
        dirs.push_back (found[i]);

    std::sort (dirs.begin(), dirs.end(), [] (const juce::File& a, const juce::File& b)
    {
        return a.getFullPathName().compareIgnoreCase (b.getFullPathName()) < 0;
    });
    return dirs;
}

int countImportableFilesInDirectoryTree (const juce::File& directory)
{
    if (! directory.isDirectory())
        return 0;

    int count = (int) collectImportableFilesInDirectory (directory).size();
    for (const auto& sub : collectImmediateSubdirectories (directory))
        count += countImportableFilesInDirectoryTree (sub);
    return count;
}
} // namespace

void MainComponent::deleteRecording(int index)
{
    if (index >= 0 && index < (int)recordings.size()) {
        bool wasSelected = (index == selectedRecordingIdx);
        toolInputSourceByRecording_.erase(index);
        std::map<int, std::vector<int>> newSrc;
        for (const auto& kv : toolInputSourceByRecording_) {
            if (kv.first < index) newSrc[kv.first] = kv.second;
            else if (kv.first > index) newSrc[kv.first - 1] = kv.second;
        }
        toolInputSourceByRecording_ = std::move(newSrc);
        recordings.erase(recordings.begin() + index);
        
        if (recordings.empty()) {
            selectedRecordingIdx = -1;
            visualizer.clearData();
            updateStatus("ALL FILES UNLOADED");
        } else if (wasSelected) {
            selectRecording(juce::jmax(0, index - 1));
        } else if (index < selectedRecordingIdx) {
            selectedRecordingIdx--;
        }
        
        builderGraph_.remapRecordingIndexAfterDelete (index);
        {
            std::map<int, BuilderRecordingResult> remapped;
            for (auto& kv : builderResultsByRec_)
            {
                if (kv.first < index)
                    remapped[kv.first] = std::move (kv.second);
                else if (kv.first > index)
                    remapped[kv.first - 1] = std::move (kv.second);
            }
            builderResultsByRec_ = std::move (remapped);
        }

        processingStrip.updateFileSelector();
        processingStrip.refreshFromCurrentRecording();
        refreshFilesSidebar();
        repaintBothHomeCanvases();
        if (isBuilderTabActive())
            builderCanvas.repaint();
        resized();
    }
}

void MainComponent::applyRecordingPermutation(const std::vector<int>& perm)
{
    const int n = (int) recordings.size();
    if ((int) perm.size() != n || n == 0)
        return;
    std::vector<bool> seen((size_t) n, false);
    for (int p : perm)
    {
        if (p < 0 || p >= n || seen[(size_t) p])
            return;
        seen[(size_t) p] = true;
    }

    std::vector<int> oldToNew(n);
    for (int ni = 0; ni < n; ++ni)
        oldToNew[(size_t) perm[(size_t) ni]] = ni;

    std::vector<std::unique_ptr<Recording>> newRecs((size_t) n);
    for (int ni = 0; ni < n; ++ni)
        newRecs[(size_t) ni] = std::move(recordings[(size_t) perm[(size_t) ni]]);
    recordings = std::move(newRecs);

    {
        std::map<std::pair<int, int>, juce::Point<int>> m;
        for (auto& kv : toolPositionsOnCanvas)
            m[{ oldToNew[(size_t) kv.first.first], kv.first.second }] = kv.second;
        toolPositionsOnCanvas = std::move(m);
    }
    {
        std::map<int, std::vector<int>> m;
        for (auto& kv : toolInputSourceByRecording_)
            m[oldToNew[(size_t) kv.first]] = std::move(kv.second);
        toolInputSourceByRecording_ = std::move(m);
    }
    {
        std::map<std::pair<int, int>, double> m;
        for (auto& kv : connectionTimeByRecAndTool_)
            m[{ oldToNew[(size_t) kv.first.first], kv.first.second }] = kv.second;
        connectionTimeByRecAndTool_ = std::move(m);
    }
    {
        std::map<int, std::vector<std::vector<Recording::Channel>>> m;
        for (auto& kv : pipelineStagesByRec_)
            m[oldToNew[(size_t) kv.first]] = std::move(kv.second);
        pipelineStagesByRec_ = std::move(m);
    }
    {
        std::map<int, BuilderRecordingResult> m;
        for (auto& kv : builderResultsByRec_)
            m[oldToNew[(size_t) kv.first]] = std::move (kv.second);
        builderResultsByRec_ = std::move (m);
    }
    {
        std::map<std::pair<int, int>, bool> m;
        for (auto& kv : toolVisualBypassByRecAndTool_)
            m[{ oldToNew[(size_t) kv.first.first], kv.first.second }] = kv.second;
        toolVisualBypassByRecAndTool_ = std::move(m);
    }

    builderGraph_.permuteRecordingIndices (oldToNew);

    if (selectedRecordingIdx >= 0 && selectedRecordingIdx < n)
        selectedRecordingIdx = oldToNew[(size_t) selectedRecordingIdx];

    processingStrip.updateFileSelector();
    processingStrip.refreshFromCurrentRecording();
    refreshFilesSidebar();
    repaintBothHomeCanvases();
}

void MainComponent::refreshFilesSidebar()
{
    sideBar.refreshFileList();
    refreshBuilderFilesPanel();
}

void MainComponent::refreshBuilderFilesPanel()
{
    builderSidePanel.refreshFilesPanel();
}

int MainComponent::findRootSidebarFolderByName (const juce::String& name) const
{
    const juce::String target = name.trim();
    if (target.isEmpty())
        return -1;

    for (int i = 0; i < (int) sidebarFolderNames_.size(); ++i)
    {
        if (! sidebarFolderNames_[(size_t) i].equalsIgnoreCase (target))
            continue;
        const int p = i < (int) sidebarFolderParent_.size() ? sidebarFolderParent_[(size_t) i] : -1;
        if (p < 0)
            return i;
    }
    return -1;
}

std::vector<int> MainComponent::collectRecordingIndicesInFolderTree (const int folderId) const
{
    if (folderId < 0 || folderId >= (int) sidebarFolderNames_.size())
        return {};

    std::set<int> folderIds;
    std::function<void (int)> walk = [&] (const int fid)
    {
        if (fid < 0 || fid >= (int) sidebarFolderNames_.size())
            return;
        if (! folderIds.insert (fid).second)
            return;
        for (int i = 0; i < (int) sidebarFolderNames_.size(); ++i)
        {
            const int p = i < (int) sidebarFolderParent_.size() ? sidebarFolderParent_[(size_t) i] : -1;
            if (p == fid)
                walk (i);
        }
    };
    walk (folderId);

    std::vector<int> out;
    for (int ri = 0; ri < (int) recordings.size(); ++ri)
    {
        if (recordings[(size_t) ri] == nullptr)
            continue;
        if (folderIds.count (recordings[(size_t) ri]->sidebarFolderIndex) != 0)
            out.push_back (ri);
    }
    std::sort (out.begin(), out.end());
    return out;
}

void MainComponent::refreshBuilderDatasetNodes()
{
    for (const auto& n : builderGraph_.getNodes())
    {
        if (n.kind != BuilderGraph::NodeKind::dataset || n.datasetFolderId < 0)
            continue;

        const auto indices = collectRecordingIndicesInFolderTree (n.datasetFolderId);
        if (auto* live = builderGraph_.findNode (n.id))
        {
            live->datasetRecordingIndices = indices;
            if (live->title.isEmpty() && n.datasetFolderId < (int) sidebarFolderNames_.size())
                live->title = sidebarFolderNames_[(size_t) n.datasetFolderId].trim();
        }
    }
}

int MainComponent::placeDatasetOnBuilderCanvas (const int folderId,
                                                 const juce::String& title,
                                                 const juce::Point<int> dropPos)
{
    if (folderId < 0 || folderId >= (int) sidebarFolderNames_.size())
    {
        updateStatus ("BUILDER - invalid dataset folder");
        return -1;
    }

    const auto indices = collectRecordingIndicesInFolderTree (folderId);
    if (indices.empty())
    {
        updateStatus ("BUILDER - folder has no importable EEG files");
        return -1;
    }

    juce::String cardTitle = title.trim();
    if (cardTitle.isEmpty())
        cardTitle = sidebarFolderNames_[(size_t) folderId].trim();

    pushBuilderCanvasStateForUndo();
    const int newId = builderGraph_.addDatasetNode (folderId, indices, dropPos, cardTitle);
    builderCanvas.repaint();
    updateStatus ("BUILDER - Dataset placed (" + juce::String ((int) indices.size()) + " files): "
                  + cardTitle);
    return newId;
}

void MainComponent::importFolderAsDatasetOnBuilderCanvas (const juce::File& directory,
                                                          const juce::Point<int> dropPos)
{
    if (! directory.isDirectory())
        return;

    if (countImportableFilesInDirectoryTree (directory) == 0)
    {
        updateStatus ("BUILDER - no importable EEG files in folder");
        return;
    }

    auto batch = std::make_shared<FolderImportBatchState>();
    folderImportBatch_ = batch;

    importDirectoryPreservingStructure (directory, -1, batch);

    int folderId = findRootSidebarFolderByName (directory.getFileName());
    if (folderId < 0)
    {
        for (int i = 0; i < (int) sidebarFolderNames_.size(); ++i)
        {
            if (sidebarFolderNames_[(size_t) i].startsWithIgnoreCase (directory.getFileName()))
            {
                const int p = i < (int) sidebarFolderParent_.size() ? sidebarFolderParent_[(size_t) i] : -1;
                if (p < 0)
                {
                    folderId = i;
                    break;
                }
            }
        }
    }

    if (folderId < 0)
    {
        updateStatus ("BUILDER - could not resolve imported folder");
        return;
    }

    const juce::String datasetTitle = directory.getFileName();
    batch->whenIdleCallbacks.push_back ([this, folderId, datasetTitle, dropPos]()
    {
        const int newId = placeDatasetOnBuilderCanvas (folderId, datasetTitle, dropPos);
        if (newId >= 0)
            builderCanvas.selectNode (newId);
    });

    refreshFilesSidebar();

    if (batch->pendingImports == 0)
        updateStatus ("BUILDER - no importable EEG files in folder");
    else
        updateStatus ("BUILDER - importing " + juce::String (batch->pendingImports) + " file(s) for dataset...");
}

void MainComponent::runBuilderMlPipelineForRecordingIndices (const std::vector<int>& recordingIndices)
{
    if (recordingIndices.empty())
    {
        RunScheduler::runMlDlPipeline (*this);
        return;
    }

    std::vector<int> ordered;
    ordered.reserve (recordingIndices.size());
    std::set<int> seen;
    for (const int recIdx : recordingIndices)
    {
        if (recIdx < 0 || recIdx >= (int) recordings.size())
            continue;
        if (! seen.insert (recIdx).second)
            continue;
        ordered.push_back (recIdx);
    }

    if (ordered.empty())
    {
        RunScheduler::runMlDlPipeline (*this);
        return;
    }

    for (const int recIdx : ordered)
    {
        builderGraph_.setBatchRunRecordingOverride (recIdx);
        const juce::String fileLabel = recordings[(size_t) recIdx]->fileName;
        appendBuilderConsole ("\n--- ML / DL for " + fileLabel + " (rec " + juce::String (recIdx + 1) + ") ---\n");
        RunScheduler::runMlDlPipeline (*this);
    }
    builderGraph_.clearBatchRunRecordingOverride();
}

namespace
{
struct ScopedBatchPooledRun
{
    BuilderGraph& graph;
    bool active = false;

    ScopedBatchPooledRun (BuilderGraph& g, const int datasetNodeId, const int recordingOverride)
        : graph (g)
    {
        graph.setBatchRunPooledDatasetNode (datasetNodeId);
        graph.setBatchRunRecordingOverride (recordingOverride);
        active = true;
    }

    ~ScopedBatchPooledRun()
    {
        if (active)
        {
            graph.clearBatchRunRecordingOverride();
            graph.clearBatchRunPooledDatasetNode();
        }
    }

    ScopedBatchPooledRun (const ScopedBatchPooledRun&) = delete;
    ScopedBatchPooledRun& operator= (const ScopedBatchPooledRun&) = delete;
};
} // namespace

void MainComponent::runBuilderMlAfterSignalChain (const std::vector<int>& recordingIndices)
{
    const int pooledDatasetId = builderGraph_.findPooledDatasetNodeIdForRecordings (recordingIndices);
    if (pooledDatasetId >= 0)
    {
        if (auto* ds = builderGraph_.findNode (pooledDatasetId))
        {
            if (BuilderGraphDataset::isPooledMode (*ds) && ! ds->datasetRecordingIndices.empty())
            {
                const auto recordingAt = [this] (const int recIdx) -> const Recording*
                {
                    if (recIdx < 0 || recIdx >= (int) recordings.size())
                        return nullptr;
                    return recordings[(size_t) recIdx].get();
                };

                juce::String prepErr;
                appendBuilderConsole ("\n--- Pooled dataset: preparing epochs for "
                                      + juce::String ((int) ds->datasetRecordingIndices.size()) + " files ---\n");
                if (! BuilderMlRunner::ensureRecordingEpochsForIndices (
                        builderGraph_, ds->datasetRecordingIndices, recordingAt, prepErr))
                {
                    appendBuilderConsole ("  Pooled prep failed: " + prepErr + "\n");
                    builderGraph_.setDatasetBatchRunSummary (pooledDatasetId,
                                                             0,
                                                             (int) ds->datasetRecordingIndices.size(),
                                                             "Epoch prep failed");
                    return;
                }

                juce::String mergeErr;
                juce::String mergeWarn;
                juce::StringArray fileLabels;
                for (const int recIdx : ds->datasetRecordingIndices)
                {
                    if (recIdx >= 0 && recIdx < (int) recordings.size() && recordings[(size_t) recIdx] != nullptr)
                        fileLabels.add (recordings[(size_t) recIdx]->fileName);
                    else
                        fileLabels.add ("rec_" + juce::String (recIdx));
                }
                appendBuilderConsole ("\n--- Pooled dataset: merging epochs from "
                                      + juce::String ((int) ds->datasetRecordingIndices.size()) + " files ---\n");
                if (! BuilderRejectRunner::mergeDatasetEpochsForPooledRun (pooledDatasetId,
                                                                           ds->datasetRecordingIndices,
                                                                           fileLabels,
                                                                           mergeErr,
                                                                           &mergeWarn))
                {
                    appendBuilderConsole ("  Pooled merge failed: " + mergeErr + "\n");
                    builderGraph_.setDatasetBatchRunSummary (pooledDatasetId,
                                                             0,
                                                             (int) ds->datasetRecordingIndices.size(),
                                                             "Merge failed");
                    return;
                }

                if (mergeWarn.isNotEmpty())
                    appendBuilderConsole ("  " + mergeWarn);

                const auto mergeSummary = BuilderRejectRunner::formatPooledMergeSummary (
                    BuilderRejectRunner::pooledDatasetWorkDirPath (pooledDatasetId));
                if (mergeSummary.isNotEmpty())
                    appendBuilderConsole ("  " + mergeSummary + "\n");

                const auto poolDir = BuilderRejectRunner::pooledDatasetWorkDirPath (pooledDatasetId);
                if (poolDir.isDirectory() && BuilderRejectRunner::hasEpochsBundle (poolDir))
                    BuilderGraphMl::syncMlNodesFromEpochsBundle (builderGraph_, poolDir, -1);

                ScopedBatchPooledRun pooledScope (builderGraph_,
                                                  pooledDatasetId,
                                                  ds->datasetRecordingIndices.front());
                appendBuilderConsole ("\n--- ML / DL (pooled merged dataset) ---\n");
                RunScheduler::runMlDlPipeline (*this);
                builderGraph_.setDatasetBatchRunSummary (pooledDatasetId,
                                                         1,
                                                         0,
                                                         "Pooled: " + juce::String ((int) ds->datasetRecordingIndices.size())
                                                             + " files merged");
                return;
            }
        }
    }

    runBuilderMlPipelineForRecordingIndices (recordingIndices);
}

void MainComponent::updateDatasetBatchSummariesFromResults()
{
    for (const auto& n : builderGraph_.getNodes())
    {
        if (n.kind != BuilderGraph::NodeKind::dataset || n.datasetRecordingIndices.empty())
            continue;

        int ok = 0;
        int fail = 0;
        for (const int recIdx : n.datasetRecordingIndices)
        {
            const auto it = builderResultsByRec_.find (recIdx);
            if (it != builderResultsByRec_.end() && ! it->second.outputChannels.empty())
                ++ok;
            else
                ++fail;
        }

        const juce::String summary = juce::String (ok) + "/" + juce::String ((int) n.datasetRecordingIndices.size())
                                     + " files processed";
        builderGraph_.setDatasetBatchRunSummary (n.id, ok, fail, summary);
    }
}

int MainComponent::createSidebarFolderAndGetIndex(const juce::String& name, int parentFolderId)
{
    juce::String n = name.trim();
    if (n.isEmpty())
        return -1;
    if (parentFolderId >= (int) sidebarFolderNames_.size())
        parentFolderId = -1;
    sidebarFolderNames_.push_back(n);
    sidebarFolderExpanded_.push_back(true);
    sidebarFolderParent_.push_back(parentFolderId);
    return (int) sidebarFolderNames_.size() - 1;
}

void MainComponent::createSidebarFolder(const juce::String& name, int parentFolderId)
{
    if (createSidebarFolderAndGetIndex(name, parentFolderId) >= 0)
        refreshFilesSidebar();
}

void MainComponent::renameSidebarFolder(int folderId, const juce::String& newName)
{
    if (folderId < 0 || folderId >= (int) sidebarFolderNames_.size())
        return;
    const juce::String trimmed = newName.trim();
    if (trimmed.isEmpty())
        return;
    sidebarFolderNames_[(size_t) folderId] = trimmed;
    refreshFilesSidebar();
}

void MainComponent::deleteSidebarFolder(int folderId, bool recursive)
{
    if (folderId < 0 || folderId >= (int) sidebarFolderNames_.size())
        return;

    std::vector<bool> toDelete(sidebarFolderNames_.size(), false);
    toDelete[(size_t) folderId] = true;

    if (recursive)
    {
        bool changed = true;
        while (changed)
        {
            changed = false;
            for (int i = 0; i < (int) sidebarFolderNames_.size(); ++i)
            {
                const int p = i < (int) sidebarFolderParent_.size() ? sidebarFolderParent_[(size_t) i] : -1;
                if (p >= 0 && p < (int) toDelete.size() && toDelete[(size_t) p] && !toDelete[(size_t) i])
                {
                    toDelete[(size_t) i] = true;
                    changed = true;
                }
            }
        }
    }

    if (!recursive)
    {
        // Reparent direct children to root when only deleting one folder.
        for (auto& p : sidebarFolderParent_)
            if (p == folderId)
                p = -1;
    }

    std::vector<int> oldToNew(sidebarFolderNames_.size(), -1);
    std::vector<juce::String> newNames;
    std::vector<bool> newExpanded;
    std::vector<int> newParents;
    for (int old = 0; old < (int) sidebarFolderNames_.size(); ++old)
    {
        if (toDelete[(size_t) old])
            continue;
        oldToNew[(size_t) old] = (int) newNames.size();
        newNames.push_back(sidebarFolderNames_[(size_t) old]);
        newExpanded.push_back(old < (int) sidebarFolderExpanded_.size() ? sidebarFolderExpanded_[(size_t) old] : true);
        newParents.push_back(old < (int) sidebarFolderParent_.size() ? sidebarFolderParent_[(size_t) old] : -1);
    }

    for (auto& p : newParents)
        p = (p >= 0 && p < (int) oldToNew.size()) ? oldToNew[(size_t) p] : -1;

    for (auto& rec : recordings)
    {
        if (rec == nullptr)
            continue;
        const int oldIdx = rec->sidebarFolderIndex;
        rec->sidebarFolderIndex = (oldIdx >= 0 && oldIdx < (int) oldToNew.size()) ? oldToNew[(size_t) oldIdx] : -1;
    }

    sidebarFolderNames_ = std::move(newNames);
    sidebarFolderExpanded_ = std::move(newExpanded);
    sidebarFolderParent_ = std::move(newParents);
    refreshFilesSidebar();
}

void MainComponent::moveSidebarFolder(int folderId, int newParentFolderId)
{
    if (folderId < 0 || folderId >= (int) sidebarFolderNames_.size())
        return;
    if (newParentFolderId < -1 || newParentFolderId >= (int) sidebarFolderNames_.size())
        return;
    if (newParentFolderId == folderId)
        return;

    // Prevent cycles.
    int p = newParentFolderId;
    while (p >= 0)
    {
        if (p == folderId)
            return;
        p = p < (int) sidebarFolderParent_.size() ? sidebarFolderParent_[(size_t) p] : -1;
    }

    if (folderId >= (int) sidebarFolderParent_.size())
        sidebarFolderParent_.resize(sidebarFolderNames_.size(), -1);
    sidebarFolderParent_[(size_t) folderId] = newParentFolderId;
    refreshFilesSidebar();
}

void MainComponent::reorderSidebarFolderSibling(int folderId, int targetSiblingId, bool placeAfter)
{
    if (folderId < 0 || targetSiblingId < 0
        || folderId >= (int) sidebarFolderNames_.size()
        || targetSiblingId >= (int) sidebarFolderNames_.size()
        || folderId == targetSiblingId)
        return;

    const int parentA = folderId < (int) sidebarFolderParent_.size() ? sidebarFolderParent_[(size_t) folderId] : -1;
    const int parentB = targetSiblingId < (int) sidebarFolderParent_.size() ? sidebarFolderParent_[(size_t) targetSiblingId] : -1;
    if (parentA != parentB)
        return;

    std::vector<int> order;
    order.reserve(sidebarFolderNames_.size());
    for (int i = 0; i < (int) sidebarFolderNames_.size(); ++i)
        order.push_back(i);

    auto itFrom = std::find(order.begin(), order.end(), folderId);
    auto itTarget = std::find(order.begin(), order.end(), targetSiblingId);
    if (itFrom == order.end() || itTarget == order.end())
        return;

    order.erase(itFrom);
    itTarget = std::find(order.begin(), order.end(), targetSiblingId);
    if (itTarget == order.end())
        return;
    const int insertPos = (int) std::distance(order.begin(), itTarget) + (placeAfter ? 1 : 0);
    order.insert(order.begin() + juce::jlimit(0, (int) order.size(), insertPos), folderId);

    std::vector<int> oldToNew(sidebarFolderNames_.size(), -1);
    for (int newIdx = 0; newIdx < (int) order.size(); ++newIdx)
        oldToNew[(size_t) order[(size_t) newIdx]] = newIdx;

    std::vector<juce::String> newNames(order.size());
    std::vector<bool> newExpanded(order.size(), true);
    std::vector<int> newParents(order.size(), -1);
    for (int newIdx = 0; newIdx < (int) order.size(); ++newIdx)
    {
        const int oldIdx = order[(size_t) newIdx];
        newNames[(size_t) newIdx] = sidebarFolderNames_[(size_t) oldIdx];
        newExpanded[(size_t) newIdx] = oldIdx < (int) sidebarFolderExpanded_.size() ? sidebarFolderExpanded_[(size_t) oldIdx] : true;
        const int oldParent = oldIdx < (int) sidebarFolderParent_.size() ? sidebarFolderParent_[(size_t) oldIdx] : -1;
        newParents[(size_t) newIdx] = (oldParent >= 0 && oldParent < (int) oldToNew.size()) ? oldToNew[(size_t) oldParent] : -1;
    }

    for (auto& rec : recordings)
    {
        if (rec == nullptr)
            continue;
        const int oldIdx = rec->sidebarFolderIndex;
        rec->sidebarFolderIndex = (oldIdx >= 0 && oldIdx < (int) oldToNew.size()) ? oldToNew[(size_t) oldIdx] : -1;
    }

    sidebarFolderNames_ = std::move(newNames);
    sidebarFolderExpanded_ = std::move(newExpanded);
    sidebarFolderParent_ = std::move(newParents);
    refreshFilesSidebar();
}

int MainComponent::ensureSidebarFolder (const juce::String& baseName, int parentFolderId)
{
    juce::String name = baseName.trim();
    if (name.isEmpty())
        name = "Folder";

    auto existsUnderParent = [this] (const juce::String& n, int parentId) -> bool
    {
        for (int i = 0; i < (int) sidebarFolderNames_.size(); ++i)
        {
            if (! sidebarFolderNames_[(size_t) i].equalsIgnoreCase (n))
                continue;
            const int p = i < (int) sidebarFolderParent_.size() ? sidebarFolderParent_[(size_t) i] : -1;
            if (p == parentId)
                return true;
        }
        return false;
    };

    juce::String candidate = name;
    int suffix = 2;
    while (existsUnderParent (candidate, parentFolderId))
        candidate = name + " (" + juce::String (suffix++) + ")";

    return createSidebarFolderAndGetIndex (candidate, parentFolderId);
}

void MainComponent::importDirectoryPreservingStructure (const juce::File& directory, int parentFolderId,
                                                        FolderImportBatchPtr batch)
{
    if (! directory.isDirectory())
        return;

    if (countImportableFilesInDirectoryTree (directory) == 0)
    {
        DBG_TO_FILE ("[FileDrop] importDirectoryPreservingStructure skip empty branch \""
                     << directory.getFullPathName() << "\"");
        return;
    }

    DBG_TO_FILE ("[FileDrop] importDirectoryPreservingStructure dossier=\"" << directory.getFullPathName()
                << "\" parentFolderId=" << parentFolderId);

    const int folderId = ensureSidebarFolder (directory.getFileName(), parentFolderId);

    for (const auto& f : collectImportableFilesInDirectory (directory))
        importOneDataFileByExtension (f, folderId, batch);

    for (const auto& sub : collectImmediateSubdirectories (directory))
        importDirectoryPreservingStructure (sub, folderId, batch);
}

void MainComponent::importPathIntoSidebarFolder(const juce::File& path, int folderId)
{
    DBG_TO_FILE ("[FileDrop] importPathIntoSidebarFolder folderId=" << folderId << " chemin=\"" << path.getFullPathName()
                << "\" dossier=" << (path.isDirectory() ? "oui" : "non"));
    if (folderId < 0)
    {
        DBG_TO_FILE ("[FileDrop] importPathIntoSidebarFolder arrêt : folderId invalide");
        return;
    }

    FolderImportBatchPtr batch;
    if (path.isDirectory())
    {
        batch = std::make_shared<FolderImportBatchState>();
        folderImportBatch_ = batch;
    }

    if (path.isDirectory())
    {
        importDirectoryPreservingStructure (path, folderId, batch);
        refreshFilesSidebar();
        if (batch != nullptr && batch->pendingImports > 0)
            updateStatus ("IMPORT : " + juce::String (batch->pendingImports) + " fichier(s) en cours...");
        return;
    }
    if (! path.existsAsFile())
    {
        DBG_TO_FILE ("[FileDrop] importPathIntoSidebarFolder arrêt : fichier inexistant.");
        return;
    }
    importOneDataFileByExtension (path, folderId);
    refreshFilesSidebar();
}

void MainComponent::importOneDataFileByExtension(const juce::File& file, int targetSidebarFolderId,
                                                 FolderImportBatchPtr batch)
{
    const juce::File logHint = juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("signal_studio_debug.log");

    DBG_TO_FILE("[FileLoad route] importOneDataFileByExtension path=\"" << file.getFullPathName()
                << "\" folderId=" << targetSidebarFolderId << "\"");

    if (! file.exists())
        return;

    if (file.isDirectory())
    {
        importDirectoryPreservingStructure (file, targetSidebarFolderId, batch);
        return;
    }

    juce::String ext = file.getFileExtension().toLowerCase();
    ext = normalizeBrainVisionExtensionFromFileName (file, ext);

    if (! isSupportedSignalDataExtension(ext))
    {
        DBG_TO_FILE("[FileDrop] unsupported extension: " << ext);
        return;
    }

    if (ext == ".fdt")
    {
        loadFdtFromPath (file, targetSidebarFolderId, batch);
        return;
    }

    juce::File importPath = file;
    if (ext == ".eeg" || ext == ".dat" || ext == ".vmrk")
    {
        importPath = resolveBrainVisionHeaderFile (file);
        if (! importPath.existsAsFile())
        {
            updateStatus ("BrainVision : .vhdr introuvable — voir " + logHint.getFullPathName());
            return;
        }
    }

    if (batch != nullptr)
        notifyFolderImportScheduled (batch);

    importDataFile (importPath, targetSidebarFolderId, 0, 0.0, batch);
}

void MainComponent::importDroppedPaths (const juce::StringArray& paths)
{
    DBG_TO_FILE ("[FileDrop] importDroppedPaths nb=" << paths.size() << summarizeFileDropPaths (paths));
    if (paths.isEmpty())
        return;

    const int countBefore = (int) recordings.size();

    FolderImportBatchPtr batch;
    bool needsBatch = false;
    for (int i = 0; i < paths.size(); ++i)
    {
        const juce::File f (paths[i]);
        if (f.isDirectory())
        {
            needsBatch = true;
            break;
        }
    }
    if (needsBatch || paths.size() > 1)
    {
        batch = std::make_shared<FolderImportBatchState>();
        folderImportBatch_ = batch;
    }

    for (int i = 0; i < paths.size(); ++i)
    {
        const juce::File f (paths[i]);
        if (f.isDirectory())
            importDirectoryPreservingStructure (f, -1, batch);
        else
            importOneDataFileByExtension (f, -1, batch);
    }

    refreshFilesSidebar();

    if (batch != nullptr && batch->pendingImports > 0)
    {
        updateStatus ("IMPORT : " + juce::String (batch->pendingImports) + " fichier(s) en cours...");
        return;
    }

    const int countAfter = (int) recordings.size();
    const int added = countAfter - countBefore;

    if (added > 0)
    {
        selectRecording (countAfter - 1);
        updateStatus ("IMPORT : " + juce::String (added) + " jeu(x) chargé(s) — "
                      + recordings[(size_t) (countAfter - 1)]->fileName);
        if (auto* tl = findParentComponentOfClass<juce::TopLevelWindow>())
            tl->toFront (true);
        repaint();
    }
    else if (needsBatch)
    {
        updateStatus ("IMPORT : aucun fichier EEG importable dans le(s) dossier(s)");
    }
}

void MainComponent::tryLoadExternalDataFile(const juce::File& file)
{
    juce::StringArray one;
    one.add (file.getFullPathName());
    importDroppedPaths (one);
}

void MainComponent::loadDataFilesFromDirectory(const juce::File& directory, bool recursive)
{
    DBG_TO_FILE ("[FileDrop] loadDataFilesFromDirectory dossier=\"" << directory.getFullPathName() << "\" récursif=" << (recursive ? "oui" : "non"));
    if (! directory.isDirectory())
    {
        DBG_TO_FILE ("[FileDrop] loadDataFilesFromDirectory arrêt : ce n'est pas un dossier.");
        return;
    }

    if (recursive)
    {
        auto batch = std::make_shared<FolderImportBatchState>();
        folderImportBatch_ = batch;
        importDirectoryPreservingStructure (directory, -1, batch);
    }
    else
    {
        if (countImportableFilesInDirectoryTree (directory) == 0)
        {
            updateStatus ("IMPORT : aucun fichier EEG importable dans le dossier");
            return;
        }

        auto batch = std::make_shared<FolderImportBatchState>();
        folderImportBatch_ = batch;
        const int folderId = ensureSidebarFolder (directory.getFileName(), -1);
        for (const auto& f : collectImportableFilesInDirectory (directory))
            importOneDataFileByExtension (f, folderId, batch);
    }

    refreshFilesSidebar();
}

float calculateHealthScore(const std::vector<float>& samples)
{
    if (samples.empty())
        return 0.0f;

    // 1. Calculate Mean Impedance (placeholder - usually requires specific hardware data)
    // For now, we'll use a proxy: high variance/amplitude might imply poor contact (high impedance)
    float sum = 0.0f;
    float sumSq = 0.0f;
    for (float s : samples)
    {
        sum += s;
        sumSq += s * s;
    }
    float mean = sum / (float)samples.size();
    float variance = (sumSq / (float)samples.size()) - (mean * mean);
    float impedanceProxy = std::sqrt(std::abs(variance)); // Higher variance -> worse impedance

    // 2. Calculate RMS Noise
    // For simplicity, directly using RMS of the signal as a noise proxy (ideally, band-pass filtered)
    float rmsNoise = std::sqrt(sumSq / (float)samples.size());

    // 3. Number of Outliers
    // Using a simple Z-score based outlier detection (e.g., > 3 standard deviations from mean)
    float stdDev = std::sqrt(std::abs(variance));
    int outlierCount = 0;
    const float outlierThresholdStdDev = 3.0f;
    for (float s : samples)
    {
        if (std::abs(s - mean) > outlierThresholdStdDev * stdDev)
        {
            outlierCount++;
        }
    }
    float outlierRatio = (float)outlierCount / (float)samples.size();

    // Combine metrics into a 0-100 score
    // Lower impedanceProxy, lower rmsNoise, lower outlierRatio should result in higher score.
    // These weights are arbitrary and would need calibration with real data.
    float impedanceScore = juce::jlimit(0.0f, 100.0f, 100.0f - (impedanceProxy * 5.0f)); // Scale to 0-100, higher proxy means lower score
    float noiseScore = juce::jlimit(0.0f, 100.0f, 100.0f - (rmsNoise * 2.0f));           // Scale to 0-100
    float outlierScore = juce::jlimit(0.0f, 100.0f, 100.0f - (outlierRatio * 500.0f));   // Scale to 0-100

    // Combine scores with some weighting
    float healthScore = (impedanceScore * 0.3f) + (noiseScore * 0.4f) + (outlierScore * 0.3f);
    return juce::jlimit(0.0f, 100.0f, healthScore);
}

double MainComponent::getUnitScaleFactorToMicrovolts(const juce::String& unit)
{
    juce::String u = unit.trim().toLowerCase();
    if (u == "v") return 1e6;
    if (u == "mv") return 1000.0;
    if (u == "uv" || u == juce::String::fromUTF8("µv") || u.containsChar(0x00B5)) return 1.0;
    return 1.0;
}

void MainComponent::normalizeRecordingUnits(Recording& rec, const juce::String& unit)
{
    double factor = getUnitScaleFactorToMicrovolts(unit);
    if (factor == 1.0) return;
    for (auto& ch : rec.channels)
        for (float& s : ch.samples) s = (float)((double)s * factor);
}

void MainComponent::normalizeRecordingUnitsPerChannel(Recording& rec, const std::vector<juce::String>& unitsPerChannel)
{
    for (size_t i = 0; i < rec.channels.size() && i < unitsPerChannel.size(); ++i)
    {
        double factor = getUnitScaleFactorToMicrovolts(unitsPerChannel[i]);
        if (factor == 1.0) continue;
        for (float& s : rec.channels[i].samples) s = (float)((double)s * factor);
    }
}


void MainComponent::notifyFolderImportScheduled (FolderImportBatchPtr batch)
{
    if (batch == nullptr)
        return;
    ++batch->pendingImports;
}

void MainComponent::notifyFolderImportFinished (FolderImportBatchPtr batch, const bool success)
{
    if (batch == nullptr)
        return;

    if (success)
        ++batch->successCount;
    else
        ++batch->failCount;

    --batch->pendingImports;

    refreshFilesSidebar();
    refreshBuilderDatasetNodes();
    if (isBuilderTabActive())
        builderCanvas.repaint();

    if (batch->pendingImports > 0)
        return;

    const int total = batch->successCount + batch->failCount;
    if (total > 0)
    {
        juce::String status = "IMPORT : " + juce::String (batch->successCount) + "/" + juce::String (total)
                              + " fichier(s) chargé(s)";
        if (batch->failCount > 0)
            status += " (" + juce::String (batch->failCount) + " échec(s))";
        updateStatus (status);

        if (batch->successCount > 0 && ! recordings.empty())
        {
            selectRecording ((int) recordings.size() - 1);
            if (auto* tl = findParentComponentOfClass<juce::TopLevelWindow>())
                tl->toFront (true);
            repaint();
        }
    }

    for (const auto& cb : batch->whenIdleCallbacks)
        if (cb)
            cb();

    if (folderImportBatch_ == batch)
        folderImportBatch_.reset();
}

void MainComponent::finishRecordingImport(std::unique_ptr<Recording> newRec,
                                          const juce::String& statusMessage,
                                          const int targetSidebarFolderId,
                                          FolderImportBatchPtr batch)
{
    if (newRec == nullptr)
        return;

    if (targetSidebarFolderId >= 0)
        newRec->sidebarFolderIndex = targetSidebarFolderId;

    importEventsIntoRecording (*newRec, false);

    recordings.push_back (std::move (newRec));
    const int newRecIdx = (int) recordings.size() - 1;
    processingStrip.updateFileSelector();

    const bool deferSelection = batch != nullptr && batch->pendingImports > 1;
    if (! deferSelection)
        selectRecording (newRecIdx);

    onRecordingMarkersSourceChanged (newRecIdx);

    if (batch == nullptr)
        updateStatus (statusMessage);

    Recording* pushed = recordings.back().get();
    for (auto* w : map2DWindows)
        if (w != nullptr && w->isVisible())
            w->setRecording (pushed);
    for (auto* w : r1RejectWindows)
        if (w != nullptr && w->isVisible())
            w->setRecording (pushed);

    refreshFilesSidebar();
    refreshBuilderDatasetNodes();
    if (isBuilderTabActive())
        builderCanvas.repaint();

    resized();
}

void MainComponent::importDataFile(const juce::File& file,
                                   const int targetSidebarFolderId,
                                   const int fdtNbchan,
                                   const double fdtSrate,
                                   FolderImportBatchPtr batch)
{
    if (! file.existsAsFile())
        return;

    updateStatus ("IMPORTING " + file.getFileName() + "...");

    eegImportFacade_.importFileAsync (
        file,
        fdtNbchan,
        fdtSrate,
        [this] (float pct, const juce::String& stage)
        {
            juce::MessageManager::callAsync ([this, pct, stage]()
            {
                updateStatus ("IMPORT (" + stage + ") " + juce::String ((int) pct) + "%");
            });
        },
        [this, targetSidebarFolderId, file, batch] (EegImportFacade::ImportResult result)
        {
            if (! result.ok || result.recording == nullptr)
            {
                updateStatus ("IMPORT FAILED: " + result.error);
                DBG_TO_FILE ("[EegImport] failed: " << result.error);

                juce::String alertTitle = "Import EEG";
                juce::String alertBody = result.error;
                if (result.error.containsIgnoreCase ("mémoire vive")
                    || result.error.containsIgnoreCase ("OUT_OF_MEMORY")
                    || result.error.containsIgnoreCase ("too volumineux"))
                    alertTitle = "Fichier trop volumineux";

                juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
                                                        alertTitle,
                                                        alertBody);

                if (batch != nullptr)
                    notifyFolderImportFinished (batch, false);
                return;
            }

            finishRecordingImport (std::move (result.recording),
                                   "LOADED: " + file.getFileName(),
                                   targetSidebarFolderId,
                                   batch);

            if (batch != nullptr)
                notifyFolderImportFinished (batch, true);
        });
}

void MainComponent::importDataFileWithChooser(const juce::String& title, const juce::String& wildcard)
{
    fileChooser = std::make_unique<juce::FileChooser> (
        title,
        juce::File::getSpecialLocation (juce::File::userHomeDirectory),
        wildcard);

    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc)
                              {
                                  const juce::File f = fc.getResult();
                                  if (f.existsAsFile())
                                      importOneDataFileByExtension (f);
                              });
}

void MainComponent::loadCsvFile()
{
    importDataFileWithChooser ("SELECT EEG DATA",
                               "*.csv;*.xdf;*.edf;*.bdf;*.vhdr;*.set;*.fdt;*.fif;*.h5;*.hdf5;*.cnt;*.gdf");
}

void MainComponent::loadXdfFile()
{
    importDataFileWithChooser ("SELECT XDF", "*.xdf");
}

void MainComponent::loadEeglabFile()
{
    importDataFileWithChooser ("SELECT EEGLAB", "*.set");
}

void MainComponent::loadFdtFile()
{
    importDataFileWithChooser ("SELECT FDT", "*.fdt");
}

void MainComponent::loadFdtFromPath(const juce::File& fdtFile, int targetSidebarFolderId, FolderImportBatchPtr batch)
{
    if (! fdtFile.existsAsFile())
        return;

    const juce::File setSibling = fdtFile.getSiblingFile (fdtFile.getFileNameWithoutExtension() + ".set");
    if (setSibling.existsAsFile())
    {
        if (batch != nullptr)
            notifyFolderImportScheduled (batch);
        importDataFile (setSibling, targetSidebarFolderId, 0, 0.0, batch);
        return;
    }

    const juce::int64 sz = fdtFile.getSize();
    if (sz < (juce::int64) (sizeof (float) * 32))
    {
        updateStatus ("FDT: fichier trop petit.");
        return;
    }
    if (sz % (juce::int64) sizeof (float) != 0)
    {
        updateStatus ("FDT: taille non multiple de 4 octets.");
        return;
    }
    const int nFloats = (int) (sz / (juce::int64) sizeof (float));

    juce::MessageManager::callAsync ([this, fdtFile, nFloats, targetSidebarFolderId, batch]() mutable
    {
        auto* aw = new juce::AlertWindow (
            "FDT EEGLAB (sans .set)",
            "Indiquez le nombre de canaux et le Hz pour ce binaire float32.",
            juce::AlertWindow::QuestionIcon);
        aw->addTextEditor ("nbchan", "64", "Nombre de canaux :");
        aw->addTextEditor ("srate", "250", "Échantillonnage (Hz) :");
        aw->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
        aw->addButton ("Annuler", 0, juce::KeyPress (juce::KeyPress::escapeKey));

        aw->enterModalState (true, juce::ModalCallbackFunction::create ([this, fdtFile, nFloats, targetSidebarFolderId, batch, aw] (int result) mutable
        {
            const int nbchan = aw->getTextEditorContents ("nbchan").trim().getIntValue();
            const double srate = aw->getTextEditorContents ("srate").trim().getDoubleValue();
            delete aw;

            if (result != 1 || nbchan < 2 || srate <= 0.0)
            {
                updateStatus ("FDT : chargement annulé.");
                return;
            }
            if (nFloats % nbchan != 0)
            {
                updateStatus ("FDT : échantillons non divisibles par le nombre de canaux.");
                return;
            }
            if (batch != nullptr)
                notifyFolderImportScheduled (batch);
            importDataFile (fdtFile, targetSidebarFolderId, nbchan, srate, batch);
        }), true);
    });
}

void MainComponent::loadBrainVisionFile()
{
    auto chooser = std::make_shared<juce::FileChooser> (
        "SELECT BRAINVISION FOLDER",
        juce::File::getSpecialLocation (juce::File::userHomeDirectory),
        "*");

    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                          [this, chooser] (const juce::FileChooser& fc)
                          {
                              const juce::File dir = fc.getResult();
                              if (dir.isDirectory())
                                  loadDataFilesFromDirectory (dir, true);
                          });
}

void MainComponent::loadEdfBdfFile()
{
    importDataFileWithChooser ("SELECT EDF/BDF", "*.edf;*.bdf");
}

void MainComponent::loadHdf5File()
{
    importDataFileWithChooser ("SELECT HDF5", "*.h5;*.hdf5");
}

void MainComponent::exportProcessedFile()
{
    if (selectedRecordingIdx < 0 || selectedRecordingIdx >= (int)recordings.size()) return;

    auto& rec = *recordings[selectedRecordingIdx];
    
    fileChooser = std::make_unique<juce::FileChooser>("EXPORT PROCESSED DATA", 
        juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("processed_" + rec.fileName), 
        "*.csv");

    fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles, [this, &rec](const juce::FileChooser& fc) {
        auto file = fc.getResult();
        if (file.existsAsFile()) file.deleteFile();

        std::unique_ptr<juce::FileOutputStream> outputStream = file.createOutputStream();
        if (outputStream == nullptr) return;

        updateStatus("EXPORTING...");

        // 1. Header
        juce::String header = "Time";
        for (const auto& channel : rec.channels) header << "," << channel.name;
                outputStream->writeText(header + "\n", false, false, nullptr);

        // 2. Data
        // On suppose que tous les canaux ont la même taille et que le sampleRate est global
        if (!rec.channels.empty()) {
            int numSamples = (int)rec.channels[0].samples.size();
            double samplePeriod = 1.0 / rec.sampleRate;

            for (int s = 0; s < numSamples; ++s) {
                juce::String line = juce::String(s * samplePeriod, 6); // Timestamp
                for (const auto& channel : rec.channels) {
                    line << "," << juce::String(channel.samples[s], 6);
                }
                outputStream->writeText(line + "\n", false, false, nullptr);
            }
        }

        outputStream->flush();
        updateStatus("DATA EXPORTED: " + file.getFileName());
    });
}

void MainComponent::exportHdf5File(bool exportProcessed)
{
    if (selectedRecordingIdx < 0 || selectedRecordingIdx >= (int)recordings.size()) return;

    auto& rec = *recordings[selectedRecordingIdx];
    juce::String defaultName = rec.fileName.upToLastOccurrenceOf(".", false, false) + (exportProcessed ? "_processed.h5" : ".h5");

    fileChooser = std::make_unique<juce::FileChooser>(exportProcessed ? "EXPORT HDF5 (PROCESSED)" : "EXPORT HDF5",
        juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile(defaultName),
        "*.h5;*.hdf5");

    fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles, [this, &rec, exportProcessed](const juce::FileChooser& fc) {
        auto file = fc.getResult();
        if (file == juce::File()) return;

        juce::File saveFile = file.getFileExtension().isEmpty() ? file.withFileExtension(".h5") : file;
        updateStatus("EXPORTING HDF5...");

        if (HDF5Serializer::exportRecording(rec, saveFile.getFullPathName().toStdString(), exportProcessed))
            updateStatus("HDF5 EXPORTED: " + saveFile.getFileName());
        else
            updateStatus("HDF5 EXPORT FAILED");
    });
}

void MainComponent::savePresetFile()
{
    if (selectedRecordingIdx < 0 || selectedRecordingIdx >= (int)recordings.size()) return;
    auto& rec = *recordings[selectedRecordingIdx];
    const int cardW = 168;
    std::vector<juce::Point<int>> positions;
    positions.reserve(rec.appliedTools.size());
    for (int i = 0; i < (int)rec.appliedTools.size(); ++i)
    {
        auto it = toolPositionsOnCanvas.find({selectedRecordingIdx, i});
        if (it != toolPositionsOnCanvas.end())
            positions.push_back(it->second);
        else
            positions.push_back(juce::Point<int>(80 + i * (cardW + 16), 80));
    }
    fileChooser = std::make_unique<juce::FileChooser>("SAVE PRESET",
        juce::File::getSpecialLocation(juce::File::userHomeDirectory),
        "*.json");
    fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles, [this, &rec, positions](const juce::FileChooser& fc) {
        auto file = fc.getResult();
        if (file == juce::File()) return;
        juce::File saveFile = file.getFileExtension().isEmpty() ? file.withFileExtension(".json") : file;
        if (PresetManager::savePreset(rec.appliedTools, positions, saveFile.getFullPathName().toStdString()))
            updateStatus("PRESET SAVED: " + saveFile.getFileName());
        else
            updateStatus("PRESET SAVE FAILED");
    });
}

void MainComponent::loadPresetFile()
{
    if (selectedRecordingIdx < 0 || selectedRecordingIdx >= (int)recordings.size()) return;
    auto* rec = recordings[selectedRecordingIdx].get();
    int recIdx = selectedRecordingIdx;
    fileChooser = std::make_unique<juce::FileChooser>("LOAD PRESET",
        juce::File::getSpecialLocation(juce::File::userHomeDirectory),
        "*.json");
    fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, rec, recIdx](const juce::FileChooser& fc) {
        auto file = fc.getResult();
        if (!file.existsAsFile()) return;
        std::vector<juce::Point<int>> positions;
        if (PresetManager::loadPreset(rec->appliedTools, positions, file.getFullPathName().toStdString()))
        {
            for (int i = 0; i < (int)positions.size() && i < (int)rec->appliedTools.size(); ++i)
                toolPositionsOnCanvas[{recIdx, i}] = positions[i];
            for (int i = (int)rec->appliedTools.size(); ; ++i)
            {
                auto it = toolPositionsOnCanvas.find({recIdx, i});
                if (it == toolPositionsOnCanvas.end()) break;
                toolPositionsOnCanvas.erase(it);
            }
            processingStrip.refreshFromCurrentRecording();
            updateVisualizerProcessing();
            updateStatus("PRESET LOADED: " + file.getFileName());
        }
        else
            updateStatus("PRESET LOAD FAILED");
    });
}

void MainComponent::saveBuilderGraphFile()
{
    const juce::File startDir = lastBuilderGraphFile_.existsAsFile()
        ? lastBuilderGraphFile_.getParentDirectory()
        : juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);

    fileChooser = std::make_unique<juce::FileChooser> ("SAVE BUILDER GRAPH", startDir, "*.sbuilder");
    fileChooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc)
                              {
                                  auto file = fc.getResult();
                                  if (file == juce::File())
                                      return;

                                  juce::File saveFile = file.getFileExtension().isEmpty()
                                      ? file.withFileExtension (".sbuilder")
                                      : file;

                                  BuilderGraphPersistence::DocumentMeta meta;
                                  meta.name = saveFile.getFileNameWithoutExtension();
                                  meta.recordingIndex = juce::jmax (0, builderGraph_.getPrimaryRecordingIndex());

                                  juce::String err;
                                  if (BuilderGraphPersistence::saveToFile (builderGraph_, saveFile, err, meta))
                                  {
                                      lastBuilderGraphFile_ = saveFile;
                                      updateStatus ("BUILDER GRAPH SAVED: " + saveFile.getFileName());
                                  }
                                  else
                                      updateStatus ("BUILDER GRAPH SAVE FAILED: " + err);
                              });
}

void MainComponent::loadBuilderGraphFile()
{
    const juce::File startDir = lastBuilderGraphFile_.existsAsFile()
        ? lastBuilderGraphFile_.getParentDirectory()
        : juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);

    fileChooser = std::make_unique<juce::FileChooser> ("OPEN BUILDER GRAPH", startDir, "*.sbuilder");
    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc)
                              {
                                  auto file = fc.getResult();
                                  if (! file.existsAsFile())
                                      return;

                                  BuilderGraphPersistence::DocumentMeta meta;
                                  juce::String err;
                                  if (! BuilderGraphPersistence::loadFromFile (builderGraph_, file, err, &meta))
                                  {
                                      updateStatus ("BUILDER GRAPH LOAD FAILED: " + err);
                                      return;
                                  }

                                  undoBuilderCanvasStack_.clear();
                                  redoBuilderCanvasStack_.clear();
                                  closeBuilderNodeInspector();
                                  builderCanvas.selectNode (-1);
                                  builderCanvas.clearTransientInteractionState();
                                  builderCanvas.updateContentExtentFromGraph();
                                  ++builderGraphRevision_;
                                  lastBuilderGraphFile_ = file;
                                  builderCanvas.repaint();
                                  secondaryToolBar.repaint();
                                  updateStatus ("BUILDER GRAPH LOADED: " + file.getFileName());
                              });
}

void MainComponent::promptNewUserCard()
{
    auto* aw = new juce::AlertWindow ("New card", "Card name:", juce::AlertWindow::QuestionIcon);
    aw->addTextEditor ("name", "My Feature", "Name");
    aw->addButton ("Create", 1, juce::KeyPress (juce::KeyPress::returnKey));
    aw->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    aw->enterModalState (true,
                          juce::ModalCallbackFunction::create ([this, aw] (int result)
                          {
                              if (result == 1)
                              {
                                  UserCardCreator::CreatedCard created;
                                  juce::String err;
                                  if (! UserCardCreator::createUserCard (aw->getTextEditorContents ("name"),
                                                                         created,
                                                                         err))
                                  {
                                      juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
                                                                              "New card",
                                                                              err);
                                  }
                                  else
                                  {
                                      UserCardCreator::registerCreatedCard();
                                      UserCardCreator::revealCardFolder (created.folder);
                                      builderSidePanel.openPanel ("carte");
                                      builderSidePanel.reloadUserCards();
                                      updateStatus ("USER CARD CREATED: " + created.displayName
                                                    + " (" + created.cardId + ")");
                                  }
                              }
                              delete aw;
                          }),
                          true);
}

void MainComponent::updateStatus(const juce::String& text)
{
    statusBar.setText(text, juce::dontSendNotification);
}

double MainComponent::convertVarToDoubleSafe(const juce::var& var, const juce::String& warningMessage)
{
    if (var.isDouble())
    {
        return static_cast<double>(var); // Use static_cast as a direct conversion attempt
    }
    updateStatus(warningMessage);
    return 0.0;
}
