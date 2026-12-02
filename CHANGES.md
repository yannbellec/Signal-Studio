# What changed

## Base: the original visuals

The WebGL hero, the rotating word, the glass buttons, the transparent
nav, the cards, the footer: unchanged. What follows is added on top.

## The requests, one by one

**The EEG traces.** They draw once on load, in the application frame on
the home page, under the title
`ccep_soz_pipeline.sbuilder · 144ch · 2048Hz`, with the stimulation
marker at t=0 and the legend, in place of the "APP SCREENSHOT SLOT"
square. A comment in `index.html` says how to put a real screenshot
there instead.

**The FAQ boxes.** The height now follows the content instead of being
cut at 260px, the body rises as it opens, and the button turns on the
same curve. Respects `prefers-reduced-motion`.

**Corner smoothing.** Fourteen `border-radius` values brought down to
four (`--r-xs`, `--r-sm`, `--r-md`, `--r-pill`). Applied to **boxes**
only: pills, bullets and buttons keep their shape, as asked.

**Centring.** One content width, one centring, on the containers, the
section headers and the manifesto.

**The odd font.** `Instrument Serif` in italics is gone everywhere:
accent word of the title, rotating word of the hero, numbers of the
statistics, manifesto, footer, sub page titles. Replaced by
**IBM Plex Sans**, drawn by IBM Research for technical documentation:
it is the sans serif found in papers and on lab websites.

**The ugly characters in front of titles.** It was `.eyebrow::before`,
a graticule drawn in CSS that read as four broken characters. Removed.

**The docs, one page per component.** 19 generated pages, plus a home
page. Left rail in the style of VS Code: a vertical scale, a **lit
dot** that slides to the current page, **collapsible groups** whose
state is remembered, a live filter field, a table of contents on the
right that follows scrolling, and previous/next pagination at the
bottom. Can be regenerated: `python3 tools/build_docs.py`.

**The chat, as comments.** Square corners everywhere (3px), no more
bubbles: a comment thread with a separating rule, a vertical line that
ties replies together, square avatars. And it is mounted **under every
docs page** and **under every extension page**: same component, same
API, same database, so a message posted under a page appears in the
forum. No feature removed.

**The marketplace.** `/extensions/item/?id=...`: identity band with icon,
publisher, version and statistics; Details / Installation / Versions /
Discussion tabs; content column on the left, metadata on the right
(information, categories, resources, SHA-256 checksum). Layout taken
from marketplace.visualstudio.com. The page is built from the database
on load, because the content is dynamic and cannot be generated ahead.

**The identifiers.** Everything is filled in `wrangler.toml`:
database_id, bucket, `signastudio` project, repository, and the two
admin accounts. See `DEPLOYMENT.md`: only clicks remain.

## Checks

```
35 pages, 1833 references: no dead link, no broken anchor
16 pages rendered: zero console error, zero overflow
mobile 390px: no overflow, docs included
```

## Not done

The new scientific texts (validation section, published pipelines)
exist in `/docs/validation/` but were not brought up to the home page.

The "serious" components of the download page are wired to the
release feed (real version, size and link), but the SHA-256 checksum
table was not added to that page.
