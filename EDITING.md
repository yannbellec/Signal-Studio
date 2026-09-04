# Editing published entries

## What you asked, and what was actually there

The API already let an administrator edit any entry: the ownership check
is `if (row.author_id !== user.id && !isAdmin(user, env))`, and an
administrator passes it.

**But there was no interface for it.** The admin page only offered
approve and reject; the account page only listed your own publications.
The capability existed for whoever was willing to write curl by hand.

Three things were also genuinely missing:

- `version` and `slug` were not editable at all, by anyone
- an administrator could not reach another person's entry from the UI
- edits by a moderator left no trace

All three are now handled.

## Where you can edit

| From | Reaches |
|---|---|
| `/admin/` → **All entries** | Every entry, any state, searchable |
| `/admin/` → Pending | An **Edit** button next to Approve and Reject |
| `/account/` | Your own publications |
| Any entry page | An **Edit this entry** button, for the author or a moderator |

## What the editor covers

Everything on an entry, in five groups:

**Identity** — name, version, identifier, developer name, icon
(replaceable, uploaded on save), summary.

**Description** — full markdown description, release notes, tags,
categories.

**Compatibility** — minimum and maximum app version, platforms,
dependencies, licence.

**Links** — repository, homepage, bug reports.

**State** — visibility (public, unlisted, draft), listed or not,
deprecated with its reason and its replacement.

**Moderation**, administrators only — review state, note to the author,
author display name.

## Three deliberate restrictions

**Version and identifier are administrators only.** An author who
renames a version other people have installed breaks reproducibility for
all of them silently. The fields are hidden rather than disabled for
everyone else: a greyed-out field invites someone to go looking for why.

**The account id cannot be changed.** Only the display name. Ownership
is not a text field.

**Every moderator edit is logged.** Editing someone else's entry writes
to `moderation_log` with the actor, the target and which fields changed,
visible under Audit log. Without that, nobody can find out who changed
what.

## An author's edit sends the entry back to review

By design: otherwise you approve an empty entry and its author fills it
with something else afterwards. An administrator's edit does not
re-queue it, and the review state can be set directly in the same panel.

Changing the review state goes through `/api/admin/review/`, not through
the edit endpoint, so the author is still notified and the decision is
still logged.
