# Ce qui a change

## Base : le visuel d'origine

Le hero WebGL, le mot qui tourne, les boutons en verre, la nav
transparente, les cartes, le pied de page : inchanges. Ce qui
suit s'ajoute par-dessus.

## Tes demandes, une par une

**Les courbes EEG.** Elles se dessinent une fois au chargement,
dans le cadre de l'application sur la home, sous le titre
`ccep_soz_pipeline.sbuilder · 144ch · 2048Hz`, avec le marqueur
de stimulation a t=0 et la legende. A la place du carre
« APP SCREENSHOT SLOT ». Un commentaire dans `index.html` dit
comment mettre une vraie capture a la place.

**Les box de la FAQ.** La hauteur suit maintenant le contenu au
lieu d'etre coupee a 260px, le corps monte en s'ouvrant, et le
bouton tourne sur la meme courbe. Respecte
`prefers-reduced-motion`.

**Le lissage angulaire.** Quatorze valeurs de `border-radius`
ramenees a quatre (`--r-xs`, `--r-sm`, `--r-md`, `--r-pill`).
Applique aux **boites** seulement : les pastilles, les puces et
les boutons gardent leur forme, comme demande.

**La centralisation.** Une seule largeur de contenu, un seul
centrage, sur les conteneurs, les en-tetes de section et le
manifeste.

**La police bizarre.** `Instrument Serif` en italique disparait
partout — mot d'accent du titre, mot rotatif du hero, chiffres
des statistiques, manifeste, pied de page, titres de sous-pages.
Remplacee par **IBM Plex Sans**, dessinee par IBM Research pour
la documentation technique : c'est la sans qu'on retrouve dans
les papiers et sur les sites de labo.

**Les caracteres moches devant les titres.** C'etait
`.eyebrow::before`, un graticule dessine en CSS qui se lisait
comme quatre caracteres casses. Retire.

**La doc, une page par composant.** 19 pages generees, plus une
page d'accueil. Rail de gauche facon VS Code : une echelle
verticale, un **point lumineux** qui glisse jusqu'a la page
courante, des **groupes repliables** dont l'etat est retenu, un
champ de filtre en direct, un sommaire a droite qui suit le
defilement, et une pagination precedent/suivant en bas.
Regenerable : `python3 tools/build_docs.py`.

**Le chat, en commentaires.** Angles droits partout (3px), plus
de bulles : un fil de commentaires avec une regle de separation,
un filet vertical qui rattache les reponses, des avatars carres.
Et il est monte **sous chaque page de doc** et **sous chaque
fiche d'extension** — meme composant, meme API, meme base : un
message poste sous une page apparait dans le forum. Aucune
fonction retiree.

**Le marketplace.** `/extensions/item/?id=…` : bandeau
d'identite avec icone, editeur, version et statistiques ; onglets
Details / Installation / Versions / Discussion ; colonne de
contenu a gauche, metadonnees a droite (informations,
categories, ressources, empreinte SHA-256). Disposition reprise
de marketplace.visualstudio.com. La fiche se construit depuis la
base au chargement, parce que le contenu est dynamique et ne
peut pas etre pre-genere.

**Les identifiants.** Tout est rempli dans `wrangler.toml` :
database_id, bucket, projet `signastudio`, depot, et les deux
comptes admin. Voir `DEPLOIEMENT.md` — il ne te reste que des
clics.

## Verifications

```
35 pages, 1833 references : aucun lien mort, aucune ancre cassee
16 pages rendues : zero erreur console, zero debordement
mobile 390px : pas de debordement, doc comprise
```

## Ce que je n'ai pas fait

Les nouveaux textes scientifiques (section validation, pipelines
publies) existent dans `/docs/validation/` mais je ne les ai pas
remontes sur la home — dis-moi si tu les veux la aussi.

Les composants « serieux » de la page download sont cables sur le
flux de releases (version, taille et lien reels), mais je n'ai
pas ajoute le tableau des empreintes SHA-256 sur cette page.
