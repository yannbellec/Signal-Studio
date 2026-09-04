# Interface components

No migration for this one. Nothing new in the database except the
`/api/search` endpoint, which reads existing tables.

## Command palette

**Cmd+K**, Ctrl+K, or `/` from anywhere. One field over three sources.

Documentation is searched **client-side** from `assets/search-index.json`,
which is static and already loaded by the docs. Sending that query to a
worker would be slower and would cost a database read for something
already on the machine.

The marketplace and the forum come from `/api/search`, which uses the
FTS5 indexes already built for each.

Results arrive in two waves on purpose: navigation and documentation are
local and appear immediately, then the catalogue and forum fill in. A
palette that waits for the network before showing anything feels broken
even when it is fast.

Arrow keys move, Enter opens, Escape closes, and matched terms are
highlighted. On documentation pages Cmd+K focuses the existing rail
search instead of opening a palette over it.

## Unified search

`/api/search?q=` returns grouped results from the catalogue and the
forum. Each group degrades independently: if one FTS table is missing,
that group is skipped rather than the whole search failing.

## Transient notifications

`Toast.ok()`, `Toast.error()`, `Toast.info()`. This replaces `alert()`
in five files, which blocked the page and could not be styled.

Three details that matter:

- **Errors stay 8 seconds, everything else 4.** An error is read, not
  merely noticed.
- **The countdown pauses on hover**, so a message does not vanish
  mid-sentence.
- **`aria-live="polite"`**, announced without stealing focus. A
  notification that takes focus interrupts what the person was doing,
  which is the opposite of the point.

## Skeletons

`Skeleton.tiles()`, `.rows()`, `.article()`, `.table()`, and a shared
`.empty()`.

A skeleton has the **shape of the expected content**, so the page does
not jump when data arrives. That is the difference from a spinner, which
tells you nothing about what is coming. Wired into the marketplace, the
account, the admin queue, the forum and the archive.

`Skeleton.empty()` gives every empty state the same shape: an icon, what
is empty, **why**, and what to do about it. "No results" on its own tells
someone they failed without telling them at what.

## 404 and 500

The 404 says the address is wrong or something moved, that neither is
your fault, and that arriving there from a link on this site is a bug we
want reported.

The 500 says the error was logged automatically so you do not have to
report it, and then the thing that actually matters: **your work is not
affected**. Signal Studio runs on your machine and keeps working when
this site is down.

Both offer the palette and six likely destinations, including the error
code index in case the application sent you there.

## Mobile drawer

Below 900px the navigation links were hidden **with no replacement**, so
the site had no navigation at all on a phone beyond the logo. This is
that replacement: 18 links in four groups, the current page marked, a
search button, and account actions at the bottom.

Focus is trapped while open, Escape closes, and focus returns to the
button that opened it rather than jumping to the top of the page.

## Getting started

Seven steps on the home page and the account page, progress in
`localStorage`. It is a nudge, not a record we keep about people.

Two behaviours worth naming:

- **Steps tick themselves** when you visit the matching page. Asking
  someone to confirm they read the page they are reading is absurd.
- **It disappears when complete**, and can be dismissed at any point. A
  checklist you cannot get rid of is nagging.

The last step is "tell us what broke", described as the single most
useful thing a beta user can do, because it is.

## What still needs you

1. **Wire 404 and 500 in Cloudflare Pages.** `404.html` is picked up
   automatically; the 500 needs the middleware to serve it, which it
   currently does inline.
2. **The palette does not yet search your own installed cards** — it
   covers the site, not the application.
