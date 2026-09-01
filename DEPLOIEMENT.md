# Deploiement — tout est deja rempli

Tes identifiants sont deja dans `wrangler.toml`. Il ne reste que
des clics dans le dashboard, parce qu'un projet Pages relie a git
ne lit pas les bindings d'un fichier.

```
projet Pages ......... signastudio
base D1 .............. signalstudio
database_id .......... 4091e62c-ea26-4511-9743-a7d97a9707b7
bucket R2 ............ signalstudio-files
depot du site ........ yannbellec/Signal-Studio
compte Cloudflare .... 5991f3aa57061befb43cfd69cee7e81e
```

## 1. Brancher la base et le stockage

Cloudflare → **Workers & Pages** → **signastudio** → **Settings**
→ **Bindings** → **Add**.

| Type | Variable | Valeur |
|---|---|---|
| D1 database | `DB` | signalstudio |
| R2 bucket | `FILES` | signalstudio-files |

Puis **Variables and Secrets** → **Add** (type *Text*, pas Secret) :

| Nom | Valeur |
|---|---|
| `CLERK_ISSUER` | `https://clerk.eeg.studio` |
| `GITHUB_REPO` | `yannbellec/signalstudio-releases` |
| `ADMIN_IDS` | `user_3EYx8kBaljL9VAvopTuXkglq5p4,user_3EYb8oojRswAAldsSlfAvpL3IC0` |

`ADMIN_IDS` n'a pas besoin d'etre un secret : un identifiant
Clerk est public, le connaitre ne donne aucun acces.

## 2. Redeployer

Les bindings ne prennent effet qu'au deploiement suivant. Soit un
push, soit **Deployments → … → Retry deployment**.

## 3. Verifier

```
curl https://eeg.studio/api/catalog/health
```
doit repondre `{"ok":true,"items":0}` — 0 parce que la base est
neuve, c'est normal.

```
curl https://eeg.studio/api/db/posts?limit=1
curl https://eeg.studio/api/release/latest
```

La derniere repondra 404 tant que le depot des releases n'existe
pas. C'est attendu.

## 4. Plus tard : les installeurs

Cree `yannbellec/signalstudio-releases` en **public**, puis suis
`RELEASES.md`. Rien d'autre a configurer : `GITHUB_REPO` pointe
deja dessus.
