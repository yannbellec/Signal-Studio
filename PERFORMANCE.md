# Performance and accessibility

No migration. Everything here is assets and markup.

## Self-hosted fonts

Google Fonts is gone entirely: **0 requests** to `gstatic` or
`googleapis` on any page. IBM Plex is served from our own domain.

Three reasons, in order:

1. **Privacy.** A request to `fonts.gstatic.com` sends the visitor's IP
   to a third party on every page. A German court found that contrary to
   the GDPR in 2022. Our privacy page claims no third party receives
   anything; this is what makes the claim true.
2. **Speed.** No DNS lookup and TLS handshake to a separate domain
   before the first text.
3. **Reliability.** The site no longer depends on a service that is not
   ours.

**Subset to what the site uses**: Latin, the punctuation, the arrows and
the check marks actually present in the pages.

| | Before | After |
|---|---|---|
| Eight weights | 465 KB | **119 KB** |

Only the two regular weights are preloaded. Preloading all eight would
make the visitor pay for files they do not need yet.

`font-display: swap` shows text immediately in the fallback, and a
metric-matched fallback face keeps the swap from shifting the layout.

## Images

**157 images given explicit dimensions**, read from the actual files
rather than estimated. Without width and height the browser only learns
how much space to reserve once the image loads, and the text jumps at
that moment.

Lazy loading on everything except the logo and favicons: deferring the
logo would delay the first useful paint.

**WebP with PNG fallback**, saving 181 KB. Converted only where it is
actually smaller — a WebP heavier than its source is pointless. `og.png`
stays PNG because not every social network reads WebP.

## ARIA and keyboard

`assets/js/a11y.js` applies the WAI-ARIA patterns at runtime rather than
baking them into every template. The markup is generated in eight
places, and one script that finds the patterns is easier to keep correct
than eight templates that must each remember.

**Tabs** — six tab sets get `tablist` / `tab` / `tabpanel`, arrow keys,
Home and End. One tab in the tab order, arrows do the rest, so you do
not cross ten tabs to reach the content. Verified: arrow right moves to
RIS, End jumps to CITATION.cff.

**Accordions** — 11 FAQ items get `aria-expanded` and `role="region"`,
and the panel is hidden from the accessibility tree when closed so a
screen reader does not read invisible content. The clickable `div`
becomes a real button, keyboard-operable.

**Documentation rail** — `role="navigation"`, collapsible groups with
`aria-expanded`, `aria-current="page"` on the current page, and up/down
arrows within the rail.

**Live regions** on eight containers that fill asynchronously. Without
them, a list that populates after a search is silent.

## Dark theme

Three states in a cycle: **system, light, dark**. System is the default
and comes first, because someone whose machine goes dark at sunset
expects the site to follow without being asked.

Applied by a small inline script in the `<head>`, before the first
paint. An external file would arrive after, and the page would flash
light on every load.

**It is not the light theme inverted.** Backgrounds are slightly warm,
like the paper of the light theme. Contrasts were computed separately:

| | Light | Dark |
|---|---|---|
| Body text | 15.7:1 | 15.8:1 |
| Links | 6.0:1 | 7.1:1 |

The light theme's blue drops to 2.9:1 on a dark background, so it is
lightened. Coloured states, code blocks, the navigation bar and the hero
each needed their own treatment because they carry hardcoded colours
that variables do not reach.

The switch transition applies only to a deliberate change, never to page
load, so the page does not fade in colour on every visit.

## Keyboard navigation

First Tab lands on the skip link, verified. Focus is visible everywhere,
including on coloured backgrounds where a blue outline on blue is
invisible. Internal link targets have `scroll-margin-top` so they do not
land under the fixed bar. Anything revealed on hover is also revealed on
focus.

## A regression I introduced, and fixed

While removing the Google Fonts tags I discovered that `docs/_source.html`
had been overwritten earlier in this project with a generated page,
which silently emptied **16 documentation pages** — they read "this page
is still to be written" in both languages.

They have been rewritten into the generator: overview, install,
concepts, cards, card anatomy, authoring, skins, the canvas, pipeline
model, execution and caching, saving and sharing, models, model
catalogue, model inputs and outputs, bring your own, and data formats.

They are now generated from the build script rather than from a file
that can be overwritten, so this cannot recur.

## What still needs you

1. **Screen reader testing.** The ARIA is correct by the specification
   and verified in the DOM, but nobody has run NVDA or VoiceOver over
   it. Still the largest gap, and the accessibility statement says so.
2. **Regenerate the visual baseline** — the dark theme and the font
   change alter every screenshot.
3. **The `og.png` social card** does not have a dark variant. It is
   shown on other people's sites, so it does not need one.
