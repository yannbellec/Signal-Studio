# Community

## Migration

```bash
wrangler d1 execute signalstudio --remote --file=backend/d1/migrate-005-community.sql
```

## Nested replies

`parent_id` and `depth` on each reply, capped at five levels. Past that
the indentation eats the width and a thread stops being readable, so
deeper replies flatten to level five rather than being refused.

The tree is rebuilt client side from the flat list the API returns,
because nesting is presentation, not storage. The accepted answer is
pulled to the top regardless of its age.

## Markdown editor

`assets/js/md-editor.js`. Write and Preview tabs, a toolbar for bold,
italic, inline code, code blocks, quotes, lists and links.

**Images** paste, drop or upload, and land in R2 under
`u/<your id>/forum/`. **Mentions** complete as you type `@`, matched
against publisher slugs.

Rendering escapes first, then allows only what was decided: headings,
lists, quotes, code, bold, italic, links, images and mentions. Nothing
else survives, so a paste from a website cannot bring markup with it.

Ctrl/Cmd + Enter posts.

## Mentions and notifications

`@name` is resolved against publisher slugs, which is what a person can
actually be found by. An unmatched `@` is left as text rather than
guessed at. Mentioning yourself does not notify you.

Each match writes a mention record and a notification linking to the
exact reply.

## Resolved, and accepted answers

The thread author or a moderator marks the reply that answered the
question. That reply moves to the top with a label, the thread is marked
resolved, and its author is notified. Unaccepting reverses all of it.

The forum list filters on unresolved, which is what someone scanning for
questions to answer actually wants.

## Search

FTS5 over titles and bodies, with categories, state and four sorts
including **unanswered**. Before this the forum had a `LIKE` over the
last fifty threads in the browser.

## Moderation

Pin, unpin, lock, unlock, hide, change category, merge, ban, unban.
Every action writes to `moderation_log` with the actor, target and
reason, visible under Audit log in `/admin/`.

**Merging** moves the replies to the target thread and turns the
original into a redirect rather than deleting it, so old links still
land somewhere.

**Bans** can be temporary (they expire on their own) or shadow, where
the person sees their own posts and nobody else does. Shadow banning is
there for spam, not for disagreement, and it is logged like everything
else.

## Anti-spam

Two layers, because either alone is thin.

**Turnstile** proves a browser is driving. The script is on every page
that writes. If `TURNSTILE_SECRET` is not set, the check is skipped, so
the site works before you configure it:

```bash
wrangler pages secret put TURNSTILE_SECRET --project-name signastudio
```

**Rate limits** stop a real signed-in account from flooding: 5 threads,
20 replies and 60 votes per ten minutes. A fixed window in one D1 row.
Coarse, but it stops the thing it is meant to stop.

If the Turnstile call itself fails, the request is let through rather
than locking everyone out of writing. That is a deliberate choice: an
outage at Cloudflare should not silence the forum.

## Digests

Per-person preferences in the account: address, cadence (off, daily,
weekly), and three switches for replies, mentions and reviews.

Two rules matter more than the code:

1. **Nobody is emailed who did not ask.** A preferences row only exists
   once someone opens the page, so silence is the default.
2. **One-click unsubscribe that needs no sign-in.** A link that asks you
   to log in first is not an unsubscribe link. `/api/notify/unsubscribe?t=`
   turns everything off and says so.

`.github/workflows/digest.yml` runs daily and weekly, and does nothing
if the mail keys are absent rather than failing loudly.
`tools/send_digest.py` is provider-agnostic; fill in the endpoint you
use.

## Code of conduct

`/conduct/`. Short, because the project is small enough that it can be.

It says what is expected, what is not, and what happens, in that order.
Two things are called out separately:

- **Condescension towards beginners** is named as unacceptable, not just
  discouraged. It is the failure mode of technical forums.
- **Patient data** has its own section, because it is the rule most often
  broken with good intentions, by people trying to give enough detail to
  be helped. Posting it skips straight to removal.

Enforcement is described as done by hand, by people, and explicitly not
a court. If a moderator is the problem, the page says to say so
publicly, since a small project has no appeals committee and openness is
the only real check.
