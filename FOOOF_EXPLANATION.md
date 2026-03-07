# Explication de FOOOF et de l'analyse de qualité des signaux EEG

## Qu'est-ce que FOOOF ?

**FOOOF** (Fitting Oscillations & One Over F) est une bibliothèque Python qui décompose le spectre de puissance d'un signal EEG en deux composantes :

1. **Composante périodique** : Les oscillations (alpha, beta, gamma, etc.)
2. **Composante apériodique** : La pente 1/f (bruit de fond)

## Ce que fait notre script

### 1. Calcul du PSD (Power Spectral Density)
- Utilise la méthode de **Welch** pour calculer le spectre de puissance de chaque canal
- Le PSD montre comment l'énergie est distribuée en fonction de la fréquence
- Pour chaque canal, on obtient un graphique puissance vs fréquence

### 2. Ajustement FOOOF
- FOOOF ajuste un modèle mathématique sur le PSD de chaque canal
- Le modèle sépare :
  - **L'offset** : niveau de base du signal
  - **L'exponent (pente 1/f)** : mesure de la décroissance du bruit de fond
  - **Les pics** : oscillations périodiques (alpha, beta, etc.)

### 3. Extraction de l'exponent (1/f slope)
- L'**exponent** est la pente de la composante apériodique
- C'est une mesure de la **qualité du signal** et de la **connectivité électrode-scalp**

## Signification de l'exponent

### Exponents positifs (typiques pour EEG)
- **0.7 - 2.5** : ✅ **BON** - Signal EEG normal, bonne connexion électrode-scalp
  - Indique un signal avec une décroissance naturelle du bruit de fond
  - Les valeurs autour de 1.0 sont typiques pour un signal EEG sain

### Exponents négatifs ou très faibles (< 0.7)
- ❌ **MAUVAIS** - Problèmes possibles :
  - **Électrode déconnectée** : pas de signal réel, juste du bruit
  - **Mauvaise connexion** : impédance élevée, signal faible
  - **Artéfacts** : mouvement, clignements, etc.
  - **Taux d'échantillonnage trop bas** : pas assez de données pour un bon ajustement

### Exponents très élevés (> 2.5)
- ❌ **MAUVAIS** - Problèmes possibles :
  - **Signal saturé** : électrode en contact avec la peau mais signal trop fort
  - **Artéfacts électriques** : interférences 50/60 Hz
  - **Signal non-EEG** : autre type de signal

## Pourquoi certains canaux ont des exponents négatifs ?

Dans vos résultats, beaucoup de canaux ont des exponents négatifs (ex: Fz: -0.206, F3: -0.180). Cela peut indiquer :

1. **Taux d'échantillonnage très bas** (43.48 Hz)
   - Pas assez de résolution fréquentielle pour un bon ajustement FOOOF
   - Le warning indique que fmax a été réduit à 21.24 Hz (Nyquist)

2. **Données sous-échantillonnées**
   - Les données ont été décimées pour réduire la taille
   - Cela peut dégrader la qualité du signal

3. **Canaux réellement mauvais**
   - Certains canaux peuvent être déconnectés ou avoir une mauvaise connexion
   - Les exponents négatifs sont un bon indicateur de problèmes

## Interprétation de vos résultats

### Canaux BONS (exponents entre 0.7 et 2.5)
- **Fp1: 0.886** ✅
- **Fp2: 1.203** ✅
- **POz: 1.494** ✅
- **FC4: 1.707** ✅

Ces canaux ont des signaux de bonne qualité avec une connexion électrode-scalp correcte.

### Canaux MAUVAIS (exponents < 0.7 ou négatifs)
- **Fz: -0.206** ❌
- **F3: -0.180** ❌
- **Cz: -0.118** ❌
- **Oz: -0.320** ❌

Ces canaux ont probablement :
- Une connexion électrode-scalp défaillante
- Des artéfacts
- Ou un signal trop faible pour être analysé correctement

## Recommandations

1. **Vérifier les connexions électrodes** : Les canaux avec exponents négatifs peuvent nécessiter une vérification de l'impédance

2. **Augmenter le taux d'échantillonnage** : 43.48 Hz est très bas pour une analyse FOOOF fiable (idéalement > 100 Hz)

3. **Utiliser plus de données** : Plus d'échantillons = meilleur ajustement FOOOF

4. **Interpréter avec prudence** : Avec un taux d'échantillonnage si bas, les résultats doivent être interprétés avec prudence

## Références

- FOOOF est basé sur la recherche de Voytek et al. (2015)
- L'exponent 1/f est une mesure établie de la qualité du signal neural
- Les valeurs typiques pour EEG sont entre 0.5 et 2.5

