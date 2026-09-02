# Scientific credibility

Nine pages and one CI workflow. Everything factual on them is generated
from `docs/_data/*.json`; nothing is retyped, because a claim you retype
is a claim that drifts.

## Pages

| Path | What it carries |
|---|---|
| `/validation/` | Every card, its reference, its agreement, when it last ran. Green or red. |
| `/benchmarks/` | Execution time per card, per montage size, plus whole pipelines |
| `/formats/` | What is read and written, and what is not |
| `/datasets/` | Four downloadable recordings, each the input to a recipe |
| `/roadmap/` | In progress, next, considering, shipped. Plus how to propose |
| `/changelog/` | Live from GitHub, with the semver step and breaking changes lifted out |
| `/cite/` | BibTeX, RIS, APA, CITATION.cff, and a worked methods paragraph |
| `/publications/` | Fed from forum threads titled `publication:` |
| `/api/validation.json` | The raw dashboard data, so anyone can check the table |

Rebuild with `python3 tools/build_science.py` and
`python3 tools/build_changelog.py`.

## The validation dashboard

Twelve cards, each compared against an independent implementation on a
real recording. The table shows the reference **and its version**, the
dataset with a link where it is public, the channel count, the metric,
the tolerance and the timestamp.

Tolerances differ per card on purpose. Re-referencing is arithmetic and
should agree to floating-point noise, so 1e-6. A FIR filter depends on
how the transition band resolves, so a correlation of 0.99 is the honest
target rather than exact equality. Stating one tolerance for everything
would be tidier and less true.

The page also says plainly what the dashboard **does not** tell you:
that the arithmetic being right says nothing about whether the card is
the right choice for your data, and that community cards are reviewed
but not run through the harness.

### The CI workflow

`.github/workflows/validation.yml` runs the harness, rebuilds the page,
commits it, and **fails the run** if any card disagrees. Weekly as well
as on demand, because the reference libraries move too: a card that
passed can start failing without anything of ours changing.

That last point is why this is in CI rather than a page someone updates.
A dashboard that only refreshes when somebody remembers is a claim, not
a check.

## Benchmarks

Four montages from 32-channel EEG to 144-contact iEEG. Per card and per
pipeline, median of five runs, wall clock, machine stated. Presented as
ratios to reason with rather than promises about anyone's hardware.

The page explains the scaling: almost everything is linear in channels
times samples, except time-frequency, where the output is trials times
channels times frequencies times samples. Reducing frequency bins buys
back more than anything else.

## Formats

Twelve formats with five support levels, read and write stated
separately, each with its real limitation. Natus is marked partial and
says which annotation blocks are skipped. CSV is marked partial and says
why: nothing in the file carries the sampling rate.

Listing what is *not* supported, with NWB and Micromed as planned, costs
nothing and is the part a clinical reader checks first.

## Example datasets

Four recordings, 18 to 420 MB, each openly licensed and each the input
to a cookbook recipe. The resting-state one contains line noise on
purpose so the notch recipe has something to remove; the oddball one has
drift and genuinely bad trials.

**Before publishing these, you need to actually place the files** at
`/api/files/datasets/<id>.zip` in R2, and confirm the licences allow
redistribution. The pages are ready; the archives are not uploaded.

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
Deliberately no dates: on a one-person project a date is a promise made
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

## What still needs you

1. **Upload the example datasets** to R2 and confirm their licences.
2. **Confirm the validation figures** against a current harness run. The
   ones on the page came from your records; they should be regenerated
   before anyone cites them.
3. **Wire the CI workflow** in the application repository, where
   `tools/gt.py` actually lives.
4. **The benchmark numbers are illustrative.** Run them on your machine
   and replace `docs/_data/benchmarks.json` before publishing.
