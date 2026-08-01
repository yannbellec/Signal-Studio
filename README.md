# Signal Studio — site

Site statique (Cloudflare Pages). Aucune étape de build : ce qui est dans le
dépôt est ce qui est servi.

## Structure

```
/
├── index.html              home
├── download/               téléchargements par plateforme
├── docs/                   documentation (page unique, sommaire latéral)
├── faq/                    FAQ par catégorie
├── changelog/              notes de version + roadmap (#roadmap)
├── software/               présentation produit
├── workflows/              galerie de workflows
├── extensions/             extensions / modules
├── instruments/            marketplace de skins
├── community/              forum (Supabase)
├── account/                profil utilisateur (Clerk)
│
├── assets/
│   ├── css/                7 modules, chargés dans l'ordre (voir ci-dessous)
│   ├── js/
│   │   ├── auth.js         intégration Clerk
│   │   └── vendor/         dépendances tierces (gpu-io)
│   └── img/                logo
│
├── backend/
│   ├── schema.sql          schéma Supabase
│   └── functions/          Edge Functions (notify-email)
│
└── _redirects              anciennes URLs .html -> URLs propres
```

## CSS

`styles.css` (1 296 lignes) a été découpé en 7 modules. **L'ordre de chargement
compte** : concaténés dans cet ordre, ils reproduisent le fichier d'origine à
l'octet près, donc la cascade est identique.

| Module | Rôle |
|---|---|
| `tokens.css` | variables de design, fondations |
| `nav.css` | barre de navigation, boutons nav |
| `base.css` | layout global, typographie |
| `hero.css` | hero, canvas WebGL, hero mobile |
| `sections.css` | sections de contenu, cartes, FAQ |
| `utilities.css` | responsive, animations, effets |
| `auth.css` | modale auth, widget utilisateur, compte |

Chaque page charge les 7 dans l'ordre. En ajouter un : l'insérer au bon rang
dans **toutes** les pages.

## Conventions

- **Chemins racine-relatifs** (`/download/`, `/assets/css/nav.css`). Ils
  fonctionnent quelle que soit la profondeur de la page.
- **Une page = un dossier + `index.html`**, donc des URLs sans `.html`.
- Les liens restant à renseigner portent `data-todo="..."`. Pour les lister :

```bash
grep -rn 'data-todo' --include='*.html' .
```

## Aperçu local

Les chemins racine-relatifs imposent un serveur (pas d'ouverture en `file://`) :

```bash
python3 -m http.server 8000
# http://localhost:8000
```

## Vérification d'intégrité

`check_site.py` valide que chaque lien interne, chaque ancre et chaque asset
résout vers un fichier réel, et que les 7 CSS sont liés partout.

```bash
python3 check_site.py
```
