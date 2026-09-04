# Trust and compliance

## Migration

```bash
wrangler d1 execute signalstudio --remote --file=backend/d1/migrate-006-compliance.sql
```

Adds the `incidents` table, seeded with the August outage.

## Pages

| Path | Covers |
|---|---|
| `/privacy/` | What the application and the site collect, and what they do not |
| `/terms/` | Terms of use, including the not-a-medical-device statement |
| `/security/` | Disclosure process, response commitments, and the real weak points |
| `/.well-known/security.txt` | Machine-readable security contact |
| `/data-location/` | Exactly where every piece of data lives |
| `/gdpr/` | GDPR posture, and an honest answer on HIPAA |
| `/status/` | Live availability, measured on load, plus incident history |
| `/accessibility/` | WCAG 2.2 AA audit result, including what still fails |

Every one is linked from the footer of all 153 pages.

## The thread running through all of them

**The application never transmits recordings.** That single fact is what
makes most of this simple, and it is stated plainly on each page rather
than buried. A hospital's data protection officer reading
`/data-location/` gets the answer in the first box: patient data never
reaches us, so no processing relationship arises.

Each page also says how to verify it, rather than asking to be believed:
all network code is in the Python scripts inside the installation, and
they are readable.

## Security

The disclosure process gives real deadlines: 3 days to acknowledge, 10
to accept or decline with reasoning, 30 to fix a critical issue. It says
this is a one-person project and that a missed deadline will come with
an explanation rather than silence.

**It lists the weak points** rather than claiming there are none:

- extensions are not sandboxed and run with the user's permissions
- installers are not yet code-signed
- review is done by one person, which scales badly

A security page that claims no weaknesses tells a researcher you have
not looked.

`security.txt` also states what we most want to hear about, in order,
and asks people not to run automated scanners against production.

## HIPAA

The page says clearly: **NeuraCrypt is not a business associate and does
not sign BAAs.**

The reasoning is given rather than asserted. A BAA governs a vendor that
creates, receives, maintains or transmits PHI. Signal Studio does none
of those; recordings are opened from your disk, processed locally, and
written back. Installing it is closer to installing MATLAB than to using
a cloud service.

Then it lists where you must be careful anyway: never post patient data
to the forum, published workflow files can carry identifiers in paths,
extensions can read any file you can, and the update check leaves your
network.

It ends by saying what we cannot provide, and why anyone offering a BAA
for locally-run analysis software is selling reassurance rather than
protection.

## Status

`/api/status` performs each check when called: a database query, an R2
reachability test, the release feed, the forum. Nothing is
pre-computed, so the board cannot claim a service is up while it is
down.

The page states that it does **not** cover the desktop application,
which keeps working when all of this is down.

No uptime percentage is published, because we have not measured for long
enough to have an honest one. What is committed to instead: every
incident affecting users gets written up with what broke, why, and what
changed.

The seeded incident is the August outage — the free-tier Supabase
project that paused after a week of inactivity and stopped resolving in
DNS. It is not a flattering entry, which is the point.

## Accessibility: a real audit, not a statement

A scripted DOM audit across every page found genuine failures. All were
fixed:

| Problem | Criterion | Scope |
|---|---|---|
| No skip link | 2.4.1 | 152 pages |
| No `<main>` landmark | 1.3.1 | 39 pages |
| 8 unlabelled form fields | 4.1.2 | Forum |
| Lightest text at **2.75:1** | 1.4.3 | Site-wide |
| Focus invisible on coloured backgrounds | 2.4.11 | Buttons |
| Touch targets under 44 px | 2.5.8 | Tabs |

The contrast failure is the one worth naming. `--ink-4` was `#98938a`,
measuring 2.75:1 against the background — well under the 4.5:1 AA
threshold, and used for every hint and caption on the site. Darkened to
`#6f6a61`, which measures 4.84:1. **Computed with the WCAG luminance
formula, not judged by eye.**

Also added: `prefers-reduced-motion`, `prefers-contrast: more`, and
44 px targets on coarse pointers.

**The statement lists what still fails**, because that is the only
useful part of such a document: no real screen reader testing has been
done, the desktop application is not covered, and the editor's preview
switch is not announced. Claiming full conformance without having tested
with NVDA would be a lie that costs someone real time.

## Cookies

**The banner does not appear**, because the site sets no analytics or
advertising cookies — only the ones that keep you signed in. Under the
ePrivacy directive no consent is required for those, and a banner that
appears when there is nothing to consent to trains people to click
without reading.

The code is in place with `ANALYTICS = null`. If measurement is ever
added, set that to a loader function and consent is asked *before*
anything is set, rather than bolted on afterwards.

## What still needs you

1. **Legal review.** Every page says it was written by engineers, not
   counsel. That is honest, but it is not a substitute.
2. **The jurisdiction.** Delaware is stated in the terms and the EULA,
   matching what we set earlier. If NeuraCrypt is established elsewhere,
   both need correcting together.
3. **The email addresses** — `security@`, `privacy@`, `accessibility@` —
   need to exist and be read.
4. **Screen reader testing.** The largest remaining accessibility gap,
   and the statement says so.
