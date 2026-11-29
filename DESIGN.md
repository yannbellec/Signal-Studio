# Design contract

Read this before changing anything visual. It exists because the
alternative — re-deciding the palette and the spacing on every
prompt — is exactly how the site ended up looking like every
other generated landing page. The choices below are written down
once so they stop being re-made.

---

## What this is

A desktop application for analysing neural recordings, written by
one PhD student. Its distinguishing claim is that every
processing step is visible, adjustable, and checked against an
independent implementation.

**Audience:** neuroscientists and clinical researchers who
currently write Python or MATLAB scripts to do this.

**The site's job:** make a sceptical researcher believe the
numbers, and download the build.

That last line settles most arguments. A device that does not
help with belief or with downloading does not belong on the page.

---

## The idea

**The site wears the application's chrome.**

A menu bar at the top, a status bar at the bottom, and everything
between them arranged in panes. Not a landing page that
advertises a tool — a surface that looks like the tool.

This does the work that a "scientific" look normally tries to do
with serif type and beige, without landing in either of the two
clichés it usually lands in.

---

## Colour

Six values. Two of them are accents and they have separate jobs.

| Token | Hex | Job |
|---|---|---|
| `--paper` | `#f4f0e4` | the sheet |
| `--paper-2` | `#eae4d4` | recessed: title bars, gutters, table headers |
| `--panel` | `#fbf9f2` | raised: the inside of a pane |
| `--ink` | `#16171a` | text |
| `--rule` | `#d6ceb8` | hairline |
| `--pigment` | `#23407e` | **structure**: links, focus, the status bar |
| `--trace` | `#b4451f` | **data**: signal traces, event markers, measured values |

`--pigment` is prussian ink, deliberately not `#1d4ed8`, which is
Tailwind `blue-700` and therefore the default accent of the
internet.

`--trace` is chart-recorder ink. **It is never a button and never
decoration.** If it appears, it is marking something measured. A
reader should be able to learn that rule without being told.

Nothing else is coloured. When something needs to stand out and
neither accent applies, the answer is a rule or a change of
surface, not a new colour.

---

## Type

**IBM Plex Sans** and **IBM Plex Mono**. Nothing else, no serif.

Plex was drawn for technical documentation, it is not the default
of any AI builder, and Plex Mono is a genuine editor face — which
is the point, since the site is meant to read like the
application.

Mono carries all structural chrome, and only where the label
names a real identifier: a filename, a version, a card id, a
unit. Not as an ornament above every heading.

**Never:**
- a serif italic accent word in a headline
- tracked-out all-caps labels
- a typographic label above content that does not need one
- meta strings joined with middle dots

---

## The one primitive

**The pane.** A rectangle, a 1px rule, a title bar carrying a real
identifier, a body.

```
┌──────────────────────────────────────────┐
│ canvas   ccep_soz_pipeline.sbuilder ● live│   ← .pane-bar
├──────────────────────────────────────────┤
│                                          │
│              (content)                   │   ← .pane-body
│                                          │
├──────────────────────────────────────────┤
│ Windows build, dark theme.               │   ← .pane-foot
└──────────────────────────────────────────┘
```

Everything is a pane: a download, a screenshot, a validation
table, a code listing, a catalogue entry. Repeating one primitive
is what makes a site look designed instead of assembled, and it
is the single strongest thing on this list.

**Do not add a second card style.** If a pane cannot hold it,
that is a signal the content wants restructuring, not a new
component.

---

## Geometry and depth

- **One radius:** `--r: 2px`. Panels are square. That is the
  editor reading.
- **No box-shadows.** None. Depth is a 1px rule and a change of
  surface.
- **No gradients**, no `backdrop-filter`, no glassmorphism.

The old site had eleven different border-radius values. That
inconsistency is itself a listed tell.

---

## Motion

**One orchestrated moment:** the hero traces draw themselves once
on load. That is the whole budget.

Scroll-triggered fade-ups on every section are the generic
default and read as generated. `.reveal` is kept as a no-op so
existing markup renders immediately rather than staying invisible.

Motion that answers a click — opening, expanding, confirming — is
always welcome, because it shows what changed.

`prefers-reduced-motion` is honoured globally in `tokens.css`.

---

## Layout

Left-aligned throughout. No centred hero.

Prose lines cap at `--measure` (68ch). Numbers that get compared
use `font-variant-numeric: tabular-nums`.

---

## The signature

The **status bar**. Pinned to the bottom of every page, in
pigment, mono, reporting three real things: the released version,
the platform detected, and whether the catalogue API is
answering.

It is the one element allowed to be loud, and it earns it by
being functional — it is also how you find out the backend is
down, from any page.

Chanel's rule applies to everything else: before shipping, remove
one accessory.

---

## Writing

- Plain verbs, sentence case, no filler.
- Describe what something does; do not sell it.
- **Never state a number that was not measured.** This is the rule
  that was broken worst, and it costs more with this audience than
  any styling ever will.
- An empty state is an invitation to act. A failure state says
  what happened and what to do — never a raw browser error string
  rendered into the page.
- Name things the way a user would: they open a card, not a
  manifest-declared processing node.

---

## Screenshot slots

Seven placeholders are in the markup, each a pane with a fixed
aspect ratio and the `<img>` already written in a comment. Drop
the file in `/assets/img/shots/`, swap the block for the
commented-out tag.

| Slot | Ratio | File |
|---|---|---|
| builder canvas | 16:10 | `builder.png` |
| node graph | 4:3 | `nodes.png` |
| gears view | 4:3 | `gears.png` |
| plots | 4:3 | `plots.png` |
| a card on the canvas | 4:3 | `card-rendered.png` |
| the Band Pass card | 16:10 | `band-pass.png` |
| gears, Band Pass | 16:10 | `gears-band-pass.png` |

Real screenshots of a real interface do more for credibility than
any drawn diagram, which is why the drawn ones were removed. The
gears view in particular is the strongest single image available:
it is the claim of the whole product, visible.

---

## Checks before shipping

```bash
python3 tools/apply_shell.py --check   # every page in step with the shell
python3 check_site.py                  # links, anchors, assets resolve
```

Then, by eye: 390px wide with no horizontal scroll, keyboard focus
visible on every control, and the console clean.

---

## Figures (2026-11)

Data figures on the home and software pages are computed, never
drawn by hand: `tools/make_site_figures.py` reads public PhysioNet
recordings with MNE-Python, writes `assets/fig/*.svg` and pastes them
inline between `<!-- fig:NAME -->` markers. Colours come from
`assets/css/figures.css` (two data colours: the result and the
reference), so a figure follows the light and dark themes. Every
figure has a caption that names the recording.

No fluid simulations, cursor glows, rotating words, parallax or
colour washes: they were removed because they made the site look
like a generated launch page.
