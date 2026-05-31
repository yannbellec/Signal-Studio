# BUILDER Run golden — capture & replay

Developer-first non-regression guard for full BUILDER Runs during the declarative cards
migration. CI runs the compare step only when `SIGNALSTUDIO_GOLDEN_DATA_ROOT` is set.

**Gate rule:** Steps A0–E do **not** start until baseline golden is captured, validated, and
committed. A0 in particular must not land before golden — new manifests can shift scheduler
phases with no way to detect the drift if golden was captured on an already-modified tree.

Drafting missing `card.json` files on a non-merged branch (without loading them) is fine.
**Committing** anything that touches Run behavior waits for golden.

## Prerequisites

- Built Signal Studio app (Release or Debug) with Étape 0 hook (`BuilderRunGolden`)
- Python 3.11+ with project `requirements.txt`
- PhysioNet D1-MI files (or your usual pooled BCI dataset)
- `SIGNALSTUDIO_GOLDEN_DATA_ROOT` pointing at the dataset folder
- **Third-party cards toggle OFF** during capture (legacy-only reference)

## Scenarios (both required)

| Golden file | Role |
|-------------|------|
| `tests/golden/builder/bci_pooled_riemann.console.txt` | Full path incl. `model_spec` (Riemann) |
| `tests/golden/builder/ml_bandpower.console.txt` | `ml_pipeline` only — isolates canary path |

Golden 2 is **not** optional: Riemann golden alone would not catch regressions on pure
`ml_pipeline` (bandpower → Split → Fit).

---

## Capture validation checklist (before commit)

Run this for **each** scenario. A baseline that fails these checks is worse than no baseline.

### 1. HEAD-vs-HEAD stability (most important)

On unchanged HEAD, run the **same** scenario twice, dump both times, compare:

```bash
export SIGNALSTUDIO_RUN_GOLDEN_PATH="/tmp/run1.txt"
# Run #1 in app → wait for === Run finished ===

export SIGNALSTUDIO_RUN_GOLDEN_PATH="/tmp/run2.txt"
# Run #2 in app (no code/data/graph changes)

python scripts/validate_golden_stability.py /tmp/run1.txt /tmp/run2.txt
# → exit 0 required before committing golden
```

If this fails, the Run or normalization is non-deterministic (dict order, timing, unstable
floats). Fix before freezing golden — otherwise non-regression proof is impossible.

### 2. Normalization grain (human review)

Normalize one dump and read the output:

```bash
python scripts/normalize_builder_run_console.py /tmp/run1.txt /tmp/review.txt
less /tmp/review.txt
```

**Must remain** (semantic signal):

- Section headers (`--- SVM ---`, `--- ML pipeline ---`, …)
- Card lines `[phase] Title` with `OK:` / `ERROR:` / `WARNING:`
- Counters: `n_samples`, `n_features`, class summaries
- Order of sections and cards

**Must be removed** (cosmetic noise):

- Absolute paths, PIDs, durations, run timestamps
- Machine-specific log paths

**Must not be stripped** (regression signal):

- Numeric counters and summaries (e.g. future canary `n_features = n_channels × 3`)
- Error/warning text content

Under-normalization → golden breaks every run for cosmetic reasons.  
Over-normalization → golden misses real calculation regressions.

### 3. Both scenarios captured

Commit only after both Riemann and bandpower pass stability + review.

### 4. Third-party OFF

Confirm Settings: third-party cards disabled. Baseline = pure legacy, no user cards loaded.

---

## Capture procedure

1. Open the scenario graph in BUILDER (fixture `.sbuilder` once added to repo).
2. Third-party toggle **OFF**.
3. Run with dump enabled:

```bash
export SIGNALSTUDIO_RUN_GOLDEN_PATH="/tmp/builder_run_raw.txt"
# Launch Signal Studio from the same shell so the env var is visible to the app.
open build/SignalStudio.app   # or your local build path
```

4. Press **Run**; wait for `=== Run finished ===`.
5. Validate stability (double-run) and review normalization (see above).
6. Store golden:

```bash
python scripts/capture_builder_run_golden.py /tmp/builder_run_raw.txt \
  tests/golden/builder/bci_pooled_riemann.console.txt
```

7. Repeat for bandpower → `tests/golden/builder/ml_bandpower.console.txt`.
8. Commit both `.console.txt` files.

## Replay (every commit / PR in this migration)

```bash
export SIGNALSTUDIO_RUN_GOLDEN_PATH="/tmp/builder_run_raw.txt"
# Run scenario in app

python scripts/compare_builder_run_golden.py \
  tests/golden/builder/bci_pooled_riemann.console.txt \
  /tmp/builder_run_raw.txt

# Or both:
./scripts/run_builder_golden_suite.sh /tmp/builder_run_raw.txt
```

Exit code `0` = diff empty.

## Signal that baseline is healthy → A0 may start

- [ ] Both golden files committed
- [ ] `validate_golden_stability.py` exit 0 (double-capture) per scenario
- [ ] Normalized files reviewed (semantic content preserved)
- [ ] Re-run compare vs golden → exit 0
- [ ] Third-party was OFF during capture

Paste a normalized `.console.txt` for review before commit if normalization grain is uncertain.

## Normalization rules

Implemented in `scripts/normalize_builder_run_console.py`:

- Run header timestamp → `<TIMESTAMP>`
- Absolute paths → `<ABS_PATH>`
- `builder_reject/rec_N`, `ml_node_ID`, `dl_node_ID` → placeholders
- Line endings unified; trailing blank lines trimmed
- **Not** normalized: `n_samples`, `n_features`, OK/ERROR text, section order

## CI

The `builder-golden` job in `.github/workflows/ci.yml` is **skipped** when
`SIGNALSTUDIO_GOLDEN_DATA_ROOT` is not configured. Local golden gate applies to every
migration commit regardless.

## Hook (C++)

When `SIGNALSTUDIO_RUN_GOLDEN_PATH` is set, `MainComponent::finishBuilderPipelineRun`
writes raw `builderConsoleText_` to that path via `BuilderRunGolden::dumpConsoleIfRequested`.
No Run semantics are changed.
