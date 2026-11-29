# The documentation system

Everything under `docs/` except `_data/` and `_source.html` is
**generated**. Delete it and rebuild:

```bash
python3 tools/build_docs.py
```

138 pages, 110 search entries, both languages.

## What is generated from data, not written by hand

| Source | Produces |
|---|---|
| `docs/_data/cards.json` | the card reference index, plus one page per card |
| `docs/_data/errors.json` | the error index, plus one page per code |
| `docs/_data/glossary.json` | the glossary page, and the hover definitions everywhere |

A card page carries its ports, every parameter with its type, default,
unit and meaning, its validation figures, and the manifest itself. None
of it is retyped, so the page cannot drift from what the application
loads. Add a card to the JSON, rebuild, and its page exists.

## Full-text search

`assets/search-index.json` is built at generation time: title, group,
language and the first 1400 characters of each page. 64 KB, fetched
once on first keystroke.

Scoring favours a title match over a body match, and an entry is
dropped unless every search word appears somewhere in it. Arrow keys
move through results, Enter opens, Escape clears, and **Ctrl/Cmd + K**
focuses the field from anywhere on the page.

The rail filter still works alongside it: typing narrows the tree and
shows ranked results at the same time.

## Error codes

The application shows `SS-E042`; the user lands on
`/docs/errors/SS-E042/` and reads what it means, why it happens, and
what to do. Sixteen codes, each with a severity.

Wire this in the application by making the code in the error message a
link to `https://eeg.studio/docs/errors/<code>/`.

## Bilingual

English at `/docs/…`, French at `/docs/fr/…`. The language selector
swaps the prefix and keeps you on the same page. `<html lang>` is set
per page, so screen readers and translation tools behave.

Hand-written sections are currently English in both trees; the titles,
the navigation and the generated pages are translated. Translating the
prose is a matter of filling the French side of `HAND_WRITTEN` in the
generator.

## Versioned

The selector offers 0.9 and 1.0. Only 0.9 is published: choosing 1.0
says so and stays. The plumbing exists so that archiving a version
later is a build-time concern, not a redesign.

## Tutorials

`/docs/first-pipeline/` is eight guided steps. Each has a Done button;
progress is kept in `localStorage` and survives leaving the page. A
progress bar sits above the steps, with a reset.

Add one by wrapping steps in `<div data-tutorial="id">` with
`<div class="tut-step" data-step="n">` inside. The script does the
rest.

## Cookbook

Four recipes, each stated as a problem, then the pipeline, then what to
watch. The last part is the one that matters: it says why the order of
two cards changes the result, which is the kind of thing that is
learned painfully otherwise.

## Copy buttons

Every code block gets one, added at runtime rather than baked into the
markup. Appears on hover, confirms for a second and a half.

## Edit on GitHub

Each page footer links to the right source: `_data/` for generated
pages, `_source.html` for hand-written ones.

## PDF export

Print stylesheet in `docs.css`. The rail, the table of contents, the
navigation, the footer and the comment thread are hidden; code blocks
turn light; internal links print their full address; tables and
headings avoid page breaks. The button is in the footer of every page
and at the bottom of the table of contents.

## Glossary on hover

23 terms. The **first** occurrence of each term on a page gets a dotted
underline; hovering shows the definition. First occurrence only, on
purpose: marking every one turns a page into a minefield. The
definitions load once from `assets/glossary.json`.

## Migration guides

`/docs/migration/` states the compatibility policy: within a major
version, parameters may be added, never removed or renamed. A card that
must change incompatibly gets a new identifier, and the old one is
deprecated with a link to its replacement.

## Keyboard shortcuts

`/docs/shortcuts/`, five groups, rendered with `<kbd>`. **These are
documented, not verified against the application.** Check them against
the real menu accelerators before anyone relies on them.

## Adding a page

Add a tuple to `TREE` in `tools/build_docs.py`: slug, English title,
French title, and the source id if the content comes from
`_source.html`. If it is new prose, add it to `HAND_WRITTEN` instead.
Rebuild.

## The app pages (plain words)

The docs follow the app: Getting started, Your data, The Builder, Cards (one page per
family plus one page per card), Plots, Workflows and papers, Models, AI, Create your own,
Settings, Help. They are written in simple English for people who never processed EEG.

| File | What it holds |
|---|---|
| `tools/docs_app_cards.py` | every card of the public edition: what it does, when to use it, its settings with the labels the app shows |
| `tools/docs_app_pages.py`, `tools/docs_app_pages2.py` | the hand-written pages |
| `tools/docs_app_svg.py` | the line drawings (window, run steps, epoch, card, plots), inline SVG in the site colours |
| `assets/js/docs-tools.js`, `assets/css/docs-app.css` | the small tools: filter, epoch, resample, run order, card finder |

When a card is added to `editions/public.json` in the app, add it to `docs_app_cards.py`
and rebuild. Writing rules: short sentences, common words, say what the reader sees on the
screen, say it plainly when something is missing or not sure.
