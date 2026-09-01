# Why the site read as vibe-coded, and what changed

This is the diagnosis the redesign was built from. It is kept in
the repository so the reasoning survives, and so the same things
do not creep back in a year from now.

---

## 1. The measurable part

The most useful reference here is Adrian Krebs' audit of Show HN
landing pages. He scored 1,590 of them in a headless browser
against sixteen DOM and CSS patterns that designers had described
to him as tells, and sorted the results: 22% triggered four or
more patterns, 32% triggered two or three, 46% triggered none or
one. The most common single pattern was a permanent dark theme,
on about a third of pages, then gradient backgrounds, then grids
of icon cards.

The method is worth copying because it is deterministic. Each
pattern is a CSS or DOM check, not a model looking at a
screenshot — letting a model grade generated design would
introduce exactly the bias being measured.

### The sixteen, grouped

**Type.** Inter for everything, especially a centred hero
headline. The same recurring pairings — Space Grotesk, Instrument
Serif, Geist. A serif italic used to accent one word of an
otherwise sans headline.

**Colour.** A particular lavender-purple. Permanent dark mode with
mid-grey body text and all-caps section labels. Body contrast that
only just passes, or does not. Gradients everywhere. Large
coloured glows and coloured box-shadows.

**Layout.** A centred hero in a generic sans. A badge directly
above the H1. Coloured borders on cards, usually top or left.
Identical feature cards with an icon on top. Numbered 1-2-3 step
sequences. Stat banner rows. Emoji icons in navigation. All-caps
headings and labels.

**CSS.** shadcn/ui defaults, and glassmorphism.

One designer's line about the coloured left border stuck: it is
about as reliable a signal of generated design as the em dash is
in generated text. Once you see it you cannot stop seeing it.

### How this site scored

| # | Pattern | Where |
|---|---|---|
| 2 | Repeated font pairing | `Geist` + `Instrument Serif` + `Newsreader` — the named combination |
| 3 | Serif italic accent word | `.serif-italic` on *visible*, *deserves*, *tired*, *See* |
| 7–8 | Gradients and glows | `box-shadow: 0 0 0 4px rgba(99,140,255,.2)`, `radial-gradient` in `.dev-band` and `.final-cta::before` |
| 9 | Centred hero, generic sans | the whole hero |
| 10 | Badge above the H1 | `NEW · 0.9: Workflow templates` |
| 12 | Identical icon-top cards | `.pillars-grid`, four cards, same blue SVG chip |
| 13 | Numbered sequences | `.app-annot` 1→4, `STEP 01`→`04`, `.flow` `01/02/03` |
| 14 | Stat banner | `.stats` with animated counters |
| 16 | All-caps labels | `.eyebrow`, above every section |
| CSS | Glassmorphism | `.liquid-glass`, `backdrop-filter: blur(18px)` on the nav |
| CSS | Inconsistent radii | 4, 6, 8, 10, 12, 14, 16, 18, 22, 100, 999px on one site |

Eleven, where four is the threshold for the heavy bucket. The
accent colour `#1d4ed8` is Tailwind's `blue-700` exactly, which is
to say the default accent of anything that comes out of a chat
window.

### What the clean 46% do differently

Three things, and the third matters most: a palette that is not
the model's default, a type system that is not Inter, and **one
strong layout primitive repeated** rather than seven card styles
and three stat banners and four step sequences.

---

## 2. The part that mattered more

The CSS was maybe a third of the problem. What actually cost
credibility, for a scientific audience, was the content.

**Invented figures, animated.** `240+ public workflows`, `68
community extensions`, `2.1k Discord members`, `100% free`, each
counting up when it scrolled into view — with an empty catalogue
behind them and no Discord (`data-todo="discord-invite"`). A
researcher who clicks *Browse all 240+* and lands on an empty grid
does not come back.

**Invented users.** `@j.luck`, `@m.riedner`, `@t.brookes`, with
download and fork counts. Those read as real names in this field
— Luck for ERP CORE, Riedner for sleep, Brookes for MEG. That is
past a design problem.

**A founding quote with a broken placeholder.** The cite line was
`,  FOUNDING NOTE · 2025` — the orphan comma sat where a name was
meant to go.

**Two contradictory APIs.** The home page showed a `@node`
decorator with `from signal_studio import node, Signal`. The docs
page showed `card.json` + `run.py`. Both cannot be true, and a
developer notices within seconds. It reads as copy written by
someone who never opened the product.

**Features that do not exist.** `signal-studio publish
my_pipeline.sigs`, GPU rendering "at 60fps on 256ch", eight
visualization tabs, `.deb` / `.rpm` / Flatpak builds, and an MIT
licence on a repository that is private.

**And the counts:**

```
82   data-todo="…" placeholders shipped to production
97   href="#" dead links
0/13 pages with a favicon
0/13 pages with Open Graph tags
1/13 pages with a meta description
13/13 pages titled almost identically
```

The GitHub link in the navigation, on a project presenting itself
as open source, pointed at `#`.

**The logo.** `assets/img/logo.png` was a JPEG renamed `.png`,
2000×2000, no alpha channel, so an opaque white square. On top of
that, `nav.css` applied `filter: brightness(0)` while the nav was
transparent, which flattened the whole image — background included
— to solid black. That was the "invalid logo".

---

## 3. After

| | before | after |
|---|---|---|
| favicon | 0/13 | 13/13 |
| Open Graph | 0/13 | 13/13 |
| meta description | 1/13 | 13/13 |
| unique titles | ~1 | 13/13 |
| `data-todo` | 82 | 0 |
| dead links | 97 | 0 |
| serif-italic accents | 4 | 0 |
| hand-drawn fake UI | 3 SVGs | 0, replaced by 7 screenshot slots |
| invented figures | many | 0 |
| horizontal overflow | — | none, 1440px and 390px |
| JS errors | — | none, all 13 pages |
| `supabase.co` references | 6 files | 0 |

Patterns from the sixteen still deliberately triggered: none.
Where a legacy class survives because other pages use it, it has
been restyled rather than deleted — `.eyebrow` is now a plain mono
identifier in sentence case, `.pillar-icon` is `display: none`,
`.code-head-dots` (the fake traffic lights) is gone, and `.stats`
is plain tabular figures with no counter animation.

---

## 4. How to keep it this way

Run the shell check in CI:

```bash
python3 tools/apply_shell.py --check   # exits 1 if any page has drifted
python3 check_site.py                  # links, anchors, assets
```

And read `DESIGN.md` before adding a colour, a radius or a
shadow. The single highest-leverage rule in it is the one the
clean 46% follow: one layout primitive, repeated.

### Sources

- Adrian Krebs, the Show HN design audit — <https://www.adriankrebs.ch/blog/design-slop/>
- Developers Digest, write-up of the sixteen patterns — <https://www.developersdigest.tech/blog/ai-design-slop-and-how-to-spot-it>
- Sinton Agency, on the failures under the surface (performance, mobile, accessibility, SEO) — <https://www.sinton.agency/blog/how-to-spot-a-vibe-coded-website>
