#pragma once

#include <JuceHeader.h>
#include <cstddef>

/**
 * Fixed BUILDER ML/DL run phase order (Option B).
 *
 * One entry per legacy console section header in runBuilderMlPipelineOnWorker.
 * manifest.run.phase must match RunPhaseOrder::manifestPhase(id) for each card.
 *
 * INVARIANT: order and console headers must stay byte-identical to pre-refactor runs
 * until golden baselines are intentionally updated.
 *
 * Debt: refactor to compact taxonomy (Option A) post-canary.
 */
namespace RunPhaseOrder
{
enum class Id : std::uint16_t
{
    modelSpecSvm = 0,
    modelSpecRiemann,
    modelSpecFilterBank,
    modelSpecFbcsp,
    modelSpecXdawnSpatial,
    modelSpecXdawnClassifier,
    dlTensorizer,
    mlPipelinePreDomainSplitter,
    mlPipelinePreTransferLearning,
    mlPipelinePreGenerative,
    mlPipelinePreAdversarial,
    mlPipelinePreSyntheticInjector,
    dlArchitectureAutoencoder,
    dlArchitectureSpikeEncoder,
    dlArchitectureSnnBlock,
    dlArchitectureDeepConvNet,
    dlArchitectureShallowConvNet,
    dlArchitectureEegTcNet,
    dlArchitectureEegConformer,
    dlArchitectureTsceptionGnn,
    dlArchitectureEegTransformer,
    mlPipeline,
    dlFit,
    monitorPreTopo,
    monitorTopoPsd,
    monitorFc,
    monitorRiemannManifold,
    monitorFbcspSelection,
    monitorXdawnErpTail,
    count
};

struct Entry
{
    Id id;
    const char* manifestPhase;
    const char* consoleHeader; /** nullptr = no header for this step */
    bool repairEegnetDlMlLinksBefore = false;
};

constexpr std::size_t kPhaseCount = static_cast<std::size_t> (Id::count);

/** Ordered table — do not reorder without updating golden baselines. */
const Entry& entry (Id id) noexcept;
const Entry* orderedEntries() noexcept;
std::size_t orderedEntryCount() noexcept;

juce::String manifestPhase (Id id);
juce::String consoleHeader (Id id);

} // namespace RunPhaseOrder
