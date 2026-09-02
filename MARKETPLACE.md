# Le marketplace

## Ce qui existe maintenant

| Adresse | Role |
|---|---|
| `/extensions/` | Parcours : En vedette, Les plus installes, Ajoutes recemment, filtre par type, recherche |
| `/extensions/item/?id=…` | Fiche detaillee, cinq onglets |
| `/publish/` | Page de publication complete |
| `/admin/` | File de relecture |
| `/account/` | Tableau de bord : publications, profil editeur, notifications |

## Le circuit d'approbation

```
publication  ->  approved = 0   (en attente)
                      |
        /admin/  -> approve  ->  approved = 1   public
                 -> reject   ->  approved = -1  refuse, motif transmis
```

Trois choses a savoir :

- **C'est le serveur qui impose `approved = 0`.** La page de
  publication ne choisit pas cette valeur, donc on ne peut pas
  la contourner depuis le navigateur.
- **Le public ne voit que `approved = 1`.** Un auteur voit ses
  propres soumissions en attente, un administrateur voit tout.
  Le filtrage est dans la requete SQL, pas dans l'affichage.
- **Une modification par l'auteur repasse en attente.** Sinon on
  pourrait faire approuver une fiche vide puis y mettre autre
  chose. Un administrateur peut editer sans declencher ce retour.

Les administrateurs sont les comptes listes dans `ADMIN_IDS`.
Les tiens y sont deja. `/admin/` refuse toute autre session, et
le refus vient de l'API, pas de la page.

## La fiche detaillee

Bandeau d'identite : icone, nom, editeur, installations, note,
licence. Cinq onglets : Details, Historique des versions, Notes
et avis, Installation, Questions. Colonne de droite :
categories, mots-cles, compatibilite, dependances, ressources,
informations, empreinte SHA-256.

## La page de publication

Cinq etapes, onze champs obligatoires, une liste de controle a
droite qui se coche en direct. Le bouton de soumission reste
desactive tant que tout n'est pas rempli, et affiche l'avancement.

Champs obligatoires : nom, type, identifiant, developpeur,
icone, resume, fichier, description (300 caracteres minimum),
version minimale, licence, plateformes.

Le fichier et l'icone partent vers R2 sous
`u/<ton id>/<type>/<slug>/<version>/`. Le serveur refuse tout
autre prefixe, donc personne ne peut ecraser le fichier d'un
autre.

## Le compte, branche

Huit onglets : vue d'ensemble, mes cards, mes workflows, mes
extensions, mes modeles, mes habillages, profil editeur,
notifications. Cinq compteurs en tete : publications, en ligne,
en attente, installations, note moyenne. Le lien vers la
moderation n'apparait que pour un administrateur.

## Avant que ca tourne

```
wrangler d1 execute signalstudio --remote --file=backend/d1/migrate-002-marketplace.sql
```

Sans cette migration, les nouvelles colonnes n'existent pas et
la publication echouera.

## Ce qui reste ouvert

L'analyse statique du Python televerse n'est pas faite. Tu
acceptes du code executable venant d'inconnus : tant que la
relecture est manuelle et que tu es seul a relire, ca tient,
mais c'est le point a traiter avant d'ouvrir largement.
