# API Signal Studio — contrat pour le logiciel desktop

Tout est servi depuis **https://eeg.studio/api** (Cloudflare Pages
Functions, D1 + R2). Aucune authentification n'est requise pour
lire ; publier depuis l'app n'est pas prevu pour l'instant.

Le logiciel doit continuer a passer par ses processus Python
enfants (`market_search.py`, `market_install.py`, `update_check.py`),
comme aujourd'hui : le build a `JUCE_USE_CURL=0` et aucun appel
HTTP natif. Seule l'URL de base change.

## Base

    https://eeg.studio/api

Remplace l'ancienne base Supabase
`https://rzhvbfkppvzynfescydf.supabase.co/rest/v1` partout ou elle
apparait. Il n'y a plus de cle `apikey` ni d'en-tete
`Authorization` a envoyer pour lire.

## Rechercher / lister le catalogue

    GET /api/catalog?kind=<type>&q=<texte>&sort=<tri>&limit=<n>

- `kind` : `card` | `workflow` | `extension` | `model` | `skin` (optionnel)
- `q` : recherche plein texte (optionnel)
- `sort` : `downloads` (defaut) | `recent`
- `limit` : defaut 200, max 500

Reponse :

    { "ok": true, "items": [ <entree>, ... ] }

Une entree :

    {
      "id": "uuid",
      "kind": "card",
      "slug": "band-pass",
      "version": "1.0.0",
      "name": "Band Pass",
      "summary": "…",
      "description": "…",
      "readme": "…markdown…",
      "tags": ["filter","temporal"],
      "categories": ["preprocessing"],
      "author_name": "…",
      "display_name": "…",
      "publisher": "yann-bellec",
      "unique_id": "yann-bellec.band-pass",
      "icon_url": "/api/files/…"    ou une URL absolue, ou null,
      "url": "/api/files/…"         le fichier a telecharger,
      "file_name": "band-pass.zip",
      "file_size": 12345,
      "sha256": "…",
      "downloads": 42,
      "rating": 4.5,               ou null,
      "rating_count": 8,
      "min_app": "0.9.0",
      "platforms": ["windows","macos"],
      "dependencies": ["signalstudio.notch>=1.0"],
      "version_from": "…", "updated_at": "…", "created_at": "…"
    }

IMPORTANT : `url` et `icon_url` peuvent etre **relatifs**
(`/api/files/...`). Le client doit les prefixer avec
`https://eeg.studio` s'ils commencent par `/`.

Seules les entrees approuvees (approved = 1) sont renvoyees ici.

## Recuperer une entree precise

    GET /api/catalog/<id>
    -> { "ok": true, "item": <entree> }

## Telecharger un fichier

L'entree porte deja `url`. Il suffit de le suivre (en le
prefixant du domaine s'il est relatif). Le fichier arrive avec
un `content-disposition: attachment`.

Pour compter l'installation (optionnel, sans consequence si omis) :

    POST /api/catalog/<id>/download
    -> { "ok": true }

## Verifier l'integrite

Chaque entree porte `sha256`. Apres telechargement, l'app
recalcule l'empreinte du fichier et la compare. En cas d'ecart,
ne pas installer.

## Mises a jour du logiciel

    GET /api/release/latest
    -> { "ok": true, "version": "0.9.2", "assets": [ … ], … }

Voir `desktop/updater/README.md` pour le detail. `update_check.py`
et `update_download.py` sont deja ecrits.

## Ce qui a change par rapport a Supabase

| Avant (Supabase) | Maintenant (eeg.studio) |
|---|---|
| `…supabase.co/rest/v1/cards?select=*` | `/api/catalog?kind=card` |
| en-tete `apikey: <cle>` | rien |
| `…/storage/v1/object/public/cards/<path>` | champ `url` de l'entree |
| filtre `?kind=eq.card` (PostgREST) | `?kind=card` |
| tri `?order=downloads.desc` | `?sort=downloads` |

Le point d'acces PostgREST reste disponible en compatibilite sous
`/api/db/<table>` si du code en depend encore, mais le nouveau
code devrait viser `/api/catalog`.
