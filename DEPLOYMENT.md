# Deployment: everything is already filled in

The identifiers are already in `wrangler.toml`. Only clicks in the
dashboard remain, because a Pages project linked to git does not read
the bindings of a file.

```
Pages project ........ signastudio
D1 database .......... signalstudio
database_id .......... 4091e62c-ea26-4511-9743-a7d97a9707b7
R2 bucket ............ signalstudio-files
site repository ...... yannbellec/Signal-Studio
Cloudflare account ... 5991f3aa57061befb43cfd69cee7e81e
```

## 1. Connect the database and the storage

Cloudflare -> **Workers & Pages** -> **signastudio** -> **Settings**
-> **Bindings** -> **Add**.

| Type | Variable | Value |
|---|---|---|
| D1 database | `DB` | signalstudio |
| R2 bucket | `FILES` | signalstudio-files |

Then **Variables and Secrets** -> **Add** (type *Text*, not Secret):

| Name | Value |
|---|---|
| `CLERK_ISSUER` | `https://clerk.eeg.studio` |
| `GITHUB_REPO` | `NeuraCrypt/signalstudio-releases` |
| `ADMIN_IDS` | `user_3EYx8kBaljL9VAvopTuXkglq5p4,user_3EYb8oojRswAAldsSlfAvpL3IC0` |

`ADMIN_IDS` does not need to be a secret: a Clerk identifier is
public, and knowing it gives no access.

## 2. Redeploy

Bindings take effect only at the next deployment. Either a push, or
**Deployments -> ... -> Retry deployment**.

## 3. Check

```
curl https://eeg.studio/api/catalog/health
```
must answer `{"ok":true,"items":0}` (0 because the database is new,
which is normal).

```
curl https://eeg.studio/api/db/posts?limit=1
curl https://eeg.studio/api/release/latest
```

The last one answers 404 as long as the releases repository has no
public release. That is expected.

## 4. Later: the installers

Make `NeuraCrypt/signalstudio-releases` **public**, then follow
`RELEASES.md`. Nothing else to configure: `GITHUB_REPO` already points
to it.
