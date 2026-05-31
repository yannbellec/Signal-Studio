# BUILDER UI locale policy

All user-visible strings for the BUILDER feature must follow these rules:

1. **Language: English only** - status bar, card labels, panel titles, tooltips, popup menus, empty states, `.sbuilder` `displayName` / `description`, and README snippets under `BuilderTools/`.

2. **Source encoding: ASCII in `.cpp` / `.h`** - use plain string literals (`"Cutoff (fc)"`). Do not embed accented letters or symbols (e.g. `e` with acute, `phi`, `Delta`, em dash) in source files. Use `...` not ellipsis, `-` not em dash. This avoids mojibake when the compiler narrow charset is not UTF-8.

3. **No `SignalStudioUtf8` in BUILDER modules** - BUILDER code should not depend on `Utf8Literal.h` for UI text; English ASCII literals are sufficient.

4. **Tool files on disk** - prefer ASCII filenames (e.g. `high-pass.sbuilder`). Default numbered layout under `BuilderTools/`:
   - `01_Data_&_Events/` - read events, mapper, latency shifter, behavioral linker, concatenate
   - `02_Preprocessing/1_Temporal_Filters/` - notch, high/low/band/poly band pass
   - `02_Preprocessing/2_Spatial_Filters/` - CAR, CSD, drop channels, manual interpolation
   - `02_Preprocessing/3_Artifacts/` - resample, ICA
   - `03_Epoching_&_Rejection/` - epoching, baseline, MNE threshold, autoreject
   - `04_Analysis_Features/` - ERP, spectral, source, connectivity subfolders
   - `05_Statistics/` - cluster permutation, basic stats (t-test)
   - `06_Export/` - export data
   - `07_Viewers/` - `1_Realtime_&_Raw`, `2_Quality_Control`, `3_Results_2D`, `4_Results_3D`
   - All cards: bottom **view** OUT port; link monitors after Run
   Legacy folders (`filters/`, `Events/`, `reject/`, `viewers/`, `Traitement Spatial/`, etc.) are migrated on library refresh. Cards panel shows the numbered tree.

5. **Builtin IDs stay technical** - e.g. `HIGH PASS`, `LOW PASS`, `BAND PASS`, `POLY BAND PASS`, `NOTCH`, `CAR`, `CSD`, `MONITOR` (visual-only, not in `SignalProcessor` pipeline). Only **display** strings are English.

6. **Status prefix** - use `BUILDER - ` (ASCII hyphen), not Unicode em dash. Prefer `BuilderStrings::statusPrefix()` for new code.

## Modules in scope (keep in sync)

| Area | Files |
|------|--------|
| Policy + shared strings | `Builder/BUILDER_UI_LOCALE.md`, `BuilderStrings.h` |
| Graph / params | `BuilderGraph.h`, `BuilderGraph.cpp` |
| Card paint | `BuilderPipelinePaint.cpp` |
| Input / status | `BuilderCanvas.cpp`, `BuilderCanvas.h` |
| Tools on disk | `BuilderToolLibrary.cpp`, `BuilderToolLibrary.h` |
| Inspector | `BuilderNodeInfoPanel.cpp`, `BuilderNodeInfoPanel.h`, `BuilderCardGuide.*`, `BuilderMarkdownRenderer.*`, `Resources/BuilderCardGuides/*.md` |
| Left chrome | `BuilderSideRail.*`, `BuilderSidePanel.*`, `BuilderNodesPanel.*`, `BuilderFilesPanel.*`, `BuilderFilesLibrary.*` |
| Selection bar | `BuilderNodeSelectionBar.*` |
| Run control | `BuilderRunButton.*` |
| Host wiring | `MainComponent.cpp` (BUILDER status strings only) |
| Behavioral linker | `Tools/BehavioralLinker.*`, `BuilderGraphBehavioralLinker.*` - comma/pipe alias split; NOT mode meta at A only |

When adding a panel, card parameter, or status message: English ASCII literal, update `BuilderGraph::paramsForNode` and paint labels together, and add a line here if the file is new.
