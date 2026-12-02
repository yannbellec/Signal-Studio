# Accounts

## The bug you hit, and why

Clicking **My profile**, **My workflows** or **My extensions** sent you
back to the home page. The cause was in `assets/js/auth.js`: the user
menu used **relative** links.

```html
<a href="profile.html">    My profile
<a href="workflows.html">  My workflows
<a href="extensions.html"> My extensions
```

Those files do not exist. `_redirects` does carry
`/profile.html -> /account/`, but that rule only matches at the root.
From `/account/` the link resolved to `/account/profile.html`; from
`/docs/card/band-pass/` it resolved to
`/docs/card/band-pass/profile.html`. Neither exists, so Pages fell back
to the home page.

It appeared to work from the home page only, by accident.

**Fixed:** absolute paths, each pointing at the right tab.

```
/account/#profile    /account/#workflow    /account/#extension
/account/#card       /account/#tokens
```

The account page reads the hash and opens that tab. `auth.js` was also
being loaded twice on `/account/`; now once.

A note left in `_redirects` says why every application link must be
absolute, so this does not come back.

## Profile

Avatar, display name, affiliation, bio, website, GitHub, ORCID,
location, pronouns. ORCID is checked against its real format
(`0000-0000-0000-0000`, last character may be X) before saving, because
a malformed identifier on a publisher page is worse than none.

The public version is at `/publisher/?slug=...`.

## API tokens

For publishing from a script or from CI without your password.

```
Authorization: Bearer ss_...
```

**A token is shown once.** Only its SHA-256 is stored, so reading the
database gives an attacker nothing usable. The same property means a
lost token cannot be recovered: revoke it and make another. The page
says so rather than letting you find out.

Each token has a name, scopes (`publish`, `read`), an optional expiry
(90 days, a year, or never), and shows its prefix, when it was created,
when it was last used and from which address. Revoking takes effect on
the next request.

Server side, `authenticate()` accepts either a Clerk session or a
token, so publishing and file upload work identically from the browser
and from a script.

## Organisations

A lab publishes under one name instead of under whoever happened to
press the button. Work stays attributed to the lab as people come and
go, which is usually what you want in research.

Roles: owner, admin, member. Owners and admins invite by email; the
invitee joins by signing in and accepting. The owner cannot be removed.
An organisation carries a name, description, website and its ROR
identifier.

The publish form gains a **Publish as** selector listing your
organisations. Public page at `/org/?slug=...`.

## Data export and deletion

**Export** at `/api/account/export` returns one JSON file with
everything held about you: profile, publications, posts, replies,
votes, reviews, installs, notifications, organisations, token metadata
and account events. Token values are not included, because they are not
stored.

**Deletion** removes the profile, tokens, votes, reviews, install
history and notifications. Two deliberate choices:

- **Forum posts are kept but detached**, shown as `[deleted]`. Removing
  them would gut conversations other people took part in, and their
  contributions are not yours to delete.
- **Published work is your choice.** A checkbox keeps it in the
  marketplace under `[deleted]`, or removes it entirely. Someone may
  depend on a card you published; you get to decide, rather than us.

Deletion asks you to type `DELETE`. There is no undo and the page says
so.

## Sessions

Sessions are held by Clerk. The privacy tab opens the Clerk account
panel, which lists every signed-in device and can sign them out, plus a
**Sign out everywhere** button.

We do not reimplement session management on top of Clerk. Two systems
tracking the same sessions is how you end up with a page claiming a
device is signed out while it is not.

The tab also shows a **recent account activity** log: token creation
and revocation, organisation changes, exports.

## Migration

```bash
wrangler d1 execute signalstudio --remote --file=backend/d1/migrate-004-accounts.sql
```

Adds `api_tokens`, `orgs`, `org_members`, `org_invites`,
`account_events`, plus profile columns and `catalog.org_slug`.
