# Guide manuel — Stress test Model Library Builder (23 modèles)

Document opérationnel pour tester **vous-même** dans Signal Studio (onglet **BUILDER**) tous les modèles de la **Model Library**. Chaque section décrit : jeu de données EEG, branchement minimal des cartes, paramètres à régler, ordre de Run, résultat attendu et variations à essayer.

---

## 1. Objectif et périmètre

| Élément | Détail |
|---------|--------|
| **Cible** | 23 entrées de la Model Library (`BuilderLibraryModal.cpp`) |
| **Mode** | Tests manuels dans l’UI Builder (pas de script requis) |
| **Succès minimal** | Pipeline Run sans crash, cartes ML/DL en statut OK |
| **Succès fonctionnel** | Monitors alimentés + métrique cohérente (accuracy, loss, MSE, etc.) |
| **Succès exhaustif** | Variations de paramètres + cas limites documentés en fin de guide |

**Deux modes de placement dans la library :**

- **Workflow complet** (16 modèles classifiers / DL) : un clic place un graphe pré-câblé via `MainComponent::placeBuilder*WorkflowFromLibrary()`.
- **Carte isolée** (7 utilitaires ML) : un clic place **une seule carte** — branchement manuel requis.

---

## 2. Prérequis

### 2.1 Backend Python

Avant toute session de test, vérifier l’interpréteur bundlé :

```bash
cd "/Users/constellation/Documents/Signal Studio"
third_party/signalstudio_venv/bin/python scripts/verify_signalstudio_python.py
```

Attendu : `verify_signalstudio_python: OK`.

### 2.2 Jeux de données à télécharger (hors repo)

Créer un dossier local, par ex. `~/SignalStudioTestData/`.

| ID | Paradigme | Fichiers | URL / source |
|----|-----------|----------|--------------|
| **D1-MI** | Motor imagery court | `S001R03.edf` + `S001R03.edf.event`, `S001R04.edf` + sidecar, `S004R04.edf` + sidecar | [PhysioNet EEG Motor Movement](https://physionet.org/content/eegmmidb/1.0.0/) |
| **D2-MI** | Motor imagery long, multi-sujet | `A01T.gdf`, `A02T.gdf`, `A03T.gdf` | [BCI Competition IV 2a](https://www.bbci.de/competition/download/competition_iv/BCICIV_2a_gdf.zip) |
| **D3-ERP** | P300 / oddball | Dataset P300 ou ERP public (ex. BNCI P300, ERP CORE) | [BNCI Horizon](https://bnci-horizon-2020.eu/database/data-sets) ou [ERP CORE](https://osf.io/thsqg/) |
| **D4-REST** | Repos continu | OpenNeuro resting 64 ch (~5–10 min) | ex. ds000101 sur OpenNeuro |

**Aucun EEG n’est inclus dans le dépôt Signal Studio** — ces fichiers doivent être téléchargés localement.

### 2.3 Codes événements et mapping

| Dataset | Class 0 | Class 1 | Notes UI |
|---------|---------|---------|----------|
| D1 PhysioNet R03/R04 | `1` (T1) | `2` (T2) | Importer `.edf` ; le sidecar `.edf.event` est fusionné automatiquement si présent |
| D2 BCI IV 2a | `769` (main gauche) | `770` (main droite) | Dans l’UI Label/Bandpower, utiliser les **noms d’annotation** `769`/`770`. MNE mappe en codes internes 7/8 — si « Auto from file » ne suffit pas, lire les codes dans Events Stem Monitor |
| D3 P300 | target | non-target | Mapper via **EVENT MAPPER** avant Epoching selon votre fichier |
| D4 Repos | codes synthétiques | — | Segmenter en fenêtres fixes ; créer marqueurs via sidecar CSV ou **BEHAVIORAL LINKER** |

### 2.4 Fenêtres d’époques par paradigme

| Paradigme | tmin | tmax | Baseline | Modèles concernés |
|-----------|------|------|----------|-------------------|
| MI PhysioNet (D1) | -0.2 | 0.8 | At create **Off** (Baseline Correction après si besoin) | SVM, Riemann, FBCSP, DL, SNN, GNN |
| MI BCI IV 2a (D2) | 0.0 | 4.0 | idem | FBCSP, DL, Domain Adapt, EEG-TCNet |
| ERP/P300 (D3) | -0.1 | 0.7 | At create **On** (-0.1…0) | xDAWN (réglé auto au placement) |
| Repos segmenté (D4) | 0.0 | 2.0 | Off | Riemann AE, Generative |

---

## 3. Protocole général dans Builder

### 3.0 Carte Dataset (batch — recommandé pour stress test)

Pour traiter **tout un dossier** (ex. `D1-MI/`) en une seule exécution :

1. Importer le dossier dans **Files** (glisser `D1-MI` sur le panneau Files).
2. Glisser la **ligne dossier** `D1-MI` depuis Files vers le **canvas Builder** → carte **Dataset** (badge DATASET, bleu).
3. Câbler la chaîne signal + modèle comme pour un EEG Source unique.
4. Choisir **Processing Mode** sur la carte Dataset :
   - **Per file (Independent)** — un entraînement ML/DL par fichier (SVM, FBCSP, Riemann, xDAWN, stress-test fichier par fichier).
   - **Pooled (Merged Dataset)** — fusion de toutes les epochs puis **un seul** entraînement ML/DL (EEGNet, Transformers, GNN, domain adaptation, autoencodeurs). Harmonisation auto : intersection des canaux, resample à la sfreq la plus basse, crop si longueurs d'epochs différentes.
   - **Mémoire (OOM)** : au-delà d’environ **4 Go** estimés, la fusion passe en mode **streaming** (un fichier à la fois → `pool_epochs_data.f32` sur disque, pas de `concatenate_epochs` monolithique en RAM). Le tensorizer DL écrit `X.npy` par blocs. Pour des dizaines de fichiers lourds (ex. 50 × 200 Mo), privilégier **Per file** ou réduire le dataset ; l’entraînement PyTorch peut encore exiger beaucoup de RAM selon le modèle.
5. **Run** → chaîne signal sur chaque fichier ; ML/DL selon le mode choisi.

Alternative : glisser un dossier OS directement sur le canvas Builder (import + carte Dataset).

La carte affiche : mode de traitement, nombre de fichiers, résumé du dernier batch (OK / fail).

---

### 3.1 Workflow type pour chaque test

1. **Nouveau canvas** (ou supprimer le workflow précédent).
2. Glisser le fichier EEG depuis le panneau **FILES** → nœud **EEG Source**.
3. Construire la **chaîne signal** (section 4).
4. Onglet latéral **BUILDER** → **Model Library** → cliquer le modèle.
5. Vérifier le câblage (ports colorés connectés, pas de « link blocked »).
6. Ajuster les paramètres dans l’inspecteur de chaque carte.
7. **Run** pipeline (ou Run carte par carte si debug).
8. Contrôler monitors + log Builder.
9. Noter le résultat dans la grille de traçabilité (section 10).

### 3.2 Système de ports ML/DL

| Couleur | Rôle | Exemples |
|---------|------|----------|
| Vert IN/OUT | Signal EEG continu | EEG Source → NOTCH → Epoching |
| Cyan DATA | Features / tenseurs | Bandpower OUT → Split DATA IN |
| Magenta TARGET | Labels y | Label OUT → Split TARGET IN |
| Jaune MODEL | Spec / modèle entraîné | SVM MODEL OUT → Fit MODEL IN |
| Orange HISTORY | Courbes d’entraînement | Fit HISTORY OUT → Training History |
| GRAPH / SPIKES | GNN / SNN | Adjacency Builder → Fit ; Spike Encoder → Fit |

**Règle critique :** Split DATA IN doit venir de **X_train** (port 0 du Split), jamais du port test. Scaler DATA IN = port 0 (train) uniquement.

### 3.3 Ordre de test recommandé

1. Utilitaires ML : label → bandpower → split → scaler → fit → predict  
2. ML classique : svm → riemann → fbcsp → xdawn  
3. DL CNN : eegnet → shallowconvnet → deepconvnet → eeg_tcnet  
4. DL attention : eeg_conformer → tsception → eeg_transformer  
5. DL spécialisé : gnn → snn → riemann_ae → domain_adapt → generative  

---

## 4. Chaîne signal commune (à refaire pour chaque dataset)

Construire **une fois par fichier EEG**, en amont de toute carte ML/DL :

```
EEG Source → NOTCH → HIGH PASS → CAR → READ EVENTS → Epoching
```

### Paramètres recommandés

| Carte | Paramètre | Valeur stress-test |
|-------|-----------|-------------------|
| **NOTCH** | Fréquence | 50 Hz (ou 60 Hz selon pays) |
| **NOTCH** | Q | 30 |
| **HIGH PASS** | Cutoff | 0.5 Hz |
| **CAR** | — | défaut |
| **READ EVENTS** | Source | embedded ; Import si sidecar externe |
| **Epoching** | Dup events | Drop |
| **Epoching** | Reject BAD | On |
| **Epoching** | Event ID | all |
| **Epoching** | tmin / tmax | voir tableau section 2.4 |

### QC avant de lancer un modèle

- [ ] **Events Stem Monitor** sur READ EVENTS : stems visibles  
- [ ] Run Epoching → **Epochs Image** : n_epochs > 0 (≥ 20 min ; ≥ 50 pour DL exhaustif)  
- [ ] Log Builder : pas d’erreur Python / `result.json ok: false`  
- [ ] Bandpower et Label : **mêmes codes classe** (sinon époques silencieusement exclues)

---

## 5. Fiches modèle — workflows auto (16 modèles)

Pour chaque modèle : ouvrir Model Library, cliquer la carte. Le graphe pré-câblé est inséré automatiquement. Ajuster Epoching **avant** le premier Run si le dataset diffère du défaut.

---

### 5.1 `svm` — SVM (Support Vector Machine)

| | |
|---|---|
| **Dataset** | D1-MI — `S001R03.edf` |
| **Paradigme** | Motor imagery binaire (T1 vs T2) |

**Graphe auto-placé :**

```
Epoching → Bandpower Extractor ──┐
         → Label Extractor ──────┼→ Train/Test Split → Standard Scaler → Model Fit ← SVM
                                 │                                              ↓
                                 └──────────────────────────────────── Model Predict → CM / ROC / Report / Inspector
```

**Paramètres clés :**

| Carte | Paramètre | Valeur |
|-------|-----------|--------|
| Epoching | tmin / tmax | -0.2 / 0.8 s |
| Bandpower Extractor | Class 0 / Class 1 | `1` / `2` |
| Label Extractor | Class 0 / Class 1 | `1` / `2` |
| Train/Test Split | Test size | 20 % |
| Train/Test Split | Shuffle | On |
| SVM | Kernel | RBF |
| SVM | C | 1.0 |
| SVM | Gamma | scale |
| Neural Net Fit | — | N/A |

**Run :** Run pipeline global (Epoching puis chaîne ML).

**Résultat attendu :**

- Model Fit : statut OK, modèle entraîné visible  
- Confusion Matrix / Classification Report : matrice non vide  
- Accuracy test > 50 % (PhysioNet MI est difficile ; objectif stress = au-dessus du hasard)

**Variations exhaustives :**

- Kernel linear, poly ; C = 0.1, 10  
- Retirer Standard Scaler (dégradation attendue)  
- Inverser Class 0/1 (accuracy ~0 % ou ~100 % → incohérence détectable)  
- Ajouter **Leakage Auditor** en amont de Fit → doit bloquer Fit si échec

---

### 5.2 `riemann` — Riemannian Geometry

| | |
|---|---|
| **Dataset** | D1-MI |
| **Paradigme** | Motor imagery — classification sur variété de covariances |

**Graphe auto :**

```
Epoching → Covariance Estimator + Label → Split → Fit ← Riemannian Classifier → Predict → Manifold Viewer + CM/ROC
```

**Paramètres clés :**

| Carte | Paramètre | Valeur auto / recommandée |
|-------|-----------|---------------------------|
| Covariance Estimator | Méthode | Ledoit-Wolf |
| Riemannian Classifier | Algorithm | Tangent+LR |
| Riemannian Classifier | Metric | Riemann |
| Split | Test size | 20 % |

**Résultat attendu :**

- Manifold Viewer : nuage de points par classe  
- Fit OK ; accuracy > 50 %

**Variations :** MDM ; Tangent+SVM ; Metric Log-Euclidean / Kullback-Leibler.

---

### 5.3 `fbcsp` — FBCSP

| | |
|---|---|
| **Dataset** | D1-MI (court) ou **D2-MI** (fenêtre 0–4 s, meilleur pour FBCSP) |
| **Paradigme** | Motor imagery / SMR |

**Graphe auto :**

```
Epoching → Filter Bank Extractor + Label → Split → Fit ← FBCSP Classifier → Predict → FBCSP Selection Viewer
```

**Paramètres clés :**

| Carte | Paramètre | Valeur |
|-------|-----------|--------|
| Epoching (D2) | tmin / tmax | 0.0 / 4.0 s |
| Label (D2) | Class 0 / 1 | `769` / `770` (ou Auto from file) |
| FBCSP Classifier | M components | 4 |
| FBCSP Classifier | Selection | mibif |
| FBCSP Classifier | K features | 8 |
| FBCSP Classifier | Final classifier | svm |

**Résultat attendu :**

- FBCSP Selection Viewer : composantes spatiales  
- Sur D2 : accuracy ≥ 60–70 % typique après Run complet

**Variations :** M = 1 / 16 ; K = 2 / 64 ; classifier lda / xgboost ; selection anova / lasso.

---

### 5.4 `xdawn` — xDAWN (P300 / ERP)

| | |
|---|---|
| **Dataset** | D3-ERP (P300 / oddball) |
| **Paradigme** | ERP spatial filtering + classification |

**Graphe auto :**

```
Epoching (-0.1…0.7 s auto) → xDAWN Spatial Filter → Epochs Vectorizer + Label → Split → Fit ← xDAWN Classifier → Predict → ERP Viewer
```

**Paramètres clés :**

| Carte | Paramètre | Valeur |
|-------|-----------|--------|
| Epoching | tmin / tmax | **-0.1 / 0.7 s** (réglé au placement) |
| Epoching | At create | On ; baseline -0.1…0 |
| xDAWN Classifier | Type | BLDA |
| Label Extractor | Auto from file | On ; mapper target / non-target |

**Résultat attendu :**

- ERP Viewer : composante ERP rehaussée  
- AUC ROC ≥ 0.65 (dataset P300 propre)

**Variations :** Classifier SVM Linear ; tmax = 0.5 s ; Run sans events → Epoching doit échouer proprement.

---

### 5.5 `riemann_ae` — Riemannian Autoencoder

| | |
|---|---|
| **Dataset** | D1-MI ou D4-REST (segments 2 s) |
| **Paradigme** | Non supervisé — reconstruction MSE |

**Graphe auto :**

```
Epoching → Epochs Tensorizer → Autoencoder Architecture → Neural Net Fit → Neural Net Predict
         → Label (pour Latent Explorer)     ↓
                              Reconstruction Monitor + Latent Space Explorer + Training History
```

**Paramètres clés :**

| Carte | Paramètre | Valeur stress |
|-------|-----------|---------------|
| Autoencoder Architecture | Backbone | cnn |
| Autoencoder Architecture | Latent dim | 32 |
| Autoencoder Architecture | Denoising | Off |
| Neural Net Fit | Batch / Epochs / LR | 16 / 20 / 0.001 |
| Neural Net Fit | AdamW | On |

**Résultat attendu :**

- Training History : loss MSE décroissante  
- Reconstruction Monitor : trace ressemblant à l’entrée  
- Latent Explorer : scatter 2D/ND coloré par labels si Label branché

**Variations :** backbone lstm / transformer ; latent 2 / 128 ; Denoising On ; epochs = 1.

---

### 5.6 `snn` — Spiking Neural Network

| | |
|---|---|
| **Dataset** | D1-MI |
| **Paradigme** | Classification neuromorphique (spikes) |

**Graphe auto :**

```
Epoching → Tensorizer → Spike Encoder → Label → Split → SNN Architecture → Neural Net Fit → Predict → Raster Monitor
```

**Paramètres clés :**

| Carte | Paramètre | Valeur |
|-------|-----------|--------|
| SNN Architecture | Dynamics | LIF |
| SNN Architecture | tau | 10 ms |
| Neural Net Fit | Batch / Epochs | 16 / 30 |

**Résultat attendu :**

- Raster Monitor : spikes visibles  
- Accuracy ≥ 50 %

**Variations :** Izhikevich ; soft reset ; tau 2 / 50 ms.

---

### 5.7 `domain_adapt` — Domain Adaptation

| | |
|---|---|
| **Dataset** | D2-MI — **concaténer A01T + A02T** (carte CONCATENATE) ou deux sessions PhysioNet (S001 + S004) |
| **Paradigme** | Transfer learning cross-sujet / cross-session |

**Graphe auto :**

```
Epoching → Tensorizer → Domain Splitter → Transfer Learning Architecture → Neural Net Fit → Domain Alignment Monitor
                      → Label
```

**Paramètres clés :**

| Carte | Paramètre | Valeur |
|-------|-----------|--------|
| Domain Splitter | Séparation domaines | sujet A vs B (metadata session) |
| Transfer Learning Architecture | Alignment | Adversarial (DANN) — puis tester CORAL, Riemannian Procrustes |
| Neural Net Fit | Batch / Epochs | 16 / 50 |

**Résultat attendu :**

- Fit OK sans erreur ports dual-domain (source + target domain DATA)  
- Domain Alignment Monitor : distributions source/cible visibles

**Variations :** un seul domaine → erreur attendue ; epochs = 5 ; CORAL vs DANN.

---

### 5.8 `generative` — Generative EEG

| | |
|---|---|
| **Dataset** | D1-MI ou D4-REST |
| **Paradigme** | Génération synthétique (WGAN-GP / Diffusion) |

**Graphe auto :**

```
Epoching → Tensorizer → Generative Architecture → Adversarial Fit → Synthetic Injector → Synthetic EEG Inspector
```

**Paramètres clés :**

| Carte | Paramètre | Valeur |
|-------|-----------|--------|
| Generative Architecture | Algorithm | WGAN-GP |
| Generative Architecture | Backbone | CNN 1D |
| Generative Architecture | Latent dim | 64 |
| Generative Architecture | Conditioning | Off |
| Adversarial Fit | Epochs | 20 (smoke) / 50–100 (qualité) |

**Résultat attendu :**

- Training History : losses G/D  
- Synthetic EEG Inspector : traces synthétiques plausibles (spectre comparable au réel)

**Variations :** Diffusion DDPM ; LSTM backbone ; conditioning On (brancher Label).

---

### 5.9 à 5.16 — Modèles DL BCI (8 architectures)

Tous partagent le squelette auto-placé :

```
Epoching → Epochs Tensorizer + Label → Split (20 %) → [Architecture] → Neural Net Fit → Neural Net Predict → monitors
```

**Label Extractor :** Auto from file = **On** (réglé auto dans les workflows DL).

#### Paramètres Neural Net Fit communs

| Mode | Batch | Max Epochs | LR | Scheduler | AdamW |
|------|-------|------------|-----|-----------|-------|
| Smoke | 16 | 5–10 | 0.001 | Off | On |
| Exhaustif | 32 | 50–100 | 0.001 | Cosine | On |

---

#### 5.9 `eegnet`

| | |
|---|---|
| **Dataset** | D1-MI |
| **Monitors auto** | Training History, Evaluation, ROC, Inspector, Topo/PSD ← EEGNet MODEL |

| Carte | Paramètres | Défaut stress |
|-------|------------|---------------|
| EEGNet Architecture | F1 / D / Dropout | 8 / 2 / 0.25 |

**Attendu :** accuracy > 50 % ; Topo Monitor non vide post-fit.

**Variations :** F1 = 4 / 16 ; Dropout 0 / 0.5 ; batch = 4.

---

#### 5.10 `deepconvnet`

| **Dataset** | D1-MI |

| Paramètres arch | Temporal kernel, First filters, Deep blocks, Activation=elu, Pooling=max |

**Attendu :** loss ↓ ; accuracy > 50 %.

**Variations :** avg pooling ; blocks 1 / 4.

---

#### 5.11 `shallowconvnet`

| **Dataset** | D1-MI |

| Paramètres arch | Temporal kernel, N filters, Pool window, Dropout |

**Attendu :** comparable EEGNet sur MI court.

**Variations :** pool window 25 / 75 ms.

---

#### 5.12 `eeg_tcnet`

| **Dataset** | **D2-MI** (fenêtre 0–4 s obligatoire — fenêtre PhysioNet courte trop petite pour TCN profond) |

| Paramètres arch | Spatial filters, TCN kernel, TCN blocks, Dilation ×2, Causal Off |

**Attendu :** Fit + Predict OK sur D2 ; sur D1 court, échec ou sortie temporelle dégénérée possible.

**Variations :** Causal On ; blocks 1 / 8.

---

#### 5.13 `eeg_conformer`

| **Dataset** | D1-MI |

| Paramètres arch | Temporal kernel, Spatial filters, Embed dim, Heads, Layers, Pool kernel/stride |

**Attendu :** accuracy > 50 %.

**Variations :** heads 1 / 8 ; layers 1 / 6.

---

#### 5.14 `tsception`

| **Dataset** | D1-MI (doc : aussi émotion ; D1 suffit pour stress) |

| Paramètres arch | Temporal filters, Asymmetric kernels, Global kernels, Dropout |

**Variations :** dropout 0 / 0.5.

---

#### 5.15 `eeg_transformer`

| **Dataset** | D1-MI |

**Réglages auto au placement :**

| Carte | Paramètre | Valeur auto |
|-------|-----------|-------------|
| Epochs Tensorizer | Mode | **Tokens** |
| Epochs Tensorizer | Patch size | 50 ms |
| Epochs Tensorizer | Overlap | 25 % |
| Epochs Tensorizer | Positional encoding | On |
| Neural Net Fit | Batch / Epochs / LR | 32 / 150 / 3e-4 |
| Neural Net Fit | Scheduler / AdamW | Cosine / On |
| FC Matrix monitor | layer / head | -1 / 0 |

**Attendu :** FC Matrix heatmap ; accuracy > 50 %.

**Variations :** patch 25 / 100 ms ; epochs = 10 ; positional encoding Off.

---

#### 5.16 `gnn` — Graph Neural Network

| **Dataset** | D1-MI |

**Graphe auto :**

```
Graph Adjacency Builder → Tensorizer + Label → Split → GNN Architecture → Fit → Predict → Graph Structure Viewer
```

| Carte | Paramètres | Valeur |
|-------|-----------|--------|
| Graph Adjacency Builder | Edge method | correlation (ou physical distance) |
| Graph Adjacency Builder | Sparsity | 20 % |
| GNN Architecture | Layer type | GCN |
| GNN Architecture | Hidden layers | 2 |
| GNN Architecture | Pooling | mean |

**Attendu :**

- Graph Structure Viewer : matrice d’adjacence  
- Fit reçoit **GRAPH IN** + DATA IN + TARGET IN  
- Predict : vérifier statut (branche GNN predict en évolution)

**Variations :** sparsity 5 / 50 % ; GAT / GraphSAGE ; Drop Channels (< 8 canaux) → mismatch attendu.

---

## 6. Cartes utilitaires ML (7 — placement carte seule)

Ces entrées de la library placent **une seule carte**. Utiliser le pipeline hôte minimal :

```
[Chaîne signal §4] → Epoching
Epoching ──→ Bandpower ──→ Split ←── Label
                              ↓
                           Scaler → Fit ← SVM → Predict
```

Remplacer ou insérer la carte testée selon le tableau.

| modelId | Rôle | Branchement minimal | Params | Résultat attendu | Cas limite |
|---------|------|---------------------|--------|------------------|------------|
| `bandpower_extractor` | Features | Epoching → Bandpower | Class 0/1 = codes dataset | DATA OUT alimenté ; n_samples > 0 | codes `99`/`100` → 0 époque |
| `epochs_vectorizer` | Features brutes | Epoching → Vectorizer | fenêtre **courte** (-0.1…0.7 s) | matrice haute dimension | fenêtre 4 s → warning / risque OOM |
| `label_extractor` | Cibles y | Epoching → Label | Auto from file ou codes manuels | TARGET OUT binaire | 3 classes sans cutoff → erreur |
| `standard_scaler` | Normalisation | Split port 0 → Scaler | fit train only | X scaled train + test | DATA IN = port test → **link blocked** |
| `train_test_split` | Partition | Bandpower + Label → Split | test=20 %, shuffle=On | 4 ports X_tr/X_te/y_tr/y_te | test=50 % ; n < 5 → stratify fail |
| `model_fit` | Entraînement | MODEL←SVM, DATA←Scaler, TARGET←Split | — | modèle entraîné | Leakage Auditor fail → block |
| `model_predict` | Inférence | MODEL←Fit, DATA←Scaler port 1 | — | PRED length = n_test | modèle non entraîné → erreur |

---

## 7. Cas limites transversaux (à tester manuellement)

| # | Modèle pilote | Action dans Builder | Résultat attendu |
|---|---------------|---------------------|------------------|
| 1 | svm | Placer workflow **sans** EEG Source | Status : « Place an EEG file » |
| 2 | eegnet | Omettre READ EVENTS | Epoching fail — message explicite |
| 3 | xdawn | Event ID = code inexistant | 0 epochs ; ML fail propre |
| 4 | bandpower + label | Class 0 = `99` (invalide) | 0 samples / erreur labels |
| 5 | standard_scaler | Tenter DATA IN depuis port test Split | Connexion **bloquée** (UI) |
| 6 | eeg_transformer | Batch=128, Epochs=500 | OOM ou freeze (stress machine) |
| 7 | fbcsp | Bypass Model Fit → Run Predict | Predict fail « no trained model » |
| 8 | svm | Scaler retiré, Run Fit | Dégradation ou warning leakage |

---

## 8. Checklist par Run (à cocher)

- [ ] EEG Source lié au bon fichier (D1 / D2 / D3 / D4)  
- [ ] READ EVENTS Run OK — Events Stem Monitor OK  
- [ ] Epoching : n_epochs ≥ 20 (smoke) ; ≥ 50 (DL exhaustif)  
- [ ] Ports ML/DL connectés — pas de « link blocked »  
- [ ] Run pipeline — pas de traceback dans log Builder  
- [ ] Cartes ML/DL : statut OK post-Run  
- [ ] Monitor principal alimenté (CM, Training History, ERP Viewer, etc.)  
- [ ] Métrique notée (accuracy / AUC / loss / MSE)

---

## 9. Critères de succès globaux

| Niveau | Critère |
|--------|---------|
| **Smoke** | 23/23 modèles : placement + Run sans crash |
| **Fonctionnel** | 23/23 : statut OK + monitor principal visible |
| **Exhaustif** | 16 workflows × ≥ 3 variations + 7 utilitaires × cas limites + 8 cas transversaux |

**Seuils performance (indicatifs, non bloquants pour stress infra) :**

- Classifiers MI binaires : accuracy test > 50 %  
- xDAWN P300 : AUC > 0.6  
- DL : loss finale < loss initiale  
- AE / Generative : loss ↓ sur 20+ epochs ou reconstruction visuelle plausible  

---

## 10. Grille de traçabilité (à remplir à la main)

Copier ce bloc pour **chaque** test :

```
Model: [modelId]
Dataset: [D1/D2/D3/D4 + nom fichier]
Date:
Signal chain: OK / FAIL
Epoching n_epochs:
Params modifiés: [...]
Run: OK / FAIL
Monitor principal: OK / FAIL / N/A
Accuracy / AUC / Loss / MSE: [...]
Variations testées: [...]
Edge cases: [...]
Notes / bugs: [...]
```

---

## 11. Pièges connus et astuces

| Sujet | Détail |
|-------|--------|
| **PhysioNet events** | Toujours garder le `.edf.event` à côté du `.edf` ; vérifier fusion dans Events Stem Monitor |
| **BCI IV 2a codes** | Annotations `769`/`770` ≠ codes entiers dans le tableau events MNE ; préférer **Auto from file** sur Label Extractor |
| **Bandpower vs Label** | Class 0/1 **identiques** sur les deux cartes — sinon époques exclues silencieusement |
| **Epochs Vectorizer** | Uniquement fenêtres **courtes** ; éviter sur MI 4 s (milliers de features) |
| **EEG-TCNet** | Préférer D2 fenêtre longue ; D1 court (-0.2…0.8 s) peut échouer |
| **Domain Adapt** | Nécessite vraiment **deux domaines** (concat 2 sujets ou 2 sessions) |
| **GNN Predict** | Vérifier branchement GRAPH + comportement Predict après Fit |
| **Run global** | Un Run pipeline exécute Epoching puis `ml_pipeline_run.py` / `dl_pipeline_run.py` dans l’ordre topologique |

---

## 12. Références code (pour aller plus loin)

| Rôle | Fichier |
|------|---------|
| Catalogue 23 modèles | `Source/BuilderLibraryModal.cpp` |
| Placement workflows auto | `Source/MainComponent.cpp` (~11274–15050) |
| Règles ports ML | `Source/BuilderGraphMl.cpp` |
| Règles ports DL | `Source/BuilderGraphDl.cpp` |
| Guides cartes | `Resources/BuilderCardGuides/*.md` |
| Backend ML | `scripts/ml_pipeline_run.py` |
| Backend DL | `scripts/dl_pipeline_run.py` |

---

## Annexe A — Liste des 23 entrées Model Library

| # | modelId | Badge | Placement |
|---|---------|-------|-----------|
| 1 | svm | CLASS | Workflow auto |
| 2 | riemann | CLASS | Workflow auto |
| 3 | fbcsp | CLASS | Workflow auto |
| 4 | xdawn | CLASS | Workflow auto |
| 5 | riemann_ae | DL | Workflow auto |
| 6 | snn | DL | Workflow auto |
| 7 | domain_adapt | DL | Workflow auto |
| 8 | generative | DL | Workflow auto |
| 9 | eegnet | DL | Workflow auto |
| 10 | deepconvnet | DL | Workflow auto |
| 11 | shallowconvnet | DL | Workflow auto |
| 12 | eeg_tcnet | DL | Workflow auto |
| 13 | eeg_conformer | DL | Workflow auto |
| 14 | tsception | DL | Workflow auto |
| 15 | eeg_transformer | DL | Workflow auto |
| 16 | gnn | DL | Workflow auto |
| 17 | bandpower_extractor | FEAT | Carte seule |
| 18 | epochs_vectorizer | DATA | Carte seule |
| 19 | label_extractor | TARGET | Carte seule |
| 20 | standard_scaler | FEAT | Carte seule |
| 21 | train_test_split | SPLIT | Carte seule |
| 22 | model_fit | TRAIN | Carte seule |
| 23 | model_predict | INFER | Carte seule |

---

## Annexe B — Schéma global (mermaid)

```mermaid
flowchart LR
  subgraph signalChain [Chaîne signal]
    EEG[EEG Source] --> NOTCH[NOTCH]
    NOTCH --> HP[HIGH PASS]
    HP --> CAR[CAR]
    CAR --> RE[READ EVENTS]
    RE --> EP[EPOCHING]
  end
  subgraph mlFlow [Branche ML/DL]
    EP --> FEAT[Feature ou Tensorizer]
    EP --> LAB[Label Extractor]
    FEAT --> SPLIT[Train/Test Split]
    LAB --> SPLIT
    ARCH[Architecture] --> FIT[Fit]
    SPLIT --> FIT
    FIT --> PRED[Predict]
    PRED --> MON[Monitors]
  end
```

---

*Document généré pour tests manuels Builder — Signal Studio Model Library stress test.*
