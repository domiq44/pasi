# Référence du langage pseudo-code

## Vue d'ensemble

`pasi` interprète un sous-ensemble d'un pseudo-code algorithmique avec :

- Variables typées : entier, réel, chaîne, booléen
- Structures de contrôle : `Si/Alors/Sinon`, `TantQue/Faire`, `Pour/FinPour`, `Repeter/Jusqu'a`
- Opérateurs arithmétiques, de comparaison et logiques
- Concaténation de chaînes avec `+`
- Tableaux unidimensionnels
- Fonctions et procédures (avec récursion et portées locales)
- Enregistrements à champs scalaires
- Mots-clés bilingues français / anglais
- Mode strict (détection des variables non déclarées)

## Programme type

```text
Algorithm NomAlgorithme
Variable x, y : integer
Variable s : real
Variable nom : string
Variable ok : boolean
Begin
    x <- 42
    Si x > 0 Alors
        Afficher "x positif"
    Sinon
        Afficher "x négatif"
    FinSi
    Pour i de 1 a 10 pas 2
        y <- y + i
    FinPour
    TantQue x > 0 Faire
        x <- x - 1
    FinTantQue
    Repeter
        Afficher "boucle"
    Jusqu'a x < 0
    Lire x
    Afficher "Résultat: ", x
End
```

Le `Fin` (ou `End`) final est obligatoire. Des lignes de commentaire (`//`, `#`)
après le `Fin`, ou un commentaire en fin de ligne, sont acceptées.

Les identifiants peuvent contenir des lettres accentuées (`café`, `prénom`) et
commencer par `_` (ex: `_compteur`).

## Types

| Mot-clé FR | Mot-clé EN | Type | Alias |
| --- | --- | --- | --- |
| `entier` | `integer` | Entier | — |
| `reel` | `real`, `double` | Réel | — |
| `chaine` | `string` | Chaîne | — |
| `booleen` | `boolean` | Booléen | — |

Les formes accentuées `réel`, `chaîne` et `booléen` sont également acceptées.

La déclaration suit la forme `Variable nom(s) : type` ; le `:` avant le type
est obligatoire.

### Valeurs booléennes

`Vrai` / `True` / `Faux` / `False`

## Structures de contrôle

| Construction FR | Construction EN | Description |
| --- | --- | --- |
| `Si … Alors` | `If … Then` | Condition |
| `Sinon` | `Else` | Branche alternative |
| `FinSi` | `EndIf` | Fin de condition |
| `Pour … de … a …` | `For … from … to …` | Boucle Pour |
| `FinPour` | `EndFor`, `Next` | Fin de boucle Pour |
| `TantQue … Faire` | `While … Do` | Boucle TantQue |
| `FinTantQue` | `EndWhile` | Fin de boucle TantQue |
| `Repeter` | `Repeat` | Boucle Repeter |
| `Jusqu'a` | `Until` | Condition de sortie |

Le `pas` (ou `step`) est optionnel dans `Pour` et peut être une expression
entiere réévaluée à chaque itération. La borne de début est évaluée une fois à
l'entrée ; la borne de fin est réévaluée à chaque itération.

## Opérateurs

| Catégorie | Opérateurs |
| --- | --- |
| Arithmétiques | `+`, `-`, `*`, `/`, `%`, `mod` (mot-clé), `div` (mot-clé) |
| Comparaison | `=`, `<>`, `<`, `>`, `<=`, `>=` |
| Logiques | `et` (and), `ou` (or), `non` (not) |
| Concaténation | `+` (entre chaînes) |

- `/` produit toujours un réel (`7 / 2` vaut `3.5`) ; division par zéro → erreur, résultat `0`
- `%` (ou `mod`) exige deux entiers ; modulo par zéro → erreur, résultat `0`
- `div` exige deux entiers et tronque vers zéro (`10 div 3` vaut `3`)
- Les littéraux réels acceptent la notation scientifique (`1e3` vaut `1000.0`)
- Les chaînes acceptent `\n`, `\t`, `\"`, `\\`
- `+` avec au moins une chaîne est une concaténation
- `et`/`ou` sont en court-circuit ; `non` s'applique à toute la comparaison qui suit

## Règles de typage

À l'assignation, seules les conversions sans perte sont acceptées :

- entier → réel (toujours OK)
- réel intégral dans les bornes → entier (OK)
- Toute autre combinaison : erreur comptée, la variable conserve sa valeur

Arithmétique sur chaîne ou booléen, comparaisons entre types différents,
condition de type chaîne : erreur comptée avec résultat neutre (`0`/`Faux`).

## Tableaux unidimensionnels

Deux formes équivalentes :

```text
Variable t[10] : entier
Variable t : tableau[10] d'entier
```

Indices de `0` à `9`. Taille littérale de 1 à 1024. L'accès `t[i]` prend une
expression entière pour indice. Indice non entier, hors bornes, scalaire indexé,
tableau sans indice : erreurs comptées à valeur neutre de l'élément.

## Tableaux bidimensionnels

Deux formes équivalentes :

```text
Variable m[3][4] : entier
Variable m : tableau[3][4] d'entier
```

Indices de ligne `0` à `2`, de colonne `0` à `3`. Taille littérale de 1 à 1024
par dimension. L'accès `m[i][j]` prend deux expressions entières pour indices.
La disposition en mémoire est row-major (`offset = i * colonnes + j`).

Indice non entier, hors bornes, seconde dimension sur un tableau 1D, scalaire
indexé, tableau sans indice : erreurs comptées à valeur neutre de l'élément.

## Fonctions et procédures

```text
Fonction carre(a : entier) : entier
    Variable b : entier
    b <- a * a
    Retourner b
FinFonction

Procedure affiche_x(p : Point)
    Afficher p.x
FinProcedure
```

- Les définitions se placent en tête de programme, avant `Debut`
- Chaque appel crée une portée locale (paramètres + variables déclarées dans le corps)
- La récursion fonctionne
- Un appel de fonction est une expression ; un appel de procédure est une instruction
- `Retourner expr` termine une fonction ; sans `Retourner`, la valeur par défaut est rendue
- Erreurs comptées : routine indéfinie, mauvais nombre/type d'argument, champ inconnu,
  `Retourner` avec valeur dans une procédure, etc.

## Enregistrements

```text
Enregistrement Point
    Variable x : reel
    Variable y : reel
FinEnregistrement
```

- Champs scalaires uniquement
- Accès `p.champ` en expression, affectation, `Lire`, paramètre, retour
- Affecter un enregistrement à un autre du même type copie tous les champs
- Pas d'enregistrements imbriqués
- Tableaux d'enregistrements : `Variable t[3] : Point`, accès `t[i].champ`
  en expression, affectation `t[i].champ <- valeur`, `Lire t[i].champ`,
  `Afficher t[i].champ`

## Limites

| Élément | Limite |
| --- | --- |
| Ligne source | 511 caractères |
| Nom de variable | 63 caractères |
| Bornes de boucle `Pour` | 127 caractères |
| Chaîne littérale / concaténation | 511 caractères |
| Ligne lue par `Lire` en batch | 510 caractères |
| Variables | 256 (tableaux inclus) |
| Éléments par tableau 1D | 1 à 1024 |
| Éléments par tableau 2D | 1 à 1024 par dimension |
| Routines | 64 |
| Types d'enregistrement | 32 (16 paramètres, 16 champs max) |
| Profondeur d'appel | 64 |
| Instructions | 2000 |
| Budget d'étapes | 1 000 000 (défaut) |

Tout dépassement est détecté comme une erreur comptée, jamais de troncature silencieuse.
