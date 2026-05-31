#include "RunPhaseOrder.h"

namespace RunPhaseOrder
{
namespace
{
// clang-format off
constexpr Entry kEntries[] = {
    { Id::modelSpecSvm,                  "model_spec_svm",                  "--- SVM ---\n", true },
    { Id::modelSpecRiemann,               "model_spec_riemann",              "--- Riemannian classifier ---\n" },
    { Id::modelSpecFilterBank,            "model_spec_filter_bank",          "--- Filter Bank Extractor ---\n" },
    { Id::modelSpecFbcsp,                 "model_spec_fbcsp",                "--- FBCSP classifier spec ---\n" },
    { Id::modelSpecXdawnSpatial,          "model_spec_xdawn_spatial",        "--- xDAWN spatial filter ---\n" },
    { Id::modelSpecXdawnClassifier,       "model_spec_xdawn_classifier",     "--- xDAWN classifier spec ---\n" },
    { Id::dlTensorizer,                   "dl_tensorizer",                   "--- DL tensorizer ---\n" },
    { Id::mlPipelinePreDomainSplitter,     "ml_pipeline_pre_domain_splitter", "--- Domain Splitter ---\n" },
    { Id::mlPipelinePreTransferLearning, "ml_pipeline_pre_transfer_learning", "--- Transfer Learning architecture ---\n" },
    { Id::mlPipelinePreGenerative,         "ml_pipeline_pre_generative",      "--- Generative architecture (GAN/Diffusion) ---\n" },
    { Id::mlPipelinePreAdversarial,      "ml_pipeline_pre_adversarial",     "--- Adversarial Fit ---\n" },
    { Id::mlPipelinePreSyntheticInjector, "ml_pipeline_pre_synthetic_injector", "--- Synthetic Data Injector ---\n" },
    { Id::dlArchitectureAutoencoder,      "dl_architecture_autoencoder",     "--- EEGNet architecture ---\n" },
    { Id::dlArchitectureSpikeEncoder,     "dl_architecture_spike_encoder",   "--- Spike Encoder ---\n" },
    { Id::dlArchitectureSnnBlock,         "dl_architecture_snn_block",       "--- SNN architecture ---\n" },
    { Id::dlArchitectureDeepConvNet,       "dl_architecture_deepconvnet",     "--- DeepConvNet architecture ---\n" },
    { Id::dlArchitectureShallowConvNet,   "dl_architecture_shallowconvnet",  "--- ShallowConvNet architecture ---\n" },
    { Id::dlArchitectureEegTcNet,         "dl_architecture_eeg_tcnet",       "--- EEG-TCNet architecture ---\n" },
    { Id::dlArchitectureEegConformer,      "dl_architecture_eeg_conformer",   "--- EEG-Conformer architecture ---\n" },
    { Id::dlArchitectureTsceptionGnn,      "dl_architecture_tsception_gnn",   "--- TSCeption architecture ---\n" },
    { Id::dlArchitectureEegTransformer,    "dl_architecture_eeg_transformer", "--- EEG-Transformer architecture ---\n" },
    { Id::mlPipeline,                     "ml_pipeline",                     "--- ML pipeline ---\n", true },
    { Id::dlFit,                          "dl_fit",                          "--- DL fit / predict ---\n" },
    { Id::monitorPreTopo,                 "monitor_pre_topo",                nullptr },
    { Id::monitorTopoPsd,                 "monitor_topo_psd",                "--- Topo / PSD monitors ---\n" },
    { Id::monitorFc,                      "monitor_fc",                      "--- FC matrix monitors ---\n" },
    { Id::monitorRiemannManifold,         "monitor_riemann_manifold",        "--- Riemann manifold monitors ---\n" },
    { Id::monitorFbcspSelection,           "monitor_fbcsp_selection",         "--- FBCSP selection viewer ---\n" },
    { Id::monitorXdawnErpTail,            "monitor_xdawn_erp_tail",          "--- xDAWN ERP viewer ---\n" },
};
// clang-format on

static_assert (sizeof (kEntries) / sizeof (kEntries[0]) == kPhaseCount,
               "RunPhaseOrder table must have one entry per Id");
} // namespace

const Entry& entry (Id id) noexcept
{
    const auto idx = static_cast<std::size_t> (id);
    jassert (idx < kPhaseCount);
    return kEntries[idx];
}

const Entry* orderedEntries() noexcept
{
    return kEntries;
}

std::size_t orderedEntryCount() noexcept
{
    return kPhaseCount;
}

juce::String manifestPhase (Id id)
{
    return entry (id).manifestPhase;
}

juce::String consoleHeader (Id id)
{
    const char* h = entry (id).consoleHeader;
    return h != nullptr ? juce::String (h) : juce::String();
}

} // namespace RunPhaseOrder
