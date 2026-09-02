# Prompt d'audit — a coller dans Cursor

Ouvre le depot du logiciel Signal Studio (C++/JUCE, branches
`windows` et `macos`) et donne ce prompt a Cursor. Il ne modifie
RIEN : il produit un rapport. On lira le rapport avant de toucher
au code.

---

Tu es en train d'auditer le logiciel desktop Signal Studio
(C++/JUCE, avec des scripts Python enfants pour le reseau). Le
logiciel etait connecte a un backend Supabase qui a ete
remplace par une nouvelle API sur https://eeg.studio/api
(Cloudflare D1 + R2). Je dois rebrancher le logiciel sur cette
nouvelle API.

NE MODIFIE AUCUN FICHIER. Produis uniquement un rapport
structure, en francais, avec pour chaque point le chemin du
fichier et le numero de ligne.

Cherche et liste, exhaustivement :

## 1. Tout ce qui pointe vers l'ancien backend
- Toute occurrence de la chaine "supabase" (URL, sous-domaine,
  commentaire), quel que soit le fichier (.cpp, .h, .py, .json,
  .cmake, .jucer).
- Toute cle d'API en dur (chaines qui ressemblent a
  "sb_...", "eyJ...", "apikey", "anon", "service_role").
- Toute URL de base d'API stockee dans une constante, une macro,
  un fichier de config ou une variable d'environnement.
  Donne le nom exact de chaque constante et son emplacement.

## 2. La couche reseau
- Identifie les scripts Python enfants lances par le C++
  (par ex. market_search.py, market_install.py, update_check.py).
  Pour chacun : que fait-il, quelle URL il construit, quels
  parametres il envoie, quel format de reponse il attend (JSON ?
  quelles cles ?).
- Repere le code C++ qui lance ces processus (ChildProcess ou
  equivalent) : ou sont-ils appeles, comment les arguments sont
  passes, comment la sortie est parsee.
- Y a-t-il des appels HTTP natifs (curl, JUCE URL::readEntire
  TextStream, WinHTTP, NSURLSession) en plus des scripts Python ?
  Si oui, ou.

## 3. Le format de donnees attendu
- Quand le logiciel recoit la liste des cards/extensions, quelles
  cles JSON lit-il exactement ? (name, slug, storage_path,
  download_url, file, kind, version… liste precise)
- Comment construit-il l'URL de telechargement d'un fichier a
  partir d'une entree ? (concatene-t-il un chemin de storage
  Supabase ? lit-il un champ url direct ?)
- Ou les fichiers telecharges sont-ils ecrits sur le disque
  (dossier des cards utilisateur) ? Chemin exact par plateforme.

## 4. L'authentification
- Le logiciel envoie-t-il un jeton, une cle, un en-tete
  d'authentification lors des appels ? Si oui, d'ou vient-il ?

## 5. La verification d'integrite
- Le logiciel verifie-t-il un checksum/hash apres telechargement ?
  Ou, et avec quel algorithme ?

## 6. La configuration de build
- Ou est defini JUCE_USE_CURL ? A quelle valeur ?
- Ou est stocke le numero de version de l'application (celui qui
  sera compare au flux de mise a jour) ?
- Comment le build localise-t-il les scripts Python (chemin
  relatif, ressource embarquee) ?

## Format du rapport
Pour chaque section, une liste. Chaque entree :
`chemin/fichier.cpp:ligne — description en une phrase`.
Termine par une section « Ce qu'il faudra changer pour pointer
sur https://eeg.studio/api », en listant les endroits precis,
sans encore ecrire le code.
