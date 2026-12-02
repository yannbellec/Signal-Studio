# Scientific credibility

Nine pages and one CI workflow. Everything factual on them is generated
from `docs/_data/*.json`; nothing is retyped, because a claim you retype
is a claim that drifts.

## Pages

| Path | What it carries |
|---|---|
| `/validation/` | Every C++ against MNE-Python comparison, every other automated test, and the two PDF reports. Green or red. |
| `/benchmarks/` | Execution time per card and engine, measured during the validation run |
| `/formats/` | What is read and written, and what is not |
| `/datasets/` | Three real public datasets, downloaded from their archive, each the input to a recipe |
| `/roadmap/` | In progress, next, considering, shipped. Plus how to propose |
| `/changelog/` | Live from GitHub, with the semver step and breaking changes lifted out |
| `/cite/` | BibTeX, RIS, APA, CITATION.cff, and a worked methods paragraph |
| `/publications/` | Fed from forum threads titled `publication:` |
| `/api/validation.json` | The raw dashboard data, so anyone can check the table |

Rebuild with `python3 tools/build_science.py` and
`python3 tools/build_changelog.py`.

## The validation dashboard

Every number on `/validation/`, on `/benchmarks/` and in the small table of
the home page comes from the reports of the application's own harness. Nothing
is typed.

The harness is compiled into the application (`Source/Tools/EngineParity.cpp`
in the application repository) and runs with `--engine-parity`. For each case it
runs one card twice with the same settings on the same data, once with the C++
engine and once with the MNE-Python engine bundled in the application, and
compares the outputs on every channel and sample, leaving out 2 s at each edge.
It covers the cards that have both engines: high pass, low pass, band pass,
notch, Band B1, Poly Band Pass, CAR, linked mastoids and CSD, 23 cases per
recording.

Two recordings are used: the PhysioNet EEG Motor Movement/Imagery recording
S001R01 (64 channels, 160 Hz, exported by `tools/validation/export_recording.py`
with MNE's own reader, no resampling, no filtering), and a simulated 21 channel
cap generated inside the application with a fixed seed.

Tolerances: 1e-4 relative difference when both engines compute the same
arithmetic (only single against double precision can differ), 2e-2 for FIR
filters, whose kernels are designed from the same specification and may differ
by a tap.

Every other automated test of the application (C++ self checks, Catch2,
Vitest) is run by `tools/validation/run_test_suite.py`, and its result is listed
on the same page, failures and tests that cannot run unattended included.

Two open access PDF reports are written by `tools/validation/make_reports.py`
and published in `validation/reports/`.

Update everything:

```bash
# in the application repository, after a build
python -I tools/validation/export_recording.py --recording eegbci --out rec/eegbci_s001r01
"Signal Studio" --engine-parity out/recording --input rec/eegbci_s001r01.json
"Signal Studio" --engine-parity out/simulated
python3 tools/validation/run_test_suite.py --build build --out out/test_suite.json
python3 tools/validation/make_reports.py --parity out/recording out/simulated --suite out/test_suite.json --out reports/

# in this repository
python3 tools/import_engine_parity.py out/recording/engine_parity.json out/simulated/engine_parity.json --suite out/test_suite.json
cp reports/*.pdf validation/reports/
python3 tools/build_science.py
```

## Benchmarks

The wall time of each card in each engine, measured during the same harness
run, on the machine named on the page. The MNE time includes starting the
bundled Python process for that card. No illustrative numbers.

## Formats

Twelve formats with five support levels, read and write stated
separately, each with its real limitation. Natus is marked partial and
says which annotation blocks are skipped. CSV is marked partial and says
why: nothing in the file carries the sampling rate.

Listing what is *not* supported, with NWB and Micromed as planned, costs
nothing and is the part a clinical reader checks first.

## Example datasets

Three real, openly licensed datasets, each downloaded from the archive that
publishes it (PhysioNet, OpenNeuro), never from us. Channel count, sampling
rate, file size, DOI and licence are read from the archive's own metadata.

## Reproducibility on workflows

A workflow entry now shows the exact card versions it ran with, in a
Reproducibility block, each linking to its marketplace page. Installing
them reproduces the analysis rather than an approximation of it.

## Citation

Four formats with tabs, downloadable `.bib` and `.ris`, and a
`CITATION.cff` at the repository root that GitHub reads to offer a
citation button.

The methods paragraph is written out as an example, ending with a
sentence pointing at the public validation dashboard. That sentence is
the one that lets a reviewer check a claim instead of taking it on
trust.

No DOI yet. The page says so, and points at roadmap item R-006 for
Zenodo archiving.

## Roadmap

Four columns, fourteen items, each with an identifier and an area.
Deliberately no dates: on a small project a date is a promise made
with information nobody has, and the page says that.

The proposal section asks for the problem rather than the feature, what
you do today instead, and what you can contribute. A request that comes
with a test file moves faster than one that does not, and saying so
saves everyone time.

## Changelog

Semver step derived by comparing each release to the one before it.
Lines starting with `BREAKING:` are lifted out of the notes into their
own box, because a breaking change buried in a bullet list is a breaking
change nobody read.

The compatibility promise is stated: from 1.0, a pipeline saved on any
1.x opens on any later 1.x. Before 1.0 it does not hold, and the page
says that too.

## What still needs doing

1. **Run the harness in CI** in the application repository, so that the
   reports are refreshed on every release rather than by hand.
2. **Extend the harness** to the cards that have no MNE engine yet
   (epoching, rejection, time frequency, statistics), each against an
   independent reference.
