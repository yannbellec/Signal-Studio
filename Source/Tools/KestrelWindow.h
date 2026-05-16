#pragma once

#include <JuceHeader.h>
#include "../Utf8Literal.h"
#include "Recording.h"
#include "ModernLookAndFeel.h"
#include "TopoEngine.h"
#include <cmath>
#include <map>
#include <set>
#include <vector>

class KestrelWindow : public juce::DocumentWindow
{
public:
    KestrelWindow(const juce::String& name, Recording* initialRecording);
    ~KestrelWindow() override;

    void resized() override;
    void closeButtonPressed() override;
    void minimiseButtonPressed() override;
    int getDesktopWindowStyleFlags() const override;
    juce::BorderSize<int> getBorderThickness() const override;

    std::function<void()> onClose;

private:
    ModernLookAndFeel modernLookAndFeel;

    class MarginHitImageButton : public juce::ImageButton
    {
    public:
        bool hitTest(int x, int y) override
        {
            return x >= 5 && y >= 5 && x < getWidth() - 5 && y < getHeight() - 5;
        }
    };

    class DisplayScreenComponent : public juce::Component
    {
    public:
        struct UiState
        {
            float c0 = 0.06f;
            float c1 = 0.35f;
            float c2 = 0.35f;
            float c3 = 0.24f;
            int scrollRow = 0;
            int selectedIc = -1;
            bool showClassLabels = false;
            bool menuBlankView = false;
            bool menuTwoColumnView = false;
            bool compMenuMode = false;
        };

        void setRecording(Recording* recording)
        {
            recording_ = recording;
            tableScrollRow_ = 0;
            selectedIcIndex_ = -1;
            selectedIcLinkDataIndex_ = -1;
            selectedIcLinkArea_ = {};
            repaint();
        }

        UiState getUiState() const
        {
            UiState s;
            s.c0 = columnProportions_[0];
            s.c1 = columnProportions_[1];
            s.c2 = columnProportions_[2];
            s.c3 = columnProportions_[3];
            s.scrollRow = tableScrollRow_;
            s.selectedIc = selectedIcIndex_;
            s.showClassLabels = showClassLabels_;
            s.menuBlankView = menuBlankView_;
            s.menuTwoColumnView = menuTwoColumnView_;
            s.compMenuMode = compMenuMode_;
            return s;
        }

        void setUiState(const UiState& s)
        {
            columnProportions_[0] = juce::jmax(0.05f, s.c0);
            columnProportions_[1] = juce::jmax(0.05f, s.c1);
            columnProportions_[2] = juce::jmax(0.05f, s.c2);
            columnProportions_[3] = juce::jmax(0.05f, s.c3);
            tableScrollRow_ = juce::jmax(0, s.scrollRow);
            selectedIcIndex_ = s.selectedIc;
            showClassLabels_ = s.showClassLabels;
            menuBlankView_ = s.menuBlankView;
            menuTwoColumnView_ = (menuBlankView_ ? s.menuTwoColumnView : false);
            compMenuMode_ = (menuTwoColumnView_ ? s.compMenuMode : false);
            selectedIcLinkDataIndex_ = -1;
            selectedIcLinkArea_ = {};
            repaint();
        }

        void setShowClassLabels(bool shouldShow)
        {
            showClassLabels_ = shouldShow;
            repaint();
        }

        bool getShowClassLabels() const noexcept { return showClassLabels_; }

        /* **************************************************************************/

        /** NEURICA — grille 3 colonnes (menu vide / « deux colonnes ») : règle NON NÉGOCIABLE.

            Le viewport affiche TOUJOURS exactement kIcaNeuricaTableVisibleRows lignes de grille
            (10). On n’augmente PAS ce nombre pour « tout montrer » : si le contenu logique
            dépasse (p.ex. Initialization : sous-colonnes Mode d’init / graines / etc.), utiliser le défilement vertical
            icaNeuricaVScroll_ et/ou les sous-scrolls existants (liste d’algorithmes, optimiseur).

            Ne pas repasser à 12, 14, etc. sans décision produit explicite — scroll obligatoire.
        */
        static constexpr int kIcaNeuricaTableVisibleRows = 10;
        /** Colonne milieu Initialization : lignes 0…3 = Mode d’init, Random seed, N restarts, Init amplitude scale (aligné sur lr grille). */
        static constexpr int kIcaNeuricaInitializationMidRows = 4;
        /** Colonne milieu Data : lignes 0…9 (sfreq … crop time ; valeur col. 3 toujours ligne 0). */
        static constexpr int kIcaNeuricaDataMidRows = 10;
        /** Colonne milieu Dimensionality : 5 sous-onglets (valeur col. 3 ligne 0). */
        static constexpr int kIcaNeuricaDimensionalityMidRows = 5;
        static constexpr int kIcaNeuricaStabilityMidRows = 8;
        /** Colonne milieu Rejection : stratégie … passe-haut post-ICA (col. 3 = ligne 0). */
        static constexpr int kIcaNeuricaRejectionMidRows = 9;
        /** Liste d’algorithmes (onglet « Méthode », col. 3) : même fenêtre que la grille. */
        static constexpr int kIcaAlgorithmVisibleSlots = kIcaNeuricaTableVisibleRows;
        /** Colonne milieu (Optimiseur) : ligne 0 = en-tête ; lignes 1…9 = paramètres 1…12 (défilement). */
        static constexpr int kIcaOptimizerMiddleSlots = 9;
        static constexpr int kIcaOptimizerLastParamIndex = 12;
        /** Indices de paramètres 1…12 affichés sur 9 lignes : défilement max = 12 − 9. */
        static constexpr int kIcaOptimizerMaxSubmenuScroll = kIcaOptimizerLastParamIndex - kIcaOptimizerMiddleSlots;

        int maxNeuricaTableVerticalScrollForCurrentMaster() const noexcept
        {
            return 0;
        }

        bool getIcaFasticaDeflationEnabled() const noexcept { return icaFasticaDeflation_; }
        void setIcaFasticaDeflationEnabled(bool enabled)
        {
            if (icaFasticaDeflation_ == enabled)
                return;
            icaFasticaDeflation_ = enabled;
            repaint();
        }

        bool getIcaFasticaExtendedSubgaussian() const noexcept { return icaFasticaExtendedSubgaussian_; }
        void setIcaFasticaExtendedSubgaussian(bool enabled)
        {
            if (icaFasticaExtendedSubgaussian_ == enabled)
                return;
            icaFasticaExtendedSubgaussian_ = enabled;
            repaint();
        }

        /** NEURICA : Déflation / Extended / Contraste / Non-linéarité / β logcosh / Annealisation (voir ``ica_menu_params.py``). */
        void setIcaNeuricaAlgoSupport(bool deflationSupported,
                                      bool extendedSupported,
                                      bool contrastPanelSupported,
                                      const bool contrastRowOk[7],
                                      bool nlPanelSupported,
                                      const bool nlRowOk[8],
                                      const bool initializationRowOk[7])
        {
            bool changed = (icaUiDeflationSupported_ != deflationSupported || icaUiExtendedSupported_ != extendedSupported
                            || icaUiContrastPanelSupported_ != contrastPanelSupported
                            || icaUiNlPanelSupported_ != nlPanelSupported);
            icaUiDeflationSupported_ = deflationSupported;
            icaUiExtendedSupported_ = extendedSupported;
            icaUiContrastPanelSupported_ = contrastPanelSupported;
            icaUiNlPanelSupported_ = nlPanelSupported;
            if (contrastRowOk != nullptr)
            {
                for (int i = 0; i < 7; ++i)
                {
                    if (icaContrastRowSupported_[(size_t) i] != contrastRowOk[i])
                        changed = true;
                    icaContrastRowSupported_[(size_t) i] = contrastRowOk[i];
                }
            }
            if (nlRowOk != nullptr)
            {
                for (int i = 0; i < 8; ++i)
                {
                    if (icaNlRowSupported_[(size_t) i] != nlRowOk[i])
                        changed = true;
                    icaNlRowSupported_[(size_t) i] = nlRowOk[i];
                }
            }
            if (initializationRowOk != nullptr)
            {
                for (int i = 0; i < 7; ++i)
                {
                    if (icaInitializationRowSupported_[(size_t) i] != initializationRowOk[i])
                        changed = true;
                    icaInitializationRowSupported_[(size_t) i] = initializationRowOk[i];
                }
            }
            if (! changed)
                return;

            if (! icaContrastRowSupported_[(size_t) icaContrastSelectedIndex_])
            {
                icaContrastSelectedIndex_ = 0;
                for (int i = 0; i < 7; ++i)
                {
                    if (icaContrastRowSupported_[(size_t) i])
                    {
                        icaContrastSelectedIndex_ = i;
                        break;
                    }
                }
            }
            if (! icaNlRowSupported_[(size_t) icaNlSelectedIndex_])
            {
                icaNlSelectedIndex_ = 0;
                for (int i = 0; i < 8; ++i)
                {
                    if (icaNlRowSupported_[(size_t) i])
                    {
                        icaNlSelectedIndex_ = i;
                        break;
                    }
                }
            }
            if (! icaInitializationRowSupported_[(size_t) icaInitializationPresetIndex_])
            {
                icaInitializationPresetIndex_ = 0;
                for (int i = 0; i < 7; ++i)
                {
                    if (icaInitializationRowSupported_[(size_t) i])
                    {
                        icaInitializationPresetIndex_ = i;
                        break;
                    }
                }
            }

            const bool badDefl = !deflationSupported && icaMiddleTabRow_ == 1 && selectedCellCol_ == 2
                                 && selectedCellRow_ >= 0 && selectedCellRow_ <= 1;
            const bool badExt = !extendedSupported && icaMiddleTabRow_ == 2 && selectedCellCol_ == 2
                                && selectedCellRow_ >= 0 && selectedCellRow_ <= 1;
            const bool badCt = !contrastPanelSupported && icaMiddleTabRow_ == 3 && selectedCellCol_ == 2;
            const bool badNl = !nlPanelSupported && icaMiddleTabRow_ == 4 && selectedCellCol_ == 2;
            const juce::String ck = icaNeuricaAlgorithmKeyContext_.trim().toLowerCase();
            const bool algoHasBetaPane = (ck == "fastica" || ck == "rica" || ck == "sica" || ck == "kica" || ck == "tica"
                                          || ck == "slowica" || ck == "robustica" || ck == "complex-ica" || ck == "group-ica"
                                          || ck == "flow-ica");
            const bool badBeta = !algoHasBetaPane && icaMiddleTabRow_ == 5 && selectedCellCol_ == 2;
            const bool algoHasAnnealPane = (ck == "vae-ica" || ck == "ivae" || ck == "tcl");
            const bool badAnneal = !algoHasAnnealPane && icaMiddleTabRow_ == 6 && selectedCellCol_ == 2;
            const bool algoHasBatchPane = (ck == "vae-ica" || ck == "ivae" || ck == "tcl");
            const bool badBatch = !algoHasBatchPane && icaMiddleTabRow_ == 7 && selectedCellCol_ == 2;
            const bool algoHasParallelPane = (ck == "fastica" || ck == "infomax" || ck == "extended-infomax"
                                              || ck == "picard" || ck == "picard-o" || ck == "group-ica"
                                              || ck == "vae-ica" || ck == "ivae" || ck == "tcl");
            const bool badParallel = !algoHasParallelPane && icaMiddleTabRow_ == 8 && selectedCellCol_ == 2;
            const bool algoHasOptimizerPane = (ck == "vae-ica" || ck == "ivae" || ck == "flow-ica" || ck == "tcl");
            const bool badOptimizer = !algoHasOptimizerPane && icaMasterSelectedRow_ == 1 && selectedCellCol_ == 2;
            if (badDefl || badExt || badCt || badNl || badBeta || badAnneal || badBatch || badParallel || badOptimizer)
            {
                selectedCellCol_ = 1;
                selectedCellRow_ = (icaMasterSelectedRow_ == 0 ? juce::jlimit(0, 8, icaMiddleTabRow_)
                                                             : (icaMasterSelectedRow_ == 1
                                                                    ? juce::jlimit(0, kIcaOptimizerLastParamIndex, icaOptimizerParamRow_)
                                                                    : 0));
            }
            repaint();
        }

        juce::String getIcaContrastFunKey() const noexcept
        {
            static const juce::String keys[7] = { "logcosh", "exp", "cube", "pow3", "skew", "gauss", "user-defined" };
            return keys[(size_t) juce::jlimit(0, 6, icaContrastSelectedIndex_)];
        }

        void setIcaContrastFunKey(const juce::String& key)
        {
            static const juce::String keys[7] = { "logcosh", "exp", "cube", "pow3", "skew", "gauss", "user-defined" };
            const juce::String k = key.trim().toLowerCase();
            for (int i = 0; i < 7; ++i)
            {
                if (keys[(size_t) i] == k)
                {
                    icaContrastSelectedIndex_ = i;
                    recomputeIcaLogcoshBetaPane();
                    repaint();
                    return;
                }
            }
            recomputeIcaLogcoshBetaPane();
            repaint();
        }

        juce::String getIcaNonlinearityKey() const noexcept
        {
            static const juce::String keys[8] = {
                "tanh", "sigmoid", "atanh", "relu", "leaky_relu", "elu", "swish", "gelu"
            };
            return keys[(size_t) juce::jlimit(0, 7, icaNlSelectedIndex_)];
        }

        void setIcaNonlinearityKey(const juce::String& key)
        {
            static const juce::String keys[8] = {
                "tanh", "sigmoid", "atanh", "relu", "leaky_relu", "elu", "swish", "gelu"
            };
            juce::String k = key.trim().toLowerCase();
            k = k.replaceCharacter(' ', '_');
            if (k == "leakyrelu")
                k = "leaky_relu";
            for (int i = 0; i < 8; ++i)
            {
                if (keys[(size_t) i] == k)
                {
                    icaNlSelectedIndex_ = i;
                    recomputeIcaLogcoshBetaPane();
                    repaint();
                    return;
                }
            }
            recomputeIcaLogcoshBetaPane();
            repaint();
        }

        void setIcaNeuricaAlgorithmKeyContext(const juce::String& key) noexcept
        {
            icaNeuricaAlgorithmKeyContext_ = key.trim().toLowerCase();
        }

        bool getIcaUiBetaPaneByAlgorithm() const noexcept { return icaUiBetaPaneByAlgorithm_; }

        void recomputeIcaLogcoshBetaPane() noexcept
        {
            const juce::String k = icaNeuricaAlgorithmKeyContext_.trim().toLowerCase();
            icaUiBetaPaneByAlgorithm_ = (k == "fastica" || k == "rica" || k == "sica" || k == "kica" || k == "tica"
                                           || k == "slowica" || k == "robustica" || k == "complex-ica" || k == "group-ica"
                                           || k == "flow-ica");
            const bool logcosh = (getIcaContrastFunKey() == "logcosh");
            const bool tanhPath = (k == "fastica") || (getIcaNonlinearityKey() == "tanh");
            icaBetaPresetsClickable_ = icaUiBetaPaneByAlgorithm_ && logcosh && tanhPath;
            if (! icaUiBetaPaneByAlgorithm_ && icaMiddleTabRow_ == 5)
            {
                icaMiddleTabRow_ = 0;
                selectedCellCol_ = 1;
                selectedCellRow_ = 0;
            }
        }

        bool getIcaUiAnnealPanelByAlgorithm() const noexcept { return icaUiAnnealPanelByAlgorithm_; }

        void recomputeIcaAnnealPane() noexcept
        {
            const juce::String k = icaNeuricaAlgorithmKeyContext_.trim().toLowerCase();
            icaUiAnnealPanelByAlgorithm_ = (k == "vae-ica" || k == "ivae" || k == "tcl");
            if (! icaUiAnnealPanelByAlgorithm_ && icaMiddleTabRow_ == 6)
            {
                icaMiddleTabRow_ = 0;
                selectedCellCol_ = 1;
                selectedCellRow_ = 0;
            }
        }

        bool getIcaUiBatchPanelByAlgorithm() const noexcept { return icaUiBatchPanelByAlgorithm_; }

        void recomputeIcaBatchPane() noexcept
        {
            const juce::String k = icaNeuricaAlgorithmKeyContext_.trim().toLowerCase();
            icaUiBatchPanelByAlgorithm_ = (k == "vae-ica" || k == "ivae" || k == "tcl");
            if (! icaUiBatchPanelByAlgorithm_ && icaMiddleTabRow_ == 7)
            {
                icaMiddleTabRow_ = 0;
                selectedCellCol_ = 1;
                selectedCellRow_ = 0;
            }
        }

        bool getIcaUiParallelPanelByAlgorithm() const noexcept { return icaUiParallelPanelByAlgorithm_; }

        void recomputeIcaParallelPane() noexcept
        {
            const juce::String k = icaNeuricaAlgorithmKeyContext_.trim().toLowerCase();
            icaUiParallelPanelByAlgorithm_ = (k == "fastica" || k == "infomax" || k == "extended-infomax"
                                                || k == "picard" || k == "picard-o" || k == "group-ica"
                                                || k == "vae-ica" || k == "ivae" || k == "tcl");
            if (! icaUiParallelPanelByAlgorithm_ && icaMiddleTabRow_ == 8)
            {
                icaMiddleTabRow_ = 0;
                selectedCellCol_ = 1;
                selectedCellRow_ = 0;
            }
        }

        int getIcaNWorkers() const noexcept
        {
            static constexpr int presets[8] = { 1, 2, 4, 8, 12, 16, 24, 32 };
            const int i = juce::jlimit(0, 7, icaNWorkersPresetIndex_);
            return presets[(size_t) i];
        }

        void setIcaNWorkers(int value) noexcept
        {
            static constexpr int presets[8] = { 1, 2, 4, 8, 12, 16, 24, 32 };
            int best = 0;
            int bestDiff = 1 << 30;
            for (int i = 0; i < 8; ++i)
            {
                const int d = std::abs(presets[(size_t) i] - value);
                if (d < bestDiff)
                {
                    bestDiff = d;
                    best = i;
                }
            }
            icaNWorkersPresetIndex_ = best;
            repaint();
        }

        bool getIcaUiOptimizerPanelByAlgorithm() const noexcept { return icaUiOptimizerPanelByAlgorithm_; }

        void recomputeIcaOptimizerPane() noexcept
        {
            const juce::String k = icaNeuricaAlgorithmKeyContext_.trim().toLowerCase();
            icaUiOptimizerPanelByAlgorithm_ = (k == "vae-ica" || k == "ivae" || k == "flow-ica" || k == "tcl");
            if (! icaUiOptimizerPanelByAlgorithm_ && icaMasterSelectedRow_ == 1)
            {
                icaMasterSelectedRow_ = 0;
                icaMiddleTabRow_ = 0;
                selectedCellCol_ = 1;
                selectedCellRow_ = 0;
            }
        }

        void recomputeIcaRandomSeedRow() noexcept
        {
            const juce::String k = icaNeuricaAlgorithmKeyContext_.trim().toLowerCase();
            icaUiRandomSeedSupportedByAlgorithm_ = (k != "sobi" && k != "jade" && k != "amica");
        }

        juce::String getIcaOptimizerKey() const noexcept
        {
            static const juce::String keys[9] = {
                "natural_gradient", "lbfgs", "sgd_momentum", "adam", "adamw",
                "conjugate_gradient", "newton_raphson", "trust_region", "quasi_newton"
            };
            return keys[(size_t) juce::jlimit(0, 8, icaOptimizerPresetIndex_)];
        }

        void setIcaOptimizerKey(const juce::String& key) noexcept
        {
            static const juce::String keys[9] = {
                "natural_gradient", "lbfgs", "sgd_momentum", "adam", "adamw",
                "conjugate_gradient", "newton_raphson", "trust_region", "quasi_newton"
            };
            juce::String k = key.trim().toLowerCase().replace("-", "_");
            if (k == "sgd")
                k = "sgd_momentum";
            for (int i = 0; i < 9; ++i)
            {
                if (keys[(size_t) i] == k)
                {
                    icaOptimizerPresetIndex_ = i;
                    repaint();
                    return;
                }
            }
            repaint();
        }

        double getIcaLearningRate() const noexcept
        {
            static constexpr double presets[8] = { 1.0e-5, 5.0e-5, 1.0e-4, 5.0e-4, 1.0e-3, 3.0e-3, 1.0e-2, 3.0e-2 };
            const int i = juce::jlimit(0, 7, icaLearningRatePresetIndex_);
            return presets[(size_t) i];
        }

        void setIcaLearningRate(double value) noexcept
        {
            static constexpr double presets[8] = { 1.0e-5, 5.0e-5, 1.0e-4, 5.0e-4, 1.0e-3, 3.0e-3, 1.0e-2, 3.0e-2 };
            int best = 4;
            double bestDiff = 1.0e9;
            for (int i = 0; i < 8; ++i)
            {
                const double d = std::abs(presets[(size_t) i] - value);
                if (d < bestDiff)
                {
                    bestDiff = d;
                    best = i;
                }
            }
            icaLearningRatePresetIndex_ = best;
            repaint();
        }

        bool getIcaAdaptiveLrEnabled() const noexcept { return icaAdaptiveLrEnabled_; }

        void setIcaAdaptiveLrEnabled(bool on) noexcept
        {
            if (icaAdaptiveLrEnabled_ == on)
                return;
            icaAdaptiveLrEnabled_ = on;
            repaint();
        }

        juce::String getIcaLrScheduleKey() const noexcept
        {
            static const juce::String keys[4] = { "constant", "step_decay", "cosine", "warm_restart" };
            return keys[(size_t) juce::jlimit(0, 3, icaLrScheduleIndex_)];
        }

        void setIcaLrScheduleKey(const juce::String& key) noexcept
        {
            static const juce::String keys[4] = { "constant", "step_decay", "cosine", "warm_restart" };
            juce::String k = key.trim().toLowerCase().replace("-", "_");
            if (k == "warmrestart")
                k = "warm_restart";
            for (int i = 0; i < 4; ++i)
            {
                if (keys[(size_t) i] == k)
                {
                    icaLrScheduleIndex_ = i;
                    repaint();
                    return;
                }
            }
            repaint();
        }

        double getIcaMomentum() const noexcept
        {
            static constexpr double presets[7] = { 0.90, 0.85, 0.80, 0.75, 0.70, 0.95, 0.60 };
            const int i = juce::jlimit(0, 6, icaMomentumPresetIndex_);
            return presets[(size_t) i];
        }

        void setIcaMomentum(double value) noexcept
        {
            static constexpr double presets[7] = { 0.90, 0.85, 0.80, 0.75, 0.70, 0.95, 0.60 };
            int best = 4;
            double bestDiff = 1.0e9;
            for (int i = 0; i < 7; ++i)
            {
                const double d = std::abs(presets[(size_t) i] - value);
                if (d < bestDiff)
                {
                    bestDiff = d;
                    best = i;
                }
            }
            icaMomentumPresetIndex_ = best;
            repaint();
        }

        double getIcaAdamEpsilon() const noexcept
        {
            static constexpr double presets[7] = { 1.0e-10, 1.0e-9, 1.0e-8, 1.0e-7, 1.0e-6, 1.0e-5, 1.0e-4 };
            const int i = juce::jlimit(0, 6, icaAdamEpsilonPresetIndex_);
            return presets[(size_t) i];
        }

        void setIcaAdamEpsilon(double value) noexcept
        {
            static constexpr double presets[7] = { 1.0e-10, 1.0e-9, 1.0e-8, 1.0e-7, 1.0e-6, 1.0e-5, 1.0e-4 };
            int best = 2;
            double bestDiff = 1.0e9;
            for (int i = 0; i < 7; ++i)
            {
                const double d = std::abs(presets[(size_t) i] - value);
                if (d < bestDiff)
                {
                    bestDiff = d;
                    best = i;
                }
            }
            icaAdamEpsilonPresetIndex_ = best;
            repaint();
        }

        double getIcaWeightDecay() const noexcept
        {
            static constexpr double presets[7] = { 0.0, 1.0e-6, 1.0e-5, 1.0e-4, 1.0e-3, 1.0e-2, 5.0e-2 };
            const int i = juce::jlimit(0, 6, icaWeightDecayPresetIndex_);
            return presets[(size_t) i];
        }

        void setIcaWeightDecay(double value) noexcept
        {
            static constexpr double presets[7] = { 0.0, 1.0e-6, 1.0e-5, 1.0e-4, 1.0e-3, 1.0e-2, 5.0e-2 };
            int best = 0;
            double bestDiff = 1.0e9;
            for (int i = 0; i < 7; ++i)
            {
                const double d = std::abs(presets[(size_t) i] - value);
                if (d < bestDiff)
                {
                    bestDiff = d;
                    best = i;
                }
            }
            icaWeightDecayPresetIndex_ = best;
            repaint();
        }

        bool getIcaGradientClippingEnabled() const noexcept { return icaGradientClippingEnabled_; }
        void setIcaGradientClippingEnabled(bool enabled) noexcept
        {
            icaGradientClippingEnabled_ = enabled;
            repaint();
        }

        double getIcaGradientClipValue() const noexcept
        {
            static constexpr double presets[7] = { 0.1, 0.5, 1.0, 2.0, 5.0, 10.0, 20.0 };
            const int i = juce::jlimit(0, 6, icaGradientClipValuePresetIndex_);
            return presets[(size_t) i];
        }

        void setIcaGradientClipValue(double value) noexcept
        {
            static constexpr double presets[7] = { 0.1, 0.5, 1.0, 2.0, 5.0, 10.0, 20.0 };
            int best = 2;
            double bestDiff = 1.0e9;
            for (int i = 0; i < 7; ++i)
            {
                const double d = std::abs(presets[(size_t) i] - value);
                if (d < bestDiff)
                {
                    bestDiff = d;
                    best = i;
                }
            }
            icaGradientClipValuePresetIndex_ = best;
            repaint();
        }

        int getIcaMaxIterations() const noexcept
        {
            static constexpr int presets[7] = { 25, 50, 75, 100, 150, 200, 300 };
            const int i = juce::jlimit(0, 6, icaMaxIterationsPresetIndex_);
            return presets[(size_t) i];
        }

        void setIcaMaxIterations(int value) noexcept
        {
            static constexpr int presets[7] = { 25, 50, 75, 100, 150, 200, 300 };
            int best = 3;
            int bestDiff = 1 << 30;
            for (int i = 0; i < 7; ++i)
            {
                const int d = std::abs(presets[(size_t) i] - value);
                if (d < bestDiff)
                {
                    bestDiff = d;
                    best = i;
                }
            }
            icaMaxIterationsPresetIndex_ = best;
            repaint();
        }

        double getIcaTolerance() const noexcept
        {
            static constexpr double presets[7] = { 1.0e-8, 1.0e-7, 1.0e-6, 1.0e-5, 1.0e-4, 1.0e-3, 1.0e-2 };
            const int i = juce::jlimit(0, 6, icaTolerancePresetIndex_);
            return presets[(size_t) i];
        }

        void setIcaTolerance(double value) noexcept
        {
            static constexpr double presets[7] = { 1.0e-8, 1.0e-7, 1.0e-6, 1.0e-5, 1.0e-4, 1.0e-3, 1.0e-2 };
            int best = 2;
            double bestDiff = 1.0e9;
            for (int i = 0; i < 7; ++i)
            {
                const double d = std::abs(presets[(size_t) i] - value);
                if (d < bestDiff)
                {
                    bestDiff = d;
                    best = i;
                }
            }
            icaTolerancePresetIndex_ = best;
            repaint();
        }

        int getIcaEarlyStoppingPatience() const noexcept
        {
            static constexpr int presets[7] = { 3, 5, 8, 12, 16, 24, 32 };
            const int i = juce::jlimit(0, 6, icaEarlyStoppingPatiencePresetIndex_);
            return presets[(size_t) i];
        }

        void setIcaEarlyStoppingPatience(int value) noexcept
        {
            static constexpr int presets[7] = { 3, 5, 8, 12, 16, 24, 32 };
            int best = 3;
            int bestDiff = 1 << 30;
            for (int i = 0; i < 7; ++i)
            {
                const int d = std::abs(presets[(size_t) i] - value);
                if (d < bestDiff)
                {
                    bestDiff = d;
                    best = i;
                }
            }
            icaEarlyStoppingPatiencePresetIndex_ = best;
            repaint();
        }

        bool getIcaNesterovMomentumEnabled() const noexcept { return icaNesterovMomentumEnabled_; }
        void setIcaNesterovMomentumEnabled(bool enabled) noexcept
        {
            icaNesterovMomentumEnabled_ = enabled;
            repaint();
        }

        juce::String getIcaInitializationKey() const noexcept
        {
            static const juce::String keys[7] = {
                "random_gaussian", "pca_warm_start", "svd", "sobi", "prior_model", "identity", "user_matrix"
            };
            return keys[(size_t) juce::jlimit(0, 6, icaInitializationPresetIndex_)];
        }
        void setIcaInitializationKey(const juce::String& key) noexcept
        {
            static const juce::String keys[7] = {
                "random_gaussian", "pca_warm_start", "svd", "sobi", "prior_model", "identity", "user_matrix"
            };
            static const juce::String legacy[7] = {
                "xavier_uniform", "xavier_normal", "kaiming_uniform", "kaiming_normal", "orthogonal", "identity", "default"
            };
            const juce::String k = key.trim().toLowerCase();
            for (int i = 0; i < 7; ++i)
            {
                if (keys[(size_t) i] == k)
                {
                    icaInitializationPresetIndex_ = i;
                    repaint();
                    return;
                }
            }
            for (int i = 0; i < 7; ++i)
            {
                if (legacy[(size_t) i] == k)
                {
                    icaInitializationPresetIndex_ = (i == 6 ? 5 : 0);
                    repaint();
                    return;
                }
            }
            repaint();
        }

        bool getIcaRandomSeedAuto() const noexcept { return icaRandomSeedAuto_; }
        void setIcaRandomSeedAuto(bool v) noexcept
        {
            if (icaRandomSeedAuto_ == v)
                return;
            icaRandomSeedAuto_ = v;
            repaint();
        }
        int getIcaRandomSeedFixedValue() const noexcept { return icaRandomSeedFixedValue_; }
        void setIcaRandomSeedFixedValue(int v) noexcept
        {
            v = juce::jlimit(0, 2147483647, v);
            if (icaRandomSeedFixedValue_ == v)
                return;
            icaRandomSeedFixedValue_ = v;
            repaint();
        }
        bool getIcaUiRandomSeedSupportedByAlgorithm() const noexcept { return icaUiRandomSeedSupportedByAlgorithm_; }

        bool getIcaNRestartsAuto() const noexcept { return icaNRestartsAuto_; }
        void setIcaNRestartsAuto(bool v) noexcept
        {
            if (icaNRestartsAuto_ == v)
                return;
            icaNRestartsAuto_ = v;
            repaint();
        }
        int getIcaNRestartsFixedValue() const noexcept { return icaNRestartsFixedValue_; }
        void setIcaNRestartsFixedValue(int v) noexcept
        {
            v = juce::jlimit(1, 64, v);
            if (icaNRestartsFixedValue_ == v)
                return;
            icaNRestartsFixedValue_ = v;
            repaint();
        }

        bool getIcaInitAmplitudeScaleAuto() const noexcept { return icaInitAmplitudeScaleAuto_; }
        void setIcaInitAmplitudeScaleAuto(bool v) noexcept
        {
            if (icaInitAmplitudeScaleAuto_ == v)
                return;
            icaInitAmplitudeScaleAuto_ = v;
            repaint();
        }
        double getIcaInitAmplitudeScaleFixedValue() const noexcept { return icaInitAmplitudeScaleFixedValue_; }
        void setIcaInitAmplitudeScaleFixedValue(double v) noexcept
        {
            if (! std::isfinite(v))
                v = 1.0;
            v = juce::jlimit(1.0e-12, 1.0e12, v);
            if (icaInitAmplitudeScaleFixedValue_ == v)
                return;
            icaInitAmplitudeScaleFixedValue_ = v;
            repaint();
        }

        juce::String getIcaBatchModeKey() const noexcept
        {
            static const juce::String keys[3] = { "full", "mini", "stochastic" };
            return keys[(size_t) juce::jlimit(0, 2, icaBatchModeIndex_)];
        }

        void setIcaBatchModeKey(const juce::String& key)
        {
            static const juce::String keys[3] = { "full", "mini", "stochastic" };
            const juce::String k = key.trim().toLowerCase();
            for (int i = 0; i < 3; ++i)
            {
                if (keys[(size_t) i] == k)
                {
                    icaBatchModeIndex_ = i;
                    repaint();
                    return;
                }
            }
            repaint();
        }

        int getIcaBatchSize() const noexcept
        {
            static constexpr int presets[7] = { 16, 32, 64, 128, 256, 512, 1024 };
            const int i = juce::jlimit(0, 6, icaBatchSizePresetIndex_);
            return presets[(size_t) i];
        }

        void setIcaBatchSize(int value) noexcept
        {
            static constexpr int presets[7] = { 16, 32, 64, 128, 256, 512, 1024 };
            int best = 2;
            int bestDiff = 1 << 30;
            for (int i = 0; i < 7; ++i)
            {
                const int d = std::abs(presets[(size_t) i] - value);
                if (d < bestDiff)
                {
                    bestDiff = d;
                    best = i;
                }
            }
            icaBatchSizePresetIndex_ = best;
            repaint();
        }

        bool getIcaAnnealEnabled() const noexcept { return icaAnnealEnabled_; }

        void setIcaAnnealEnabled(bool on) noexcept
        {
            if (icaAnnealEnabled_ == on)
                return;
            icaAnnealEnabled_ = on;
            repaint();
        }

        juce::String getIcaAnnealScheduleKey() const noexcept
        {
            static const juce::String keys[3] = { "linear", "cosine", "exponential" };
            return keys[(size_t) juce::jlimit(0, 2, icaAnnealScheduleIndex_)];
        }

        void setIcaAnnealScheduleKey(const juce::String& key)
        {
            static const juce::String keys[3] = { "linear", "cosine", "exponential" };
            const juce::String k = key.trim().toLowerCase();
            for (int i = 0; i < 3; ++i)
            {
                if (keys[(size_t) i] == k)
                {
                    icaAnnealScheduleIndex_ = i;
                    repaint();
                    return;
                }
            }
        }

        double getIcaLogcoshBeta() const noexcept
        {
            static constexpr double presets[8] = { 0.1, 0.25, 0.5, 0.75, 1.0, 1.25, 1.5, 2.0 };
            const int i = juce::jlimit(0, 7, icaBetaSelectedIndex_);
            return presets[(size_t) i];
        }

        void setIcaLogcoshBeta(double value) noexcept
        {
            static constexpr double presets[8] = { 0.1, 0.25, 0.5, 0.75, 1.0, 1.25, 1.5, 2.0 };
            int best = 4;
            double bestDiff = 1.0e9;
            for (int i = 0; i < 8; ++i)
            {
                const double d = std::abs(presets[(size_t) i] - value);
                if (d < bestDiff)
                {
                    bestDiff = d;
                    best = i;
                }
            }
            icaBetaSelectedIndex_ = best;
            repaint();
        }

        int getIcaAlgorithmMiddleTabRow() const noexcept { return icaMiddleTabRow_; }
        void setIcaAlgorithmMiddleTabRow(int row)
        {
            const int r = juce::jlimit(0, 8, row);
            if (icaMiddleTabRow_ == r)
                return;
            icaMiddleTabRow_ = r;
            repaint();
        }

        int getIcaInitializationMiddleTabRow() const noexcept { return icaInitializationMiddleTabRow_; }
        void setIcaInitializationMiddleTabRow(int tabRow) noexcept
        {
            const int t = juce::jlimit(0, 3, tabRow);
            if (icaInitializationMiddleTabRow_ == t)
                return;
            icaInitializationMiddleTabRow_ = t;
            repaint();
        }

        void setMenuBlankView(bool shouldShow)
        {
            menuBlankView_ = shouldShow;
            selectedIcLinkDataIndex_ = -1;
            selectedIcLinkArea_ = {};
            repaint();
        }

        bool getMenuBlankView() const noexcept { return menuBlankView_; }

        void setMenuTwoColumnView(bool shouldShow)
        {
            menuTwoColumnView_ = shouldShow;
            if (menuTwoColumnView_)
                menuBlankView_ = true;
            if (! shouldShow)
            {
                selectedCellRow_ = -1;
                selectedCellCol_ = -1;
                icaMasterSelectedRow_ = 0;
                icaMiddleTabRow_ = 0;
                        icaSubmenuScroll_ = 0;
                icaNeuricaVScroll_ = 0;
                icaInitializationMiddleTabRow_ = 0;
                compMenuMode_ = false;
            }
            selectedIcLinkDataIndex_ = -1;
            selectedIcLinkArea_ = {};
            repaint();
        }

        bool getMenuTwoColumnView() const noexcept { return menuTwoColumnView_; }
        void setCompMenuMode(bool enabled) noexcept
        {
            compMenuMode_ = enabled;
            if (! enabled)
                compSelectedMomentRow_ = -1;
            repaint();
        }
        bool getCompMenuMode() const noexcept { return compMenuMode_; }

        void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override
        {
            if (menuBlankView_ && menuTwoColumnView_)
            {
                auto bounds = getLocalBounds().toFloat();
                const float bandHeight = juce::jmax(30.0f, bounds.getHeight() * 0.075f);
                const float subBandHeight = juce::jmax(16.0f, bandHeight * 0.62f);
                auto algoBand = bounds.withHeight(bandHeight);
                auto subBand = algoBand.withTop(algoBand.getBottom()).withHeight(subBandHeight);
                const float bottomBandHeight = ((bandHeight * 3.0f) / 1.8f) * 0.78f;
                auto bottomBand = bounds.withTop(bounds.getBottom() - bottomBandHeight).withHeight(bottomBandHeight);
                auto tableArea = bounds.withTop(subBand.getBottom() + 4.0f).withBottom(bottomBand.getY() - 4.0f);
                const float tw = tableArea.getWidth();
                const float xRightThird = tableArea.getX() + (2.0f / 3.0f) * tw;
                if (compMenuMode_ && tableArea.contains(e.position))
                {
                    const int icCount = recording_ != nullptr ? (int) recording_->icaTimeCourses.size() : 0;
                    const int maxSubScroll = juce::jmax(0, icCount - 8);
                    if (wheel.deltaY < -0.001f)
                        icaSubmenuScroll_ = juce::jmin(maxSubScroll, icaSubmenuScroll_ + 1);
                    else if (wheel.deltaY > 0.001f)
                        icaSubmenuScroll_ = juce::jmax(0, icaSubmenuScroll_ - 1);
                    if (onNeuricaPersistRequest != nullptr)
                        onNeuricaPersistRequest();
                    repaint();
                    return;
                }
                const float xMidThird = tableArea.getX() + (1.0f / 3.0f) * tw;
                if (tableArea.contains(e.position) && e.position.x >= xMidThird && e.position.x < xRightThird
                    && icaMasterSelectedRow_ == 1)
                {
                    const int maxOptScroll = kIcaOptimizerMaxSubmenuScroll;
                    if (wheel.deltaY < -0.001f)
                        icaOptimizerSubmenuScroll_ = juce::jmin(maxOptScroll, icaOptimizerSubmenuScroll_ + 1);
                    else if (wheel.deltaY > 0.001f)
                        icaOptimizerSubmenuScroll_ = juce::jmax(0, icaOptimizerSubmenuScroll_ - 1);
                    if (onNeuricaPersistRequest != nullptr)
                        onNeuricaPersistRequest();
                    repaint();
                    return;
                }
                if (tableArea.contains(e.position) && e.position.x >= xRightThird
                    && icaMasterSelectedRow_ == 0 && icaMiddleTabRow_ == 0 && algorithmEntries_.size() > 0)
                {
                    const int maxSubScroll = juce::jmax(0, (int) algorithmEntries_.size() - kIcaAlgorithmVisibleSlots);
                    if (wheel.deltaY < -0.001f)
                        icaSubmenuScroll_ = juce::jmin(maxSubScroll, icaSubmenuScroll_ + 1);
                    else if (wheel.deltaY > 0.001f)
                        icaSubmenuScroll_ = juce::jmax(0, icaSubmenuScroll_ - 1);
                    if (icaMiddleTabRow_ == 0 && algorithmEntries_.size() > 0)
                    {
                        selectedCellCol_ = 2;
                        const int si = selectedAlgorithmEntry_;
                        selectedCellRow_ = juce::jlimit(0, kIcaAlgorithmVisibleSlots - 1, si - icaSubmenuScroll_);
                    }
                    if (onNeuricaPersistRequest != nullptr)
                        onNeuricaPersistRequest();
                    repaint();
                    return;
                }
                if (tableArea.contains(e.position) && icaMasterSelectedRow_ == 2)
                {
                    const int maxVS = maxNeuricaTableVerticalScrollForCurrentMaster();
                    if (maxVS > 0)
                    {
                        if (wheel.deltaY < -0.001f)
                            icaNeuricaVScroll_ = juce::jmin(maxVS, icaNeuricaVScroll_ + 1);
                        else if (wheel.deltaY > 0.001f)
                            icaNeuricaVScroll_ = juce::jmax(0, icaNeuricaVScroll_ - 1);
                        if (onNeuricaPersistRequest != nullptr)
                            onNeuricaPersistRequest();
                        repaint();
                        return;
                    }
                }
                if (tableArea.contains(e.position) && e.position.x >= xRightThird && icaMasterSelectedRow_ == 5
                    && selectedCellCol_ == 2 && selectedCellRow_ == 0 && icaStabilityMiddleTabRow_ == 3
                    && icaStabilityCondMonitorEnabled_)
                {
                    const float cw = tw / 3.0f;
                    const float cellLeft = tableArea.getX() + 2.0f * cw;
                    const float relX = e.position.x - cellLeft;
                    if (relX >= cw * (2.0f / 3.0f))
                    {
                        if (wheel.deltaY < -0.001f)
                            icaStabilityCondThreshold_ = juce::jmin(1.0e18, icaStabilityCondThreshold_ * 1.15);
                        else if (wheel.deltaY > 0.001f)
                            icaStabilityCondThreshold_ = juce::jmax(1.0e3, icaStabilityCondThreshold_ / 1.15);
                        if (onNeuricaPersistRequest != nullptr)
                            onNeuricaPersistRequest();
                        repaint();
                        return;
                    }
                }
                if (tableArea.contains(e.position) && e.position.x >= xRightThird && icaMasterSelectedRow_ == 6
                    && selectedCellCol_ == 2 && selectedCellRow_ == 0)
                {
                    const float cw = tw / 3.0f;
                    const float cellLeft = tableArea.getX() + 2.0f * cw;
                    const float relX = e.position.x - cellLeft;
                    const int rtm = icaRejectionMiddleTabRow_;
                    const bool inc = wheel.deltaY < -0.001f;
                    const bool dec = wheel.deltaY > 0.001f;
                    if (inc || dec)
                    {
                        if (rtm == 2)
                            icaRejectionSoftAlpha_ = juce::jlimit(0.0, 1.0,
                                                                 icaRejectionSoftAlpha_ + (inc ? 0.02 : -0.02));
                        else if (rtm == 3)
                        {
                            if (relX < cw * 0.5f)
                                icaRejectionBandFmin_ = juce::jlimit(0.01, 1.0e6,
                                                                     icaRejectionBandFmin_ + (inc ? 0.25 : -0.25));
                            else
                                icaRejectionBandFmax_ = juce::jlimit(0.01, 1.0e6,
                                                                     icaRejectionBandFmax_ + (inc ? 0.25 : -0.25));
                            if (icaRejectionBandFmax_ < icaRejectionBandFmin_ + 0.1)
                                icaRejectionBandFmax_ = icaRejectionBandFmin_ + 0.1;
                        }
                        else if (rtm == 6 && icaRejectionWaveletOn_ && relX >= cw * 0.5f)
                            icaRejectionWaveletLevel_ = juce::jlimit(1, 16, icaRejectionWaveletLevel_ + (inc ? 1 : -1));
                        else if (rtm == 8)
                            icaRejectionPostHighpassHz_ = juce::jlimit(0.0, 500.0,
                                                                       icaRejectionPostHighpassHz_ + (inc ? 0.1 : -0.1));
                        if (onNeuricaPersistRequest != nullptr)
                            onNeuricaPersistRequest();
                        repaint();
                        return;
                    }
                }
            }

            const int chCount = recording_ != nullptr ? (int) recording_->channels.size() : 0;
            const int icCount = recording_ != nullptr ? (int) recording_->icaTimeCourses.size() : 0;
            const int dataRows = juce::jmax(chCount, icCount);
            const int maxStart = juce::jmax(0, dataRows - 9); // 9 lignes data + 1 ligne header = 10 visibles

            if (wheel.deltaY < -0.001f)
                tableScrollRow_ = juce::jmin(maxStart, tableScrollRow_ + 1);
            else if (wheel.deltaY > 0.001f)
                tableScrollRow_ = juce::jmax(0, tableScrollRow_ - 1);

            repaint();
        }

        void setAlgorithmMetrics(const juce::String& kept,
                                 const juce::String& rej,
                                 const juce::String& brain,
                                 const juce::String& snr)
        {
            keptValue_ = kept.isNotEmpty() ? kept : juce::String("0");
            rejValue_ = rej.isNotEmpty() ? rej : juce::String("0");
            brainValue_ = brain.isNotEmpty() ? brain : juce::String("-");
            snrValue_ = snr.isNotEmpty() ? snr : juce::String("-");
            repaint();
        }

        void setAlgorithmName(const juce::String& name)
        {
            algorithmName_ = name.isNotEmpty() ? name : juce::String("FastICA");
            repaint();
        }

        void setAlgorithmEntries(const juce::StringArray& entries, int selectedIndex)
        {
            algorithmEntries_ = entries;
            selectedAlgorithmEntry_ = juce::jlimit(0, juce::jmax(0, algorithmEntries_.size() - 1), selectedIndex);
            const int n = (int) algorithmEntries_.size();
            const int maxSub = juce::jmax(0, n - kIcaAlgorithmVisibleSlots);

            // Bandeau du haut / run / sous-menu Algorithm : même index — surligner la ligne droite visible.
            if (menuBlankView_ && menuTwoColumnView_ && n > 0 && icaMasterSelectedRow_ == 0)
            {
                const int si = selectedAlgorithmEntry_;
                int scroll = si - kIcaAlgorithmVisibleSlots / 2;
                scroll = juce::jlimit(0, maxSub, scroll);
                icaSubmenuScroll_ = scroll;
                if (icaMiddleTabRow_ == 0)
                {
                    selectedCellRow_ = juce::jlimit(0, kIcaAlgorithmVisibleSlots - 1, si - scroll);
                    selectedCellCol_ = 2;
                }
            }
            else
            {
                icaSubmenuScroll_ = juce::jlimit(0, maxSub, icaSubmenuScroll_);
            }

            repaint();
        }

        /** Après changement d’onglet milieu (refresh), garde la surbrillance colonne milieu cohérente avec ``icaMiddleTabRow_``. */
        void syncNeuricaTableSelectionWithMiddleTab() noexcept
        {
            if (! menuBlankView_ || ! menuTwoColumnView_)
                return;
            if (icaMasterSelectedRow_ == 0)
            {
                if (selectedCellCol_ == 1)
                    selectedCellRow_ = juce::jlimit(0, 8, icaMiddleTabRow_);
            }
            else if (icaMasterSelectedRow_ == 1)
            {
                if (selectedCellCol_ == 1)
                {
                    icaOptimizerParamRow_ = juce::jlimit(0, kIcaOptimizerLastParamIndex, icaOptimizerParamRow_);
                    clampIcaOptimizerSubmenuScrollToSelection();
                    syncNeuricaOptimizerMiddleColumnRowFromParam();
                }
                if (selectedCellCol_ == 2)
                {
                    if (icaOptimizerParamRow_ == 0)
                        selectedCellRow_ = juce::jlimit(0, 8, icaOptimizerPresetIndex_);
                    else if (icaOptimizerParamRow_ == 1)
                        selectedCellRow_ = juce::jlimit(0, 7, icaLearningRatePresetIndex_);
                    else if (icaOptimizerParamRow_ == 2)
                        selectedCellRow_ = (icaAdaptiveLrEnabled_ ? 1 : 0);
                    else if (icaOptimizerParamRow_ == 3)
                        selectedCellRow_ = juce::jlimit(0, 3, icaLrScheduleIndex_);
                    else if (icaOptimizerParamRow_ == 4)
                        selectedCellRow_ = juce::jlimit(0, 6, icaMomentumPresetIndex_);
                    else if (icaOptimizerParamRow_ == 5)
                        selectedCellRow_ = juce::jlimit(0, 6, icaAdamEpsilonPresetIndex_);
                    else if (icaOptimizerParamRow_ == 6)
                        selectedCellRow_ = juce::jlimit(0, 6, icaWeightDecayPresetIndex_);
                    else if (icaOptimizerParamRow_ == 7)
                        selectedCellRow_ = (icaGradientClippingEnabled_ ? 1 : 0);
                    else if (icaOptimizerParamRow_ == 8)
                        selectedCellRow_ = juce::jlimit(0, 6, icaGradientClipValuePresetIndex_);
                    else if (icaOptimizerParamRow_ == 9)
                        selectedCellRow_ = juce::jlimit(0, 6, icaMaxIterationsPresetIndex_);
                    else if (icaOptimizerParamRow_ == 10)
                        selectedCellRow_ = juce::jlimit(0, 6, icaTolerancePresetIndex_);
                    else if (icaOptimizerParamRow_ == 11)
                        selectedCellRow_ = juce::jlimit(0, 6, icaEarlyStoppingPatiencePresetIndex_);
                    else if (icaOptimizerParamRow_ == 12)
                        selectedCellRow_ = (icaNesterovMomentumEnabled_ ? 1 : 0);
                }
            }
            else if (icaMasterSelectedRow_ == 2)
            {
                if (selectedCellCol_ == 1)
                    selectedCellRow_ = juce::jlimit(0, kIcaNeuricaInitializationMidRows - 1, icaInitializationMiddleTabRow_);
                else if (selectedCellCol_ == 2)
                {
                    const int t = icaInitializationMiddleTabRow_;
                    if (t == 0)
                        selectedCellRow_ = juce::jlimit(0, 6, icaInitializationPresetIndex_);
                    else
                        selectedCellRow_ = juce::jlimit(0, 1, selectedCellRow_);
                }
            }
            else if (icaMasterSelectedRow_ == 3)
            {
                if (selectedCellCol_ == 1)
                    selectedCellRow_ = juce::jlimit(0, kIcaNeuricaDataMidRows - 1, icaDataMiddleTabRow_);
                else if (selectedCellCol_ == 2)
                    selectedCellRow_ = 0;
            }
            else if (icaMasterSelectedRow_ == 4)
            {
                if (selectedCellCol_ == 1)
                    selectedCellRow_ = juce::jlimit(0, kIcaNeuricaDimensionalityMidRows - 1, icaDimensionalityMiddleTabRow_);
                else if (selectedCellCol_ == 2)
                    selectedCellRow_ = 0;
            }
            else if (icaMasterSelectedRow_ == 5)
            {
                if (selectedCellCol_ == 1)
                    selectedCellRow_ = juce::jlimit(0, kIcaNeuricaStabilityMidRows - 1, icaStabilityMiddleTabRow_);
                else if (selectedCellCol_ == 2)
                    selectedCellRow_ = 0;
            }
            else if (icaMasterSelectedRow_ == 6)
            {
                if (selectedCellCol_ == 1)
                    selectedCellRow_ = juce::jlimit(0, kIcaNeuricaRejectionMidRows - 1, icaRejectionMiddleTabRow_);
                else if (selectedCellCol_ == 2)
                    selectedCellRow_ = 0;
            }
        }

        /** Restaure ligne/colonne surlignées + master + scroll liste algos (JSON Kestrel). */
        void restoreNeuricaTableGridFromPersisted(int masterRow, int cellRow, int cellCol, int algoScroll) noexcept
        {
            const int mr = juce::jlimit(0, 6, masterRow);
            if (icaMasterMenuLabel(mr).isNotEmpty())
                icaMasterSelectedRow_ = mr;
            else
                icaMasterSelectedRow_ = 0;
            const int n = (int) algorithmEntries_.size();
            const int maxSub = juce::jmax(0, n - kIcaAlgorithmVisibleSlots);
            icaSubmenuScroll_ = juce::jlimit(0, maxSub, algoScroll);
            selectedCellCol_ = juce::jlimit(0, 2, cellCol);
            selectedCellRow_ = juce::jlimit(0, 13, cellRow);
            if (icaMasterSelectedRow_ == 0 && icaMiddleTabRow_ == 0 && selectedCellCol_ == 2 && n > 0)
            {
                const int si = selectedAlgorithmEntry_;
                selectedCellRow_ = juce::jlimit(0, kIcaAlgorithmVisibleSlots - 1, si - icaSubmenuScroll_);
            }
            if (icaMasterSelectedRow_ == 1 && selectedCellCol_ == 1)
                icaOptimizerParamRow_ = juce::jlimit(0, kIcaOptimizerLastParamIndex, icaOptimizerParamRow_);
            if (icaMasterSelectedRow_ == 1 && selectedCellCol_ == 2)
            {
                if (icaOptimizerParamRow_ == 0)
                    selectedCellRow_ = juce::jlimit(0, 8, icaOptimizerPresetIndex_);
                else if (icaOptimizerParamRow_ == 1)
                    selectedCellRow_ = juce::jlimit(0, 7, icaLearningRatePresetIndex_);
                else if (icaOptimizerParamRow_ == 2)
                    selectedCellRow_ = (icaAdaptiveLrEnabled_ ? 1 : 0);
                else if (icaOptimizerParamRow_ == 3)
                    selectedCellRow_ = juce::jlimit(0, 3, icaLrScheduleIndex_);
                else if (icaOptimizerParamRow_ == 4)
                    selectedCellRow_ = juce::jlimit(0, 6, icaMomentumPresetIndex_);
                else if (icaOptimizerParamRow_ == 5)
                    selectedCellRow_ = juce::jlimit(0, 6, icaAdamEpsilonPresetIndex_);
                else if (icaOptimizerParamRow_ == 6)
                    selectedCellRow_ = juce::jlimit(0, 6, icaWeightDecayPresetIndex_);
                else if (icaOptimizerParamRow_ == 7)
                    selectedCellRow_ = (icaGradientClippingEnabled_ ? 1 : 0);
                else if (icaOptimizerParamRow_ == 8)
                    selectedCellRow_ = juce::jlimit(0, 6, icaGradientClipValuePresetIndex_);
                else if (icaOptimizerParamRow_ == 9)
                    selectedCellRow_ = juce::jlimit(0, 6, icaMaxIterationsPresetIndex_);
                else if (icaOptimizerParamRow_ == 10)
                    selectedCellRow_ = juce::jlimit(0, 6, icaTolerancePresetIndex_);
                else if (icaOptimizerParamRow_ == 11)
                    selectedCellRow_ = juce::jlimit(0, 6, icaEarlyStoppingPatiencePresetIndex_);
                else if (icaOptimizerParamRow_ == 12)
                    selectedCellRow_ = (icaNesterovMomentumEnabled_ ? 1 : 0);
            }
            if (icaMasterSelectedRow_ == 2 && selectedCellCol_ == 2)
            {
                const int t = icaInitializationMiddleTabRow_;
                if (t == 0)
                    selectedCellRow_ = juce::jlimit(0, 6, icaInitializationPresetIndex_);
                else
                    selectedCellRow_ = juce::jlimit(0, 1, selectedCellRow_);
            }
            if (icaMasterSelectedRow_ == 2 && selectedCellCol_ == 1)
                selectedCellRow_ = juce::jlimit(0, kIcaNeuricaInitializationMidRows - 1, icaInitializationMiddleTabRow_);
            if (icaMasterSelectedRow_ == 3 && selectedCellCol_ == 1)
                selectedCellRow_ = juce::jlimit(0, kIcaNeuricaDataMidRows - 1, icaDataMiddleTabRow_);
            if (icaMasterSelectedRow_ == 3 && selectedCellCol_ == 2)
                selectedCellRow_ = 0;
            if (icaMasterSelectedRow_ == 4 && selectedCellCol_ == 1)
                selectedCellRow_ = juce::jlimit(0, kIcaNeuricaDimensionalityMidRows - 1, icaDimensionalityMiddleTabRow_);
            if (icaMasterSelectedRow_ == 4 && selectedCellCol_ == 2)
                selectedCellRow_ = 0;
            if (icaMasterSelectedRow_ == 5 && selectedCellCol_ == 1)
                selectedCellRow_ = juce::jlimit(0, kIcaNeuricaStabilityMidRows - 1, icaStabilityMiddleTabRow_);
            if (icaMasterSelectedRow_ == 5 && selectedCellCol_ == 2)
                selectedCellRow_ = 0;
            if (icaMasterSelectedRow_ == 6 && selectedCellCol_ == 1)
                selectedCellRow_ = juce::jlimit(0, kIcaNeuricaRejectionMidRows - 1, icaRejectionMiddleTabRow_);
            if (icaMasterSelectedRow_ == 6 && selectedCellCol_ == 2)
                selectedCellRow_ = 0;
        }

        int getIcaMasterMenuRow() const noexcept { return icaMasterSelectedRow_; }
        void setIcaMasterMenuRow(int row) noexcept
        {
            const int r = juce::jlimit(0, 6, row);
            const int next = icaMasterMenuLabel(r).isNotEmpty() ? r : 0;
            if (next != icaMasterSelectedRow_)
            {
                icaNeuricaVScroll_ = 0;
                if (next == 2)
                    icaInitializationMiddleTabRow_ = 0;
                else if (next == 3)
                    icaDataMiddleTabRow_ = 0;
                else if (next == 4)
                    icaDimensionalityMiddleTabRow_ = 0;
                else if (next == 5)
                    icaStabilityMiddleTabRow_ = 0;
                else if (next == 6)
                    icaRejectionMiddleTabRow_ = 0;
            }
            icaMasterSelectedRow_ = next;
            repaint();
        }
        int getIcaAlgorithmSubmenuScroll() const noexcept { return icaSubmenuScroll_; }
        int getIcaOptimizerSubmenuScroll() const noexcept { return icaOptimizerSubmenuScroll_; }
        int getIcaOptimizerParamRow() const noexcept { return icaOptimizerParamRow_; }
        int getIcaNeuricaGridCellRow() const noexcept { return selectedCellRow_; }
        int getIcaNeuricaGridCellCol() const noexcept { return selectedCellCol_; }

        int getIcaStabilityMiddleTabRow() const noexcept { return icaStabilityMiddleTabRow_; }
        int getIcaStabilityGpuIndex() const noexcept { return icaStabilityGpuIndex_; }
        int getIcaStabilityWRegIndex() const noexcept { return icaStabilityWRegIndex_; }
        int getIcaStabilityOrthoIndex() const noexcept { return icaStabilityOrthoIndex_; }
        int getIcaStabilitySignFlipIndex() const noexcept { return icaStabilitySignFlipIndex_; }
        int getIcaStabilitySortIndex() const noexcept { return icaStabilitySortIndex_; }
        bool getIcaStabilityPrecisionFloat32() const noexcept { return icaStabilityPrecisionFloat32_; }
        juce::String getIcaStabilityDeviceKey() const noexcept
        {
            static const char* keys[3] = { "cuda", "mps", "cpu" };
            return keys[(size_t) juce::jlimit(0, 2, icaStabilityGpuIndex_)];
        }
        juce::String getIcaStabilityWRegKey() const noexcept { return icaStabilityWRegIndex_ == 0 ? "tikhonov" : "none"; }
        bool getIcaStabilityCondMonitorEnabled() const noexcept { return icaStabilityCondMonitorEnabled_; }
        double getIcaStabilityCondThreshold() const noexcept { return icaStabilityCondThreshold_; }
        juce::String getIcaStabilityOrthogonalizationKey() const noexcept
        {
            static const char* keys[4] = { "gram-schmidt", "symmetric", "qr", "none" };
            return keys[(size_t) juce::jlimit(0, 3, icaStabilityOrthoIndex_)];
        }
        bool getIcaStabilitySymmetricDecorrelation() const noexcept { return icaStabilitySymmetricDecorr_; }
        juce::String getIcaStabilitySignFlipKey() const noexcept
        {
            static const char* keys[3] = { "none", "max_abs", "pos_kurtosis" };
            return keys[(size_t) juce::jlimit(0, 2, icaStabilitySignFlipIndex_)];
        }
        juce::String getIcaStabilitySortKey() const noexcept
        {
            static const char* keys[5] = { "kurtosis", "variance", "neg_entropy", "dom_frequency", "user" };
            return keys[(size_t) juce::jlimit(0, 4, icaStabilitySortIndex_)];
        }

        int getIcaRejectionMiddleTabRow() const noexcept { return icaRejectionMiddleTabRow_; }
        int getIcaRejectionStrategyIndex() const noexcept { return icaRejectionStrategyIndex_; }
        bool getIcaRejectionComponentsAuto() const noexcept { return icaRejectionComponentsAuto_; }
        juce::String getIcaRejectionManualIndices() const noexcept { return icaRejectionManualIndices_; }
        double getIcaRejectionSoftAlpha() const noexcept { return icaRejectionSoftAlpha_; }
        double getIcaRejectionBandFmin() const noexcept { return icaRejectionBandFmin_; }
        double getIcaRejectionBandFmax() const noexcept { return icaRejectionBandFmax_; }
        int getIcaRejectionRerefIndex() const noexcept { return icaRejectionRerefIndex_; }
        int getIcaRejectionInterpIndex() const noexcept { return icaRejectionInterpIndex_; }
        bool getIcaRejectionWaveletOn() const noexcept { return icaRejectionWaveletOn_; }
        int getIcaRejectionWaveletLevel() const noexcept { return icaRejectionWaveletLevel_; }
        bool getIcaRejectionBaselineOn() const noexcept { return icaRejectionBaselineOn_; }
        double getIcaRejectionPostHighpassHz() const noexcept { return icaRejectionPostHighpassHz_; }

        void setIcaRejectionManualIndices(const juce::String& s) noexcept
        {
            juce::String t = s.trim();
            if (t.length() > 256)
                t = t.substring(0, 256);
            icaRejectionManualIndices_ = t;
            repaint();
        }

        void restoreIcaRejectionFromPersisted(int midTab,
                                              int stratIdx,
                                              bool compAuto,
                                              const juce::String& manual,
                                              double softA,
                                              double bfmin,
                                              double bfmax,
                                              int reref,
                                              int interp,
                                              bool wavOn,
                                              int wavLv,
                                              bool baseOn,
                                              double hpHz) noexcept
        {
            icaRejectionMiddleTabRow_ = juce::jlimit(0, kIcaNeuricaRejectionMidRows - 1, midTab);
            icaRejectionStrategyIndex_ = juce::jlimit(0, 5, stratIdx);
            icaRejectionComponentsAuto_ = compAuto;
            icaRejectionManualIndices_ = manual.trim().substring(0, 256);
            icaRejectionSoftAlpha_ = juce::jlimit(0.0, 1.0, softA);
            icaRejectionBandFmin_ = juce::jlimit(0.01, 1.0e6, bfmin);
            icaRejectionBandFmax_ = juce::jlimit(0.01, 1.0e6, bfmax);
            if (icaRejectionBandFmax_ < icaRejectionBandFmin_)
            {
                const double swapTmp = icaRejectionBandFmin_;
                icaRejectionBandFmin_ = icaRejectionBandFmax_;
                icaRejectionBandFmax_ = swapTmp;
            }
            icaRejectionRerefIndex_ = juce::jlimit(0, 2, reref);
            icaRejectionInterpIndex_ = juce::jlimit(0, 2, interp);
            icaRejectionWaveletOn_ = wavOn;
            icaRejectionWaveletLevel_ = juce::jlimit(1, 16, wavLv);
            icaRejectionBaselineOn_ = baseOn;
            icaRejectionPostHighpassHz_ = juce::jlimit(0.0, 1.0e6, hpHz);
            repaint();
        }

        void restoreIcaStabilityFromPersisted(int midTab,
                                              bool precF32,
                                              int gpuIdx,
                                              int wRegIdx,
                                              bool condOn,
                                              double condTh,
                                              int orthoIdx,
                                              bool symDec,
                                              int signIdx,
                                              int sortIdx) noexcept
        {
            icaStabilityMiddleTabRow_ = juce::jlimit(0, kIcaNeuricaStabilityMidRows - 1, midTab);
            icaStabilityPrecisionFloat32_ = precF32;
            icaStabilityGpuIndex_ = juce::jlimit(0, 2, gpuIdx);
            icaStabilityWRegIndex_ = juce::jlimit(0, 1, wRegIdx);
            icaStabilityCondMonitorEnabled_ = condOn;
            icaStabilityCondThreshold_ = juce::jlimit(1.0e3, 1.0e18, condTh);
            icaStabilityOrthoIndex_ = juce::jlimit(0, 3, orthoIdx);
            icaStabilitySymmetricDecorr_ = symDec;
            icaStabilitySignFlipIndex_ = juce::jlimit(0, 2, signIdx);
            icaStabilitySortIndex_ = juce::jlimit(0, 4, sortIdx);
            repaint();
        }

        /** Garde le défilement du sous-menu Optimiseur dans les bornes et la sélection visible (comme la liste Algorithm). */
        void clampIcaOptimizerSubmenuScrollToSelection() noexcept
        {
            if (icaOptimizerParamRow_ <= 0)
            {
                icaOptimizerSubmenuScroll_ = 0;
                return;
            }
            const int lo = juce::jmax(0, icaOptimizerParamRow_ - kIcaOptimizerMiddleSlots);
            const int hi = juce::jmin(kIcaOptimizerMaxSubmenuScroll, icaOptimizerParamRow_ - 1);
            if (lo <= hi)
                icaOptimizerSubmenuScroll_ = juce::jlimit(lo, hi, icaOptimizerSubmenuScroll_);
            else
                icaOptimizerSubmenuScroll_ = juce::jlimit(0, kIcaOptimizerMaxSubmenuScroll, icaOptimizerSubmenuScroll_);
        }

        /** Restauration JSON : paramètre logique + scroll liste milieu (voir ``icaOptimizerParamRow`` / ``icaOptimizerSubmenuScroll``). */
        void restoreIcaOptimizerNavigationFromPersisted(int paramRow, int submenuScroll) noexcept
        {
            icaOptimizerParamRow_ = juce::jlimit(0, kIcaOptimizerLastParamIndex, paramRow);
            icaOptimizerSubmenuScroll_ = juce::jlimit(0, kIcaOptimizerMaxSubmenuScroll, submenuScroll);
            clampIcaOptimizerSubmenuScrollToSelection();
            syncNeuricaOptimizerMiddleColumnRowFromParam();
        }

        /** Aligne la ligne surlignée (col. 1) sur ``icaOptimizerParamRow_`` et le défilement courant. */
        void syncNeuricaOptimizerMiddleColumnRowFromParam() noexcept
        {
            if (icaMasterSelectedRow_ != 1 || selectedCellCol_ != 1)
                return;
            if (icaOptimizerParamRow_ <= 0)
                selectedCellRow_ = 0;
            else
                selectedCellRow_ = juce::jlimit(1, 9, icaOptimizerParamRow_ - icaOptimizerSubmenuScroll_);
        }

        void mouseMove(const juce::MouseEvent& e) override
        {
            auto bounds = getLocalBounds().toFloat();
            const float bandHeight = juce::jmax(30.0f, bounds.getHeight() * 0.075f);
            auto algoBand = bounds.withHeight(bandHeight);
            const float arrowSize = juce::jmax(8.0f, bandHeight * 0.22f);
            const float sideInset = juce::jmax(14.0f, bandHeight * 0.30f);
            const float midY = algoBand.getCentreY();
            const float leftX = algoBand.getX() + sideInset;
            const float rightX = algoBand.getRight() - sideInset;
            const auto leftHit = juce::Rectangle<float>(leftX - arrowSize * 0.6f, midY - arrowSize * 1.4f,
                                                        arrowSize * 2.2f, arrowSize * 2.8f);
            const auto rightHit = juce::Rectangle<float>(rightX - arrowSize * 1.6f, midY - arrowSize * 1.4f,
                                                         arrowSize * 2.2f, arrowSize * 2.8f);
            if (leftHit.contains(e.position) || rightHit.contains(e.position))
            {
                if (activeSeparatorDrag_ < 0)
                    setMouseCursor(juce::MouseCursor::PointingHandCursor);
                return;
            }

            const float subBandHeight = juce::jmax(16.0f, bandHeight * 0.62f);
            auto subBand = bounds.withHeight(bandHeight).withTop(bounds.getY() + bandHeight).withHeight(subBandHeight);
            const float bottomBandHeight = ((bandHeight * 3.0f) / 1.8f) * 0.78f;
            auto bottomBand = bounds.withTop(bounds.getBottom() - bottomBandHeight).withHeight(bottomBandHeight);
            auto tableArea = bounds.withTop(subBand.getBottom() + 4.0f).withBottom(bottomBand.getY() - 4.0f);
            if (!tableArea.contains(e.position))
            {
                if (activeSeparatorDrag_ < 0)
                    setMouseCursor(juce::MouseCursor::NormalCursor);
                return;
            }

            const float columnGap = juce::jmax(10.0f, tableArea.getWidth() * 0.012f);
            const float totalGap = columnGap * 3.0f;
            const float usableW = juce::jmax(120.0f, tableArea.getWidth() - totalGap);
            const float sumProp = juce::jmax(1.0e-6f, columnProportions_[0] + columnProportions_[1] + columnProportions_[2] + columnProportions_[3]);
            const float c1w = usableW * (columnProportions_[0] / sumProp);
            const float c2w = usableW * (columnProportions_[1] / sumProp);
            const float c3w = usableW * (columnProportions_[2] / sumProp);
            const float c4w = usableW * (columnProportions_[3] / sumProp);
            auto col1 = juce::Rectangle<float>(tableArea.getX(), tableArea.getY(), c1w, tableArea.getHeight());
            auto col2 = juce::Rectangle<float>(col1.getRight() + columnGap, tableArea.getY(), c2w, tableArea.getHeight());
            auto col3 = juce::Rectangle<float>(col2.getRight() + columnGap, tableArea.getY(), c3w, tableArea.getHeight());
            auto col4 = juce::Rectangle<float>(col3.getRight() + columnGap, tableArea.getY(), c4w, tableArea.getHeight());
            juce::ignoreUnused(col4);

            const float sep1X = col1.getRight() + columnGap * 0.5f;
            const float sep2X = col2.getRight() + columnGap * 0.5f;
            const float sep3X = col3.getRight() + columnGap * 0.5f;
            const float hitRadius = juce::jmax(5.0f, columnGap * 0.45f);
            const bool nearSeparator = std::abs(e.position.x - sep1X) <= hitRadius
                                    || std::abs(e.position.x - sep2X) <= hitRadius
                                    || std::abs(e.position.x - sep3X) <= hitRadius;
            if (activeSeparatorDrag_ < 0)
                setMouseCursor(nearSeparator ? juce::MouseCursor::LeftRightResizeCursor
                                             : juce::MouseCursor::NormalCursor);
        }

        void mouseDown(const juce::MouseEvent& e) override
        {
            if (selectedIcLinkDataIndex_ >= 0 && selectedIcLinkArea_.contains(e.position))
            {
                showDetailedScalpMap(selectedIcLinkDataIndex_);
                return;
            }

            auto bounds = getLocalBounds().toFloat();
            const float bandHeight = juce::jmax(30.0f, bounds.getHeight() * 0.075f);
            auto algoBand = bounds.withHeight(bandHeight);
            const float arrowSize = juce::jmax(8.0f, bandHeight * 0.22f);
            const float sideInset = juce::jmax(14.0f, bandHeight * 0.30f);
            const float midY = algoBand.getCentreY();
            const float leftX = algoBand.getX() + sideInset;
            const float rightX = algoBand.getRight() - sideInset;
            const auto leftHit = juce::Rectangle<float>(leftX - arrowSize * 0.6f, midY - arrowSize * 1.4f,
                                                        arrowSize * 2.2f, arrowSize * 2.8f);
            const auto rightHit = juce::Rectangle<float>(rightX - arrowSize * 1.6f, midY - arrowSize * 1.4f,
                                                         arrowSize * 2.2f, arrowSize * 2.8f);
            if (leftHit.contains(e.position))
            {
                if (onAlgorithmStepRequest != nullptr)
                    onAlgorithmStepRequest(-1);
                return;
            }
            if (rightHit.contains(e.position))
            {
                if (onAlgorithmStepRequest != nullptr)
                    onAlgorithmStepRequest(+1);
                return;
            }

            const float subBandHeight = juce::jmax(16.0f, bandHeight * 0.62f);
            auto subBand = bounds.withHeight(bandHeight).withTop(bounds.getY() + bandHeight).withHeight(subBandHeight);
            const float bottomBandHeight = ((bandHeight * 3.0f) / 1.8f) * 0.78f;
            auto bottomBand = bounds.withTop(bounds.getBottom() - bottomBandHeight).withHeight(bottomBandHeight);
            auto tableArea = bounds.withTop(subBand.getBottom() + 4.0f).withBottom(bottomBand.getY() - 4.0f);
            if (!tableArea.contains(e.position))
                return;

            const int visibleRows = compMenuMode_ ? 8 : kIcaNeuricaTableVisibleRows;
            const float rowH = tableArea.getHeight() / (float) visibleRows;

            // Vue ICA 3 colonnes: traiter AVANT les hit-tests 4-colonnes / col3 (sinon "Algorithm" n'est jamais cliquable).
            if (menuBlankView_ && menuTwoColumnView_)
            {
                const int row = juce::jlimit(0, visibleRows - 1, (int) std::floor((e.position.y - tableArea.getY()) / rowH));
                const int lr = compMenuMode_ ? row : (row + icaNeuricaVScroll_);
                const float tx = tableArea.getX();
                const float tw = tableArea.getWidth();
                const float cw = tw / 3.0f;
                int col = 0;
                if (e.position.x >= tx + 2.0f * cw)
                    col = 2;
                else if (e.position.x >= tx + cw)
                    col = 1;
                selectedCellRow_ = lr;
                selectedCellCol_ = col;

                if (compMenuMode_)
                {
                    if (col == 0)
                    {
                        const int icCount = recording_ != nullptr ? (int) recording_->icaTimeCourses.size() : 0;
                        const int icIdx = icaSubmenuScroll_ + row;
                        if (icIdx >= 0 && icIdx < icCount)
                            selectedIcIndex_ = icIdx;
                        else
                            selectedIcIndex_ = -1;
                        compSelectedMomentRow_ = -1;
                    }
                    else if (col == 1)
                    {
                        if (row >= 0 && row <= 14 && selectedIcIndex_ >= 0)
                            compSelectedMomentRow_ = row;
                    }
                    repaint();
                    return;
                }

                if (col == 0)
                {
                    if (icaMasterMenuLabel(lr).isNotEmpty())
                    {
                        if (lr == 1 && ! icaUiOptimizerPanelByAlgorithm_)
                        {
                            repaint();
                            return;
                        }
                        icaMasterSelectedRow_ = lr;
                        icaMiddleTabRow_ = 0;
                        icaSubmenuScroll_ = 0;
                        icaNeuricaVScroll_ = 0;
                        if (lr == 1)
                        {
                            // Vue Optimizer: toujours entrer sur le paramètre 1 (type d'optimiseur),
                            // pour éviter de garder un état visuel précédent ambigu.
                            icaOptimizerParamRow_ = 0;
                            icaOptimizerSubmenuScroll_ = 0;
                            selectedCellRow_ = 0;
                            selectedCellCol_ = 1;
                        }
                        else if (lr == 2)
                        {
                            icaInitializationMiddleTabRow_ = 0;
                            selectedCellRow_ = 0;
                            selectedCellCol_ = 1;
                        }
                        else if (lr == 3)
                        {
                            icaDataMiddleTabRow_ = 0;
                            selectedCellRow_ = 0;
                            selectedCellCol_ = 1;
                        }
                        else if (lr == 4)
                        {
                            icaDimensionalityMiddleTabRow_ = 0;
                            selectedCellRow_ = 0;
                            selectedCellCol_ = 1;
                        }
                        else if (lr == 5)
                        {
                            icaStabilityMiddleTabRow_ = 0;
                            selectedCellRow_ = 0;
                            selectedCellCol_ = 1;
                        }
                        else if (lr == 6)
                        {
                            icaRejectionMiddleTabRow_ = 0;
                            selectedCellRow_ = 0;
                            selectedCellCol_ = 1;
                        }
                    }
                    repaint();
                    return;
                }

                // Colonne milieu : chaque ligne (sous Algorithm) = onglet pour le contenu colonne 3.
                if (col == 1)
                {
                    if (icaMasterSelectedRow_ == 2)
                    {
                        if (lr >= 0 && lr <= 3)
                        {
                            icaInitializationMiddleTabRow_ = lr;
                            selectedCellRow_ = lr;
                            selectedCellCol_ = 1;
                        }
                        repaint();
                        return;
                    }
                    if (icaMasterSelectedRow_ == 3)
                    {
                        if (lr >= 0 && lr < kIcaNeuricaDataMidRows)
                        {
                            icaDataMiddleTabRow_ = lr;
                            selectedCellRow_ = lr;
                            selectedCellCol_ = 1;
                        }
                        repaint();
                        return;
                    }
                    if (icaMasterSelectedRow_ == 4)
                    {
                        if (lr >= 0 && lr < kIcaNeuricaDimensionalityMidRows)
                        {
                            icaDimensionalityMiddleTabRow_ = lr;
                            selectedCellRow_ = lr;
                            selectedCellCol_ = 1;
                        }
                        repaint();
                        return;
                    }
                    if (icaMasterSelectedRow_ == 5)
                    {
                        if (lr >= 0 && lr < kIcaNeuricaStabilityMidRows)
                        {
                            icaStabilityMiddleTabRow_ = lr;
                            selectedCellRow_ = lr;
                            selectedCellCol_ = 1;
                        }
                        repaint();
                        return;
                    }
                    if (icaMasterSelectedRow_ == 6)
                    {
                        if (lr >= 0 && lr < kIcaNeuricaRejectionMidRows)
                        {
                            icaRejectionMiddleTabRow_ = lr;
                            selectedCellRow_ = lr;
                            selectedCellCol_ = 1;
                        }
                        repaint();
                        return;
                    }
                    if (icaMasterSelectedRow_ == 1)
                    {
                        if (row >= 0 && row <= 9)
                        {
                            if (row == 0)
                                icaOptimizerParamRow_ = 0;
                            else
                                icaOptimizerParamRow_ = juce::jlimit(1, kIcaOptimizerLastParamIndex,
                                                                      row + icaOptimizerSubmenuScroll_);
                            clampIcaOptimizerSubmenuScrollToSelection();
                            syncNeuricaOptimizerMiddleColumnRowFromParam();
                        }
                        selectedCellCol_ = 1;
                        repaint();
                        return;
                    }
                    if (icaMasterSelectedRow_ == 0 && lr >= 0 && lr <= 8)
                    {
                        if (lr == 1 && ! icaUiDeflationSupported_)
                        {
                            repaint();
                            return;
                        }
                        if (lr == 2 && ! icaUiExtendedSupported_)
                        {
                            repaint();
                            return;
                        }
                        if (lr == 3 && ! icaUiContrastPanelSupported_)
                        {
                            repaint();
                            return;
                        }
                        if (lr == 4 && ! icaUiNlPanelSupported_)
                        {
                            repaint();
                            return;
                        }
                        if (lr == 5 && ! icaUiBetaPaneByAlgorithm_)
                        {
                            repaint();
                            return;
                        }
                        if (lr == 6 && ! icaUiAnnealPanelByAlgorithm_)
                        {
                            repaint();
                            return;
                        }
                        if (lr == 7 && ! icaUiBatchPanelByAlgorithm_)
                        {
                            repaint();
                            return;
                        }
                        if (lr == 8 && ! icaUiParallelPanelByAlgorithm_)
                        {
                            repaint();
                            return;
                        }
                        icaMiddleTabRow_ = lr;
                        selectedCellRow_ = lr;
                        selectedCellCol_ = 1;
                    }
                    repaint();
                    return;
                }

                // Initialization : onglet colonne 2 → colonne 3 exclusive (cf. ``icaInitializationMiddleTabRow_``).
                if (icaMasterSelectedRow_ == 2)
                {
                    const int it = icaInitializationMiddleTabRow_;
                    if (col == 2 && it == 0 && lr >= 0 && lr <= 6)
                    {
                        const int p = lr;
                        if (p >= 0 && p < 7 && icaInitializationRowSupported_[(size_t) p])
                        {
                            icaInitializationPresetIndex_ = p;
                            selectedCellRow_ = lr;
                            selectedCellCol_ = 2;
                        }
                    }
                    else if (col == 2 && it == 1 && lr == 0 && icaUiRandomSeedSupportedByAlgorithm_)
                    {
                        const float rel = e.position.x - (tx + 2.0f * cw);
                        if (rel < cw * 0.5f)
                            icaRandomSeedAuto_ = true;
                        else
                            icaRandomSeedAuto_ = false;
                        selectedCellRow_ = 0;
                        selectedCellCol_ = 2;
                    }
                    else if (col == 2 && it == 1 && lr == 1 && ! icaRandomSeedAuto_ && icaUiRandomSeedSupportedByAlgorithm_)
                    {
                        if (onNeuricaRandomSeedEditRequest != nullptr)
                            onNeuricaRandomSeedEditRequest();
                        selectedCellRow_ = 1;
                        selectedCellCol_ = 2;
                    }
                    else if (col == 2 && it == 2 && lr == 0 && icaUiRandomSeedSupportedByAlgorithm_)
                    {
                        const float rel = e.position.x - (tx + 2.0f * cw);
                        if (rel < cw * 0.5f)
                            icaNRestartsAuto_ = true;
                        else
                            icaNRestartsAuto_ = false;
                        selectedCellRow_ = 0;
                        selectedCellCol_ = 2;
                    }
                    else if (col == 2 && it == 2 && lr == 1 && ! icaNRestartsAuto_ && icaUiRandomSeedSupportedByAlgorithm_)
                    {
                        if (onNeuricaNRestartsEditRequest != nullptr)
                            onNeuricaNRestartsEditRequest();
                        selectedCellRow_ = 1;
                        selectedCellCol_ = 2;
                    }
                    else if (col == 2 && it == 3 && lr == 0 && icaUiRandomSeedSupportedByAlgorithm_)
                    {
                        const float rel = e.position.x - (tx + 2.0f * cw);
                        if (rel < cw * 0.5f)
                            icaInitAmplitudeScaleAuto_ = true;
                        else
                            icaInitAmplitudeScaleAuto_ = false;
                        selectedCellRow_ = 0;
                        selectedCellCol_ = 2;
                    }
                    else if (col == 2 && it == 3 && lr == 1 && ! icaInitAmplitudeScaleAuto_ && icaUiRandomSeedSupportedByAlgorithm_)
                    {
                        if (onNeuricaInitAmplitudeScaleEditRequest != nullptr)
                            onNeuricaInitAmplitudeScaleEditRequest();
                        selectedCellRow_ = 1;
                        selectedCellCol_ = 2;
                    }
                    else
                    {
                        selectedCellRow_ = lr;
                        selectedCellCol_ = col;
                    }
                    if (onNeuricaPersistRequest != nullptr)
                        onNeuricaPersistRequest();
                    repaint();
                    return;
                }
                if (icaMasterSelectedRow_ == 3)
                {
                    // Col. 3 : valeur unique sur la ligne 0 ; clics segmentés comme Initialization.
                    if (col == 2)
                    {
                        selectedCellRow_ = 0;
                        selectedCellCol_ = 2;
                        if (row == 0)
                        {
                            const int dt = icaDataMiddleTabRow_;
                            const float cellLeft = tx + 2.0f * cw;
                            const float relX = e.position.x - cellLeft;
                            if (dt == 5)
                            {
                                const float t = relX / cw;
                                if (t < (1.0f / 3.0f))
                                    icaDataEpochSelectionMode_ = 0;
                                else if (t < (2.0f / 3.0f))
                                    icaDataEpochSelectionMode_ = 1;
                                else
                                    icaDataEpochSelectionMode_ = 2;
                            }
                            else if (dt == 6)
                            {
                                const float t = relX / cw;
                                if (t < (1.0f / 3.0f))
                                    icaDataEpochRejectionMode_ = 0;
                                else if (t < (2.0f / 3.0f))
                                    icaDataEpochRejectionMode_ = 1;
                                else
                                    icaDataEpochRejectionMode_ = 2;
                            }
                            else if (dt == 7)
                            {
                                if (relX < cw * 0.5f)
                                    icaDataRejectedEpochInterpolationEnabled_ = false;
                                else
                                    icaDataRejectedEpochInterpolationEnabled_ = true;
                            }
                        }
                    }
                    else
                    {
                        selectedCellRow_ = lr;
                        selectedCellCol_ = col;
                    }
                    if (onNeuricaPersistRequest != nullptr)
                        onNeuricaPersistRequest();
                    repaint();
                    return;
                }
                if (icaMasterSelectedRow_ == 4)
                {
                    if (col == 2)
                    {
                        selectedCellRow_ = 0;
                        selectedCellCol_ = 2;
                        if (row == 0)
                        {
                            const int dtm = icaDimensionalityMiddleTabRow_;
                            const float cellLeft = tx + 2.0f * cw;
                            const float relX = e.position.x - cellLeft;
                            if (dtm == 1)
                            {
                                const float t = juce::jlimit(0.0f, 0.999999f, relX / cw);
                                icaDimensionalityRankMethod_ = juce::jlimit(0, 5, (int) (t * 6.0f));
                            }
                            else if (dtm == 4)
                            {
                                if (relX < cw * 0.5f)
                                    icaDimensionalityForceFullRank_ = false;
                                else
                                    icaDimensionalityForceFullRank_ = true;
                            }
                        }
                    }
                    else
                    {
                        selectedCellRow_ = lr;
                        selectedCellCol_ = col;
                    }
                    if (onNeuricaPersistRequest != nullptr)
                        onNeuricaPersistRequest();
                    repaint();
                    return;
                }
                if (icaMasterSelectedRow_ == 5)
                {
                    if (col == 2)
                    {
                        selectedCellRow_ = 0;
                        selectedCellCol_ = 2;
                        if (row == 0)
                        {
                            const int stm = icaStabilityMiddleTabRow_;
                            const float cellLeft = tx + 2.0f * cw;
                            const float relX = e.position.x - cellLeft;
                            const float t3 = relX / cw;
                            if (stm == 0)
                            {
                                if (t3 < 0.5f)
                                    icaStabilityPrecisionFloat32_ = true;
                                else
                                    icaStabilityPrecisionFloat32_ = false;
                            }
                            else if (stm == 1)
                            {
                                if (t3 < (1.0f / 3.0f))
                                    icaStabilityGpuIndex_ = 0;
                                else if (t3 < (2.0f / 3.0f))
                                    icaStabilityGpuIndex_ = 1;
                                else
                                    icaStabilityGpuIndex_ = 2;
                            }
                            else if (stm == 2)
                            {
                                if (t3 < 0.5f)
                                    icaStabilityWRegIndex_ = 0;
                                else
                                    icaStabilityWRegIndex_ = 1;
                            }
                            else if (stm == 3)
                            {
                                if (t3 < (1.0f / 3.0f))
                                    icaStabilityCondMonitorEnabled_ = false;
                                else if (t3 < (2.0f / 3.0f))
                                    icaStabilityCondMonitorEnabled_ = true;
                            }
                            else if (stm == 4)
                            {
                                const float t = juce::jlimit(0.0f, 0.999999f, t3);
                                icaStabilityOrthoIndex_ = juce::jlimit(0, 3, (int) (t * 4.0f));
                            }
                            else if (stm == 5)
                            {
                                if (relX < cw * 0.5f)
                                    icaStabilitySymmetricDecorr_ = false;
                                else
                                    icaStabilitySymmetricDecorr_ = true;
                            }
                            else if (stm == 6)
                            {
                                if (t3 < (1.0f / 3.0f))
                                    icaStabilitySignFlipIndex_ = 0;
                                else if (t3 < (2.0f / 3.0f))
                                    icaStabilitySignFlipIndex_ = 1;
                                else
                                    icaStabilitySignFlipIndex_ = 2;
                            }
                            else if (stm == 7)
                            {
                                const float t = juce::jlimit(0.0f, 0.999999f, t3);
                                icaStabilitySortIndex_ = juce::jlimit(0, 4, (int) (t * 5.0f));
                            }
                        }
                    }
                    else
                    {
                        selectedCellRow_ = lr;
                        selectedCellCol_ = col;
                    }
                    if (onNeuricaPersistRequest != nullptr)
                        onNeuricaPersistRequest();
                    repaint();
                    return;
                }
                if (icaMasterSelectedRow_ == 6)
                {
                    if (col == 2)
                    {
                        selectedCellRow_ = 0;
                        selectedCellCol_ = 2;
                        if (row == 0)
                        {
                            const int rtm = icaRejectionMiddleTabRow_;
                            const float cellLeft = tx + 2.0f * cw;
                            const float relX = e.position.x - cellLeft;
                            const float t3 = relX / cw;
                            if (rtm == 0)
                            {
                                const float t = juce::jlimit(0.0f, 0.999999f, t3);
                                icaRejectionStrategyIndex_ = juce::jlimit(0, 5, (int) (t * 6.0f));
                            }
                            else if (rtm == 1)
                            {
                                if (t3 < (1.0f / 3.0f))
                                    icaRejectionComponentsAuto_ = true;
                                else if (t3 < (2.0f / 3.0f))
                                    icaRejectionComponentsAuto_ = false;
                                else if (onNeuricaRejectionManualEditRequest != nullptr)
                                    onNeuricaRejectionManualEditRequest();
                            }
                            else if (rtm == 4)
                            {
                                if (t3 < (1.0f / 3.0f))
                                    icaRejectionRerefIndex_ = 0;
                                else if (t3 < (2.0f / 3.0f))
                                    icaRejectionRerefIndex_ = 1;
                                else
                                    icaRejectionRerefIndex_ = 2;
                            }
                            else if (rtm == 5)
                            {
                                if (t3 < (1.0f / 3.0f))
                                    icaRejectionInterpIndex_ = 0;
                                else if (t3 < (2.0f / 3.0f))
                                    icaRejectionInterpIndex_ = 1;
                                else
                                    icaRejectionInterpIndex_ = 2;
                            }
                            else if (rtm == 6)
                            {
                                if (relX < cw * 0.5f)
                                    icaRejectionWaveletOn_ = false;
                                else
                                    icaRejectionWaveletOn_ = true;
                            }
                            else if (rtm == 7)
                            {
                                if (relX < cw * 0.5f)
                                    icaRejectionBaselineOn_ = false;
                                else
                                    icaRejectionBaselineOn_ = true;
                            }
                        }
                    }
                    else
                    {
                        selectedCellRow_ = lr;
                        selectedCellCol_ = col;
                    }
                    if (onNeuricaPersistRequest != nullptr)
                        onNeuricaPersistRequest();
                    repaint();
                    return;
                }

                // Col. 3 : vue Optimizer (master ligne 1) = une ligne par choix d’optimiseur.
                if (icaMasterSelectedRow_ == 1)
                {
                    if (! icaUiOptimizerPanelByAlgorithm_)
                    {
                        selectedCellRow_ = row;
                        selectedCellCol_ = col;
                        repaint();
                        return;
                    }
                    if (col == 2 && icaOptimizerParamRow_ == 0 && row >= 0 && row <= 8)
                    {
                        icaOptimizerPresetIndex_ = row;
                        selectedCellRow_ = row;
                        selectedCellCol_ = 2;
                    }
                    else if (col == 2 && icaOptimizerParamRow_ == 1 && row >= 0 && row <= 7)
                    {
                        icaLearningRatePresetIndex_ = row;
                        selectedCellRow_ = row;
                        selectedCellCol_ = 2;
                    }
                    else if (col == 2 && icaOptimizerParamRow_ == 2 && (row == 0 || row == 1))
                    {
                        icaAdaptiveLrEnabled_ = (row == 1);
                        selectedCellRow_ = row;
                        selectedCellCol_ = 2;
                    }
                    else if (col == 2 && icaOptimizerParamRow_ == 3 && row >= 0 && row <= 3)
                    {
                        icaLrScheduleIndex_ = row;
                        selectedCellRow_ = row;
                        selectedCellCol_ = 2;
                    }
                    else if (col == 2 && icaOptimizerParamRow_ == 4 && row >= 0 && row <= 6)
                    {
                        icaMomentumPresetIndex_ = row;
                        selectedCellRow_ = row;
                        selectedCellCol_ = 2;
                    }
                    else if (col == 2 && icaOptimizerParamRow_ == 5 && row >= 0 && row <= 6)
                    {
                        icaAdamEpsilonPresetIndex_ = row;
                        selectedCellRow_ = row;
                        selectedCellCol_ = 2;
                    }
                    else if (col == 2 && icaOptimizerParamRow_ == 6 && row >= 0 && row <= 6)
                    {
                        icaWeightDecayPresetIndex_ = row;
                        selectedCellRow_ = row;
                        selectedCellCol_ = 2;
                    }
                    else if (col == 2 && icaOptimizerParamRow_ == 7 && (row == 0 || row == 1))
                    {
                        icaGradientClippingEnabled_ = (row == 1);
                        selectedCellRow_ = row;
                        selectedCellCol_ = 2;
                    }
                    else if (col == 2 && icaOptimizerParamRow_ == 8 && row >= 0 && row <= 6)
                    {
                        icaGradientClipValuePresetIndex_ = row;
                        selectedCellRow_ = row;
                        selectedCellCol_ = 2;
                    }
                    else if (col == 2 && icaOptimizerParamRow_ == 9 && row >= 0 && row <= 6)
                    {
                        icaMaxIterationsPresetIndex_ = row;
                        selectedCellRow_ = row;
                        selectedCellCol_ = 2;
                    }
                    else if (col == 2 && icaOptimizerParamRow_ == 10 && row >= 0 && row <= 6)
                    {
                        icaTolerancePresetIndex_ = row;
                        selectedCellRow_ = row;
                        selectedCellCol_ = 2;
                    }
                    else if (col == 2 && icaOptimizerParamRow_ == 11 && row >= 0 && row <= 6)
                    {
                        icaEarlyStoppingPatiencePresetIndex_ = row;
                        selectedCellRow_ = row;
                        selectedCellCol_ = 2;
                    }
                    else if (col == 2 && icaOptimizerParamRow_ == 12 && (row == 0 || row == 1))
                    {
                        icaNesterovMomentumEnabled_ = (row == 1);
                        selectedCellRow_ = row;
                        selectedCellCol_ = 2;
                    }
                    else
                    {
                        selectedCellRow_ = row;
                        selectedCellCol_ = col;
                    }
                    repaint();
                    return;
                }

                // Col. 3 : onglet 0 = liste algos ; 1–2 = Off/On ; 3 = fonctions de contraste (une ligne par option).
                if (icaMasterSelectedRow_ == 0 && algorithmEntries_.size() > 0)
                {
                    if (icaMiddleTabRow_ == 1 || icaMiddleTabRow_ == 2)
                    {
                        if (row == 0 || row == 1)
                        {
                            const bool supportCol = (icaMiddleTabRow_ == 1) ? icaUiDeflationSupported_
                                                                          : icaUiExtendedSupported_;
                            if (! supportCol)
                            {
                                selectedCellCol_ = 1;
                                selectedCellRow_ = juce::jlimit(0, 8, icaMiddleTabRow_);
                                repaint();
                                return;
                            }
                            if (icaMiddleTabRow_ == 1)
                                icaFasticaDeflation_ = (row == 1);
                            else
                                icaFasticaExtendedSubgaussian_ = (row == 1);
                            selectedCellRow_ = row;
                            selectedCellCol_ = col;
                            repaint();
                            return;
                        }
                        selectedCellRow_ = row;
                        selectedCellCol_ = col;
                        repaint();
                        return;
                    }

                    if (icaMiddleTabRow_ == 3)
                    {
                        if (row >= 0 && row < 7 && icaUiContrastPanelSupported_ && icaContrastRowSupported_[(size_t) row])
                        {
                            icaContrastSelectedIndex_ = row;
                            selectedCellRow_ = row;
                            selectedCellCol_ = col;
                            repaint();
                            return;
                        }
                        selectedCellRow_ = row;
                        selectedCellCol_ = col;
                        repaint();
                        return;
                    }

                    if (icaMiddleTabRow_ == 4)
                    {
                        if (row >= 0 && row < 8 && icaUiNlPanelSupported_ && icaNlRowSupported_[(size_t) row])
                        {
                            icaNlSelectedIndex_ = row;
                            selectedCellRow_ = row;
                            selectedCellCol_ = col;
                            repaint();
                            return;
                        }
                        selectedCellRow_ = row;
                        selectedCellCol_ = col;
                        repaint();
                        return;
                    }

                    if (icaMiddleTabRow_ == 5)
                    {
                        if (row >= 0 && row < 8 && icaBetaPresetsClickable_)
                        {
                            icaBetaSelectedIndex_ = row;
                            selectedCellRow_ = row;
                            selectedCellCol_ = col;
                            repaint();
                            return;
                        }
                        selectedCellRow_ = row;
                        selectedCellCol_ = col;
                        repaint();
                        return;
                    }

                    if (icaMiddleTabRow_ == 6)
                    {
                        if (! icaUiAnnealPanelByAlgorithm_)
                        {
                            selectedCellRow_ = row;
                            selectedCellCol_ = col;
                            repaint();
                            return;
                        }
                        if (row == 0 || row == 1)
                        {
                            icaAnnealEnabled_ = (row == 1);
                            selectedCellRow_ = row;
                            selectedCellCol_ = col;
                            repaint();
                            return;
                        }
                        if (row >= 2 && row <= 4 && icaAnnealEnabled_)
                        {
                            icaAnnealScheduleIndex_ = row - 2;
                            selectedCellRow_ = row;
                            selectedCellCol_ = col;
                            repaint();
                            return;
                        }
                        selectedCellRow_ = row;
                        selectedCellCol_ = col;
                        repaint();
                        return;
                    }

                    if (icaMiddleTabRow_ == 7)
                    {
                        if (! icaUiBatchPanelByAlgorithm_)
                        {
                            selectedCellRow_ = row;
                            selectedCellCol_ = col;
                            repaint();
                            return;
                        }
                        if (row >= 0 && row <= 2)
                        {
                            icaBatchModeIndex_ = row;
                            selectedCellRow_ = row;
                            selectedCellCol_ = col;
                            repaint();
                            return;
                        }
                        if (row >= 3 && row <= 9 && icaBatchModeIndex_ == 1)
                        {
                            icaBatchSizePresetIndex_ = row - 3;
                            selectedCellRow_ = row;
                            selectedCellCol_ = col;
                            repaint();
                            return;
                        }
                        selectedCellRow_ = row;
                        selectedCellCol_ = col;
                        repaint();
                        return;
                    }

                    if (icaMiddleTabRow_ == 8)
                    {
                        if (! icaUiParallelPanelByAlgorithm_)
                        {
                            selectedCellRow_ = row;
                            selectedCellCol_ = col;
                            repaint();
                            return;
                        }
                        if (row >= 0 && row < 8)
                        {
                            icaNWorkersPresetIndex_ = row;
                            selectedCellRow_ = row;
                            selectedCellCol_ = col;
                            repaint();
                            return;
                        }
                        selectedCellRow_ = row;
                        selectedCellCol_ = col;
                        repaint();
                        return;
                    }

                    const int algoIdx = icaSubmenuScroll_ + row;
                    if (algoIdx >= 0 && algoIdx < (int) algorithmEntries_.size())
                    {
                        selectedAlgorithmEntry_ = algoIdx;
                        if (onAlgorithmSelectRequest != nullptr)
                            onAlgorithmSelectRequest(algoIdx);
                    }
                    repaint();
                    return;
                }

                repaint();
                return;
            }

            const float columnGap = juce::jmax(10.0f, tableArea.getWidth() * 0.012f);
            const float totalGap = columnGap * 3.0f;
            const float usableW = juce::jmax(120.0f, tableArea.getWidth() - totalGap);
            const float sumProp = juce::jmax(1.0e-6f, columnProportions_[0] + columnProportions_[1] + columnProportions_[2] + columnProportions_[3]);
            const float c1w = usableW * (columnProportions_[0] / sumProp);
            const float c2w = usableW * (columnProportions_[1] / sumProp);
            const float c3w = usableW * (columnProportions_[2] / sumProp);
            const float c4w = usableW * (columnProportions_[3] / sumProp);
            auto col1 = juce::Rectangle<float>(tableArea.getX(), tableArea.getY(), c1w, tableArea.getHeight());
            auto col2 = juce::Rectangle<float>(col1.getRight() + columnGap, tableArea.getY(), c2w, tableArea.getHeight());
            auto col3 = juce::Rectangle<float>(col2.getRight() + columnGap, tableArea.getY(), c3w, tableArea.getHeight());
            auto col4 = juce::Rectangle<float>(col3.getRight() + columnGap, tableArea.getY(), c4w, tableArea.getHeight());
            juce::ignoreUnused(col4);

            const float sep1X = col1.getRight() + columnGap * 0.5f;
            const float sep2X = col2.getRight() + columnGap * 0.5f;
            const float sep3X = col3.getRight() + columnGap * 0.5f;
            const float hitRadius = juce::jmax(5.0f, columnGap * 0.45f);
            if (std::abs(e.position.x - sep1X) <= hitRadius)
            {
                activeSeparatorDrag_ = 0;
                dragStartMouseX_ = e.position.x;
                dragStartUsableWidth_ = usableW;
                dragLeftStart_ = columnProportions_[0];
                dragRightStart_ = columnProportions_[1];
                return;
            }
            if (std::abs(e.position.x - sep2X) <= hitRadius)
            {
                activeSeparatorDrag_ = 1;
                dragStartMouseX_ = e.position.x;
                dragStartUsableWidth_ = usableW;
                dragLeftStart_ = columnProportions_[1];
                dragRightStart_ = columnProportions_[2];
                return;
            }
            if (std::abs(e.position.x - sep3X) <= hitRadius)
            {
                activeSeparatorDrag_ = 2;
                dragStartMouseX_ = e.position.x;
                dragStartUsableWidth_ = usableW;
                dragLeftStart_ = columnProportions_[2];
                dragRightStart_ = columnProportions_[3];
                return;
            }

            if (!col3.contains(e.position))
                return;

            const int chCount = recording_ != nullptr ? (int) recording_->channels.size() : 0;
            const int icCount = recording_ != nullptr ? (int) recording_->icaTimeCourses.size() : 0;
            const int dataRows = juce::jmax(chCount, icCount);
            const int maxScrollStart = juce::jmax(0, dataRows - (visibleRows - 1));
            const int firstDataRow = juce::jlimit(0, maxScrollStart, tableScrollRow_);

            int row = juce::jlimit(0, visibleRows - 1, (int) std::floor((e.position.y - tableArea.getY()) / rowH));
            if (row == 0)
                return;

            const int dataIndex = firstDataRow + (row - 1);
            if (dataIndex < 0 || dataIndex >= icCount)
                return;

            if (selectedIcIndex_ == dataIndex)
                selectedIcIndex_ = -1;
            else
                selectedIcIndex_ = dataIndex;

            selectedIcLinkDataIndex_ = -1;
            selectedIcLinkArea_ = {};
            repaint();
        }

        void mouseDrag(const juce::MouseEvent& e) override
        {
            if (activeSeparatorDrag_ < 0 || dragStartUsableWidth_ <= 1.0f)
                return;

            const float deltaProp = (e.position.x - dragStartMouseX_) / dragStartUsableWidth_;
            float newLeft = dragLeftStart_ + deltaProp;
            float newRight = dragRightStart_ - deltaProp;

            constexpr float minProp = 0.05f;
            if (newLeft < minProp) { newRight -= (minProp - newLeft); newLeft = minProp; }
            if (newRight < minProp) { newLeft -= (minProp - newRight); newRight = minProp; }
            newLeft = juce::jmax(minProp, newLeft);
            newRight = juce::jmax(minProp, newRight);

            if (activeSeparatorDrag_ == 0)
            {
                columnProportions_[0] = newLeft;
                columnProportions_[1] = newRight;
            }
            else if (activeSeparatorDrag_ == 1)
            {
                columnProportions_[1] = newLeft;
                columnProportions_[2] = newRight;
            }
            else if (activeSeparatorDrag_ == 2)
            {
                columnProportions_[2] = newLeft;
                columnProportions_[3] = newRight;
            }

            repaint();
        }

        void mouseUp(const juce::MouseEvent& e) override
        {
            activeSeparatorDrag_ = -1;

            if (onNeuricaPersistRequest != nullptr && menuBlankView_ && menuTwoColumnView_)
            {
                auto bounds = getLocalBounds().toFloat();
                const float bandHeight = juce::jmax(30.0f, bounds.getHeight() * 0.075f);
                const float subBandHeight = juce::jmax(16.0f, bandHeight * 0.62f);
                auto subBand = bounds.withHeight(bandHeight).withTop(bounds.getY() + bandHeight).withHeight(subBandHeight);
                const float bottomBandHeight = ((bandHeight * 3.0f) / 1.8f) * 0.78f;
                auto bottomBand = bounds.withTop(bounds.getBottom() - bottomBandHeight).withHeight(bottomBandHeight);
                auto tableArea = bounds.withTop(subBand.getBottom() + 4.0f).withBottom(bottomBand.getY() - 4.0f);
                if (tableArea.contains(e.getMouseDownPosition().toFloat()) && tableArea.contains(e.position))
                    onNeuricaPersistRequest();
            }
        }

        void paint(juce::Graphics& g) override
        {
            static constexpr float kCornerRadius = 30.0f;
            auto bounds = getLocalBounds().toFloat();

            g.setColour(juce::Colour(0xff111115));
            g.fillRoundedRectangle(bounds, kCornerRadius);

            {
                juce::Graphics::ScopedSaveState save(g);
                juce::Path clipPath;
                clipPath.addRoundedRectangle(bounds, kCornerRadius);
                g.reduceClipRegion(clipPath);

                g.setColour(juce::Colour(0xff22222a));
                for (float x = 0; x < bounds.getWidth(); x += 40.0f)
                    g.drawLine(x, 0, x, bounds.getHeight(), 1.0f);
                for (float y = 0; y < bounds.getHeight(); y += 40.0f)
                    g.drawLine(0, y, bounds.getWidth(), y, 1.0f);

                const float bandHeight = juce::jmax(30.0f, bounds.getHeight() * 0.075f);
                auto algoBand = bounds.withHeight(bandHeight);
                const float bandRadius = 10.0f;
                const float subBandHeight = juce::jmax(16.0f, bandHeight * 0.62f);
                auto subBand = algoBand.withTop(algoBand.getBottom())
                                      .withHeight(subBandHeight);
                const float bottomBandHeight = ((bandHeight * 3.0f) / 1.8f) * 0.78f;
                auto bottomBand = bounds.withTop(bounds.getBottom() - bottomBandHeight)
                                       .withHeight(bottomBandHeight);
                auto tableArea = bounds.withTop(subBand.getBottom() + 4.0f)
                                     .withBottom(bottomBand.getY() - 4.0f);

                g.setColour(juce::Colour(0xff111214).withMultipliedAlpha(0.95f));
                g.fillRoundedRectangle(tableArea, 8.0f);

                const float columnGap = juce::jmax(10.0f, tableArea.getWidth() * 0.012f);
                const float totalGap = columnGap * 3.0f;
                const float usableW = juce::jmax(120.0f, tableArea.getWidth() - totalGap);
                const float sumProp = juce::jmax(1.0e-6f, columnProportions_[0] + columnProportions_[1] + columnProportions_[2] + columnProportions_[3]);
                const float c1w = usableW * (columnProportions_[0] / sumProp);
                const float c2w = usableW * (columnProportions_[1] / sumProp);
                const float c3w = usableW * (columnProportions_[2] / sumProp);
                const float c4w = usableW * (columnProportions_[3] / sumProp);

                auto col1 = juce::Rectangle<float>(tableArea.getX(), tableArea.getY(), c1w, tableArea.getHeight());
                auto col2 = juce::Rectangle<float>(col1.getRight() + columnGap, tableArea.getY(), c2w, tableArea.getHeight());
                auto col3 = juce::Rectangle<float>(col2.getRight() + columnGap, tableArea.getY(), c3w, tableArea.getHeight());
                auto col4 = juce::Rectangle<float>(col3.getRight() + columnGap, tableArea.getY(), c4w, tableArea.getHeight());

                const float sep1X = col1.getRight() + columnGap * 0.5f;
                const float sep2X = col2.getRight() + columnGap * 0.5f;
                const float sep3X = col3.getRight() + columnGap * 0.5f;

                g.setColour(juce::Colour(0xff000000));
                if (menuBlankView_ && menuTwoColumnView_)
                {
                    const float tw = tableArea.getWidth();
                    const float sepA = tableArea.getX() + tw / 3.0f;
                    const float sepB = tableArea.getX() + (2.0f / 3.0f) * tw;
                    g.drawLine(sepA, tableArea.getY(), sepA, tableArea.getBottom(), 3.2f);
                    g.drawLine(sepB, tableArea.getY(), sepB, tableArea.getBottom(), 3.2f);
                }
                else
                {
                    g.drawLine(sep1X, tableArea.getY(), sep1X, tableArea.getBottom(), 3.2f);
                    g.drawLine(sep2X, tableArea.getY(), sep2X, tableArea.getBottom(), 3.2f);
                    g.drawLine(sep3X, tableArea.getY(), sep3X, tableArea.getBottom(), 3.2f);
                }
                g.setColour(juce::Colour(0xccffffff));
                g.drawHorizontalLine((int) std::round(tableArea.getY()), tableArea.getX(), tableArea.getRight());

                const int chCount = recording_ != nullptr ? (int) recording_->channels.size() : 0;
                const int icCount = recording_ != nullptr ? (int) recording_->icaTimeCourses.size() : 0;
                const int dataRows = menuBlankView_ ? 0 : juce::jmax(chCount, icCount);
                const int visibleRows = compMenuMode_ ? 8 : kIcaNeuricaTableVisibleRows;
                const float rowH = tableArea.getHeight() / (float) visibleRows;
                if (menuBlankView_ && menuTwoColumnView_ && ! compMenuMode_)
                    icaNeuricaVScroll_ = juce::jlimit(0, maxNeuricaTableVerticalScrollForCurrentMaster(), icaNeuricaVScroll_);
                const int maxScrollStart = juce::jmax(0, dataRows - (visibleRows - 1));
                tableScrollRow_ = juce::jlimit(0, maxScrollStart, tableScrollRow_);
                const int firstDataRow = tableScrollRow_;

                const double sampleRate = (recording_ != nullptr && recording_->sampleRate > 0.0) ? recording_->sampleRate : 250.0;
                const int fiveSecSamples = juce::jmax(1, (int) std::round(5.0 * sampleRate));

                for (int row = 0; row < visibleRows; ++row)
                {
                    auto rowRect = tableArea.withY(tableArea.getY() + (float) row * rowH).withHeight(rowH);
                    if (row == 0)
                        g.setColour(juce::Colour(0xff111113)); // ligne 0 = même fond que les lignes sombres
                    else
                        g.setColour((row % 2 == 0) ? juce::Colour(0xff111113) : juce::Colour(0xff171719));
                    g.fillRect(rowRect);

                    g.setColour(juce::Colour(0x33ffffff));
                    g.drawHorizontalLine((int) std::round(rowRect.getBottom()), tableArea.getX(), tableArea.getRight());

                    if (menuBlankView_)
                    {
                        // Vue menu vierge: garder uniquement la structure visuelle, sans aucun contenu.
                        g.setColour(juce::Colour(0xff000000));
                        if (menuTwoColumnView_)
                        {
                            const int lr = compMenuMode_ ? row : (row + icaNeuricaVScroll_);
                            const float tw = tableArea.getWidth();
                            const float cw = tw / 3.0f;
                            const float sepA = tableArea.getX() + cw;
                            const float sepB = tableArea.getX() + 2.0f * cw;
                            g.drawLine(sepA, rowRect.getY(), sepA, rowRect.getBottom(), 2.2f);
                            g.drawLine(sepB, rowRect.getY(), sepB, rowRect.getBottom(), 2.2f);
                            auto leftCell = juce::Rectangle<float>(tableArea.getX(), rowRect.getY(), cw, rowRect.getHeight());
                            auto midCell = juce::Rectangle<float>(tableArea.getX() + cw, rowRect.getY(), cw, rowRect.getHeight());
                            auto rightCell = juce::Rectangle<float>(tableArea.getX() + 2.0f * cw, rowRect.getY(), cw, rowRect.getHeight());
                            auto drawSelectedCell = [&](const juce::Rectangle<float>& cell, int cellCol)
                            {
                                if (selectedCellRow_ == lr && selectedCellCol_ == cellCol)
                                {
                                    g.setColour(juce::Colours::white.withAlpha(0.95f));
                                    g.fillRoundedRectangle(cell.reduced(2.0f, 2.0f), 4.0f);
                                }
                            };
                            {
                                const bool leftMasterPill = (selectedCellRow_ == lr && selectedCellCol_ == 0)
                                                            || (icaMasterMenuLabel(lr).isNotEmpty()
                                                                && icaMasterSelectedRow_ == lr);
                                if (leftMasterPill)
                                {
                                    g.setColour(juce::Colours::white.withAlpha(0.95f));
                                    g.fillRoundedRectangle(leftCell.reduced(2.0f, 2.0f), 4.0f);
                                }
                            }
                            if (icaMasterSelectedRow_ == 0 && lr <= 8 && icaMiddleTabRow_ == lr)
                            {
                                g.setColour(juce::Colours::white.withAlpha(0.11f));
                                g.fillRoundedRectangle(midCell.reduced(2.0f, 2.0f), 4.0f);
                            }
                            if (icaMasterSelectedRow_ == 1 && lr == 0)
                            {
                                g.setColour(juce::Colours::white.withAlpha(0.11f));
                                g.fillRoundedRectangle(midCell.reduced(2.0f, 2.0f), 4.0f);
                            }
                            if (icaMasterSelectedRow_ == 3 && lr >= 0 && lr < kIcaNeuricaDataMidRows
                                && icaDataMiddleTabRow_ == lr)
                            {
                                g.setColour(juce::Colours::white.withAlpha(0.11f));
                                g.fillRoundedRectangle(midCell.reduced(2.0f, 2.0f), 4.0f);
                            }
                            if (icaMasterSelectedRow_ == 4 && lr >= 0 && lr < kIcaNeuricaDimensionalityMidRows
                                && icaDimensionalityMiddleTabRow_ == lr)
                            {
                                g.setColour(juce::Colours::white.withAlpha(0.11f));
                                g.fillRoundedRectangle(midCell.reduced(2.0f, 2.0f), 4.0f);
                            }
                            if (icaMasterSelectedRow_ == 5 && lr >= 0 && lr < kIcaNeuricaStabilityMidRows
                                && icaStabilityMiddleTabRow_ == lr)
                            {
                                g.setColour(juce::Colours::white.withAlpha(0.11f));
                                g.fillRoundedRectangle(midCell.reduced(2.0f, 2.0f), 4.0f);
                            }
                            if (icaMasterSelectedRow_ == 6 && lr >= 0 && lr < kIcaNeuricaRejectionMidRows
                                && icaRejectionMiddleTabRow_ == lr)
                            {
                                g.setColour(juce::Colours::white.withAlpha(0.11f));
                                g.fillRoundedRectangle(midCell.reduced(2.0f, 2.0f), 4.0f);
                            }
                            if (icaMasterSelectedRow_ == 2 && lr >= 0 && lr <= 3
                                && icaInitializationMiddleTabRow_ == lr)
                            {
                                g.setColour(juce::Colours::white.withAlpha(0.11f));
                                g.fillRoundedRectangle(midCell.reduced(2.0f, 2.0f), 4.0f);
                            }
                            drawSelectedCell(midCell, 1);
                            drawSelectedCell(rightCell, 2);

                            if (compMenuMode_)
                            {
                                const int icCount = recording_ != nullptr ? (int) recording_->icaTimeCourses.size() : 0;
                                const int icIdx = icaSubmenuScroll_ + lr;
                                juce::String leftLabel = SignalStudioUtf8::str(u8"\u2014");
                                const bool persistentLeftPicked = (icIdx >= 0 && icIdx == selectedIcIndex_);
                                if (icIdx >= 0 && icIdx < icCount)
                                {
                                    leftLabel = "IC " + juce::String(icIdx + 1).paddedLeft('0', 2);
                                    if (recording_ != nullptr && icIdx < (int) recording_->icaClassifierLabels.size())
                                    {
                                        const juce::String cls = recording_->icaClassifierLabels[(size_t) icIdx];
                                        if (cls.isNotEmpty())
                                            leftLabel << "  " << cls;
                                    }
                                }
                                const bool invLeft = (selectedCellRow_ == lr && selectedCellCol_ == 0);
                                if (persistentLeftPicked)
                                {
                                    g.setColour(invLeft ? juce::Colours::white.withAlpha(0.95f)
                                                        : juce::Colours::white.withAlpha(0.10f));
                                    g.fillRoundedRectangle(leftCell.reduced(2.0f, 2.0f), 4.0f);
                                }
                                g.setColour(invLeft ? juce::Colour(0xff0f1115)
                                                    : juce::Colour(0xffd0d3db).withMultipliedAlpha(persistentLeftPicked ? 0.96f : 0.82f));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawText(leftLabel, leftCell.toNearestInt().reduced(8, 0), juce::Justification::centredLeft, true);

                                const bool hasIc = (selectedIcIndex_ >= 0 && selectedIcIndex_ < icCount);
                                const bool invMidComp = (selectedCellRow_ == lr && selectedCellCol_ == 1);
                                const bool invRightComp = (selectedCellRow_ == lr && selectedCellCol_ == 2);

                                if (lr >= 0 && lr <= 14)
                                {
                                    static const juce::String metricLabels[15] = {
                                        "Kurtosis", "Skewness", "Neg-entropy (J)", "Shannon entropy (H)",
                                        "Explained variance (%)", "Estimated SNR (dB)", "Dominant frequency (Hz)",
                                        "Band powers d/t/a/b/g/HFO (%)", "Autocorrelation (lag-1)",
                                        "Correlation with EOG channels", "Correlation with ECG channel",
                                        "Dipole fit residual variance (%)", "Estimated dipole location (x, y, z)",
                                        "Lateralization index", "Rejected epochs (%)"
                                    };
                                    const bool pickedMid = (compSelectedMomentRow_ == lr);
                                    const float midAlphaBase = hasIc ? 0.86f : 0.38f;
                                    const float midAlpha = invMidComp ? 1.0f
                                                                      : (pickedMid ? juce::jmax(midAlphaBase, 0.95f) : midAlphaBase);
                                    g.setColour(invMidComp ? juce::Colour(0xff0f1115)
                                                           : juce::Colour(0xffd0d3db).withMultipliedAlpha(midAlpha));
                                    g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.30f), juce::Font::plain));
                                    g.drawText(metricLabels[(size_t) lr], midCell.toNearestInt().reduced(8, 0), juce::Justification::centredLeft, true);

                                    juce::String vtxt = SignalStudioUtf8::str(u8"\u2014");
                                    if (hasIc && compSelectedMomentRow_ == lr)
                                    {
                                        double metric = 0.0;
                                        if (lr == 0)
                                            metric = computeIcExcessKurtosis(selectedIcIndex_);
                                        else if (lr == 1)
                                            metric = computeIcSkewness(selectedIcIndex_);
                                        else if (lr == 2)
                                            metric = computeIcNegEntropyJ(selectedIcIndex_);
                                        else if (lr == 3)
                                            metric = computeIcShannonEntropy(selectedIcIndex_);
                                        else if (lr == 4)
                                            metric = computeIcVariancePercent(selectedIcIndex_);
                                        else if (lr == 5)
                                            metric = computeIcEstimatedSnrDb(selectedIcIndex_);
                                        else if (lr == 6)
                                            metric = computeIcDominantFrequencyHz(selectedIcIndex_);
                                        else if (lr == 8)
                                            metric = computeIcAutocorrelationLag1(selectedIcIndex_);
                                        else if (lr == 9)
                                            metric = computeIcCorrelationWithEog(selectedIcIndex_);
                                        else if (lr == 10)
                                            metric = computeIcCorrelationWithEcg(selectedIcIndex_);
                                        else if (lr == 11)
                                            metric = computeIcDipoleResidualVariancePercent(selectedIcIndex_);
                                        else if (lr == 13)
                                            metric = computeIcLateralizationIndex(selectedIcIndex_);
                                        else if (lr == 14)
                                            metric = computeRejectedEpochsPercent();

                                        if (lr == 7)
                                            vtxt = computeIcBandPowerSummaryPercent(selectedIcIndex_);
                                        else if (lr == 12)
                                            vtxt = computeIcEstimatedDipoleLocationText(selectedIcIndex_);
                                        else
                                            vtxt = juce::String(metric, 4);
                                    }

                                    const float rightAlphaBase = (!hasIc || compSelectedMomentRow_ != lr) ? 0.42f : 0.90f;
                                    const float rightAlpha = invRightComp ? 1.0f : rightAlphaBase;
                                    g.setColour(invRightComp ? juce::Colour(0xff0f1115)
                                                             : juce::Colour(0xffd0d3db).withMultipliedAlpha(rightAlpha));
                                    g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.30f), juce::Font::plain));
                                    g.drawText(vtxt, rightCell.toNearestInt().reduced(8, 0), juce::Justification::centredLeft, true);
                                }
                                else
                                {
                                    g.setColour(invMidComp ? juce::Colour(0xff0f1115)
                                                           : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.40f));
                                    g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                    g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                     midCell.toNearestInt().reduced(8, 2),
                                                     juce::Justification::centredLeft,
                                                     1,
                                                     1.0f);

                                    g.setColour(invRightComp ? juce::Colour(0xff0f1115)
                                                             : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.40f));
                                    g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                    g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                     rightCell.toNearestInt().reduced(8, 2),
                                                     juce::Justification::centredLeft,
                                                     1,
                                                     1.0f);
                                }
                                continue;
                            }

                            const juce::String masterLbl = icaMasterMenuLabel(lr);
                            if (masterLbl.isNotEmpty())
                            {
                                const bool invLeft = (selectedCellRow_ == lr && selectedCellCol_ == 0)
                                                     || (icaMasterSelectedRow_ == lr);
                                const bool activeLeft = (icaMasterSelectedRow_ == lr);
                                if (invLeft)
                                    g.setColour(juce::Colour(0xff0f1115));
                                else if (activeLeft)
                                    g.setColour(juce::Colour(0xffd0d3db).withMultipliedAlpha(0.98f));
                                else if (lr == 1 && ! icaUiOptimizerPanelByAlgorithm_)
                                    g.setColour(juce::Colour(0xffd0d3db).withMultipliedAlpha(0.42f));
                                else if (lr == 2 && ! icaUiOptimizerPanelByAlgorithm_)
                                    g.setColour(juce::Colour(0xffd0d3db).withMultipliedAlpha(0.42f));
                                else
                                    g.setColour(juce::Colour(0xffd0d3db).withMultipliedAlpha(0.78f));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawText(masterLbl, leftCell.toNearestInt().reduced(8, 0), juce::Justification::centredLeft, true);
                            }

                            const bool invMid = (selectedCellRow_ == lr && selectedCellCol_ == 1);
                            const bool midTabSel = (icaMasterSelectedRow_ == 0 && lr <= 8 && icaMiddleTabRow_ == lr);
                            const bool midIniTabSel = (icaMasterSelectedRow_ == 2 && lr >= 0 && lr <= 3
                                                       && icaInitializationMiddleTabRow_ == lr);
                            const bool midDataTabSel = (icaMasterSelectedRow_ == 3 && lr >= 0 && lr < kIcaNeuricaDataMidRows
                                                        && icaDataMiddleTabRow_ == lr);
                            const bool midDimTabSel = (icaMasterSelectedRow_ == 4 && lr >= 0 && lr < kIcaNeuricaDimensionalityMidRows
                                                       && icaDimensionalityMiddleTabRow_ == lr);
                            const bool midStabTabSel = (icaMasterSelectedRow_ == 5 && lr >= 0 && lr < kIcaNeuricaStabilityMidRows
                                                        && icaStabilityMiddleTabRow_ == lr);
                            const bool midRejTabSel = (icaMasterSelectedRow_ == 6 && lr >= 0 && lr < kIcaNeuricaRejectionMidRows
                                                       && icaRejectionMiddleTabRow_ == lr);
                            if (lr == 0)
                            {
                                // Colonne 2 ligne 0 : Méthode / Optimiseur (type) / premier sous-menu Initialization (même grille que les autres masters).
                                if (icaMasterSelectedRow_ == 0)
                                {
                                    const juce::String midHeader = "Method";
                                    const float a = invMid ? 1.0f : (midTabSel ? 0.98f : 0.72f);
                                    g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                       : juce::Colour(0xffd0d3db).withMultipliedAlpha(a));
                                    g.setFont(juce::FontOptions(juce::jmax(9.0f, rowH * 0.32f), juce::Font::bold));
                                    g.drawText(midHeader, midCell.toNearestInt().reduced(8, 0), juce::Justification::centredLeft, true);
                                }
                                else if (icaMasterSelectedRow_ == 1)
                                {
                                    const juce::String midHeader = "Optimizer (type)";
                                    const float a = invMid ? 1.0f : 0.96f;
                                    g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                       : juce::Colour(0xffd0d3db).withMultipliedAlpha(a));
                                    g.setFont(juce::FontOptions(juce::jmax(9.0f, rowH * 0.32f), juce::Font::bold));
                                    g.drawText(midHeader, midCell.toNearestInt().reduced(8, 0), juce::Justification::centredLeft, true);
                                }
                                else if (icaMasterSelectedRow_ == 2)
                                {
                                    const float dimBase = 0.86f;
                                    const float dim = invMid ? 1.0f : (midIniTabSel ? juce::jmax(dimBase, 0.96f) : dimBase);
                                    g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                       : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                    g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                    g.drawText("Init mode",
                                               midCell.toNearestInt().reduced(8, 0),
                                               juce::Justification::centredLeft,
                                               true);
                                }
                                else if (icaMasterSelectedRow_ == 3)
                                {
                                    const float dimBase = 0.86f;
                                    const float dim = invMid ? 1.0f : (midDataTabSel ? juce::jmax(dimBase, 0.96f) : dimBase);
                                    g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                       : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                    g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                    g.drawText("Sampling frequency (sfreq)",
                                               midCell.toNearestInt().reduced(8, 0),
                                               juce::Justification::centredLeft,
                                               true);
                                }
                                else if (icaMasterSelectedRow_ == 4)
                                {
                                    const float dimBase = 0.86f;
                                    const float dim = invMid ? 1.0f : (midDimTabSel ? juce::jmax(dimBase, 0.96f) : dimBase);
                                    g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                       : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                    g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                    g.drawFittedText("N components to extract",
                                                     midCell.toNearestInt().reduced(8, 2),
                                                     juce::Justification::centredLeft,
                                                     1,
                                                     1.0f);
                                }
                                else if (icaMasterSelectedRow_ == 5)
                                {
                                    const float dimBase = 0.86f;
                                    const float dim = invMid ? 1.0f : (midStabTabSel ? juce::jmax(dimBase, 0.96f) : dimBase);
                                    g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                       : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                    g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                    g.drawFittedText("Precision (float32 / float64)",
                                                     midCell.toNearestInt().reduced(8, 2),
                                                     juce::Justification::centredLeft,
                                                     1,
                                                     1.0f);
                                }
                                else if (icaMasterSelectedRow_ == 6)
                                {
                                    const float dimBase = 0.86f;
                                    const float dim = invMid ? 1.0f : (midRejTabSel ? juce::jmax(dimBase, 0.96f) : dimBase);
                                    g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                       : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                    g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                    g.drawFittedText("Rejection strategy",
                                                     midCell.toNearestInt().reduced(8, 2),
                                                     juce::Justification::centredLeft,
                                                     1,
                                                     1.0f);
                                }
                            }
                            else if (icaMasterSelectedRow_ == 3 && lr == 1)
                            {
                                const float dimBase = 0.86f;
                                const float dim = invMid ? 1.0f : (midDataTabSel ? juce::jmax(dimBase, 0.96f) : dimBase);
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawText("Epoch length",
                                           midCell.toNearestInt().reduced(8, 0),
                                           juce::Justification::centredLeft,
                                           true);
                            }
                            else if (icaMasterSelectedRow_ == 3 && lr == 2)
                            {
                                const float dimBase = 0.86f;
                                const float dim = invMid ? 1.0f : (midDataTabSel ? juce::jmax(dimBase, 0.96f) : dimBase);
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawText("Baseline (ms, from trigger)",
                                           midCell.toNearestInt().reduced(8, 0),
                                           juce::Justification::centredLeft,
                                           true);
                            }
                            else if (icaMasterSelectedRow_ == 3 && lr == 3)
                            {
                                const float dimBase = 0.86f;
                                const float dim = invMid ? 1.0f : (midDataTabSel ? juce::jmax(dimBase, 0.96f) : dimBase);
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawText("Inter-epoch overlap (%)",
                                           midCell.toNearestInt().reduced(8, 0),
                                           juce::Justification::centredLeft,
                                           true);
                            }
                            else if (icaMasterSelectedRow_ == 3 && lr == 4)
                            {
                                const float dimBase = 0.86f;
                                const float dim = invMid ? 1.0f : (midDataTabSel ? juce::jmax(dimBase, 0.96f) : dimBase);
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawText("N epochs used (all / subset)",
                                           midCell.toNearestInt().reduced(8, 0),
                                           juce::Justification::centredLeft,
                                           true);
                            }
                            else if (icaMasterSelectedRow_ == 3 && lr == 5)
                            {
                                const float dimBase = 0.86f;
                                const float dim = invMid ? 1.0f : (midDataTabSel ? juce::jmax(dimBase, 0.96f) : dimBase);
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawFittedText("Epoch selection",
                                                 midCell.toNearestInt().reduced(8, 2),
                                                 juce::Justification::centredLeft,
                                                 1,
                                                 1.0f);
                            }
                            else if (icaMasterSelectedRow_ == 3 && lr == 6)
                            {
                                const float dimBase = 0.86f;
                                const float dim = invMid ? 1.0f : (midDataTabSel ? juce::jmax(dimBase, 0.96f) : dimBase);
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawFittedText("Epoch rejection",
                                                 midCell.toNearestInt().reduced(8, 2),
                                                 juce::Justification::centredLeft,
                                                 1,
                                                 1.0f);
                            }
                            else if (icaMasterSelectedRow_ == 3 && lr == 7)
                            {
                                const float dimBase = 0.86f;
                                const float dim = invMid ? 1.0f : (midDataTabSel ? juce::jmax(dimBase, 0.96f) : dimBase);
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawFittedText("Interpolation (rejected)",
                                                 midCell.toNearestInt().reduced(8, 2),
                                                 juce::Justification::centredLeft,
                                                 1,
                                                 1.0f);
                            }
                            else if (icaMasterSelectedRow_ == 3 && lr == 8)
                            {
                                const float dimBase = 0.86f;
                                const float dim = invMid ? 1.0f : (midDataTabSel ? juce::jmax(dimBase, 0.96f) : dimBase);
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawFittedText("Pre-ICA downsampling",
                                                 midCell.toNearestInt().reduced(8, 2),
                                                 juce::Justification::centredLeft,
                                                 1,
                                                 1.0f);
                            }
                            else if (icaMasterSelectedRow_ == 3 && lr == 9)
                            {
                                const float dimBase = 0.86f;
                                const float dim = invMid ? 1.0f : (midDataTabSel ? juce::jmax(dimBase, 0.96f) : dimBase);
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawFittedText("Crop time (tmin, tmax)",
                                                 midCell.toNearestInt().reduced(8, 2),
                                                 juce::Justification::centredLeft,
                                                 1,
                                                 1.0f);
                            }
                            else if (icaMasterSelectedRow_ == 4 && lr == 1)
                            {
                                const float dimBase = 0.86f;
                                const float dim = invMid ? 1.0f : (midDimTabSel ? juce::jmax(dimBase, 0.96f) : dimBase);
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawFittedText(
                                    "Rank selection (fixed / variance % / MLE / BIC / AIC / MDL)",
                                                 midCell.toNearestInt().reduced(8, 2),
                                                 juce::Justification::centredLeft,
                                                 1,
                                                 1.0f);
                            }
                            else if (icaMasterSelectedRow_ == 4 && lr == 2)
                            {
                                const float dimBase = 0.86f;
                                const float dim = invMid ? 1.0f : (midDimTabSel ? juce::jmax(dimBase, 0.96f) : dimBase);
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawFittedText("Eigenvalue threshold for rejection",
                                                 midCell.toNearestInt().reduced(8, 2),
                                                 juce::Justification::centredLeft,
                                                 1,
                                                 1.0f);
                            }
                            else if (icaMasterSelectedRow_ == 4 && lr == 3)
                            {
                                const float dimBase = 0.86f;
                                const float dim = invMid ? 1.0f : (midDimTabSel ? juce::jmax(dimBase, 0.96f) : dimBase);
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawText("Max allowed rank",
                                           midCell.toNearestInt().reduced(8, 0),
                                           juce::Justification::centredLeft,
                                           true);
                            }
                            else if (icaMasterSelectedRow_ == 4 && lr == 4)
                            {
                                const float dimBase = 0.86f;
                                const float dim = invMid ? 1.0f : (midDimTabSel ? juce::jmax(dimBase, 0.96f) : dimBase);
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawText("Force full rank (on/off)",
                                           midCell.toNearestInt().reduced(8, 0),
                                           juce::Justification::centredLeft,
                                           true);
                            }
                            else if (icaMasterSelectedRow_ == 5 && lr >= 1 && lr < kIcaNeuricaStabilityMidRows)
                            {
                                static const char* stabMid[] = {
                                    "", // unused
                                    "GPU (CUDA / MPS / CPU)",
                                    "Matrix W regularization (Tikhonov / none)",
                                    "Condition number monitoring",
                                    "Orthogonalization (Gram-Schmidt / Symmetric / QR / none)",
                                    "Symmetric decorrelation (on/off)",
                                    "Component sign (none / max abs / positive kurtosis)",
                                    "Component sort (kurtosis / variance / neg-entropy / dom. freq. / user)"
                                };
                                const float dimBase = 0.86f;
                                const float dim = invMid ? 1.0f : (midStabTabSel ? juce::jmax(dimBase, 0.96f) : dimBase);
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawFittedText(stabMid[lr],
                                                 midCell.toNearestInt().reduced(8, 2),
                                                 juce::Justification::centredLeft,
                                                 1,
                                                 1.0f);
                            }
                            else if (icaMasterSelectedRow_ == 6 && lr >= 1 && lr < kIcaNeuricaRejectionMidRows)
                            {
                                static const char* rejMid[] = {
                                    "",
                                    "Components to reject (auto / manual list)",
                                    "Soft-threshold alpha (0–1)",
                                    "Target band for selective subtraction (Hz)",
                                    "Post-ICA re-referencing",
                                    "Post-ICA channel interpolation",
                                    "Wavelet denoising of residuals (on/off + level)",
                                    "Baseline correction after rejection",
                                    "High-pass filter post-ICA (Hz)"
                                };
                                const float dimBase = 0.86f;
                                const float dim = invMid ? 1.0f : (midRejTabSel ? juce::jmax(dimBase, 0.96f) : dimBase);
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawFittedText(rejMid[lr],
                                                 midCell.toNearestInt().reduced(8, 2),
                                                 juce::Justification::centredLeft,
                                                 1,
                                                 1.0f);
                            }
                            else if (icaMasterSelectedRow_ == 0 && lr == 1)
                            {
                                const juce::String midDeflation = "Deflation";
                                const float dimBase = icaUiDeflationSupported_ ? 0.86f : 0.38f;
                                const float dim = invMid ? 1.0f
                                                         : (midTabSel ? (icaUiDeflationSupported_
                                                                             ? juce::jmax(dimBase, 0.88f)
                                                                             : juce::jmax(dimBase, 0.48f))
                                                                      : dimBase);
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawText(midDeflation, midCell.toNearestInt().reduced(8, 0), juce::Justification::centredLeft, true);
                            }
                            else if (icaMasterSelectedRow_ == 0 && lr == 2)
                            {
                                const juce::String midExt = "Extended mode";
                                const float dimBase = icaUiExtendedSupported_ ? 0.86f : 0.38f;
                                const float dim = invMid ? 1.0f
                                                         : (midTabSel ? (icaUiExtendedSupported_
                                                                             ? juce::jmax(dimBase, 0.88f)
                                                                             : juce::jmax(dimBase, 0.48f))
                                                                      : dimBase);
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawText(midExt, midCell.toNearestInt().reduced(8, 0), juce::Justification::centredLeft, true);
                            }
                            else if (icaMasterSelectedRow_ == 0 && lr == 3)
                            {
                                const juce::String midCf = "Contrast function";
                                const float dimBase = icaUiContrastPanelSupported_ ? 0.86f : 0.38f;
                                const float dim = invMid ? 1.0f
                                                         : (midTabSel ? (icaUiContrastPanelSupported_
                                                                             ? juce::jmax(dimBase, 0.88f)
                                                                             : juce::jmax(dimBase, 0.48f))
                                                                      : dimBase);
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawText(midCf, midCell.toNearestInt().reduced(8, 0), juce::Justification::centredLeft, true);
                            }
                            else if (icaMasterSelectedRow_ == 0 && lr == 4)
                            {
                                const juce::String midNl = "Nonlinearity";
                                const float dimBase = icaUiNlPanelSupported_ ? 0.86f : 0.38f;
                                const float dim = invMid ? 1.0f
                                                         : (midTabSel ? (icaUiNlPanelSupported_
                                                                             ? juce::jmax(dimBase, 0.88f)
                                                                             : juce::jmax(dimBase, 0.48f))
                                                                      : dimBase);
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawText(midNl, midCell.toNearestInt().reduced(8, 0), juce::Justification::centredLeft, true);
                            }
                            else if (icaMasterSelectedRow_ == 0 && lr == 5)
                            {
                                const juce::String midBeta = SignalStudioUtf8::str(u8"\u03b2 (logcosh)");
                                const float dimBase = icaUiBetaPaneByAlgorithm_ ? 0.86f : 0.38f;
                                const float dim = invMid ? 1.0f
                                                         : (midTabSel ? (icaUiBetaPaneByAlgorithm_
                                                                             ? juce::jmax(dimBase, 0.88f)
                                                                             : juce::jmax(dimBase, 0.48f))
                                                                      : dimBase);
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawText(midBeta, midCell.toNearestInt().reduced(8, 0), juce::Justification::centredLeft, true);
                            }
                            else if (icaMasterSelectedRow_ == 0 && lr == 6)
                            {
                                const juce::String midAnn = "Annealing";
                                const float dimBase = icaUiAnnealPanelByAlgorithm_ ? 0.86f : 0.38f;
                                const float dim = invMid ? 1.0f
                                                         : (midTabSel ? (icaUiAnnealPanelByAlgorithm_
                                                                             ? juce::jmax(dimBase, 0.88f)
                                                                             : juce::jmax(dimBase, 0.48f))
                                                                      : dimBase);
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawText(midAnn, midCell.toNearestInt().reduced(8, 0), juce::Justification::centredLeft, true);
                            }
                            else if (icaMasterSelectedRow_ == 0 && lr == 7)
                            {
                                const juce::String midBatch = "Batch mode";
                                const float dimBase = icaUiBatchPanelByAlgorithm_ ? 0.86f : 0.38f;
                                const float dim = invMid ? 1.0f
                                                         : (midTabSel ? (icaUiBatchPanelByAlgorithm_
                                                                             ? juce::jmax(dimBase, 0.88f)
                                                                             : juce::jmax(dimBase, 0.48f))
                                                                      : dimBase);
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawText(midBatch, midCell.toNearestInt().reduced(8, 0), juce::Justification::centredLeft, true);
                            }
                            else if (icaMasterSelectedRow_ == 0 && lr == 8)
                            {
                                const juce::String midPar = "Parallelization";
                                const float dimBase = icaUiParallelPanelByAlgorithm_ ? 0.86f : 0.38f;
                                const float dim = invMid ? 1.0f
                                                         : (midTabSel ? (icaUiParallelPanelByAlgorithm_
                                                                             ? juce::jmax(dimBase, 0.88f)
                                                                             : juce::jmax(dimBase, 0.48f))
                                                                      : dimBase);
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawText(midPar, midCell.toNearestInt().reduced(8, 0), juce::Justification::centredLeft, true);
                            }
                            else if (icaMasterSelectedRow_ == 0 && lr >= 9)
                            {
                                juce::Graphics::ScopedSaveState clipMid2(g);
                                g.reduceClipRegion(midCell.toNearestInt());
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.40f));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                 midCell.toNearestInt().reduced(8, 2),
                                                 juce::Justification::centredLeft,
                                                 1,
                                                 1.0f);
                            }
                            else if (icaMasterSelectedRow_ == 2 && lr == 1)
                            {
                                const float dimBase = icaUiRandomSeedSupportedByAlgorithm_ ? 0.86f : 0.38f;
                                const float dim = invMid ? 1.0f : (midIniTabSel ? juce::jmax(dimBase, 0.88f) : dimBase);
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawText("Random seed",
                                           midCell.toNearestInt().reduced(8, 0),
                                           juce::Justification::centredLeft,
                                           true);
                            }
                            else if (icaMasterSelectedRow_ == 2 && lr == 2)
                            {
                                const float dimBase = icaUiRandomSeedSupportedByAlgorithm_ ? 0.86f : 0.38f;
                                const float dim = invMid ? 1.0f : (midIniTabSel ? juce::jmax(dimBase, 0.88f) : dimBase);
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawText("N restarts",
                                           midCell.toNearestInt().reduced(8, 0),
                                           juce::Justification::centredLeft,
                                           true);
                            }
                            else if (icaMasterSelectedRow_ == 2 && lr == 3)
                            {
                                const float dimBase = icaUiRandomSeedSupportedByAlgorithm_ ? 0.86f : 0.38f;
                                const float dim = invMid ? 1.0f : (midIniTabSel ? juce::jmax(dimBase, 0.88f) : dimBase);
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(dim));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawText("Init amplitude scale",
                                           midCell.toNearestInt().reduced(8, 0),
                                           juce::Justification::centredLeft,
                                           true);
                            }
                            else if (icaMasterSelectedRow_ == 2 && lr >= 4)
                            {
                                juce::Graphics::ScopedSaveState clipMidIniPad(g);
                                g.reduceClipRegion(midCell.toNearestInt());
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.40f));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                 midCell.toNearestInt().reduced(8, 2),
                                                 juce::Justification::centredLeft,
                                                 1,
                                                 1.0f);
                            }
                            else if (icaMasterSelectedRow_ == 3 && lr >= kIcaNeuricaDataMidRows)
                            {
                                juce::Graphics::ScopedSaveState clipMidDataPad(g);
                                g.reduceClipRegion(midCell.toNearestInt());
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.40f));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                 midCell.toNearestInt().reduced(8, 2),
                                                 juce::Justification::centredLeft,
                                                 1,
                                                 1.0f);
                            }
                            else if (icaMasterSelectedRow_ == 4 && lr >= kIcaNeuricaDimensionalityMidRows)
                            {
                                juce::Graphics::ScopedSaveState clipMidDimPad(g);
                                g.reduceClipRegion(midCell.toNearestInt());
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.40f));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                 midCell.toNearestInt().reduced(8, 2),
                                                 juce::Justification::centredLeft,
                                                 1,
                                                 1.0f);
                            }
                            else if (icaMasterSelectedRow_ == 5 && lr >= kIcaNeuricaStabilityMidRows)
                            {
                                juce::Graphics::ScopedSaveState clipMidStabPad(g);
                                g.reduceClipRegion(midCell.toNearestInt());
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.40f));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                 midCell.toNearestInt().reduced(8, 2),
                                                 juce::Justification::centredLeft,
                                                 1,
                                                 1.0f);
                            }
                            else if (icaMasterSelectedRow_ == 6 && lr >= kIcaNeuricaRejectionMidRows)
                            {
                                juce::Graphics::ScopedSaveState clipMidRejPad(g);
                                g.reduceClipRegion(midCell.toNearestInt());
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.40f));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                 midCell.toNearestInt().reduced(8, 2),
                                                 juce::Justification::centredLeft,
                                                 1,
                                                 1.0f);
                            }
                            else if (icaMasterSelectedRow_ == 1 && lr >= 1)
                            {
                                juce::Graphics::ScopedSaveState clipMidOpt(g);
                                g.reduceClipRegion(midCell.toNearestInt());
                                const int optRow = juce::jlimit(1, kIcaOptimizerLastParamIndex,
                                                               lr + icaOptimizerSubmenuScroll_);
                                if (optRow == 1)
                                {
                                    const bool picked = (icaOptimizerParamRow_ == 1);
                                    const float alpha = invMid ? 1.0f : (picked ? 0.96f : 0.84f);
                                    g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                       : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                    g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                    g.drawFittedText("Learning rate (value)",
                                                     midCell.toNearestInt().reduced(8, 2),
                                                     juce::Justification::centredLeft,
                                                     1,
                                                     1.0f);
                                }
                                else if (optRow == 2)
                                {
                                    const bool picked = (icaOptimizerParamRow_ == 2);
                                    const float alpha = invMid ? 1.0f : (picked ? 0.96f : 0.84f);
                                    g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                       : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                    g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                    g.drawFittedText("Adaptive LR : on/off",
                                                     midCell.toNearestInt().reduced(8, 2),
                                                     juce::Justification::centredLeft,
                                                     1,
                                                     1.0f);
                                }
                                else if (optRow == 3)
                                {
                                    const bool picked = (icaOptimizerParamRow_ == 3);
                                    const float alpha = invMid ? 1.0f : (picked ? 0.96f : 0.84f);
                                    g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                       : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                    g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                    g.drawFittedText("LR schedule",
                                                     midCell.toNearestInt().reduced(8, 2),
                                                     juce::Justification::centredLeft,
                                                     1,
                                                     1.0f);
                                }
                                else if (optRow == 4)
                                {
                                    const bool picked = (icaOptimizerParamRow_ == 4);
                                    const float alpha = invMid ? 1.0f : (picked ? 0.96f : 0.84f);
                                    g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                       : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                    g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                    g.drawFittedText("beta1, beta2 (Adam params)",
                                                     midCell.toNearestInt().reduced(8, 2),
                                                     juce::Justification::centredLeft,
                                                     1,
                                                     1.0f);
                                }
                                else if (optRow == 5)
                                {
                                    const bool picked = (icaOptimizerParamRow_ == 5);
                                    const float alpha = invMid ? 1.0f : (picked ? 0.96f : 0.84f);
                                    g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                       : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                    g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                    g.drawFittedText("Epsilon (Adam numerical stability)",
                                                     midCell.toNearestInt().reduced(8, 2),
                                                     juce::Justification::centredLeft,
                                                     1,
                                                     1.0f);
                                }
                                else if (optRow == 6)
                                {
                                    const bool picked = (icaOptimizerParamRow_ == 6);
                                    const float alpha = invMid ? 1.0f : (picked ? 0.96f : 0.84f);
                                    g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                       : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                    g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                    g.drawFittedText("Weight decay (L2 regularization)",
                                                    midCell.toNearestInt().reduced(8, 2),
                                                    juce::Justification::centredLeft,
                                                    1,
                                                    1.0f);
                                }
                                else if (optRow == 7)
                                {
                                    const bool picked = (icaOptimizerParamRow_ == 7);
                                    const float alpha = invMid ? 1.0f : (picked ? 0.96f : 0.84f);
                                    g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                       : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                    g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                    g.drawFittedText("Gradient clipping : on/off",
                                                    midCell.toNearestInt().reduced(8, 2),
                                                    juce::Justification::centredLeft,
                                                    1,
                                                    1.0f);
                                }
                                else if (optRow == 8)
                                {
                                    const bool picked = (icaOptimizerParamRow_ == 8);
                                    const float alpha = invMid ? 1.0f : (picked ? 0.96f : 0.84f);
                                    g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                       : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                    g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                    g.drawFittedText("Gradient clipping (value)",
                                                    midCell.toNearestInt().reduced(8, 2),
                                                    juce::Justification::centredLeft,
                                                    1,
                                                    1.0f);
                                }
                                else if (optRow == 9)
                                {
                                    const bool picked = (icaOptimizerParamRow_ == 9);
                                    const float alpha = invMid ? 1.0f : (picked ? 0.96f : 0.84f);
                                    g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                       : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                    g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                    g.drawFittedText("Max iterations",
                                                    midCell.toNearestInt().reduced(8, 2),
                                                    juce::Justification::centredLeft,
                                                    1,
                                                    1.0f);
                                }
                                else if (optRow == 10)
                                {
                                    const bool picked = (icaOptimizerParamRow_ == 10);
                                    const float alpha = invMid ? 1.0f : (picked ? 0.96f : 0.84f);
                                    g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                       : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                    g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                    g.drawFittedText("Tolerance (stop criterion)",
                                                    midCell.toNearestInt().reduced(8, 2),
                                                    juce::Justification::centredLeft,
                                                    1,
                                                    1.0f);
                                }
                                else if (optRow == 11)
                                {
                                    const bool picked = (icaOptimizerParamRow_ == 11);
                                    const float alpha = invMid ? 1.0f : (picked ? 0.96f : 0.84f);
                                    g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                       : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                    g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                    g.drawFittedText("Patience (early stopping)",
                                                    midCell.toNearestInt().reduced(8, 2),
                                                    juce::Justification::centredLeft,
                                                    1,
                                                    1.0f);
                                }
                                else if (optRow == 12)
                                {
                                    const bool picked = (icaOptimizerParamRow_ == 12);
                                    const float alpha = invMid ? 1.0f : (picked ? 0.96f : 0.84f);
                                    g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                       : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                    g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                    g.drawFittedText("Nesterov momentum : on/off",
                                                    midCell.toNearestInt().reduced(8, 2),
                                                    juce::Justification::centredLeft,
                                                    1,
                                                    1.0f);
                                }
                                else
                                {
                                    g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                       : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.40f));
                                    g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                    g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                     midCell.toNearestInt().reduced(8, 2),
                                                     juce::Justification::centredLeft,
                                                     1,
                                                     1.0f);
                                }
                            }
                            else if (icaMasterSelectedRow_ != 0 && icaMasterSelectedRow_ != 1
                                     && icaMasterSelectedRow_ != 2 && icaMasterSelectedRow_ != 3
                                     && icaMasterSelectedRow_ != 4 && icaMasterSelectedRow_ != 5
                                     && icaMasterSelectedRow_ != 6
                                     && icaMasterMenuLabel(icaMasterSelectedRow_).isNotEmpty())
                            {
                                juce::Graphics::ScopedSaveState clipMid(g);
                                g.reduceClipRegion(midCell.toNearestInt());
                                g.setColour(invMid ? juce::Colour(0xff0f1115)
                                                   : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.55f));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                 midCell.toNearestInt().reduced(8, 2),
                                                 juce::Justification::centredLeft,
                                                 1,
                                                 1.0f);
                            }

                            const bool invAlgo = (selectedCellRow_ == lr && selectedCellCol_ == 2);
                            if (icaMasterSelectedRow_ == 1)
                            {
                                static const juce::String optLbl[9] = {
                                    "Natural Gradient", "L-BFGS", "SGD+Momentum", "Adam", "AdamW",
                                    "Conjugate Gradient", "Newton-Raphson", "Trust Region", "Quasi-Newton"
                                };
                                const bool panel = icaUiOptimizerPanelByAlgorithm_;
                                bool persistPickedRow = panel && ((icaOptimizerParamRow_ == 0 && lr == icaOptimizerPresetIndex_)
                                                                  || (icaOptimizerParamRow_ == 1 && lr == icaLearningRatePresetIndex_)
                                                                  || (icaOptimizerParamRow_ == 2 && lr == (icaAdaptiveLrEnabled_ ? 1 : 0))
                                                                  || (icaOptimizerParamRow_ == 3 && lr == icaLrScheduleIndex_)
                                                                  || (icaOptimizerParamRow_ == 4 && lr == icaMomentumPresetIndex_)
                                                                  || (icaOptimizerParamRow_ == 5 && lr == icaAdamEpsilonPresetIndex_)
                                                                  || (icaOptimizerParamRow_ == 6 && lr == icaWeightDecayPresetIndex_)
                                                                  || (icaOptimizerParamRow_ == 7 && lr == (icaGradientClippingEnabled_ ? 1 : 0))
                                                                  || (icaOptimizerParamRow_ == 8 && lr == icaGradientClipValuePresetIndex_)
                                                                  || (icaOptimizerParamRow_ == 9 && lr == icaMaxIterationsPresetIndex_)
                                                                  || (icaOptimizerParamRow_ == 10 && lr == icaTolerancePresetIndex_)
                                                                  || (icaOptimizerParamRow_ == 11 && lr == icaEarlyStoppingPatiencePresetIndex_)
                                                                  || (icaOptimizerParamRow_ == 12 && lr == (icaNesterovMomentumEnabled_ ? 1 : 0)));
                                if (persistPickedRow)
                                {
                                    g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                        : juce::Colours::white.withAlpha(0.10f));
                                    g.fillRoundedRectangle(rightCell.reduced(2.0f, 2.0f), 4.0f);
                                }
                                if (icaOptimizerParamRow_ == 0 && lr >= 0 && lr < 9)
                                {
                                    juce::Graphics::ScopedSaveState clipOpt(g);
                                    g.reduceClipRegion(rightCell.toNearestInt());
                                    if (panel)
                                    {
                                        const int oi = lr;
                                        const bool picked = (oi == icaOptimizerPresetIndex_);
                                        const float alphaBase = 0.88f;
                                        const float alpha = invAlgo ? 1.0f
                                                                    : (picked ? juce::jmax(alphaBase, 0.96f) : alphaBase);
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.26f), juce::Font::plain));
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                        g.drawFittedText(optLbl[(size_t) oi],
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.55f));
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.drawFittedText("Incompatible algorithm",
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (icaOptimizerParamRow_ == 1 && lr >= 0 && lr < 8)
                                {
                                    juce::Graphics::ScopedSaveState clipLr(g);
                                    g.reduceClipRegion(rightCell.toNearestInt());
                                    static const juce::String lrLbl[8] = {
                                        "1e-5", "5e-5", "1e-4", "5e-4", "1e-3", "3e-3", "1e-2", "3e-2"
                                    };
                                    if (panel)
                                    {
                                        const int li = lr;
                                        const bool picked = (li == icaLearningRatePresetIndex_);
                                        const float alphaBase = 0.88f;
                                        const float alpha = invAlgo ? 1.0f
                                                                    : (picked ? juce::jmax(alphaBase, 0.96f) : alphaBase);
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                        g.drawFittedText(lrLbl[(size_t) li],
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.38f));
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (icaOptimizerParamRow_ == 2 && (lr == 0 || lr == 1))
                                {
                                    juce::Graphics::ScopedSaveState clipAd(g);
                                    g.reduceClipRegion(rightCell.toNearestInt());
                                    if (panel)
                                    {
                                        auto colourForLabelRow = [&](bool labelIsOnChoice) -> juce::Colour {
                                            if (invAlgo)
                                                return juce::Colour(0xff0f1115);
                                            return juce::Colour(0xffd0d3db).withMultipliedAlpha(
                                                labelIsOnChoice ? (icaAdaptiveLrEnabled_ ? 0.96f : 0.48f)
                                                                : (icaAdaptiveLrEnabled_ ? 0.48f : 0.96f));
                                        };
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.30f), juce::Font::plain));
                                        if (lr == 0)
                                        {
                                            g.setColour(colourForLabelRow(false));
                                            g.drawText("Off", rightCell.toNearestInt().reduced(4, 2), juce::Justification::centred, true);
                                        }
                                        else
                                        {
                                            g.setColour(colourForLabelRow(true));
                                            g.drawText("On", rightCell.toNearestInt().reduced(4, 2), juce::Justification::centred, true);
                                        }
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.38f));
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (icaOptimizerParamRow_ == 3 && lr >= 0 && lr < 4)
                                {
                                    juce::Graphics::ScopedSaveState clipSched(g);
                                    g.reduceClipRegion(rightCell.toNearestInt());
                                    static const juce::String schLbl[4] = {
                                        "constant", "step decay", "cosine", "warm restart"
                                    };
                                    if (panel)
                                    {
                                        const int si = lr;
                                        const bool picked = (si == icaLrScheduleIndex_);
                                        const float alphaBase = 0.88f;
                                        const float alpha = invAlgo ? 1.0f
                                                                    : (picked ? juce::jmax(alphaBase, 0.96f) : alphaBase);
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                        g.drawFittedText(schLbl[(size_t) si],
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.38f));
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (icaOptimizerParamRow_ == 4 && lr >= 0 && lr < 7)
                                {
                                    juce::Graphics::ScopedSaveState clipMu(g);
                                    g.reduceClipRegion(rightCell.toNearestInt());
                                    static const juce::String muLbl[7] = {
                                        "(0.90, 0.999)", "(0.85, 0.995)", "(0.80, 0.99)",
                                        "(0.75, 0.99)", "(0.70, 0.98)", "(0.95, 0.999)", "(0.60, 0.98)"
                                    };
                                    if (panel)
                                    {
                                        const int mi = lr;
                                        const bool picked = (mi == icaMomentumPresetIndex_);
                                        const float alphaBase = 0.88f;
                                        const float alpha = invAlgo ? 1.0f
                                                                    : (picked ? juce::jmax(alphaBase, 0.96f) : alphaBase);
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                        g.drawFittedText(muLbl[(size_t) mi],
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.38f));
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (icaOptimizerParamRow_ == 5 && lr >= 0 && lr < 7)
                                {
                                    juce::Graphics::ScopedSaveState clipEps(g);
                                    g.reduceClipRegion(rightCell.toNearestInt());
                                    static const juce::String epsLbl[7] = { "1e-10", "1e-9", "1e-8", "1e-7", "1e-6", "1e-5", "1e-4" };
                                    if (panel)
                                    {
                                        const int ei = lr;
                                        const bool picked = (ei == icaAdamEpsilonPresetIndex_);
                                        const float alphaBase = 0.88f;
                                        const float alpha = invAlgo ? 1.0f
                                                                    : (picked ? juce::jmax(alphaBase, 0.96f) : alphaBase);
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                        g.drawFittedText(epsLbl[(size_t) ei],
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.38f));
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (icaOptimizerParamRow_ == 6 && lr >= 0 && lr < 7)
                                {
                                    juce::Graphics::ScopedSaveState clipWd(g);
                                    g.reduceClipRegion(rightCell.toNearestInt());
                                    static const juce::String wdLbl[7] = { "0", "1e-6", "1e-5", "1e-4", "1e-3", "1e-2", "5e-2" };
                                    if (panel)
                                    {
                                        const int wi = lr;
                                        const bool picked = (wi == icaWeightDecayPresetIndex_);
                                        const float alphaBase = 0.88f;
                                        const float alpha = invAlgo ? 1.0f
                                                                    : (picked ? juce::jmax(alphaBase, 0.96f) : alphaBase);
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                        g.drawFittedText(wdLbl[(size_t) wi],
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.38f));
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (icaOptimizerParamRow_ == 7 && (lr == 0 || lr == 1))
                                {
                                    juce::Graphics::ScopedSaveState clipGcOn(g);
                                    g.reduceClipRegion(rightCell.toNearestInt());
                                    if (panel)
                                    {
                                        const bool picked = (lr == (icaGradientClippingEnabled_ ? 1 : 0));
                                        const float alphaBase = 0.88f;
                                        const float alpha = invAlgo ? 1.0f
                                                                    : (picked ? juce::jmax(alphaBase, 0.96f) : alphaBase);
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                        g.drawFittedText(lr == 0 ? "Off" : "On",
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.38f));
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (icaOptimizerParamRow_ == 8 && lr >= 0 && lr < 7)
                                {
                                    juce::Graphics::ScopedSaveState clipGcVal(g);
                                    g.reduceClipRegion(rightCell.toNearestInt());
                                    static const juce::String gcLbl[7] = { "0.1", "0.5", "1", "2", "5", "10", "20" };
                                    if (panel)
                                    {
                                        const int gi = lr;
                                        const bool picked = (gi == icaGradientClipValuePresetIndex_);
                                        const float alphaBase = 0.88f;
                                        const float alpha = invAlgo ? 1.0f
                                                                    : (picked ? juce::jmax(alphaBase, 0.96f) : alphaBase);
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                        g.drawFittedText(gcLbl[(size_t) gi],
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.38f));
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (icaOptimizerParamRow_ == 9 && lr >= 0 && lr < 7)
                                {
                                    juce::Graphics::ScopedSaveState clipMi(g);
                                    g.reduceClipRegion(rightCell.toNearestInt());
                                    static const juce::String itLbl[7] = { "25", "50", "75", "100", "150", "200", "300" };
                                    if (panel)
                                    {
                                        const int ii = lr;
                                        const bool picked = (ii == icaMaxIterationsPresetIndex_);
                                        const float alphaBase = 0.88f;
                                        const float alpha = invAlgo ? 1.0f
                                                                    : (picked ? juce::jmax(alphaBase, 0.96f) : alphaBase);
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                        g.drawFittedText(itLbl[(size_t) ii],
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.38f));
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (icaOptimizerParamRow_ == 10 && lr >= 0 && lr < 7)
                                {
                                    juce::Graphics::ScopedSaveState clipTol(g);
                                    g.reduceClipRegion(rightCell.toNearestInt());
                                    static const juce::String tolLbl[7] = { "1e-8", "1e-7", "1e-6", "1e-5", "1e-4", "1e-3", "1e-2" };
                                    if (panel)
                                    {
                                        const int ti = lr;
                                        const bool picked = (ti == icaTolerancePresetIndex_);
                                        const float alphaBase = 0.88f;
                                        const float alpha = invAlgo ? 1.0f
                                                                    : (picked ? juce::jmax(alphaBase, 0.96f) : alphaBase);
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                        g.drawFittedText(tolLbl[(size_t) ti],
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.38f));
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (icaOptimizerParamRow_ == 11 && lr >= 0 && lr < 7)
                                {
                                    juce::Graphics::ScopedSaveState clipPat(g);
                                    g.reduceClipRegion(rightCell.toNearestInt());
                                    static const juce::String patLbl[7] = { "3", "5", "8", "12", "16", "24", "32" };
                                    if (panel)
                                    {
                                        const int pi = lr;
                                        const bool picked = (pi == icaEarlyStoppingPatiencePresetIndex_);
                                        const float alphaBase = 0.88f;
                                        const float alpha = invAlgo ? 1.0f
                                                                    : (picked ? juce::jmax(alphaBase, 0.96f) : alphaBase);
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                        g.drawFittedText(patLbl[(size_t) pi],
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.38f));
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (icaOptimizerParamRow_ == 12 && (lr == 0 || lr == 1))
                                {
                                    juce::Graphics::ScopedSaveState clipNes(g);
                                    g.reduceClipRegion(rightCell.toNearestInt());
                                    if (panel)
                                    {
                                        const bool picked = (lr == (icaNesterovMomentumEnabled_ ? 1 : 0));
                                        const float alphaBase = 0.88f;
                                        const float alpha = invAlgo ? 1.0f
                                                                    : (picked ? juce::jmax(alphaBase, 0.96f) : alphaBase);
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                        g.drawFittedText(lr == 0 ? "Off" : "On",
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.38f));
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                            }
                            else if (icaMasterSelectedRow_ == 2)
                            {
                                const bool rsOk = icaUiRandomSeedSupportedByAlgorithm_;
                                const int iniTab = icaInitializationMiddleTabRow_;
                                if (iniTab == 0)
                                {
                                    if (lr >= 0 && lr <= 6)
                                    {
                                        const int ii = lr;
                                        const bool rowOk = (ii >= 0 && ii < 7) && icaInitializationRowSupported_[(size_t) ii];
                                        const bool persistIniRow = rowOk && (lr == icaInitializationPresetIndex_);
                                        if (persistIniRow)
                                        {
                                            g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                                : juce::Colours::white.withAlpha(0.10f));
                                            g.fillRoundedRectangle(rightCell.reduced(2.0f, 2.0f), 4.0f);
                                        }
                                        juce::Graphics::ScopedSaveState clipIniMaster(g);
                                        g.reduceClipRegion(rightCell.toNearestInt());
                                        static const juce::String iniLbl[7] = {
                                            "Random Gaussian",
                                            "PCA warm start",
                                            "SVD",
                                            "SOBI",
                                            "Prior model",
                                            "Identity",
                                            "User matrix"
                                        };
                                        const float alphaBase = rowOk ? 0.88f : 0.30f;
                                        const bool picked = rowOk && (ii == icaInitializationPresetIndex_);
                                        const float alpha = invAlgo ? 1.0f
                                                                    : (picked ? juce::jmax(alphaBase, 0.96f) : alphaBase);
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                        g.drawFittedText(iniLbl[(size_t) ii],
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                    else
                                    {
                                        juce::Graphics::ScopedSaveState clipIniPadZ(g);
                                        g.reduceClipRegion(rightCell.toNearestInt());
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.42f));
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (iniTab == 1)
                                {
                                    if (lr == 0)
                                    {
                                        juce::Graphics::ScopedSaveState clipRsMode(g);
                                        g.reduceClipRegion(rightCell.toNearestInt());
                                        const float splitX = rightCell.getCentreX();
                                        auto leftHalf = rightCell.withRight(splitX);
                                        auto rightHalf = rightCell.withLeft(splitX);
                                        if (rsOk)
                                        {
                                            if (icaRandomSeedAuto_)
                                            {
                                                g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                                    : juce::Colours::white.withAlpha(0.10f));
                                                g.fillRoundedRectangle(leftHalf.reduced(2.0f, 2.0f), 4.0f);
                                            }
                                            else
                                            {
                                                g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                                    : juce::Colours::white.withAlpha(0.10f));
                                                g.fillRoundedRectangle(rightHalf.reduced(2.0f, 2.0f), 4.0f);
                                            }
                                            g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                            g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                                : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                            g.drawText("Auto",
                                                       leftHalf.toNearestInt().reduced(4, 0),
                                                       juce::Justification::centred,
                                                       true);
                                            g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                                : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                            g.drawText("Fixed value",
                                                       rightHalf.toNearestInt().reduced(4, 0),
                                                       juce::Justification::centred,
                                                       true);
                                        }
                                        else
                                        {
                                            g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                            g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                                : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.32f));
                                            g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                             rightCell.toNearestInt().reduced(8, 2),
                                                             juce::Justification::centred,
                                                             1,
                                                             1.0f);
                                        }
                                    }
                                    else if (lr == 1)
                                    {
                                        juce::Graphics::ScopedSaveState clipRsVal(g);
                                        g.reduceClipRegion(rightCell.toNearestInt());
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        if (! rsOk)
                                        {
                                            g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                                : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.32f));
                                            g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                             rightCell.toNearestInt().reduced(8, 2),
                                                             juce::Justification::centredLeft,
                                                             1,
                                                             1.0f);
                                        }
                                        else if (icaRandomSeedAuto_)
                                        {
                                            g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                                : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.55f));
                                            g.drawFittedText("Auto",
                                                             rightCell.toNearestInt().reduced(8, 2),
                                                             juce::Justification::centredLeft,
                                                             1,
                                                             1.0f);
                                        }
                                        else
                                        {
                                            g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                                : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.92f));
                                            g.drawFittedText(juce::String(icaRandomSeedFixedValue_),
                                                             rightCell.toNearestInt().reduced(8, 2),
                                                             juce::Justification::centredLeft,
                                                             1,
                                                             1.0f);
                                        }
                                    }
                                    else
                                    {
                                        juce::Graphics::ScopedSaveState clipIniPad1(g);
                                        g.reduceClipRegion(rightCell.toNearestInt());
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.42f));
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (iniTab == 2)
                                {
                                    if (lr == 0)
                                    {
                                        juce::Graphics::ScopedSaveState clipNrMode(g);
                                        g.reduceClipRegion(rightCell.toNearestInt());
                                        const float splitX = rightCell.getCentreX();
                                        auto leftHalf = rightCell.withRight(splitX);
                                        auto rightHalf = rightCell.withLeft(splitX);
                                        if (rsOk)
                                        {
                                            if (icaNRestartsAuto_)
                                            {
                                                g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                                    : juce::Colours::white.withAlpha(0.10f));
                                                g.fillRoundedRectangle(leftHalf.reduced(2.0f, 2.0f), 4.0f);
                                            }
                                            else
                                            {
                                                g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                                    : juce::Colours::white.withAlpha(0.10f));
                                                g.fillRoundedRectangle(rightHalf.reduced(2.0f, 2.0f), 4.0f);
                                            }
                                            g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                            g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                                : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                            g.drawText("Auto",
                                                       leftHalf.toNearestInt().reduced(4, 0),
                                                       juce::Justification::centred,
                                                       true);
                                            g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                                : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                            g.drawText("Fixed value",
                                                       rightHalf.toNearestInt().reduced(4, 0),
                                                       juce::Justification::centred,
                                                       true);
                                        }
                                        else
                                        {
                                            g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                            g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                                : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.32f));
                                            g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                             rightCell.toNearestInt().reduced(8, 2),
                                                             juce::Justification::centred,
                                                             1,
                                                             1.0f);
                                        }
                                    }
                                    else if (lr == 1)
                                    {
                                        juce::Graphics::ScopedSaveState clipNrVal(g);
                                        g.reduceClipRegion(rightCell.toNearestInt());
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        if (! rsOk)
                                        {
                                            g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                                : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.32f));
                                            g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                             rightCell.toNearestInt().reduced(8, 2),
                                                             juce::Justification::centredLeft,
                                                             1,
                                                             1.0f);
                                        }
                                        else if (icaNRestartsAuto_)
                                        {
                                            g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                                : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.55f));
                                            g.drawFittedText("Auto",
                                                             rightCell.toNearestInt().reduced(8, 2),
                                                             juce::Justification::centredLeft,
                                                             1,
                                                             1.0f);
                                        }
                                        else
                                        {
                                            g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                                : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.92f));
                                            g.drawFittedText(juce::String(icaNRestartsFixedValue_),
                                                             rightCell.toNearestInt().reduced(8, 2),
                                                             juce::Justification::centredLeft,
                                                             1,
                                                             1.0f);
                                        }
                                    }
                                    else
                                    {
                                        juce::Graphics::ScopedSaveState clipIniPad2(g);
                                        g.reduceClipRegion(rightCell.toNearestInt());
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.42f));
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (iniTab == 3)
                                {
                                    if (lr == 0)
                                    {
                                        juce::Graphics::ScopedSaveState clipAmpMode(g);
                                        g.reduceClipRegion(rightCell.toNearestInt());
                                        const float splitX = rightCell.getCentreX();
                                        auto leftHalf = rightCell.withRight(splitX);
                                        auto rightHalf = rightCell.withLeft(splitX);
                                        if (rsOk)
                                        {
                                            if (icaInitAmplitudeScaleAuto_)
                                            {
                                                g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                                    : juce::Colours::white.withAlpha(0.10f));
                                                g.fillRoundedRectangle(leftHalf.reduced(2.0f, 2.0f), 4.0f);
                                            }
                                            else
                                            {
                                                g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                                    : juce::Colours::white.withAlpha(0.10f));
                                                g.fillRoundedRectangle(rightHalf.reduced(2.0f, 2.0f), 4.0f);
                                            }
                                            g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                            g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                                : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                            g.drawText("Auto",
                                                       leftHalf.toNearestInt().reduced(4, 0),
                                                       juce::Justification::centred,
                                                       true);
                                            g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                                : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                            g.drawText("Fixed value",
                                                       rightHalf.toNearestInt().reduced(4, 0),
                                                       juce::Justification::centred,
                                                       true);
                                        }
                                        else
                                        {
                                            g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                            g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                                : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.32f));
                                            g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                             rightCell.toNearestInt().reduced(8, 2),
                                                             juce::Justification::centred,
                                                             1,
                                                             1.0f);
                                        }
                                    }
                                    else if (lr == 1)
                                    {
                                        juce::Graphics::ScopedSaveState clipAmpVal(g);
                                        g.reduceClipRegion(rightCell.toNearestInt());
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        if (! rsOk)
                                        {
                                            g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                                : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.32f));
                                            g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                             rightCell.toNearestInt().reduced(8, 2),
                                                             juce::Justification::centredLeft,
                                                             1,
                                                             1.0f);
                                        }
                                        else if (icaInitAmplitudeScaleAuto_)
                                        {
                                            g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                                : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.55f));
                                            g.drawFittedText("Auto",
                                                             rightCell.toNearestInt().reduced(8, 2),
                                                             juce::Justification::centredLeft,
                                                             1,
                                                             1.0f);
                                        }
                                        else
                                        {
                                            g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                                : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.92f));
                                            g.drawFittedText(juce::String(icaInitAmplitudeScaleFixedValue_, 8),
                                                             rightCell.toNearestInt().reduced(8, 2),
                                                             juce::Justification::centredLeft,
                                                             1,
                                                             1.0f);
                                        }
                                    }
                                    else
                                    {
                                        juce::Graphics::ScopedSaveState clipIniPad3(g);
                                        g.reduceClipRegion(rightCell.toNearestInt());
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.42f));
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                            }
                            else if (icaMasterSelectedRow_ == 3)
                            {
                                const int dt = icaDataMiddleTabRow_;
                                const bool valueRow = (lr == 0);
                                const bool persistPickedRow = valueRow;
                                if (persistPickedRow)
                                {
                                    g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                        : juce::Colours::white.withAlpha(0.10f));
                                    g.fillRoundedRectangle(rightCell.reduced(2.0f, 2.0f), 4.0f);
                                }

                                juce::Graphics::ScopedSaveState clipData(g);
                                g.reduceClipRegion(rightCell.toNearestInt());
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.30f), juce::Font::plain));

                                if (! valueRow)
                                {
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.42f));
                                    g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                     rightCell.toNearestInt().reduced(8, 2),
                                                     juce::Justification::centredLeft,
                                                     1,
                                                     1.0f);
                                }
                                else if (dt == 5)
                                {
                                    const float splitA = rightCell.getX() + rightCell.getWidth() * (1.0f / 3.0f);
                                    const float splitB = rightCell.getX() + rightCell.getWidth() * (2.0f / 3.0f);
                                    auto aCell = rightCell.withRight(splitA);
                                    auto bCell = rightCell.withLeft(splitA).withRight(splitB);
                                    auto cCell = rightCell.withLeft(splitB);
                                    const int m = juce::jlimit(0, 2, icaDataEpochSelectionMode_);
                                    if (m == 0)
                                    {
                                        g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                            : juce::Colours::white.withAlpha(0.10f));
                                        g.fillRoundedRectangle(aCell.reduced(2.0f, 2.0f), 4.0f);
                                    }
                                    else if (m == 1)
                                    {
                                        g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                            : juce::Colours::white.withAlpha(0.10f));
                                        g.fillRoundedRectangle(bCell.reduced(2.0f, 2.0f), 4.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                            : juce::Colours::white.withAlpha(0.10f));
                                        g.fillRoundedRectangle(cCell.reduced(2.0f, 2.0f), 4.0f);
                                    }
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                    g.drawText("Auto", aCell.toNearestInt().reduced(2, 0), juce::Justification::centred, true);
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                    g.drawText("Range",
                                               bCell.toNearestInt().reduced(2, 0),
                                               juce::Justification::centred,
                                               true);
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                    g.drawText("Events",
                                               cCell.toNearestInt().reduced(2, 0),
                                               juce::Justification::centred,
                                               true);
                                }
                                else if (dt == 6)
                                {
                                    const float splitA = rightCell.getX() + rightCell.getWidth() * (1.0f / 3.0f);
                                    const float splitB = rightCell.getX() + rightCell.getWidth() * (2.0f / 3.0f);
                                    auto aCell = rightCell.withRight(splitA);
                                    auto bCell = rightCell.withLeft(splitA).withRight(splitB);
                                    auto cCell = rightCell.withLeft(splitB);
                                    const int m = juce::jlimit(0, 2, icaDataEpochRejectionMode_);
                                    if (m == 0)
                                    {
                                        g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                            : juce::Colours::white.withAlpha(0.10f));
                                        g.fillRoundedRectangle(aCell.reduced(2.0f, 2.0f), 4.0f);
                                    }
                                    else if (m == 1)
                                    {
                                        g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                            : juce::Colours::white.withAlpha(0.10f));
                                        g.fillRoundedRectangle(bCell.reduced(2.0f, 2.0f), 4.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                            : juce::Colours::white.withAlpha(0.10f));
                                        g.fillRoundedRectangle(cCell.reduced(2.0f, 2.0f), 4.0f);
                                    }
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                    g.drawText("Amplitude",
                                               aCell.toNearestInt().reduced(2, 0),
                                               juce::Justification::centred,
                                               true);
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                    g.drawText("Gradient",
                                               bCell.toNearestInt().reduced(2, 0),
                                               juce::Justification::centred,
                                               true);
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                    g.drawFittedText("Flat line",
                                                     cCell.toNearestInt().reduced(2, 2),
                                                     juce::Justification::centred,
                                                     1,
                                                     1.0f);
                                }
                                else if (dt == 7)
                                {
                                    const float splitX = rightCell.getCentreX();
                                    auto leftHalf = rightCell.withRight(splitX);
                                    auto rightHalf = rightCell.withLeft(splitX);
                                    if (! icaDataRejectedEpochInterpolationEnabled_)
                                    {
                                        g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                            : juce::Colours::white.withAlpha(0.10f));
                                        g.fillRoundedRectangle(leftHalf.reduced(2.0f, 2.0f), 4.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                            : juce::Colours::white.withAlpha(0.10f));
                                        g.fillRoundedRectangle(rightHalf.reduced(2.0f, 2.0f), 4.0f);
                                    }
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                    g.drawText("Off", leftHalf.toNearestInt().reduced(4, 0), juce::Justification::centred, true);
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                    g.drawText("On", rightHalf.toNearestInt().reduced(4, 0), juce::Justification::centred, true);
                                }
                                else
                                {
                                    juce::String dataTxt = SignalStudioUtf8::str(u8"\u2014");
                                    if (dt == 0 && recording_ != nullptr && recording_->sampleRate > 0.0)
                                        dataTxt = juce::String(recording_->sampleRate, 3) + " Hz";
                                    else if (dt == 1 && recording_ != nullptr && recording_->sampleRate > 0.0)
                                    {
                                        const double epochMs = 5000.0;
                                        dataTxt = juce::String(epochMs, 0) + " ms";
                                    }
                                    else if (dt == 2)
                                        dataTxt = "0 ms";
                                    else if (dt == 3)
                                        dataTxt = "0 %";
                                    else if (dt == 4 && recording_ != nullptr && recording_->sampleRate > 0.0
                                             && ! recording_->channels.empty())
                                    {
                                        const int nSamples = (int) recording_->channels.front().samples.size();
                                        const int epochSamples = juce::jmax(1, (int) std::round(recording_->sampleRate * 5.0));
                                        const int nEpochs = juce::jmax(0, nSamples / epochSamples);
                                        dataTxt = "All (" + juce::String(nEpochs) + ")";
                                    }
                                    else if (dt == 8)
                                        dataTxt = juce::String(icaDataDownsampleTargetHz_, 1) + " Hz";
                                    else if (dt == 9)
                                    {
                                        const juce::String t0 = juce::String(icaDataCropTminSec_, 3);
                                        juce::String t1;
                                        if (icaDataCropTmaxSec_ < 0.0 && recording_ != nullptr && recording_->sampleRate > 0.0
                                            && ! recording_->channels.empty())
                                        {
                                            const double dur = (double) recording_->channels.front().samples.size()
                                                                 / recording_->sampleRate;
                                            t1 = juce::String(dur, 3) + " s (end)";
                                        }
                                        else
                                            t1 = juce::String(icaDataCropTmaxSec_, 3) + " s";
                                        dataTxt = t0 + " s, " + t1;
                                    }

                                    if (dataTxt == SignalStudioUtf8::str(u8"\u2014"))
                                    {
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.42f));
                                        g.drawFittedText(dataTxt,
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.92f));
                                        g.drawFittedText(dataTxt,
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                            }
                            else if (icaMasterSelectedRow_ == 4)
                            {
                                const int dtm = icaDimensionalityMiddleTabRow_;
                                const bool valueRow = (lr == 0);
                                const bool persistPickedRow = valueRow;
                                if (persistPickedRow)
                                {
                                    g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                        : juce::Colours::white.withAlpha(0.10f));
                                    g.fillRoundedRectangle(rightCell.reduced(2.0f, 2.0f), 4.0f);
                                }

                                juce::Graphics::ScopedSaveState clipDim(g);
                                g.reduceClipRegion(rightCell.toNearestInt());
                                g.setFont(juce::FontOptions(juce::jmax(7.5f, rowH * 0.26f), juce::Font::plain));

                                if (! valueRow)
                                {
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.42f));
                                    g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                     rightCell.toNearestInt().reduced(8, 2),
                                                     juce::Justification::centredLeft,
                                                     1,
                                                     1.0f);
                                }
                                else if (dtm == 1)
                                {
                                    const int m = juce::jlimit(0, 5, icaDimensionalityRankMethod_);
                                    const float w6 = rightCell.getWidth() / 6.0f;
                                    static const juce::String rankLbl[6] = {
                                        "Fixed", "Var %", "MLE", "BIC", "AIC", "MDL"
                                    };
                                    for (int i = 0; i < 6; ++i)
                                    {
                                        auto seg = rightCell.withX(rightCell.getX() + (float) i * w6).withWidth(w6);
                                        if (i == m)
                                        {
                                            g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                                : juce::Colours::white.withAlpha(0.10f));
                                            g.fillRoundedRectangle(seg.reduced(1.0f, 2.0f), 3.0f);
                                        }
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.88f));
                                        g.drawFittedText(rankLbl[(size_t) i],
                                                         seg.toNearestInt().reduced(1, 2),
                                                         juce::Justification::centred,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (dtm == 4)
                                {
                                    const float splitX = rightCell.getCentreX();
                                    auto leftHalf = rightCell.withRight(splitX);
                                    auto rightHalf = rightCell.withLeft(splitX);
                                    if (! icaDimensionalityForceFullRank_)
                                    {
                                        g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                            : juce::Colours::white.withAlpha(0.10f));
                                        g.fillRoundedRectangle(leftHalf.reduced(2.0f, 2.0f), 4.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                            : juce::Colours::white.withAlpha(0.10f));
                                        g.fillRoundedRectangle(rightHalf.reduced(2.0f, 2.0f), 4.0f);
                                    }
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                    g.drawText("Off", leftHalf.toNearestInt().reduced(4, 0), juce::Justification::centred, true);
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                    g.drawText("On", rightHalf.toNearestInt().reduced(4, 0), juce::Justification::centred, true);
                                }
                                else
                                {
                                    juce::String dimTxt = SignalStudioUtf8::str(u8"\u2014");
                                    if (dtm == 0)
                                        dimTxt = juce::String(icaDimensionalityNComponents_);
                                    else if (dtm == 2)
                                        dimTxt = juce::String(icaDimensionalityEigenThreshold_, 6);
                                    else if (dtm == 3)
                                        dimTxt = juce::String(icaDimensionalityMaxRank_);

                                    if (dimTxt == SignalStudioUtf8::str(u8"\u2014"))
                                    {
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.42f));
                                        g.drawFittedText(dimTxt,
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.92f));
                                        g.drawFittedText(dimTxt,
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                            }
                            else if (icaMasterSelectedRow_ == 5)
                            {
                                const int stm = icaStabilityMiddleTabRow_;
                                const bool valueRow = (lr == 0);
                                if (valueRow)
                                {
                                    g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                        : juce::Colours::white.withAlpha(0.10f));
                                    g.fillRoundedRectangle(rightCell.reduced(2.0f, 2.0f), 4.0f);
                                }
                                juce::Graphics::ScopedSaveState clipStab(g);
                                g.reduceClipRegion(rightCell.toNearestInt());
                                g.setFont(juce::FontOptions(juce::jmax(7.5f, rowH * 0.26f), juce::Font::plain));
                                if (! valueRow)
                                {
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.42f));
                                    g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                     rightCell.toNearestInt().reduced(8, 2),
                                                     juce::Justification::centredLeft,
                                                     1,
                                                     1.0f);
                                }
                                else if (stm == 0)
                                {
                                    const float splitX = rightCell.getCentreX();
                                    auto leftHalf = rightCell.withRight(splitX);
                                    auto rightHalf = rightCell.withLeft(splitX);
                                    if (icaStabilityPrecisionFloat32_)
                                    {
                                        g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                            : juce::Colours::white.withAlpha(0.10f));
                                        g.fillRoundedRectangle(leftHalf.reduced(2.0f, 2.0f), 4.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                            : juce::Colours::white.withAlpha(0.10f));
                                        g.fillRoundedRectangle(rightHalf.reduced(2.0f, 2.0f), 4.0f);
                                    }
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                    g.drawText("float32", leftHalf.toNearestInt().reduced(4, 0), juce::Justification::centred, true);
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                    g.drawText("float64", rightHalf.toNearestInt().reduced(4, 0), juce::Justification::centred, true);
                                }
                                else if (stm == 1)
                                {
                                    const int gpuPick = juce::jlimit(0, 2, icaStabilityGpuIndex_);
                                    const float w3 = rightCell.getWidth() / 3.0f;
                                    static const juce::String gpuLbl[3] = { "CUDA", "MPS", "CPU" };
                                    for (int i = 0; i < 3; ++i)
                                    {
                                        auto seg = rightCell.withX(rightCell.getX() + (float) i * w3).withWidth(w3);
                                        if (i == gpuPick)
                                        {
                                            g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                                : juce::Colours::white.withAlpha(0.10f));
                                            g.fillRoundedRectangle(seg.reduced(1.0f, 2.0f), 3.0f);
                                        }
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.88f));
                                        g.drawFittedText(gpuLbl[(size_t) i],
                                                         seg.toNearestInt().reduced(1, 2),
                                                         juce::Justification::centred,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (stm == 2)
                                {
                                    const float splitX = rightCell.getCentreX();
                                    auto leftHalf = rightCell.withRight(splitX);
                                    auto rightHalf = rightCell.withLeft(splitX);
                                    if (icaStabilityWRegIndex_ == 0)
                                    {
                                        g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                            : juce::Colours::white.withAlpha(0.10f));
                                        g.fillRoundedRectangle(leftHalf.reduced(2.0f, 2.0f), 4.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                            : juce::Colours::white.withAlpha(0.10f));
                                        g.fillRoundedRectangle(rightHalf.reduced(2.0f, 2.0f), 4.0f);
                                    }
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                    g.drawText("Tikhonov", leftHalf.toNearestInt().reduced(2, 0), juce::Justification::centred, true);
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                    g.drawText("none", rightHalf.toNearestInt().reduced(2, 0), juce::Justification::centred, true);
                                }
                                else if (stm == 3)
                                {
                                    const float w3 = rightCell.getWidth() / 3.0f;
                                    auto aCell = rightCell.withWidth(w3);
                                    auto bCell = rightCell.withX(rightCell.getX() + w3).withWidth(w3);
                                    auto cCell = rightCell.withX(rightCell.getX() + 2.0f * w3).withWidth(w3);
                                    if (! icaStabilityCondMonitorEnabled_)
                                    {
                                        g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                            : juce::Colours::white.withAlpha(0.10f));
                                        g.fillRoundedRectangle(aCell.reduced(2.0f, 2.0f), 4.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                            : juce::Colours::white.withAlpha(0.10f));
                                        g.fillRoundedRectangle(bCell.reduced(2.0f, 2.0f), 4.0f);
                                    }
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                    g.drawText("Off", aCell.toNearestInt().reduced(2, 0), juce::Justification::centred, true);
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                    g.drawText("On", bCell.toNearestInt().reduced(2, 0), juce::Justification::centred, true);
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.88f));
                                    const juce::String thTxt = icaStabilityCondMonitorEnabled_
                                                                     ? juce::String(icaStabilityCondThreshold_, 3)
                                                                     : juce::String("-");
                                    g.drawFittedText(thTxt,
                                                     cCell.toNearestInt().reduced(2, 2),
                                                     juce::Justification::centred,
                                                     1,
                                                     1.0f);
                                }
                                else if (stm == 4)
                                {
                                    const int oi = juce::jlimit(0, 3, icaStabilityOrthoIndex_);
                                    const float w4 = rightCell.getWidth() / 4.0f;
                                    static const juce::String orthoLbl[4] = { "GS", "Sym", "QR", "-" };
                                    for (int i = 0; i < 4; ++i)
                                    {
                                        auto seg = rightCell.withX(rightCell.getX() + (float) i * w4).withWidth(w4);
                                        if (i == oi)
                                        {
                                            g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                                : juce::Colours::white.withAlpha(0.10f));
                                            g.fillRoundedRectangle(seg.reduced(1.0f, 2.0f), 3.0f);
                                        }
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.88f));
                                        g.drawFittedText(orthoLbl[(size_t) i],
                                                         seg.toNearestInt().reduced(1, 2),
                                                         juce::Justification::centred,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (stm == 5)
                                {
                                    const float splitX = rightCell.getCentreX();
                                    auto leftHalf = rightCell.withRight(splitX);
                                    auto rightHalf = rightCell.withLeft(splitX);
                                    if (! icaStabilitySymmetricDecorr_)
                                    {
                                        g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                            : juce::Colours::white.withAlpha(0.10f));
                                        g.fillRoundedRectangle(leftHalf.reduced(2.0f, 2.0f), 4.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                            : juce::Colours::white.withAlpha(0.10f));
                                        g.fillRoundedRectangle(rightHalf.reduced(2.0f, 2.0f), 4.0f);
                                    }
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                    g.drawText("Off", leftHalf.toNearestInt().reduced(4, 0), juce::Justification::centred, true);
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                    g.drawText("On", rightHalf.toNearestInt().reduced(4, 0), juce::Justification::centred, true);
                                }
                                else if (stm == 6)
                                {
                                    const int si = juce::jlimit(0, 2, icaStabilitySignFlipIndex_);
                                    const float w3 = rightCell.getWidth() / 3.0f;
                                    static const juce::String sfLbl[3] = { "none", "max|.|", "+kurt" };
                                    for (int i = 0; i < 3; ++i)
                                    {
                                        auto seg = rightCell.withX(rightCell.getX() + (float) i * w3).withWidth(w3);
                                        if (i == si)
                                        {
                                            g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                                : juce::Colours::white.withAlpha(0.10f));
                                            g.fillRoundedRectangle(seg.reduced(1.0f, 2.0f), 3.0f);
                                        }
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.88f));
                                        g.drawFittedText(sfLbl[(size_t) i],
                                                         seg.toNearestInt().reduced(1, 2),
                                                         juce::Justification::centred,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (stm == 7)
                                {
                                    const int sortPick = juce::jlimit(0, 4, icaStabilitySortIndex_);
                                    const float w5 = rightCell.getWidth() / 5.0f;
                                    static const juce::String sortLbl[5] = { "kurt", "var", "negH", "fdom", "user" };
                                    for (int i = 0; i < 5; ++i)
                                    {
                                        auto seg = rightCell.withX(rightCell.getX() + (float) i * w5).withWidth(w5);
                                        if (i == sortPick)
                                        {
                                            g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                                : juce::Colours::white.withAlpha(0.10f));
                                            g.fillRoundedRectangle(seg.reduced(1.0f, 2.0f), 3.0f);
                                        }
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.86f));
                                        g.drawFittedText(sortLbl[(size_t) i],
                                                         seg.toNearestInt().reduced(1, 2),
                                                         juce::Justification::centred,
                                                         1,
                                                         1.0f);
                                    }
                                }
                            }
                            else if (icaMasterSelectedRow_ == 6)
                            {
                                const int rtm = icaRejectionMiddleTabRow_;
                                const bool valueRow = (lr == 0);
                                if (valueRow)
                                {
                                    g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                        : juce::Colours::white.withAlpha(0.10f));
                                    g.fillRoundedRectangle(rightCell.reduced(2.0f, 2.0f), 4.0f);
                                }
                                juce::Graphics::ScopedSaveState clipRej(g);
                                g.reduceClipRegion(rightCell.toNearestInt());
                                g.setFont(juce::FontOptions(juce::jmax(7.5f, rowH * 0.26f), juce::Font::plain));
                                if (! valueRow)
                                {
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.42f));
                                    g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                     rightCell.toNearestInt().reduced(8, 2),
                                                     juce::Justification::centredLeft,
                                                     1,
                                                     1.0f);
                                }
                                else if (rtm == 0)
                                {
                                    const int si = juce::jlimit(0, 5, icaRejectionStrategyIndex_);
                                    const float w6 = rightCell.getWidth() / 6.0f;
                                    static const juce::String stratLbl[6] = {
                                        "W·X", "Zero", "Soft", "WvShr", "SFreq", "Rob"
                                    };
                                    for (int i = 0; i < 6; ++i)
                                    {
                                        auto seg = rightCell.withX(rightCell.getX() + (float) i * w6).withWidth(w6);
                                        if (i == si)
                                        {
                                            g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                                : juce::Colours::white.withAlpha(0.10f));
                                            g.fillRoundedRectangle(seg.reduced(1.0f, 2.0f), 3.0f);
                                        }
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.84f));
                                        g.drawFittedText(stratLbl[(size_t) i],
                                                         seg.toNearestInt().reduced(1, 2),
                                                         juce::Justification::centred,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (rtm == 1)
                                {
                                    const float w3 = rightCell.getWidth() / 3.0f;
                                    auto aCell = rightCell.withWidth(w3);
                                    auto bCell = rightCell.withX(rightCell.getX() + w3).withWidth(w3);
                                    auto cCell = rightCell.withX(rightCell.getX() + 2.0f * w3).withWidth(w3);
                                    if (icaRejectionComponentsAuto_)
                                    {
                                        g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                            : juce::Colours::white.withAlpha(0.10f));
                                        g.fillRoundedRectangle(aCell.reduced(2.0f, 2.0f), 4.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                            : juce::Colours::white.withAlpha(0.10f));
                                        g.fillRoundedRectangle(bCell.reduced(2.0f, 2.0f), 4.0f);
                                    }
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                    g.drawText("Auto", aCell.toNearestInt().reduced(2, 0), juce::Justification::centred, true);
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                    g.drawText("Manual", bCell.toNearestInt().reduced(2, 0), juce::Justification::centred, true);
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.88f));
                                    g.drawFittedText("List",
                                                     cCell.toNearestInt().reduced(2, 2),
                                                     juce::Justification::centred,
                                                     1,
                                                     1.0f);
                                }
                                else if (rtm == 2)
                                {
                                    const juce::String t = juce::String(icaRejectionSoftAlpha_, 3) + "  (wheel)";
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.92f));
                                    g.drawFittedText(t,
                                                     rightCell.toNearestInt().reduced(8, 2),
                                                     juce::Justification::centredLeft,
                                                     1,
                                                     1.0f);
                                }
                                else if (rtm == 3)
                                {
                                    const float splitX = rightCell.getCentreX();
                                    auto leftH = rightCell.withRight(splitX);
                                    auto rightH = rightCell.withLeft(splitX);
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                    g.drawText(juce::String(icaRejectionBandFmin_, 2) + " Hz",
                                               leftH.toNearestInt().reduced(4, 0), juce::Justification::centred, true);
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                    g.drawText(juce::String(icaRejectionBandFmax_, 2) + " Hz",
                                               rightH.toNearestInt().reduced(4, 0), juce::Justification::centred, true);
                                }
                                else if (rtm == 4)
                                {
                                    const int ri = juce::jlimit(0, 2, icaRejectionRerefIndex_);
                                    const float w3 = rightCell.getWidth() / 3.0f;
                                    static const juce::String rLbl[3] = { "None", "Avg", "REST" };
                                    for (int i = 0; i < 3; ++i)
                                    {
                                        auto seg = rightCell.withX(rightCell.getX() + (float) i * w3).withWidth(w3);
                                        if (i == ri)
                                        {
                                            g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                                : juce::Colours::white.withAlpha(0.10f));
                                            g.fillRoundedRectangle(seg.reduced(1.0f, 2.0f), 3.0f);
                                        }
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.88f));
                                        g.drawFittedText(rLbl[(size_t) i],
                                                         seg.toNearestInt().reduced(1, 2),
                                                         juce::Justification::centred,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (rtm == 5)
                                {
                                    const int ii = juce::jlimit(0, 2, icaRejectionInterpIndex_);
                                    const float w3 = rightCell.getWidth() / 3.0f;
                                    static const juce::String iLbl[3] = { "Sph", "Lap", "NN" };
                                    for (int i = 0; i < 3; ++i)
                                    {
                                        auto seg = rightCell.withX(rightCell.getX() + (float) i * w3).withWidth(w3);
                                        if (i == ii)
                                        {
                                            g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                                : juce::Colours::white.withAlpha(0.10f));
                                            g.fillRoundedRectangle(seg.reduced(1.0f, 2.0f), 3.0f);
                                        }
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.88f));
                                        g.drawFittedText(iLbl[(size_t) i],
                                                         seg.toNearestInt().reduced(1, 2),
                                                         juce::Justification::centred,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (rtm == 6)
                                {
                                    const float splitX = rightCell.getCentreX();
                                    auto leftHalf = rightCell.withRight(splitX);
                                    auto rightHalf = rightCell.withLeft(splitX);
                                    if (! icaRejectionWaveletOn_)
                                    {
                                        g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                            : juce::Colours::white.withAlpha(0.10f));
                                        g.fillRoundedRectangle(leftHalf.reduced(2.0f, 2.0f), 4.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                            : juce::Colours::white.withAlpha(0.10f));
                                        g.fillRoundedRectangle(rightHalf.reduced(2.0f, 2.0f), 4.0f);
                                    }
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                    g.drawText("Off", leftHalf.toNearestInt().reduced(4, 0), juce::Justification::centred, true);
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                    const juce::String rv = icaRejectionWaveletOn_
                                                                ? ("Lv " + juce::String(icaRejectionWaveletLevel_))
                                                                : juce::String("-");
                                    g.drawText(rv, rightHalf.toNearestInt().reduced(4, 0), juce::Justification::centred, true);
                                }
                                else if (rtm == 7)
                                {
                                    const float splitX = rightCell.getCentreX();
                                    auto leftHalf = rightCell.withRight(splitX);
                                    auto rightHalf = rightCell.withLeft(splitX);
                                    if (! icaRejectionBaselineOn_)
                                    {
                                        g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                            : juce::Colours::white.withAlpha(0.10f));
                                        g.fillRoundedRectangle(leftHalf.reduced(2.0f, 2.0f), 4.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                            : juce::Colours::white.withAlpha(0.10f));
                                        g.fillRoundedRectangle(rightHalf.reduced(2.0f, 2.0f), 4.0f);
                                    }
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                    g.drawText("Off", leftHalf.toNearestInt().reduced(4, 0), juce::Justification::centred, true);
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.90f));
                                    g.drawText("On", rightHalf.toNearestInt().reduced(4, 0), juce::Justification::centred, true);
                                }
                                else if (rtm == 8)
                                {
                                    const juce::String hp = juce::String(icaRejectionPostHighpassHz_, 3) + " Hz (wheel)";
                                    g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                        : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.92f));
                                    g.drawFittedText(hp,
                                                     rightCell.toNearestInt().reduced(8, 2),
                                                     juce::Justification::centredLeft,
                                                     1,
                                                     1.0f);
                                }
                            }
                            else if (icaMasterSelectedRow_ == 0 && algorithmEntries_.size() > 0)
                            {
                                bool persistPickedRow = false;
                                if (icaMiddleTabRow_ == 0)
                                {
                                    persistPickedRow = (lr == (selectedAlgorithmEntry_ - icaSubmenuScroll_));
                                }
                                else if (icaMiddleTabRow_ == 1)
                                {
                                    persistPickedRow = (lr == (icaFasticaDeflation_ ? 1 : 0));
                                }
                                else if (icaMiddleTabRow_ == 2)
                                {
                                    persistPickedRow = (lr == (icaFasticaExtendedSubgaussian_ ? 1 : 0));
                                }
                                else if (icaMiddleTabRow_ == 3)
                                {
                                    persistPickedRow = (lr == icaContrastSelectedIndex_);
                                }
                                else if (icaMiddleTabRow_ == 4)
                                {
                                    persistPickedRow = (lr == icaNlSelectedIndex_);
                                }
                                else if (icaMiddleTabRow_ == 5)
                                {
                                    persistPickedRow = (lr == icaBetaSelectedIndex_);
                                }
                                else if (icaMiddleTabRow_ == 6)
                                {
                                    persistPickedRow = (lr == (icaAnnealEnabled_ ? 1 : 0))
                                                       || (icaAnnealEnabled_ && lr == (2 + icaAnnealScheduleIndex_));
                                }
                                else if (icaMiddleTabRow_ == 7)
                                {
                                    persistPickedRow = (lr == icaBatchModeIndex_)
                                                       || (icaBatchModeIndex_ == 1 && lr == (3 + icaBatchSizePresetIndex_));
                                }
                                else if (icaMiddleTabRow_ == 8)
                                {
                                    persistPickedRow = (lr == icaNWorkersPresetIndex_);
                                }

                                if (persistPickedRow)
                                {
                                    g.setColour(invAlgo ? juce::Colours::white.withAlpha(0.95f)
                                                        : juce::Colours::white.withAlpha(0.10f));
                                    g.fillRoundedRectangle(rightCell.reduced(2.0f, 2.0f), 4.0f);
                                }

                                if (icaMiddleTabRow_ == 0)
                                {
                                    const int algoIdx = icaSubmenuScroll_ + lr;
                                    if (algoIdx >= 0 && algoIdx < (int) algorithmEntries_.size())
                                    {
                                        juce::Graphics::ScopedSaveState clipRight(g);
                                        g.reduceClipRegion(rightCell.toNearestInt());
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.92f));
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.30f), juce::Font::plain));
                                        g.drawFittedText(algorithmEntries_[algoIdx],
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (icaMiddleTabRow_ == 1 || icaMiddleTabRow_ == 2)
                                {
                                    juce::Graphics::ScopedSaveState clipRight(g);
                                    g.reduceClipRegion(rightCell.toNearestInt());
                                    const bool supportCol = (icaMiddleTabRow_ == 1) ? icaUiDeflationSupported_
                                                                                  : icaUiExtendedSupported_;
                                    auto paintOffOnSeparateRows = [&](bool stateOn) {
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.30f), juce::Font::plain));
                                        auto colourForLabelRow = [&](bool labelIsOnChoice) -> juce::Colour {
                                            if (invAlgo)
                                                return juce::Colour(0xff0f1115);
                                            if (! supportCol)
                                                return juce::Colour(0xffd0d3db).withMultipliedAlpha(0.42f);
                                            return juce::Colour(0xffd0d3db).withMultipliedAlpha(labelIsOnChoice ? 0.96f : 0.48f);
                                        };
                                        if (lr == 0)
                                        {
                                            g.setColour(colourForLabelRow(! stateOn));
                                            g.drawText("Off", rightCell.toNearestInt().reduced(4, 2), juce::Justification::centred, true);
                                        }
                                        else if (lr == 1)
                                        {
                                            g.setColour(colourForLabelRow(stateOn));
                                            g.drawText("On", rightCell.toNearestInt().reduced(4, 2), juce::Justification::centred, true);
                                        }
                                    };

                                    if (icaMiddleTabRow_ == 1)
                                    {
                                        paintOffOnSeparateRows(icaFasticaDeflation_);
                                    }
                                    else
                                    {
                                        paintOffOnSeparateRows(icaFasticaExtendedSubgaussian_);
                                    }

                                    if (lr >= 2)
                                    {
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.42f));
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (icaMiddleTabRow_ == 3)
                                {
                                    juce::Graphics::ScopedSaveState clipCf(g);
                                    g.reduceClipRegion(rightCell.toNearestInt());
                                    static const juce::String cfKeys[7] = {
                                        "logcosh", "exp", "cube", "pow3", "skew", "gauss", "user-defined"
                                    };
                                    if (lr >= 0 && lr < 7)
                                    {
                                        const int oi = lr;
                                        const bool rowOk = icaUiContrastPanelSupported_ && icaContrastRowSupported_[(size_t) oi];
                                        const bool picked = (oi == icaContrastSelectedIndex_);
                                        const float alphaBase = ! icaUiContrastPanelSupported_ ? 0.38f : (rowOk ? 0.88f : 0.35f);
                                        const float alpha = invAlgo ? 1.0f
                                                                    : (picked ? juce::jmax(alphaBase, 0.96f) : alphaBase);
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.30f), juce::Font::plain));
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                        g.drawFittedText(cfKeys[(size_t) oi],
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.42f));
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (icaMiddleTabRow_ == 4)
                                {
                                    juce::Graphics::ScopedSaveState clipNl(g);
                                    g.reduceClipRegion(rightCell.toNearestInt());
                                    static const juce::String nlLabels[8] = {
                                        "tanh", "sigmoid", "atanh", "ReLU", "Leaky ReLU", "ELU", "Swish", "GELU"
                                    };
                                    if (lr >= 0 && lr < 8)
                                    {
                                        const int oi = lr;
                                        const bool rowOk = icaUiNlPanelSupported_ && icaNlRowSupported_[(size_t) oi];
                                        const bool picked = (oi == icaNlSelectedIndex_);
                                        const float alphaBase = ! icaUiNlPanelSupported_ ? 0.38f : (rowOk ? 0.88f : 0.35f);
                                        const float alpha = invAlgo ? 1.0f
                                                                    : (picked ? juce::jmax(alphaBase, 0.96f) : alphaBase);
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.30f), juce::Font::plain));
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                        g.drawFittedText(nlLabels[(size_t) oi],
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.42f));
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (icaMiddleTabRow_ == 5)
                                {
                                    juce::Graphics::ScopedSaveState clipBeta(g);
                                    g.reduceClipRegion(rightCell.toNearestInt());
                                    static const juce::String betaLabels[8] = {
                                        "0.1", "0.25", "0.5", "0.75", "1.0", "1.25", "1.5", "2.0"
                                    };
                                    if (lr >= 0 && lr < 8)
                                    {
                                        const int oi = lr;
                                        const bool rowOk = icaBetaPresetsClickable_;
                                        const bool picked = (oi == icaBetaSelectedIndex_);
                                        const float alphaBase = ! icaUiBetaPaneByAlgorithm_ ? 0.38f : (rowOk ? 0.88f : 0.35f);
                                        const float alpha = invAlgo ? 1.0f
                                                                    : (picked ? juce::jmax(alphaBase, 0.96f) : alphaBase);
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.30f), juce::Font::plain));
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                        g.drawFittedText(betaLabels[(size_t) oi],
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.42f));
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (icaMiddleTabRow_ == 6)
                                {
                                    juce::Graphics::ScopedSaveState clipAnn(g);
                                    g.reduceClipRegion(rightCell.toNearestInt());
                                    const bool panel = icaUiAnnealPanelByAlgorithm_;
                                    if (lr == 0 || lr == 1)
                                    {
                                        auto colourForLabelRow = [&](bool labelIsOnChoice) -> juce::Colour {
                                            if (invAlgo)
                                                return juce::Colour(0xff0f1115);
                                            if (! panel)
                                                return juce::Colour(0xffd0d3db).withMultipliedAlpha(0.42f);
                                            return juce::Colour(0xffd0d3db).withMultipliedAlpha(labelIsOnChoice ? 0.96f : 0.48f);
                                        };
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.30f), juce::Font::plain));
                                        if (lr == 0)
                                        {
                                            g.setColour(colourForLabelRow(! icaAnnealEnabled_));
                                            g.drawText("Off", rightCell.toNearestInt().reduced(4, 2), juce::Justification::centred, true);
                                        }
                                        else
                                        {
                                            g.setColour(colourForLabelRow(icaAnnealEnabled_));
                                            g.drawText("On", rightCell.toNearestInt().reduced(4, 2), juce::Justification::centred, true);
                                        }
                                    }
                                    else if (lr >= 2 && lr <= 4)
                                    {
                                        static const juce::String schLabels[3] = { "linear", "cosine", "exponential" };
                                        const int si = lr - 2;
                                        const bool rowOk = panel && icaAnnealEnabled_;
                                        const bool picked = (si == icaAnnealScheduleIndex_);
                                        const float alphaBase = ! panel ? 0.38f : (rowOk ? 0.88f : 0.35f);
                                        const float alpha = invAlgo ? 1.0f
                                                                    : (picked ? juce::jmax(alphaBase, 0.96f) : alphaBase);
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.30f), juce::Font::plain));
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                        g.drawFittedText(schLabels[(size_t) si],
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.42f));
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (icaMiddleTabRow_ == 7)
                                {
                                    juce::Graphics::ScopedSaveState clipBm(g);
                                    g.reduceClipRegion(rightCell.toNearestInt());
                                    const bool panel = icaUiBatchPanelByAlgorithm_;
                                    if (lr >= 0 && lr <= 2)
                                    {
                                        static const juce::String modeLbl[3] = {
                                            "full-batch", "mini-batch", "stochastic"
                                        };
                                        const int mi = lr;
                                        const bool rowOk = panel;
                                        const bool picked = (mi == icaBatchModeIndex_);
                                        const float alphaBase = ! panel ? 0.38f : (rowOk ? 0.88f : 0.35f);
                                        const float alpha = invAlgo ? 1.0f
                                                                    : (picked ? juce::jmax(alphaBase, 0.96f) : alphaBase);
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.30f), juce::Font::plain));
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                        g.drawFittedText(modeLbl[(size_t) mi],
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                    else if (lr >= 3 && lr <= 9)
                                    {
                                        static const juce::String szLbl[7] = {
                                            "16", "32", "64", "128", "256", "512", "1024"
                                        };
                                        const int si = lr - 3;
                                        const bool rowOk = panel && icaBatchModeIndex_ == 1;
                                        const bool picked = (si == icaBatchSizePresetIndex_);
                                        const float alphaBase = ! panel ? 0.38f : (rowOk ? 0.88f : 0.35f);
                                        const float alpha = invAlgo ? 1.0f
                                                                    : (picked ? juce::jmax(alphaBase, 0.96f) : alphaBase);
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.30f), juce::Font::plain));
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                        g.drawFittedText(szLbl[(size_t) si],
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.42f));
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                                else if (icaMiddleTabRow_ == 8)
                                {
                                    juce::Graphics::ScopedSaveState clipNw(g);
                                    g.reduceClipRegion(rightCell.toNearestInt());
                                    static const juce::String nwLbl[8] = {
                                        "1", "2", "4", "8", "12", "16", "24", "32"
                                    };
                                    const bool panel = icaUiParallelPanelByAlgorithm_;
                                    if (lr >= 0 && lr < 8)
                                    {
                                        const int oi = lr;
                                        const bool rowOk = panel;
                                        const bool picked = (oi == icaNWorkersPresetIndex_);
                                        const float alphaBase = ! panel ? 0.38f : (rowOk ? 0.88f : 0.35f);
                                        const float alpha = invAlgo ? 1.0f
                                                                    : (picked ? juce::jmax(alphaBase, 0.96f) : alphaBase);
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.30f), juce::Font::plain));
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(alpha));
                                        g.drawFittedText(nwLbl[(size_t) oi],
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                    else
                                    {
                                        g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                            : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.42f));
                                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                        g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                         rightCell.toNearestInt().reduced(8, 2),
                                                         juce::Justification::centredLeft,
                                                         1,
                                                         1.0f);
                                    }
                                }
                            }
                            else if (icaMasterSelectedRow_ != 5 && icaMasterSelectedRow_ != 6
                                     && icaMasterMenuLabel(icaMasterSelectedRow_).isNotEmpty())
                            {
                                juce::Graphics::ScopedSaveState clipDash(g);
                                g.reduceClipRegion(rightCell.toNearestInt());
                                g.setColour(invAlgo ? juce::Colour(0xff0f1115)
                                                    : juce::Colour(0xffd0d3db).withMultipliedAlpha(0.55f));
                                g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                                g.drawFittedText(SignalStudioUtf8::str(u8"\u2014"),
                                                 rightCell.toNearestInt().reduced(8, 2),
                                                 juce::Justification::centredLeft,
                                                 1,
                                                 1.0f);
                            }
                        }
                        else
                        {
                            g.drawLine(sep1X, rowRect.getY(), sep1X, rowRect.getBottom(), 2.2f);
                            g.drawLine(sep2X, rowRect.getY(), sep2X, rowRect.getBottom(), 2.2f);
                            g.drawLine(sep3X, rowRect.getY(), sep3X, rowRect.getBottom(), 2.2f);
                        }
                        continue;
                    }

                    // Col 1: index
                    g.setColour(juce::Colour(0xffc3c7cf));
                    g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                    const juce::String rowIndexText = (row == 0) ? juce::String("0")
                                                                  : juce::String(firstDataRow + row);
                    g.drawText(rowIndexText,
                               col1.withY(rowRect.getY()).withHeight(rowRect.getHeight()).toNearestInt().reduced(4, 0),
                               juce::Justification::centred);

                    if (row == 0)
                    {
                        g.setColour(juce::Colour(0xffd0d3db).withMultipliedAlpha(0.86f));
                        g.setFont(juce::FontOptions(juce::jmax(8.0f, rowH * 0.28f), juce::Font::plain));
                        g.drawText("EEG channels", col2.withY(rowRect.getY()).withHeight(rowRect.getHeight()).toNearestInt().reduced(6, 0), juce::Justification::centred, false);
                        g.drawText("Independent Components (IC)", col3.withY(rowRect.getY()).withHeight(rowRect.getHeight()).toNearestInt().reduced(6, 0), juce::Justification::centred, false);
                        g.drawText("Spatial topography", col4.withY(rowRect.getY()).withHeight(rowRect.getHeight()).toNearestInt().reduced(6, 0), juce::Justification::centred, false);
                        g.setColour(juce::Colour(0xffffffff));
                        g.drawLine(tableArea.getX(), rowRect.getY() + 0.5f, tableArea.getRight(), rowRect.getY() + 0.5f, 1.4f);
                        g.setColour(juce::Colour(0xff000000));
                        g.drawLine(sep1X, rowRect.getY(), sep1X, rowRect.getBottom(), 2.4f);
                        g.drawLine(sep2X, rowRect.getY(), sep2X, rowRect.getBottom(), 2.4f);
                        g.drawLine(sep3X, rowRect.getY(), sep3X, rowRect.getBottom(), 2.4f);
                        continue;
                    }

                    const int dataIndex = firstDataRow + (row - 1);

                    // Col 2: EEG channels + preview 10s
                    if (recording_ != nullptr && dataIndex < chCount)
                    {
                        const auto& ch = recording_->channels[(size_t) dataIndex];
                        auto c2 = col2.withY(rowRect.getY()).withHeight(rowRect.getHeight()).toNearestInt();
                        auto nameArea = c2.removeFromLeft(juce::jmax(42, (int) std::round(col2.getWidth() * 0.16f))).reduced(2, 0);
                        auto plotArea = c2.reduced(4, 4).toFloat();

                        g.setColour(juce::Colour(0xffd3d6dd));
                        auto channelName = ch.name.isNotEmpty() ? ch.name : ("CH" + juce::String(dataIndex + 1));
                        channelName = channelName.trim();
                        if (channelName.startsWithChar(juce::juce_wchar(0x2022)) || channelName.startsWith("."))
                            channelName = channelName.substring(1).trimStart();
                        g.drawText(channelName,
                                   nameArea, juce::Justification::centredLeft, false);

                        if (!ch.samples.empty() && plotArea.getWidth() > 6.0f && plotArea.getHeight() > 6.0f)
                        {
                            const int n = juce::jmin((int) ch.samples.size(), fiveSecSamples);
                            float maxAbs = 1.0e-6f;
                            for (int i = 0; i < n; ++i)
                                maxAbs = juce::jmax(maxAbs, std::abs(ch.samples[(size_t) i]));

                            juce::Path p;
                            bool firstPoint = true;
                            const int smoothHalfWindow = juce::jmax(2, n / 180);
                            for (int x = 0; x < (int) plotArea.getWidth(); ++x)
                            {
                                const int idx = juce::jlimit(0, n - 1, (int) std::round(((double) x / juce::jmax(1.0f, plotArea.getWidth() - 1.0f)) * (double) (n - 1)));
                                float acc = 0.0f;
                                int count = 0;
                                for (int k = juce::jmax(0, idx - smoothHalfWindow); k <= juce::jmin(n - 1, idx + smoothHalfWindow); ++k)
                                {
                                    acc += ch.samples[(size_t) k];
                                    ++count;
                                }
                                const float v = (count > 0 ? (acc / (float) count) : ch.samples[(size_t) idx]) / maxAbs;
                                const float px = plotArea.getX() + (float) x;
                                const float py = plotArea.getCentreY() - v * (plotArea.getHeight() * 0.42f);
                                if (firstPoint) { p.startNewSubPath(px, py); firstPoint = false; }
                                else p.lineTo(px, py);
                            }

                            juce::Graphics::ScopedSaveState clipScope(g);
                            g.reduceClipRegion(plotArea.toNearestInt());
                            g.setColour(juce::Colours::white);
                            g.strokePath(p, juce::PathStrokeType(1.65f));
                        }
                    }

                    // Col 3: IC + preview 10s
                    if (recording_ != nullptr && dataIndex < icCount)
                    {
                        const auto& ic = recording_->icaTimeCourses[(size_t) dataIndex];
                        auto c3 = col3.withY(rowRect.getY()).withHeight(rowRect.getHeight()).toNearestInt();
                        auto nameArea = c3.removeFromLeft(juce::jmax(26, (int) std::round(col3.getWidth() * 0.09f))).reduced(2, 0);
                        auto plotArea = c3.reduced(4, 4).toFloat();
                        const juce::String icText = "IC" + juce::String(dataIndex + 1);

                        if (showClassLabels_)
                        {
                            juce::String lab = (dataIndex >= 0 && dataIndex < (int) recording_->icaClassifierLabels.size())
                                                 ? recording_->icaClassifierLabels[(size_t) dataIndex]
                                                 : juce::String();
                            if (lab.isEmpty())
                                lab = "?";

                            const juce::String u = lab.toUpperCase();
                            juce::Colour pillBg = juce::Colour(0xff1e2a20);
                            juce::Colour pillText = juce::Colours::white.withAlpha(0.88f);
                            if (u.contains("BRAIN")) { pillBg = juce::Colour(0xff15251c); pillText = juce::Colour(0xff4cd97a); }
                            else if (u.contains("EYE") || u.contains("EOG")) { pillBg = juce::Colour(0xff2a2215); pillText = juce::Colour(0xffe8a64a); }
                            else if (u.contains("MUSCLE") || u.contains("EMG")) { pillBg = juce::Colour(0xff2a1515); pillText = juce::Colour(0xffff6b5c); }
                            else if (u.contains("HEART") || u.contains("ECG")) { pillBg = juce::Colour(0xff241528); pillText = juce::Colour(0xffb87cff); }

                            const int pillW = juce::jmax(34, juce::jmin(66, juce::roundToInt(col3.getWidth() * 0.20f)));
                            const int pillH = juce::jmax(12, juce::roundToInt(rowRect.getHeight() * 0.34f));
                            auto pillR = juce::Rectangle<int>(nameArea.getX(),
                                                              rowRect.getCentreY() - pillH / 2,
                                                              pillW,
                                                              pillH);
                            g.setColour(pillBg);
                            g.fillRoundedRectangle(pillR.toFloat(), 3.0f);
                            g.setColour(pillText.withAlpha(0.45f));
                            g.drawRoundedRectangle(pillR.toFloat().reduced(0.35f), 3.0f, 0.5f);
                            g.setFont(juce::FontOptions(juce::jmax(6.0f, rowRect.getHeight() * 0.17f), juce::Font::bold));
                            g.setColour(pillText);
                            g.drawFittedText(lab, pillR.reduced(1, 0), juce::Justification::centred, 1);

                            auto icArea = juce::Rectangle<int>(nameArea.getRight() + 4,
                                                               nameArea.getY(),
                                                               juce::jmax(16, c3.getRight() - (nameArea.getRight() + 4)),
                                                               nameArea.getHeight());
                            g.setColour(juce::Colour(0xffd3d6dd));
                            g.drawText(icText, icArea, juce::Justification::centredLeft, false);
                        }
                        else
                        {
                            g.setColour(juce::Colour(0xffd3d6dd));
                            g.drawText(icText, nameArea, juce::Justification::centredLeft, false);
                        }

                        if (selectedIcIndex_ == dataIndex)
                        {
                            g.setColour(juce::Colour(0xff58c98a).withMultipliedAlpha(0.90f));
                            g.fillRect(col3.withY(rowRect.getY()).withHeight(rowRect.getHeight()));

                            g.setColour(juce::Colour(0xfff1f5f3));
                            g.drawText(icText, nameArea, juce::Justification::centredLeft, false);

                            auto overlay = plotArea.reduced(juce::jmax(8.0f, plotArea.getWidth() * 0.06f),
                                                            juce::jmax(3.0f, plotArea.getHeight() * 0.12f));
                            g.setColour(juce::Colour(0xff171a1f).withMultipliedAlpha(0.92f));
                            g.fillRoundedRectangle(overlay, juce::jmin(6.0f, overlay.getHeight() * 0.28f));

                            const juce::String prefix = "VAR " + juce::String(computeIcVariancePercent(dataIndex), 1) + "% | ";
                            const juce::String link = "[Detailed Scalp Map]";
                            g.setFont(juce::FontOptions(juce::jmax(8.0f, overlay.getHeight() * 0.42f), juce::Font::plain));
                            const int prefixW = juce::roundToInt(g.getCurrentFont().getStringWidthFloat(prefix));
                            const int linkW = juce::roundToInt(g.getCurrentFont().getStringWidthFloat(link));
                            const int totalW = prefixW + linkW;
                            const int baseX = juce::roundToInt(overlay.getCentreX()) - totalW / 2;
                            const int textY = juce::roundToInt(overlay.getY());
                            const int textH = juce::roundToInt(overlay.getHeight());

                            g.setColour(juce::Colour(0xffd3d8dc));
                            g.drawText(prefix, juce::Rectangle<int>(baseX, textY, prefixW, textH), juce::Justification::centredLeft, false);
                            g.setColour(juce::Colour(0xff7ce2a0));
                            auto linkRect = juce::Rectangle<int>(baseX + prefixW, textY, linkW, textH);
                            g.drawText(link, linkRect, juce::Justification::centredLeft, false);
                            selectedIcLinkArea_ = linkRect.toFloat();
                            selectedIcLinkDataIndex_ = dataIndex;
                        }
                        else if (!ic.empty() && plotArea.getWidth() > 6.0f && plotArea.getHeight() > 6.0f)
                        {
                            const int n = juce::jmin((int) ic.size(), fiveSecSamples);
                            float maxAbs = 1.0e-6f;
                            for (int i = 0; i < n; ++i)
                                maxAbs = juce::jmax(maxAbs, std::abs(ic[(size_t) i]));

                            juce::Path p;
                            bool firstPoint = true;
                            const int smoothHalfWindow = juce::jmax(2, n / 180);
                            for (int x = 0; x < (int) plotArea.getWidth(); ++x)
                            {
                                const int idx = juce::jlimit(0, n - 1, (int) std::round(((double) x / juce::jmax(1.0f, plotArea.getWidth() - 1.0f)) * (double) (n - 1)));
                                float acc = 0.0f;
                                int count = 0;
                                for (int k = juce::jmax(0, idx - smoothHalfWindow); k <= juce::jmin(n - 1, idx + smoothHalfWindow); ++k)
                                {
                                    acc += ic[(size_t) k];
                                    ++count;
                                }
                                const float v = (count > 0 ? (acc / (float) count) : ic[(size_t) idx]) / maxAbs;
                                const float px = plotArea.getX() + (float) x;
                                const float py = plotArea.getCentreY() - v * (plotArea.getHeight() * 0.42f);
                                if (firstPoint) { p.startNewSubPath(px, py); firstPoint = false; }
                                else p.lineTo(px, py);
                            }

                            juce::Graphics::ScopedSaveState clipScope(g);
                            g.reduceClipRegion(plotArea.toNearestInt());
                            g.setColour(juce::Colours::white.withAlpha(0.94f));
                            g.strokePath(p, juce::PathStrokeType(1.65f));
                        }
                    }

                    // Col 4: Spatial topography (rendu via TopoEngine)
                    if (recording_ != nullptr
                        && dataIndex < (int) recording_->icaTopography.size()
                        && dataIndex < icCount)
                    {
                        const auto& topoVals = recording_->icaTopography[(size_t) dataIndex];
                        if (!topoVals.empty())
                        {
                            std::vector<std::pair<float, float>> positions;
                            std::vector<bool> includeFlags;
                            std::vector<float> values;
                            positions.reserve(recording_->channels.size());
                            includeFlags.reserve(recording_->channels.size());
                            values.reserve(recording_->channels.size());

                            for (size_t ci = 0; ci < recording_->channels.size(); ++ci)
                            {
                                const auto& ch = recording_->channels[ci];
                                if (ci >= topoVals.size())
                                    break;

                                if (ch.hasPosition && std::isfinite(ch.positionX) && std::isfinite(ch.positionY))
                                {
                                    // Convertit [-1..1] vers [0..1] attendu par TopoEngine
                                    const float x01 = juce::jlimit(0.0f, 1.0f, 0.5f + 0.5f * ch.positionX);
                                    const float y01 = juce::jlimit(0.0f, 1.0f, 0.5f - 0.5f * ch.positionY);
                                    positions.emplace_back(x01, y01);
                                    includeFlags.push_back(true);
                                    values.push_back((float) topoVals[ci]);
                                }
                            }

                            if (positions.size() >= 4 && values.size() == positions.size())
                            {
                                topoEngine_.setElectrodes(positions, includeFlags);
                                topoEngine_.setValues(values);
                                topoEngine_.setMode(false);
                                topoEngine_.ensureIdwReady();

                                juce::Image topoImage;
                                if (topoEngine_.render(topoImage) && topoImage.isValid())
                                {
                                    auto cell = col4.withY(rowRect.getY()).withHeight(rowRect.getHeight()).toNearestInt().reduced(8, 3);
                                    const int side = juce::jmax(10, juce::jmin(cell.getHeight() - 2, juce::roundToInt((float) cell.getHeight() * 0.68f)));
                                    auto topoArea = juce::Rectangle<int>(side, side).withCentre(cell.getCentre());
                                    g.drawImage(topoImage, topoArea.toFloat(), juce::RectanglePlacement::fillDestination);
                                }
                            }
                        }
                    }

                    // Séparateurs noirs par ligne (visibles même en alternance de fond).
                    g.setColour(juce::Colour(0xff000000));
                    g.drawLine(sep1X, rowRect.getY(), sep1X, rowRect.getBottom(), 2.2f);
                    g.drawLine(sep2X, rowRect.getY(), sep2X, rowRect.getBottom(), 2.2f);
                    g.drawLine(sep3X, rowRect.getY(), sep3X, rowRect.getBottom(), 2.2f);
                }

                g.setColour(juce::Colour(0xff2a2c32));
                g.fillRoundedRectangle(algoBand, bandRadius);
                g.setColour(juce::Colour(0x663a3d45));
                g.drawRoundedRectangle(algoBand, bandRadius, 1.0f);

                g.setColour(juce::Colour(0xff1d2026).withMultipliedAlpha(0.95f));
                g.fillRoundedRectangle(subBand, juce::jmin(8.0f, subBandHeight * 0.45f));
                g.setFont(juce::FontOptions(juce::jmax(13.0f, subBandHeight * 0.60f), juce::Font::bold));
                const juce::Colour labelCol(0xffa5a9b2);
                const juce::Colour keptCol(juce::Colours::white);
                const juce::Colour rejCol(0xffff8c8c);
                const juce::Colour brainCol(0xff8cf0a8);
                const juce::Colour snrCol(juce::Colours::white);

                auto row = subBand.reduced(12.0f, 0.0f).toNearestInt();
                const int cellW = juce::jmax(40, row.getWidth() / 4);
                auto drawMetricCell = [&](int idx, const juce::String& label, const juce::String& value, juce::Colour valueColour)
                {
                    auto cell = juce::Rectangle<int>(row.getX() + idx * cellW, row.getY(), cellW, row.getHeight()).reduced(3, 0);
                    auto labArea = cell.removeFromLeft(juce::jmax(20, juce::roundToInt((float) cellW * 0.56f)));
                    g.setColour(labelCol);
                    g.drawText(label + " ", labArea, juce::Justification::centredRight, false);
                    g.setColour(valueColour);
                    g.drawText(value, cell, juce::Justification::centredLeft, false);
                };
                drawMetricCell(0, "KEPT", keptValue_, keptCol);
                drawMetricCell(1, "REJ", rejValue_, rejCol);
                drawMetricCell(2, "BRAIN%", brainValue_, brainCol);
                drawMetricCell(3, "SNR", snrValue_, snrCol);

                g.setColour(juce::Colour(0xff2a2c32));
                g.fillRect(bottomBand);
                g.setColour(juce::Colours::white.withAlpha(0.80f));
                juce::Array<float> segX;
                segX.add(bottomBand.getX());
                for (int i = 1; i <= 7; ++i)
                {
                    const float xSeg = bottomBand.getX() + ((float) i / 8.0f) * bottomBand.getWidth();
                    segX.add(xSeg);
                    g.drawLine(xSeg,
                               bottomBand.getY() + bottomBand.getHeight() * 0.34f,
                               xSeg,
                               bottomBand.getBottom() - 3.0f,
                               1.2f);
                }
                segX.add(bottomBand.getRight());

                const juce::Colour segmentColours[8] = {
                    juce::Colour(0xff38d8d0), // turquoise
                    juce::Colour(0xffffdd57), // jaune
                    juce::Colour(0xff6ee28a), // vert
                    juce::Colour(0xffff6868), // rouge
                    juce::Colour(0xff6ee28a), // vert
                    juce::Colour(0xffff6868), // rouge
                    juce::Colour(0xffff6868), // rouge
                    juce::Colours::transparentBlack // dernière: case complète grisée (pas une bande)
                };

                const float markerY = bottomBand.getBottom() - juce::jmax(4.0f, bottomBand.getHeight() * 0.12f);
                const float markerThickness = juce::jmax(1.0f, bottomBand.getHeight() * 0.06f);
                const float edgeInset = juce::jmax(8.0f, bottomBand.getWidth() * 0.01f);
                const float segInset = juce::jmax(6.0f, bottomBand.getWidth() * 0.007f);

                {
                    float x1 = segX.getReference(7) + segInset;
                    float x2 = segX.getReference(8) - edgeInset;
                    if (x2 > x1 + 2.0f)
                    {
                        auto lastCell = juce::Rectangle<float>(x1,
                                                               bottomBand.getY() + 1.0f,
                                                               x2 - x1,
                                                               bottomBand.getHeight() - 2.0f);
                        g.setColour(juce::Colour(0xff3b3f48));
                        g.fillRoundedRectangle(lastCell, juce::jmin(5.0f, bottomBand.getHeight() * 0.28f));
                    }
                }

                for (int i = 0; i < 8; ++i)
                {
                    if (segmentColours[i].isTransparent())
                        continue;

                    float x1 = segX.getReference(i);
                    float x2 = segX.getReference(i + 1);
                    x1 += (i == 0 ? edgeInset : segInset);
                    x2 -= (i == 7 ? edgeInset : segInset);
                    if (x2 <= x1 + 2.0f)
                        continue;

                    g.setColour(segmentColours[i]);
                    juce::Path markerPath;
                    markerPath.startNewSubPath(x1, markerY);
                    markerPath.lineTo(x2, markerY);
                    g.strokePath(markerPath, juce::PathStrokeType(markerThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                }

                const float arrowSize = juce::jmax(8.0f, bandHeight * 0.22f);
                const float sideInset = juce::jmax(14.0f, bandHeight * 0.30f);
                const float midY = algoBand.getCentreY();
                const float leftX = algoBand.getX() + sideInset;
                const float rightX = algoBand.getRight() - sideInset;

                juce::Path leftArrow;
                leftArrow.startNewSubPath(leftX + arrowSize, midY - arrowSize);
                leftArrow.lineTo(leftX, midY);
                leftArrow.lineTo(leftX + arrowSize, midY + arrowSize);

                juce::Path rightArrow;
                rightArrow.startNewSubPath(rightX - arrowSize, midY - arrowSize);
                rightArrow.lineTo(rightX, midY);
                rightArrow.lineTo(rightX - arrowSize, midY + arrowSize);

                g.setColour(juce::Colour(0xffd4d7de));
                g.strokePath(leftArrow, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.strokePath(rightArrow, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

                g.setColour(juce::Colour(0xffeceff4).withMultipliedAlpha(0.86f));
                g.setFont(juce::FontOptions(juce::jmax(18.0f, bandHeight * 0.42f), juce::Font::plain));
                g.drawText(algorithmName_, algoBand.reduced(sideInset + arrowSize + 8.0f, 0.0f), juce::Justification::centred);
            }
        }

    private:
        static std::unique_ptr<juce::Component> makeScalpMapPreviewComponent(const juce::Image& image)
        {
            struct ScalpMapPreviewComponent final : public juce::Component
            {
                explicit ScalpMapPreviewComponent(juce::Image img) : image(std::move(img)) {}
                void paint(juce::Graphics& g) override
                {
                    g.fillAll(juce::Colour(0xff101114));
                    if (image.isValid())
                    {
                        auto area = getLocalBounds().toFloat().reduced(16.0f);
                        const float side = juce::jmin(area.getWidth(), area.getHeight());
                        auto square = juce::Rectangle<float>(side, side).withCentre(area.getCentre());
                        g.drawImage(image, square, juce::RectanglePlacement::fillDestination);
                    }
                }
                juce::Image image;
            };
            return std::make_unique<ScalpMapPreviewComponent>(image);
        }

        bool buildIcTopographyImage(int dataIndex, juce::Image& topoImage) const
        {
            if (recording_ == nullptr
                || dataIndex < 0
                || dataIndex >= (int) recording_->icaTopography.size())
                return false;

            const auto& topoVals = recording_->icaTopography[(size_t) dataIndex];
            if (topoVals.empty())
                return false;

            std::vector<std::pair<float, float>> positions;
            std::vector<bool> includeFlags;
            std::vector<float> values;
            positions.reserve(recording_->channels.size());
            includeFlags.reserve(recording_->channels.size());
            values.reserve(recording_->channels.size());

            for (size_t ci = 0; ci < recording_->channels.size(); ++ci)
            {
                const auto& ch = recording_->channels[ci];
                if (ci >= topoVals.size())
                    break;

                if (ch.hasPosition && std::isfinite(ch.positionX) && std::isfinite(ch.positionY))
                {
                    const float x01 = juce::jlimit(0.0f, 1.0f, 0.5f + 0.5f * ch.positionX);
                    const float y01 = juce::jlimit(0.0f, 1.0f, 0.5f - 0.5f * ch.positionY);
                    positions.emplace_back(x01, y01);
                    includeFlags.push_back(true);
                    values.push_back((float) topoVals[ci]);
                }
            }

            if (positions.size() < 4 || values.size() != positions.size())
                return false;

            topoEngine_.setElectrodes(positions, includeFlags);
            topoEngine_.setValues(values);
            topoEngine_.setMode(false);
            topoEngine_.ensureIdwReady();
            return topoEngine_.render(topoImage) && topoImage.isValid();
        }

        double computeIcVariancePercent(int dataIndex) const
        {
            if (recording_ == nullptr || dataIndex < 0 || dataIndex >= (int) recording_->icaTimeCourses.size())
                return 0.0;

            double total = 1.0e-30;
            for (const auto& v : recording_->icaTimeCourses)
            {
                for (float s : v)
                    total += (double) s * (double) s;
            }

            double icVar = 0.0;
            for (float s : recording_->icaTimeCourses[(size_t) dataIndex])
                icVar += (double) s * (double) s;

            return 100.0 * icVar / total;
        }

        /** Kurtosis excès (~0 pour gaussien) de la composante IC sélectionnée. */
        double computeIcExcessKurtosis(int dataIndex) const
        {
            if (recording_ == nullptr || dataIndex < 0 || dataIndex >= (int) recording_->icaTimeCourses.size())
                return 0.0;
            const auto& ic = recording_->icaTimeCourses[(size_t) dataIndex];
            const int n = (int) ic.size();
            if (n < 2)
                return 0.0;

            double mean = 0.0;
            for (float v : ic)
                mean += (double) v;
            mean /= (double) n;

            double m2 = 0.0;
            double m4 = 0.0;
            for (float v : ic)
            {
                const double d = (double) v - mean;
                const double d2 = d * d;
                m2 += d2;
                m4 += d2 * d2;
            }
            m2 /= (double) n;
            m4 /= (double) n;
            if (m2 <= 1.0e-18)
                return 0.0;
            return (m4 / (m2 * m2)) - 3.0;
        }

        /** Skewness (moment d'ordre 3 normalisé) de la composante IC sélectionnée. */
        double computeIcSkewness(int dataIndex) const
        {
            if (recording_ == nullptr || dataIndex < 0 || dataIndex >= (int) recording_->icaTimeCourses.size())
                return 0.0;
            const auto& ic = recording_->icaTimeCourses[(size_t) dataIndex];
            const int n = (int) ic.size();
            if (n < 2)
                return 0.0;

            double mean = 0.0;
            for (float v : ic)
                mean += (double) v;
            mean /= (double) n;

            double m2 = 0.0;
            double m3 = 0.0;
            for (float v : ic)
            {
                const double d = (double) v - mean;
                const double d2 = d * d;
                m2 += d2;
                m3 += d2 * d;
            }
            m2 /= (double) n;
            m3 /= (double) n;
            if (m2 <= 1.0e-18)
                return 0.0;
            return m3 / std::pow(m2, 1.5);
        }

        /** Approximation classique FastICA de la neg-entropie J via skewness + kurtosis. */
        double computeIcNegEntropyJ(int dataIndex) const
        {
            const double sk = computeIcSkewness(dataIndex);
            const double ku = computeIcExcessKurtosis(dataIndex);
            return 0.5 * sk * sk + (1.0 / 48.0) * ku * ku;
        }

        /** Entropie de Shannon discrète estimée via histogramme (bits). */
        double computeIcShannonEntropy(int dataIndex) const
        {
            if (recording_ == nullptr || dataIndex < 0 || dataIndex >= (int) recording_->icaTimeCourses.size())
                return 0.0;
            const auto& ic = recording_->icaTimeCourses[(size_t) dataIndex];
            const int n = (int) ic.size();
            if (n < 2)
                return 0.0;

            double mn = (double) ic[0];
            double mx = (double) ic[0];
            for (float v : ic)
            {
                mn = std::min(mn, (double) v);
                mx = std::max(mx, (double) v);
            }
            if (! std::isfinite(mn) || ! std::isfinite(mx) || mx <= mn)
                return 0.0;

            const int bins = juce::jlimit(8, 128, (int) std::round(std::sqrt((double) n)));
            std::vector<int> hist((size_t) bins, 0);
            const double span = mx - mn;
            for (float v : ic)
            {
                const double x = ((double) v - mn) / span;
                const int bi = juce::jlimit(0, bins - 1, (int) std::floor(x * (double) bins));
                hist[(size_t) bi] += 1;
            }

            double h = 0.0;
            for (int c : hist)
            {
                if (c <= 0)
                    continue;
                const double p = (double) c / (double) n;
                h -= p * (std::log(p) / std::log(2.0));
            }
            return h;
        }

        /** SNR estimé: puissance signal / puissance résiduelle (soustraction moyenne glissante). */
        double computeIcEstimatedSnrDb(int dataIndex) const
        {
            if (recording_ == nullptr || dataIndex < 0 || dataIndex >= (int) recording_->icaTimeCourses.size())
                return 0.0;
            const auto& ic = recording_->icaTimeCourses[(size_t) dataIndex];
            const int n = (int) ic.size();
            if (n < 8)
                return 0.0;

            double sigPow = 1.0e-18;
            for (float v : ic)
                sigPow += (double) v * (double) v;
            sigPow /= (double) n;

            const int hw = juce::jmax(2, n / 200);
            double noisePow = 1.0e-18;
            for (int i = 0; i < n; ++i)
            {
                const int a = juce::jmax(0, i - hw);
                const int b = juce::jmin(n - 1, i + hw);
                double acc = 0.0;
                int cnt = 0;
                for (int k = a; k <= b; ++k)
                {
                    acc += (double) ic[(size_t) k];
                    ++cnt;
                }
                const double trend = (cnt > 0) ? (acc / (double) cnt) : (double) ic[(size_t) i];
                const double r = (double) ic[(size_t) i] - trend;
                noisePow += r * r;
            }
            noisePow /= (double) n;

            const double ratio = sigPow / std::max(noisePow, 1.0e-18);
            return 10.0 * (std::log(ratio) / std::log(10.0));
        }

        double computeIcDominantFrequencyHz(int dataIndex) const
        {
            if (recording_ == nullptr || dataIndex < 0 || dataIndex >= (int) recording_->icaTimeCourses.size())
                return 0.0;
            const auto& ic = recording_->icaTimeCourses[(size_t) dataIndex];
            const int n = (int) ic.size();
            if (n < 16 || recording_->sampleRate <= 0.0)
                return 0.0;
            const int nfft = juce::jmin(1024, n);
            const double fs = recording_->sampleRate;
            int bestBin = 1;
            double bestPow = 0.0;
            const int maxBin = nfft / 2;
            for (int k = 1; k <= maxBin; ++k)
            {
                double re = 0.0;
                double im = 0.0;
                for (int i = 0; i < nfft; ++i)
                {
                    const double ang = (2.0 * juce::MathConstants<double>::pi * (double) k * (double) i) / (double) nfft;
                    const double x = (double) ic[(size_t) i];
                    re += x * std::cos(ang);
                    im -= x * std::sin(ang);
                }
                const double p = re * re + im * im;
                if (p > bestPow)
                {
                    bestPow = p;
                    bestBin = k;
                }
            }
            return ((double) bestBin * fs) / (double) nfft;
        }

        juce::String computeIcBandPowerSummaryPercent(int dataIndex) const
        {
            if (recording_ == nullptr || dataIndex < 0 || dataIndex >= (int) recording_->icaTimeCourses.size())
                return SignalStudioUtf8::str(u8"\u2014");
            const auto& ic = recording_->icaTimeCourses[(size_t) dataIndex];
            const int n = (int) ic.size();
            if (n < 16 || recording_->sampleRate <= 0.0)
                return SignalStudioUtf8::str(u8"\u2014");

            const int nfft = juce::jmin(1024, n);
            if (nfft < 16)
                return SignalStudioUtf8::str(u8"\u2014");
            const double fs = recording_->sampleRate;
            std::vector<double> powBins((size_t) (nfft / 2 + 1), 0.0);
            for (int k = 1; k <= nfft / 2; ++k)
            {
                double re = 0.0;
                double im = 0.0;
                for (int i = 0; i < nfft; ++i)
                {
                    const double ang = (2.0 * juce::MathConstants<double>::pi * (double) k * (double) i) / (double) nfft;
                    const double x = (double) ic[(size_t) i];
                    re += x * std::cos(ang);
                    im -= x * std::sin(ang);
                }
                powBins[(size_t) k] = re * re + im * im;
            }

            auto bandIdx = [&](double hz) -> int
            {
                return juce::jlimit(0, nfft / 2, (int) std::round(hz * (double) nfft / fs));
            };
            const int bDelta0 = bandIdx(0.5), bDelta1 = bandIdx(4.0);
            const int bTheta0 = bandIdx(4.0), bTheta1 = bandIdx(8.0);
            const int bAlpha0 = bandIdx(8.0), bAlpha1 = bandIdx(13.0);
            const int bBeta0 = bandIdx(13.0), bBeta1 = bandIdx(30.0);
            const int bGamma0 = bandIdx(30.0), bGamma1 = bandIdx(80.0);
            const int bHfo0 = bandIdx(80.0), bHfo1 = bandIdx(200.0);

            auto powerBetween = [&](int a, int b) -> double
            {
                a = juce::jmax(1, a);
                b = juce::jmin(nfft / 2, b);
                if (b <= a)
                    return 0.0;
                double p = 0.0;
                for (int k = a; k <= b; ++k)
                {
                    p += powBins[(size_t) k];
                }
                return p;
            };

            const double pD = powerBetween(bDelta0, bDelta1);
            const double pT = powerBetween(bTheta0, bTheta1);
            const double pA = powerBetween(bAlpha0, bAlpha1);
            const double pB = powerBetween(bBeta0, bBeta1);
            const double pG = powerBetween(bGamma0, bGamma1);
            const double pH = powerBetween(bHfo0, bHfo1);
            const double tot = std::max(1.0e-18, pD + pT + pA + pB + pG + pH);

            const double d = 100.0 * pD / tot;
            const double t = 100.0 * pT / tot;
            const double a = 100.0 * pA / tot;
            const double b = 100.0 * pB / tot;
            const double g = 100.0 * pG / tot;
            const double h = 100.0 * pH / tot;
            return "d:" + juce::String(d, 1) + " t:" + juce::String(t, 1) + " a:" + juce::String(a, 1)
                   + " b:" + juce::String(b, 1) + " g:" + juce::String(g, 1) + " hfo:" + juce::String(h, 1);
        }

        double computeIcAutocorrelationLag1(int dataIndex) const
        {
            if (recording_ == nullptr || dataIndex < 0 || dataIndex >= (int) recording_->icaTimeCourses.size())
                return 0.0;
            const auto& ic = recording_->icaTimeCourses[(size_t) dataIndex];
            const int n = (int) ic.size();
            if (n < 3)
                return 0.0;
            double mean = 0.0;
            for (float v : ic)
                mean += (double) v;
            mean /= (double) n;

            double num = 0.0;
            double den = 0.0;
            for (int i = 0; i < n - 1; ++i)
                num += ((double) ic[(size_t) i] - mean) * ((double) ic[(size_t) (i + 1)] - mean);
            for (int i = 0; i < n; ++i)
            {
                const double d = (double) ic[(size_t) i] - mean;
                den += d * d;
            }
            if (den <= 1.0e-18)
                return 0.0;
            return num / den;
        }

        double computeIcCorrelationWithNamedChannels(int dataIndex, const std::vector<juce::String>& tags) const
        {
            if (recording_ == nullptr || dataIndex < 0 || dataIndex >= (int) recording_->icaTimeCourses.size())
                return 0.0;
            const auto& ic = recording_->icaTimeCourses[(size_t) dataIndex];
            const int nIc = (int) ic.size();
            if (nIc < 4)
                return 0.0;

            auto corr = [](const std::vector<float>& x, const std::vector<float>& y, int n) -> double
            {
                double mx = 0.0, my = 0.0;
                for (int i = 0; i < n; ++i) { mx += (double) x[(size_t) i]; my += (double) y[(size_t) i]; }
                mx /= (double) n;
                my /= (double) n;
                double num = 0.0, dx2 = 0.0, dy2 = 0.0;
                for (int i = 0; i < n; ++i)
                {
                    const double dx = (double) x[(size_t) i] - mx;
                    const double dy = (double) y[(size_t) i] - my;
                    num += dx * dy;
                    dx2 += dx * dx;
                    dy2 += dy * dy;
                }
                const double den = std::sqrt(std::max(1.0e-18, dx2 * dy2));
                return num / den;
            };

            double bestAbs = 0.0;
            double best = 0.0;
            for (const auto& ch : recording_->channels)
            {
                const juce::String name = ch.name.toLowerCase();
                bool hit = false;
                for (const auto& t : tags)
                {
                    if (name.contains(t))
                    {
                        hit = true;
                        break;
                    }
                }
                if (! hit)
                    continue;
                const int n = juce::jmin(nIc, (int) ch.samples.size());
                if (n < 4)
                    continue;
                std::vector<float> y((size_t) n);
                for (int i = 0; i < n; ++i)
                    y[(size_t) i] = ch.samples[(size_t) i];
                const std::vector<float> x(ic.begin(), ic.begin() + n);
                const double r = corr(x, y, n);
                if (std::abs(r) > bestAbs)
                {
                    bestAbs = std::abs(r);
                    best = r;
                }
            }
            return best;
        }

        double computeIcCorrelationWithEog(int dataIndex) const
        {
            return computeIcCorrelationWithNamedChannels(dataIndex, { "eog", "eye" });
        }

        double computeIcCorrelationWithEcg(int dataIndex) const
        {
            return computeIcCorrelationWithNamedChannels(dataIndex, { "ecg", "heart" });
        }

        bool gatherIcTopoAnd3dPositions(int dataIndex,
                                        std::vector<double>& xs,
                                        std::vector<double>& ys,
                                        std::vector<double>& zs,
                                        std::vector<double>& ws) const
        {
            xs.clear();
            ys.clear();
            zs.clear();
            ws.clear();
            if (recording_ == nullptr || dataIndex < 0 || dataIndex >= (int) recording_->icaTopography.size())
                return false;
            const auto& topo = recording_->icaTopography[(size_t) dataIndex];
            if (topo.empty())
                return false;

            const int cN = juce::jmin((int) topo.size(), (int) recording_->channels.size());
            for (int c = 0; c < cN; ++c)
            {
                const auto& ch = recording_->channels[(size_t) c];
                if (! ch.hasPosition && ! ch.hasPosition3d)
                    continue;
                double x = std::numeric_limits<double>::quiet_NaN();
                double y = std::numeric_limits<double>::quiet_NaN();
                double z = std::numeric_limits<double>::quiet_NaN();
                if (ch.hasPosition3d && std::isfinite(ch.position3dX) && std::isfinite(ch.position3dY) && std::isfinite(ch.position3dZ))
                {
                    x = (double) ch.position3dX;
                    y = (double) ch.position3dY;
                    z = (double) ch.position3dZ;
                }
                else if (ch.hasPosition && std::isfinite(ch.positionX) && std::isfinite(ch.positionY))
                {
                    x = (double) ch.positionX;
                    y = (double) ch.positionY;
                    const double zz = 1.0 - x * x - y * y;
                    z = (zz > 0.0) ? std::sqrt(zz) : 0.0;
                }
                if (! std::isfinite(x) || ! std::isfinite(y) || ! std::isfinite(z))
                    continue;
                xs.push_back(x);
                ys.push_back(y);
                zs.push_back(z);
                ws.push_back((double) topo[(size_t) c]);
            }
            return xs.size() >= 4;
        }

        double computeIcDipoleResidualVariancePercent(int dataIndex) const
        {
            std::vector<double> x, y, z, w;
            if (! gatherIcTopoAnd3dPositions(dataIndex, x, y, z, w))
                return 0.0;
            const int n = (int) w.size();

            // Least squares fit: w ~= b0 + b1*x + b2*y + b3*z
            double ata[4][5] = {};
            for (int i = 0; i < n; ++i)
            {
                const double r[4] = { 1.0, x[(size_t) i], y[(size_t) i], z[(size_t) i] };
                for (int a = 0; a < 4; ++a)
                {
                    for (int b = 0; b < 4; ++b)
                        ata[a][b] += r[a] * r[b];
                    ata[a][4] += r[a] * w[(size_t) i];
                }
            }
            for (int c = 0; c < 4; ++c)
            {
                int piv = c;
                for (int r = c + 1; r < 4; ++r)
                    if (std::abs(ata[r][c]) > std::abs(ata[piv][c]))
                        piv = r;
                if (std::abs(ata[piv][c]) < 1.0e-12)
                    return 100.0;
                if (piv != c)
                    for (int k = c; k < 5; ++k)
                        std::swap(ata[c][k], ata[piv][k]);
                const double d = ata[c][c];
                for (int k = c; k < 5; ++k)
                    ata[c][k] /= d;
                for (int r = 0; r < 4; ++r)
                {
                    if (r == c)
                        continue;
                    const double f = ata[r][c];
                    for (int k = c; k < 5; ++k)
                        ata[r][k] -= f * ata[c][k];
                }
            }
            const double b0 = ata[0][4], b1 = ata[1][4], b2 = ata[2][4], b3 = ata[3][4];
            double sse = 0.0;
            double sst = 1.0e-18;
            double mw = 0.0;
            for (double v : w) mw += v;
            mw /= (double) n;
            for (int i = 0; i < n; ++i)
            {
                const double pred = b0 + b1 * x[(size_t) i] + b2 * y[(size_t) i] + b3 * z[(size_t) i];
                const double e = w[(size_t) i] - pred;
                sse += e * e;
                const double d = w[(size_t) i] - mw;
                sst += d * d;
            }
            return 100.0 * sse / sst;
        }

        juce::String computeIcEstimatedDipoleLocationText(int dataIndex) const
        {
            std::vector<double> x, y, z, w;
            if (! gatherIcTopoAnd3dPositions(dataIndex, x, y, z, w))
                return SignalStudioUtf8::str(u8"\u2014");
            double sx = 0.0, sy = 0.0, sz = 0.0, sw = 1.0e-18;
            for (size_t i = 0; i < w.size(); ++i)
            {
                const double a = std::abs(w[i]);
                sx += a * x[i];
                sy += a * y[i];
                sz += a * z[i];
                sw += a;
            }
            return "(" + juce::String(sx / sw, 3) + ", " + juce::String(sy / sw, 3) + ", " + juce::String(sz / sw, 3) + ")";
        }

        double computeIcLateralizationIndex(int dataIndex) const
        {
            std::vector<double> x, y, z, w;
            if (! gatherIcTopoAnd3dPositions(dataIndex, x, y, z, w))
                return 0.0;
            juce::ignoreUnused(y, z);
            double l = 0.0, r = 0.0;
            for (size_t i = 0; i < w.size(); ++i)
            {
                const double a = std::abs(w[i]);
                if (x[i] < 0.0) l += a;
                else if (x[i] > 0.0) r += a;
            }
            const double den = std::max(1.0e-18, l + r);
            return (r - l) / den;
        }

        double computeRejectedEpochsPercent() const
        {
            if (recording_ == nullptr || recording_->icaClassifierLabels.empty())
                return 0.0;
            const int n = (int) recording_->icaClassifierLabels.size();
            int rej = 0;
            for (const auto& lab : recording_->icaClassifierLabels)
            {
                const juce::String u = lab.toUpperCase();
                if (! u.contains("BRAIN"))
                    ++rej;
            }
            return 100.0 * (double) rej / (double) n;
        }

        void showDetailedScalpMap(int dataIndex)
        {
            juce::Image topo;
            if (!buildIcTopographyImage(dataIndex, topo))
                return;

            juce::DialogWindow::LaunchOptions opts;
            opts.dialogTitle = "Detailed Scalp Map - IC" + juce::String(dataIndex + 1);
            opts.content.setOwned(makeScalpMapPreviewComponent(topo).release());
            opts.content->setSize(560, 560);
            opts.componentToCentreAround = this;
            opts.escapeKeyTriggersCloseButton = true;
            opts.useNativeTitleBar = true;
            opts.resizable = true;
            opts.launchAsync();
        }

        Recording* recording_ = nullptr;
        int tableScrollRow_ = 0;
        mutable TopoEngine topoEngine_;
        float columnProportions_[4] { 0.06f, 0.35f, 0.35f, 0.24f };
        int activeSeparatorDrag_ = -1;
        float dragStartMouseX_ = 0.0f;
        float dragStartUsableWidth_ = 1.0f;
        float dragLeftStart_ = 0.0f;
        float dragRightStart_ = 0.0f;
        int selectedIcIndex_ = -1;
        int selectedIcLinkDataIndex_ = -1;
        juce::Rectangle<float> selectedIcLinkArea_;
        juce::String keptValue_ = "0";
        juce::String rejValue_ = "0";
        juce::String brainValue_ = "-";
        juce::String snrValue_ = "-";
        juce::String algorithmName_ = "FastICA";
        bool showClassLabels_ = false;
        bool menuBlankView_ = false;
        bool menuTwoColumnView_ = false;
        bool compMenuMode_ = false;
        int compSelectedMomentRow_ = -1;
        int selectedCellRow_ = -1;
        int selectedCellCol_ = -1;
        int icaMasterSelectedRow_ = 0;
        /** Colonne milieu NEURICA (sous Algorithm) : 0…8 = Méthode … Parallélisation. Optimiseur / Initialization sont dans la colonne de gauche. */
        int icaMiddleTabRow_ = 0;
        /** Colonne milieu sous Initialization : 0 = Mode d’init ; 1 = Random seed ; 2 = N restarts ; 3 = Init amplitude scale. Détermine exclusivement le contenu colonne 3. */
        int icaInitializationMiddleTabRow_ = 0;
        int icaSubmenuScroll_ = 0;
        /** Défilement vertical du viewport NEURICA (Initialization et tout contenu logique > visible rows). */
        int icaNeuricaVScroll_ = 0;
        juce::StringArray algorithmEntries_;
        int selectedAlgorithmEntry_ = 0;
        bool icaFasticaDeflation_ = false;
        bool icaFasticaExtendedSubgaussian_ = false;
        bool icaUiDeflationSupported_ = true;
        bool icaUiExtendedSupported_ = true;
        bool icaUiContrastPanelSupported_ = true;
        bool icaContrastRowSupported_[7] = { true, true, true, true, false, false, false };
        int icaContrastSelectedIndex_ = 0;
        bool icaUiNlPanelSupported_ = true;
        bool icaNlRowSupported_[8] = { true, true, true, true, true, true, true, true };
        int icaNlSelectedIndex_ = 0;
        bool icaInitializationRowSupported_[7] = { true, true, true, true, false, true, false };
        juce::String icaNeuricaAlgorithmKeyContext_ = "fastica";
        bool icaUiBetaPaneByAlgorithm_ = false;
        bool icaBetaPresetsClickable_ = false;
        int icaBetaSelectedIndex_ = 4;
        bool icaUiAnnealPanelByAlgorithm_ = false;
        bool icaAnnealEnabled_ = false;
        int icaAnnealScheduleIndex_ = 1;
        bool icaUiBatchPanelByAlgorithm_ = false;
        int icaBatchModeIndex_ = 0;
        int icaBatchSizePresetIndex_ = 2;
        bool icaUiParallelPanelByAlgorithm_ = false;
        int icaNWorkersPresetIndex_ = 0;
        bool icaUiOptimizerPanelByAlgorithm_ = false;
        int icaOptimizerParamRow_ = 0;
        int icaOptimizerPresetIndex_ = 3;
        int icaLearningRatePresetIndex_ = 4;
        bool icaAdaptiveLrEnabled_ = false;
        int icaLrScheduleIndex_ = 0;
        int icaMomentumPresetIndex_ = 4;
        int icaAdamEpsilonPresetIndex_ = 2;
        int icaWeightDecayPresetIndex_ = 0;
        bool icaGradientClippingEnabled_ = false;
        int icaGradientClipValuePresetIndex_ = 2;
        int icaMaxIterationsPresetIndex_ = 3;
        int icaTolerancePresetIndex_ = 2;
        int icaEarlyStoppingPatiencePresetIndex_ = 3;
        bool icaNesterovMomentumEnabled_ = true;
        int icaInitializationPresetIndex_ = 5;
        int icaOptimizerSubmenuScroll_ = 0;
        bool icaRandomSeedAuto_ = true;
        int icaRandomSeedFixedValue_ = 97;
        bool icaUiRandomSeedSupportedByAlgorithm_ = true;
        bool icaNRestartsAuto_ = true;
        int icaNRestartsFixedValue_ = 5;
        bool icaInitAmplitudeScaleAuto_ = true;
        double icaInitAmplitudeScaleFixedValue_ = 1.0;
        int icaDataMiddleTabRow_ = 0;
        /** 0 auto, 1 manual range, 2 event-based. */
        int icaDataEpochSelectionMode_ = 0;
        /** 0 amplitude, 1 gradient, 2 flat signal threshold. */
        int icaDataEpochRejectionMode_ = 0;
        bool icaDataRejectedEpochInterpolationEnabled_ = false;
        double icaDataDownsampleTargetHz_ = 250.0;
        double icaDataCropTminSec_ = 0.0;
        /** < 0 : tmax = fin d’enregistrement (affichage). */
        double icaDataCropTmaxSec_ = -1.0;

        int icaDimensionalityMiddleTabRow_ = 0;
        int icaDimensionalityNComponents_ = 32;
        /** 0 fixe, 1 variance %, 2 MLE, 3 BIC, 4 AIC, 5 MDL. */
        int icaDimensionalityRankMethod_ = 0;
        double icaDimensionalityEigenThreshold_ = 1.0e-8;
        int icaDimensionalityMaxRank_ = 64;
        bool icaDimensionalityForceFullRank_ = false;

        int icaStabilityMiddleTabRow_ = 0;
        bool icaStabilityPrecisionFloat32_ = true;
        int icaStabilityGpuIndex_ = 2;
        int icaStabilityWRegIndex_ = 1;
        bool icaStabilityCondMonitorEnabled_ = false;
        double icaStabilityCondThreshold_ = 1.0e12;
        int icaStabilityOrthoIndex_ = 3;
        bool icaStabilitySymmetricDecorr_ = false;
        int icaStabilitySignFlipIndex_ = 0;
        int icaStabilitySortIndex_ = 4;

        int icaRejectionMiddleTabRow_ = 0;
        int icaRejectionStrategyIndex_ = 0;
        bool icaRejectionComponentsAuto_ = true;
        juce::String icaRejectionManualIndices_;
        double icaRejectionSoftAlpha_ = 0.25;
        double icaRejectionBandFmin_ = 48.0;
        double icaRejectionBandFmax_ = 52.0;
        int icaRejectionRerefIndex_ = 0;
        int icaRejectionInterpIndex_ = 0;
        bool icaRejectionWaveletOn_ = false;
        int icaRejectionWaveletLevel_ = 3;
        bool icaRejectionBaselineOn_ = false;
        double icaRejectionPostHighpassHz_ = 0.5;

        static juce::String icaMasterMenuLabel(int row) noexcept
        {
            switch (row)
            {
                case 0: return "Algorithm";
                case 1: return "Optimizer";
                case 2: return "Initialization";
                case 3: return "Data";
                case 4: return "Dimensionality";
                case 5: return "Stability";
                case 6: return "Rejection";
                default: return {};
            }
        }

    public:
        std::function<void(int)> onAlgorithmStepRequest;
        std::function<void(int)> onAlgorithmSelectRequest;
        /** Persist full ``kestrelUiStateJson`` after each NEURICA grid interaction (click / wheel). */
        std::function<void()> onNeuricaPersistRequest;
        /** Edit integer random seed (fixed-value mode). */
        std::function<void()> onNeuricaRandomSeedEditRequest;
        /** Edit N restarts (fixed-value mode). */
        std::function<void()> onNeuricaNRestartsEditRequest;
        /** Edit init amplitude scale factor (fixed-value mode). */
        std::function<void()> onNeuricaInitAmplitudeScaleEditRequest;
        /** Liste manuelle d’indices de composantes (Rejection). */
        std::function<void()> onNeuricaRejectionManualEditRequest;
    };

    class ContentComponent : public juce::Component
    {
    public:
        ContentComponent(Recording* initialRecording, const std::map<juce::String, juce::Point<float>>* pngNudgeStems);
        void paint(juce::Graphics& g) override;
        void resized() override;
        void mouseDown(const juce::MouseEvent& e) override;
        void mouseDrag(const juce::MouseEvent& e) override;
        juce::Rectangle<int> getPreferredContentBounds() const noexcept;

    private:
        struct LayerSpec
        {
            juce::String name; // PNG file stem in Images/figma (e.g. bt_left, A0)
            juce::String svgGid; // <g id> this rect resolved from (debug / legacy)
            juce::Image image;
            juce::Point<int> layoutCentre; // (x + w/2, y + h/2) from the SVG <rect> (logging)
            juce::Rectangle<int> bounds;   // raw x, y, w, h from <rect> (grille 3000×4000)
            juce::Point<float> nudge;       // manual visual offset (asymmetric transparent margins in PNGs)
            int zIndex = 1;
            bool clickable = true;
            int imageDrawOffsetY = 2; // nudge Y when placing the logical-sized component
        };

        class LayerImageComponent : public juce::Component
        {
        public:
            explicit LayerImageComponent(const LayerSpec& spec);
            void paint(juce::Graphics& g) override;
            void mouseDown(const juce::MouseEvent& e) override;
            void mouseUp(const juce::MouseEvent& e) override;

        private:
            juce::String layerName_;
            juce::Image image_;
            bool clickable_ = false;
            bool pressed_ = false;
            int imageDrawOffsetY_ = 0;
        };

        juce::Image loadBinaryImageByHint(const juce::String& hint) const;
        juce::Image loadLayerImageForName(const juce::String& layerName) const;
        void buildFigmaPngMappingTables();
        juce::Image loadFigmaPngByAssetStem(const juce::String& assetStem) const;
        juce::String assetPngStemForSvgGid(const juce::String& svgGid) const;
        void buildLayoutFromFrame42Svg();
        void buildLayoutFromFrame4Preset();
        void buildLayoutFromJson();
        void parseLayerNode(const juce::var& node, juce::Point<int> parentOffset);
        static juce::Point<int> readNodeOffset(const juce::var& node);
        static juce::Rectangle<int> readNodeBounds(const juce::var& node, juce::Point<int> absoluteOffset);
        static int computeZIndexForLayer(const juce::String& layerName);
        static bool isClickableLayer(const juce::String& layerName);
        static bool isScreenOrTextLayer(const juce::String& layerName);
        static juce::String sanitizeLayerName(const juce::String& layerName);
        static juce::StringArray buildNameCandidates(const juce::String& layerName);
        static juce::String toBinaryResourceStem(const juce::String& filePath);
        void rebuildLayerComponents();
        void handleLayerClick(const juce::String& layerName);
        void runNeuricaIcaFromKestrel();
        void refreshDisplayScreenData();
        void resetKestrelToolState();
        void saveKestrelStateToRecording();
        void restoreKestrelStateFromRecording();
        /** Réapplique surlignage / scroll NEURICA depuis ``kestrelUiStateJson`` (ex. réouverture écran ICA). */
        void reapplyNeuricaGridFromKestrelJsonIfStored() noexcept;
        juce::String currentIcaAlgorithmKey() const;
        juce::String currentIcaAlgorithmDisplayName() const;
        void stepIcaAlgorithm(int delta);

        static juce::String findFrame42SvgInBinaryData();
        static juce::Rectangle<int> parseRectBoundsFromElement(const juce::XmlElement& rect);
        static juce::String resolveLayerNameForRect(const juce::XmlElement& rect, juce::XmlElement& documentRoot);
        static bool isAncestorId(juce::XmlElement& documentRoot, const juce::XmlElement& e, const juce::String& ancestorGid);
        std::map<juce::String, juce::String> figmaPngStemToResourceName_;
        std::set<juce::String> allFigmaPngStemsFromBinary_;
        std::set<juce::String> usedLayerSlots_;
        juce::Image chassisBackgroundImage_;

        const std::map<juce::String, juce::Point<float>>* pngNudgeStems_ = nullptr;

        Recording* currentRecording_ = nullptr;
        std::vector<LayerSpec> layers_;
        juce::OwnedArray<LayerImageComponent> layerComponents_;
        DisplayScreenComponent displayScreen_;
        MarginHitImageButton selectButton_;
        juce::ComponentDragger windowDragger_;
        bool icaRunning_ = false;
        int selectedAlgorithmIndex_ = 0;
    };

    // Manual (x, y) nudges in logical pixels for PNG stem names — tune per asset in C++.
    std::map<juce::String, juce::Point<float>> pngOffsets;

    ContentComponent content_;
};
