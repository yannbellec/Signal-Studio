# Checklist — couche cards déclaratives porteuse

**Statut** : verrouillé (décisions produit intégrées).  
**Règle absolue** : **chaque commit/PR de cette migration re-prouve le diff-vide-vs-golden**
(`scripts/compare_builder_run_golden.py` sur les scénarios concernés), pas seulement le dernier.

---

## Décisions produit (figées)

| # | Sujet | Décision |
|---|--------|----------|
| 1 | Données golden | Capture locale via `SIGNALSTUDIO_GOLDEN_DATA_ROOT` ; CI **skip** si absent |
| 2 | RunPhaseOrder | **Option B** (~20 sections console) ; dette « refactor B→A » post-canari |
| 3 | Canari UI | Fixture `.sbuilder` + `cardId` ; **pas** de palette User Cards dans cette passe |
| 4 | Step D | **D1 ML** avant canari ; **D2 reject/epoching** après étape E |
| 5 | Graphe canari | Logreg/SVM inline ; **pas** Riemann |
| 6 | Typage ports v1 | **`artifact kind` uniquement** ; dims/feature_type à l'exécution |
| 7 | Hook golden | Approuvé — observabilité pure (Étape 0) |
| 8 | Manifests manquants | **100 % générés en préambule A** — pas de fallback `processBuilder*` permanent |
| + | Persistance | **`cardId` + `paramsJson` save/load** dans le scope (rattaché à B) |
| + | B.ports | Manifest-aware `canEmitMlDataOut` / `acceptsMlDataInput` — **bloquant canari, même passe B** |

---

## Étape 0 — Baseline golden (BLOQUANT — gate strict)

**Objectif** : garde-fou développeur ; re-run sur HEAD inchangé = diff vide.

**Règle gate** : **aucun commit A0/A/B/C/D/E tant que la baseline n'est pas capturée,
validée et committée.** Pas de travail parallèle qui touche au Run (manifests chargés,
scheduler, identité runtime). Préparation A0 en branche non mergée (lister nodes, drafter
`card.json` sans les charger) est autorisée ; **merge** A0 attend le golden.

### Livrables tooling (fait)

- [x] `Source/BuilderRunGolden.*` — dump via `SIGNALSTUDIO_RUN_GOLDEN_PATH`
- [x] `scripts/normalize_builder_run_console.py`
- [x] `scripts/capture_builder_run_golden.py`
- [x] `scripts/compare_builder_run_golden.py`
- [x] `scripts/validate_golden_stability.py` — HEAD-vs-HEAD double-capture
- [x] `scripts/run_builder_golden_suite.sh`
- [x] `docs/builder-run-golden.md`

### Livrables capture (développeur local — gate)

- [ ] Rebuild app avec hook Étape 0
- [ ] Third-party toggle **OFF** pendant capture
- [ ] `tests/fixtures/builder/bci_pooled_riemann.sbuilder` (optionnel mais recommandé)
- [ ] `tests/fixtures/builder/ml_bandpower.sbuilder`
- [ ] Double-capture HEAD-vs-HEAD stable (×2 scénarios) → `validate_golden_stability.py` exit 0
- [ ] Revue humaine `.console.txt` normalisé (sémantique OK, bruit cosmétique retiré)
- [ ] `tests/golden/builder/bci_pooled_riemann.console.txt` committé
- [ ] `tests/golden/builder/ml_bandpower.console.txt` committé (**obligatoire**, pas optionnel)
- [ ] Re-run compare vs golden → exit 0

### Validation capture (checklist détaillée → `docs/builder-run-golden.md`)

1. **Déterminisme** : même scénario 2× sur HEAD → normalized diff vide
2. **Grain normalisation** : sections, OK/ERROR, counters (`n_samples`, `n_features`) préservés ; paths/timestamps absents
3. **Deux scénarios** : Riemann + bandpower (canary path isolé)
4. **Third-party OFF** : référentiel legacy pur

### Preuve (commit « baseline »)

```bash
# Par scénario, avant commit :
python scripts/validate_golden_stability.py /tmp/run1.txt /tmp/run2.txt

# Après commit golden :
python scripts/compare_builder_run_golden.py tests/golden/builder/bci_pooled_riemann.console.txt /tmp/run.txt
python scripts/compare_builder_run_golden.py tests/golden/builder/ml_bandpower.console.txt /tmp/run.txt
# → exit 0
```

**Signal pour lancer A0** : les 4 cases validation ci-dessus cochées + golden committé.

---

## Préambule A — Manifests déficitaires (100 % couverture Run)

**Prérequis** : Étape 0 baseline committée et validée (gate ci-dessus).

**Objectif** : tout node exécuté par `runBuilderMlPipelineOnWorker` a un `card.json` avec `run.phase`.

### Manifests à ajouter / compléter (`scripts/generate_builtin_card_manifests.py`)

Cards actuellement **sans manifest** mais exécutées par un `processBuilder*` :

| processBuilder* | run.phase proposée |
|-----------------|-------------------|
| `processBuilderDomainSplitterCards` | `ml_pipeline_pre` |
| `processBuilderTransferLearningCards` | `ml_pipeline_pre` |
| `processBuilderGenerativeArchitectureCards` | `ml_pipeline_pre` |
| `processBuilderAdversarialFitCards` | `ml_pipeline_pre` |
| `processBuilderSyntheticInjectorCards` | `ml_pipeline_pre` |
| `processBuilderSpikeEncoderCards` | `dl_architecture` |
| Monitors sans manifest dédié (FC inspect, Riemann manifold, FBCSP selection, xDAWN ERP, graph structure, recon, latent explorer, domain alignment, synthetic inspector, SNN raster) | `monitor` |

*(Liste à affiner au grep des `is*ToolNode` sans entrée registry — principe : zéro fallback permanent.)*

### Preuve

```bash
# Chaque processBuilder* mappe à ≥1 manifest avec run.phase
rg 'void MainComponent::processBuilder' Source/MainComponent.cpp  # liste handlers
rg '"phase"' Resources/cards/signalstudio/ | wc -l              # couverture
python scripts/test_card_editor_contract.py                     # 69+ manifests valides
```

**Gate golden** : diff vide après préambule (Run inchangé, manifests ajoutés seulement).

---

## Étape A — Scheduler déclaratif (Option B)

**Objectif** : `RunPhaseOrder` = séquence exacte des en-têtes console ; `manifest.run.phase` lu.

### Fichiers

| Fichier | Action |
|---------|--------|
| `Source/RunPhaseOrder.h/cpp` | **Nouveau** — table ordonnée (~20 phases) |
| `Source/RunScheduler.cpp` | Boucle phases → dispatch |
| `Source/MainComponent.cpp` | `runBuilderMlPipelineOnWorker` → délégation |
| `docs/card-contract-v1.md` | Documenter `RunPhaseOrder` invariant |

### RunPhaseOrder (Option B — ordre exact actuel)

```
 1. model_spec_svm              --- SVM ---
 2. model_spec_riemann          --- Riemannian classifier ---
 3. model_spec_filter_bank      --- Filter Bank Extractor ---
 4. model_spec_fbcsp            --- FBCSP classifier spec ---
 5. model_spec_xdawn_spatial    --- xDAWN spatial filter ---
 6. model_spec_xdawn_classifier --- xDAWN classifier spec ---
 7. dl_tensorizer               --- DL tensorizer ---
 8. ml_pipeline_pre             --- Domain Splitter --- … Synthetic Data Injector ---
 9. dl_architecture_eegnet_hdr  --- EEGNet architecture --- (autoencoder, spike, snn, eegnet)
10. dl_architecture_deepconvnet --- DeepConvNet architecture ---
11. dl_architecture_shallowconvnet
12. dl_architecture_eeg_tcnet
13. dl_architecture_eeg_conformer
14. dl_architecture_tsception_gnn --- TSCeption --- (+ GNN sans header)
15. dl_architecture_eeg_transformer
16. ml_pipeline                 --- ML pipeline --- (topo sort DATA/TARGET/MODEL)
17. dl_fit                      --- DL fit / predict ---
18. monitor_topo_psd            --- Topo / PSD monitors ---
19. monitor_fc                  --- FC matrix monitors ---
20. monitor_riemann_manifold
21. monitor_fbcsp_selection
22. monitor_xdawn_erp_plus      --- xDAWN ERP viewer --- (+ graph/recon/latent/domain/synthetic/snn raster/model inspector)
```

*(Noms internes C++ ; en-têtes console préservés byte-for-byte.)*

### Risques

- `repairEegnetDlMlLinks` — appeler aux mêmes points qu'aujourd'hui
- Phases sans nodes — no-op (comportement identique)

### Preuve

1. **Golden diff vide** (bci_pooled_riemann + ml_bandpower)
2. Grep : plus de liste plate 39× `processBuilder*` dans `runBuilderMlPipelineOnWorker`
3. Log temporaire : ordre sections console identique

**Dette** : refactor B→A (12 phases taxonomy) post-canari.

---

## Étape B — Identité runtime manifest-first + B.ports + persistance

**Objectif** : card sans `CardKind` reconnue, câblable, persistée.

### B.1 — Exécution & ordonnancement

| Symbole | Changement |
|---------|------------|
| `BuilderGraphMl::isMlPipelineNode` | manifest `run.phase == ml_pipeline` (+ legacy fallback) |
| `BuilderMlRunner::orderedMlNodeIds` | filtre phase ; deps sur edges ports |
| `BuilderMlRunner::runMlNode` | manifest python → `CardRunner` first ; skip `meta.json` writer (prep D1) |

### B.2 — B.ports (bloquant canari)

| Symbole | Changement |
|---------|------------|
| `canEmitMlDataOut` / `acceptsMlDataInput` / `acceptsMlTargetInput` / … | lire `manifest.ports.*` si manifest résolu |
| `BuilderGraph::toolMlDataLinkBlockedReason` | manifest-first |
| `ConnectionValidator` | brancher en prod (remplace appels directs si existants) |

**Typage v1** : compatibilité `artifacts[].kind` → port (`data_matrix` → DATA IN). Pas de `feature_type`.

### B.3 — Persistance (beta bloquant)

| Fichier | Changement |
|---------|------------|
| Save/load Builder graph (`.sbuilder` / JSON interne) | sérialiser `node.cardId`, `node.paramsJson` |
| `CardGraphSync::ensureNodeCardId` | appeler au load |

### Preuve

1. **Golden diff vide**
2. Fixture canari (sans impl run.py encore) : `orderedMlNodeIds` contient `user.hjorth_extractor`
3. Lien hjorth DATA OUT → Split DATA IN : pas de `linkBlockedReason`
4. Save → reload → `cardId` conservé (test manuel ou script parse `.sbuilder`)
5. Grep fallback :
   ```bash
   rg "cardKind \(node\) != CardKind::none" Source/BuilderGraphMl.cpp  # dans branche else legacy
   rg "manifest.*ports|resolveForNode" Source/BuilderGraphMl.cpp      # chemin principal
   ```

---

## Étape C — Dé-shimmer `label_extractor`

**Objectif** : SDK réel ; bit-identique vs baseline.

### Fichiers

- `Resources/cards/signalstudio/label_extractor/run.py` — SDK only
- `scripts/signalstudio_sdk/artifacts.py` — `write_target_vector`

### Preuve

1. **Golden diff vide** (Riemann golden utilise Label Extractor)
2. `rg "legacy_ml|dispatch_legacy" Resources/cards/signalstudio/label_extractor/` → 0
3. Optionnel : snapshot `artifact_manifest.json` label node

---

## Étape D1 — Unifier writer ML (`card_io.json`)

**Objectif** : un writer effectif pour le chemin ML ; `contract_version` validé Python.

### Fichiers

- `Source/BuilderMlRunner.cpp` — supprimer `meta.json` writer ; pas de re-spawn `ml_pipeline_run.py` si manifest python
- `Source/CardRunner.cpp` — upstream/paths complets
- `scripts/signalstudio_sdk/context.py` — reject si `contract_version != 1`

### Preuve

1. **Golden diff vide**
2. ```bash
   rg 'meta\.json.*replaceWithText' Source/BuilderMlRunner.cpp  # 0
   rg 'writeCardIoJson' Source/                                  # seul writer card_io
   ```
3. Test : `contract_version: 99` → exit 1

**Hors scope D1** : reject chain (`params.json`) — voir D2.

---

## Étape E — Canari `hjorth_extractor`

**Objectif** : critère binaire extensibilité ML.

### Artefacts (sans recompil après ajout)

```
Resources/cards/user/hjorth_extractor/
  card.json
  run.py
```

### Fixture

- `tests/fixtures/builder/canary_hjorth.sbuilder`
- Graphe : `Epoching → hjorth_extractor + Label Extractor → Split → Model Fit (logreg) → Predict`
- Toggle third-party ON

### Preuve

1. Build une fois ; ajouter dossier canari ; **rebuild NON**
2. Run complet OK ; `artifact_manifest.json` kind `data_matrix`, `feature_type: hjorth`
3. Model Fit + Predict summaries OK
4. Log : canari dans `orderedMlNodeIds` avant Split

---

## Étape D2 — Unifier reject/epoching (passe isolée, post-E)

**Objectif** : reject/epoching/DL via `CardRunner` ; `params.json` dérivé ou supprimé.

### Preuve

1. **Golden diff vide** (inclut sections reject/epoching)
2. Grep writers unique
3. Régression reject attribuable uniquement à D2

---

## Hors scope (cette passe)

| Élément | Raison |
|---------|--------|
| Palette User Cards | UX séparée ; fixture suffit pour acceptance |
| WebView GUI / license enforcement | Terrain porteur d'abord |
| Suppression massive `is*ToolNode` | Fallback canvas + legacy |
| Phases Run custom tierces | Décision produit séparée |
| Migration 56 shims → SDK | 1 dogfood (label_extractor) suffit |
| Suppression `ml_pipeline_run.py` | Fallback jusqu'à migration N cards |
| Refactor RunPhaseOrder B→A | Dette post-canari |

---

## Workflow commit / PR (obligatoire)

Pour **chaque** commit ou PR touchant les étapes 0–E :

1. Rebuild si C++ modifié
2. Run golden scenario(s) impactés avec `SIGNALSTUDIO_RUN_GOLDEN_PATH`
3. `python scripts/compare_builder_run_golden.py …` → **exit 0**
4. Coller sortie « OK » ou lien CI dans la description PR
5. Étapes C/D/E : greps de preuve listés ci-dessus

**Ne pas merger** si golden diff non vide, sauf mise à jour golden intentionnelle documentée (changement comportement voulu).

---

## Ordre d'exécution

```
0  Hook golden + capture baseline (GATE)
A0 Générer manifests déficitaires (GATE golden)
A  RunPhaseOrder Option B (GATE golden)
B  Manifest-first + B.ports + persistance (GATE golden + canari wiring)
C  label_extractor SDK (GATE golden)
D1 ML card_io unifié (GATE golden)
E  Canari hjorth (GATE acceptance)
D2 Reject unifié (GATE golden)
```

---

## Dette documentée

- RunPhaseOrder Option B → refactor 12 phases taxonomy
- Palette User Cards
- Migration progressive shims → SDK
- ConnectionValidator sémantique (feature_type, dims) si besoin v2
