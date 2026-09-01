# Ce qui a change — et ce qui n'a pas change

## Le visuel : identique a l'original

Les neuf feuilles de style sont celles d'origine, a l'octet pres,
a une exception pres (voir plus bas). Le hero WebGL, le mot qui
tourne en serif italique, les boutons en verre, la nav
transparente, les cartes, la grille de piliers, les statistiques,
le manifeste, le pied de page : tout est tel que tu l'avais.

```
tokens.css      IDENTIQUE      hero.css        IDENTIQUE
nav.css         IDENTIQUE      sections.css    IDENTIQUE
base.css        IDENTIQUE      utilities.css   IDENTIQUE
auth.css        IDENTIQUE      publications.css IDENTIQUE
catalog.css     + 12 lignes en fin de fichier (etat d'echec du
                catalogue, dans le style de .cat-empty existant)
```

## Ce qui a ete garde de la couche technique

**La base de donnees.** Plus de Supabase. `functions/` sert
l'API sur `eeg.studio` avec Cloudflare D1 et R2, donc plus de
projet qui se met en pause et plus de `getaddrinfo failed` tous
les huit jours. `backend/d1/schema.sql` est deja applique sur ta
base.

**Le shim.** `assets/js/pgrest-shim.js` presente la meme forme
que le client Supabase et parle a `/api`. Les pages community,
account et instruments n'ont pas ete reecrites : leur code est
inchange, seule la cible a change.

**L'etat d'echec du catalogue.** L'ancien code injectait
`e.message` brut dans la grille, ce qui affichait
« NetworkError when attempting to fetch resource » en rouge au
milieu de la page. Remplace par un message lisible et un bouton
« Try again », dans le style d'origine.

**Les releases.** `assets/js/releases.js` remplit la version, la
taille et le lien direct de chaque plateforme depuis la derniere
release GitHub. La page download garde exactement sa mise en
page ; seuls des attributs `data-*` ont ete ajoutes dans le
markup existant.

**L'updater.** `desktop/updater/` : les deux scripts Python
enfants, comme `market_search.py`. Verification SHA-256 et
signature Ed25519 avant execution.

**Les outils.** `tools/` (manifeste, signature), `.github/`
(workflow de synchro), `wrangler.toml`.

**Le logo.** `assets/img/logo.png` etait un JPEG renomme en
`.png`, sans canal alpha, donc un carre blanc opaque — et
`filter: brightness(0)` le rendait entierement noir. Remplace par
un vrai PNG transparent. Le CSS de la nav n'a pas bouge : avec
l'alpha, le filtre d'origine fait exactement ce qu'il devait
faire. Ajout des favicons, de l'icone Apple et d'une carte
sociale Open Graph — invisible sur la page.

**Les deux demos dessinees.** Le SVG « RENDERED NODE » et le
diagramme de la card Band Pass sont devenus des emplacements
captures, dans le style d'origine (`.app-media-slot`,
`.app-media-label`). Le schema conceptuel du pipeline
(Raw EEG → Filter → ICA → Epoching → Model) a ete **garde** : ce
n'est pas une fausse interface, c'est de la documentation.

**Le lien GitHub** pointait sur `#` sur les onze pages. Il pointe
maintenant sur `yannbellec/Signal-Studio`.

**Le script mort de la page instruments.** 222 lignes d'un ancien
script marketplace, laissees quand la page est passee sur
`catalog.js`. Il cherchait `#instGrid`, qui n'existe plus, et
plantait a chaque chargement. Retire.

## Ce que je n'ai pas touche

Tout le reste du contenu est celui d'origine : les statistiques
animees, les auteurs de workflows sur la home, la citation
fondatrice, les entrees Discord et YouTube du pied de page, les
liens `data-todo` restants. C'est ton contenu, pas du style, donc
je ne l'ai pas decide a ta place.

Une seule chose que je te signale sans y toucher : les trois
auteurs affiches sur la home (`@j.luck`, `@m.riedner`,
`@t.brookes`) portent des noms qui ressemblent beaucoup a des
chercheurs reels du domaine. Si l'un d'eux tombe dessus, ca
depasse la question du design. A toi de voir.

## Verifications

```
check_site.py     527 refs, aucun lien mort, aucune ancre cassee
node --check      tout le JS propre
13/13 pages       zero erreur console
supabase.co       0 reference
```

## La suite immediate

```
wrangler pages secret put ADMIN_IDS --project-name signastudio
```
valeur : `user_3EYx8kBaljL9VAvopTuXkglq5p4,user_3EYb8oojRswAAldsSlfAvpL3IC0`

Puis, dans Cloudflare → Workers & Pages → **signastudio** →
Settings → Bindings, ajouter :
- D1 : variable `DB` → base `signalstudio`
- R2 : variable `FILES` → bucket `signalstudio-files`
- Variables : `CLERK_ISSUER` = `https://clerk.eeg.studio`,
  `GITHUB_REPO` = `NeuraCrypt/signalstudio-releases`

Un projet Pages relie a git ne lit pas les bindings de
`wrangler.toml` : il faut les declarer dans le dashboard, sinon
l'API demarre sans base.
