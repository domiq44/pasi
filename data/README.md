# Exemples d'algorithmes

Soixante et un exemples numérotés, du programme le plus court (`01`, 8 lignes)
au programme complet (`32`, cas limites exhaustifs), plus vingt-neuf exemples
(`33` à `61`) de fonctions, procédures, enregistrements et tableaux
bidimensionnels. Ce fichier est la
seule source de vérité pour le catalogue des exemples : notions couvertes,
entrées stdin requises en mode batch et résultats attendus. Les sémantiques
(codes de sortie, mode `--strict`) sont décrites dans le
[guide utilisateur](../docs/USER_GUIDE.md).

## Exécution

```bash
# Interactif (interface ncurses, pas à pas avec espace)
./build/pasi data/01_addition_deux_nombres.txt

# Batch sans entrée (stdout = sorties Afficher, code 0 si aucune erreur)
./build/pasi --batch data/05_somme_pas_positif_et_negatif.txt

# Batch avec saisie stdin (exemples 09, 10, 11, 14, 16, 19, 20, 22, 25, 26, 27, 28, 29, voir tableau)
printf '50\n30\n42\n' | ./build/pasi --batch data/10_jeu_nombre_mystere_avec_lire.txt
```

## Catalogue

Les résultats attendus sont reproduits tels quels : `Afficher` joint ses
arguments par une espace (double quand le littéral précédent finit déjà par
une espace), un `Afficher` produit une ligne, et les exemples avec `Lire`
affichent leurs prompts avant le résultat.

| Fichier | Notions | Entrée stdin (batch) | Résultat attendu |
| ------- | ------- | -------------------- | ---------------- |
| `01_addition_deux_nombres.txt` | Variables, addition, `Afficher` | — | `Somme: 42` |
| `02_perimetre_et_aire_rectangle_reel.txt` | Réels, parenthèses, priorités | — | `Perimetre: 33.4`, `Aire: 52.5` |
| `03_comparaison_egalite_et_booleens.txt` | `Si` avec `=`, `Sinon` imbriqué, `et/ou/non` | — | `Majeur: Faux`, `Moins de 18 ans`, `Verification: Vrai` |
| `04_table_multiplication_paires_pour.txt` | `Pour`, modulo `%`, `Si` en boucle | — | 5 lignes : `7 x 2 = 14` … `7 x 10 = 70` |
| `05_somme_pas_positif_et_negatif.txt` | `Pour … pas 3`, `pas -1` | — | `Somme: 1717`, 34 termes, décompte de 5 à 1 |
| `06_factorielle_avec_tantque.txt` | `TantQue/Faire` | — | `Factorielle de 10 : 3628800` |
| `07_fibonacci_avec_repeter.txt` | `Repeter/Jusqu'a` | — | `Suite de Fibonacci:` puis `0`, `1`, `1`, `2`, `3`, `5`, `8`, `13`, `21`, `34` (un par ligne) |
| `08_chaines_concat_comparaison.txt` | Chaînes, concaténation, `<>` sur chaînes, virgule en chaîne | — | `Bonjour Alice Dupont !`, `liste, complete` |
| `09_programme_entierement_en_anglais.txt` | Mots-clés anglais, `Read`, `and/or/not`, `True` | `7` puis `Alice` | `Success: Alice 10 6 9`, `Not works`, `Vrai` |
| `10_jeu_nombre_mystere_avec_lire.txt` | `Lire`, recherche en boucle, `Si/Sinon` | `50`, `30`, `42` | `Trop grand`, `Trop petit`, `trouve en 3 essais` |
| `11_moyenne_notes_reel_accentue.txt` | Type accentué `réel`, `Lire` en boucle, division | `4`, `10`, `12.5`, `14`, `15.5` | `Somme: 52`, `Moyenne: 13` |
| `12_nombres_premiers_boucles_imbriquees.txt` | `Pour` imbriquées, `%` | — | `Nombres premiers jusqu a 30:` puis `2`, `3`, `5`, `7`, `11`, `13`, `17`, `19`, `23`, `29` (un par ligne) |
| `13_pyramide_etoiles_chaine_variable.txt` | Chaîne construite en boucle, boucles imbriquées | — | Pyramide de 5 lignes d'étoiles séparées par des espaces (`*` … `* * * * *`) |
| `14_caisse_enregistreuse_avec_lire.txt` | `Lire` sentinelle, remise, TVA, monnaie | `10`, `2`, `5`, `3`, `0`, `50` | `Sous-total: 35`, `Total TTC: 42`, `Monnaie a rendre: 8` |
| `15_calcul_impot_tranches_si_imbriques.txt` | `Si/Sinon` sur 4 niveaux | — | `Tranche: 30%`, `Impot: 9600`, `Revenu net: 22400` |
| `16_epargne_interets_composes_complet.txt` | Programme complet : E/S, boucles imbriquées, conditions, réels, `Repeter` | `1000`, `100`, `5`, `2`, `3000` | `Objectif atteint`, 1 retrait, `Solde apres retraits: 2623.53` |
| `17_si_imbriques_multi_niveaux.txt` | `Si`/`Sinon`/`FinSi` 4 niveaux, `et`/`ou`/`non` combinés | — | `Exonere etudiant` |
| `18_pour_dans_pour_dans_tantque.txt` | `Pour` imbriquées (3 niveaux) + `TantQue` externe | — | `Total :  108` |
| `19_repeter_jusqua_sentinelle.txt` | `Repeter/Jusqu'a` sentinelle (`0`) | `5`, `3`, `7`, `0` | `Somme totale :  15` |
| `20_validation_entree_boucle.txt` | `Lire` dans `Repeter` + `Si` validation menu 1-3 | `4`, `2` | `Option B selectionnee` |
| `21_afficher_multiples_virgules.txt` | `Afficher` 5 arguments, types mélangés, virgule dans chaîne | — | `Entier :  42  \| Reel :  3.14  \| Chaine :  hello, world  \| Booleen :  Vrai  \| Autre :  100` |
| `22_concat_chaines_boucle.txt` | Construction chaîne par concaténation dans `Pour` | `un`, `deux`, `trois`, `quatre`, `cinq` | `Phrase complete :  un deux trois quatre cinq` |
| `23_tri_bulles.txt` | Tri à bulles sur tableau `t[5]`, boucles imbriquées, drapeau echange | — | `Avant tri :  5   2   8   1   9`, `Apres tri :  1   2   5   8   9` |
| `24_recherche_sequentielle.txt` | Recherche linéaire dans un tableau `t[10]` (`Pour` + drapeau `trouve`) | — | `Trouve a la position  5` |
| `25_pgcd_euclide.txt` | `TantQue` + modulo pour PGCD (Euclide) | `48`, `18` | `PGCD :  6` |
| `26_conversion_base.txt` | Conversion décimal→base (2/8/16) `Repeter` + concat + division | `255`, `16` | `Resultat :  FF` |
| `27_suite_syracuse.txt` | Suite Collatz `TantQue` + `Si` pair/impair | `7` | `Suite :  7` puis `22`, `11`, …, `1` (un par ligne), `Etapes :  16` |
| `28_menu_interactif.txt` | Menu `Repeter` + `Lire` choix + `Si` multiples + `Jusqu'a` quitter | `1`, `10`, `5`, `5` | `Resultat :  15`, `Au revoir !` |
| `29_compteur_occurrences.txt` | Comptage chiffre dans nombre (modulo 10, division) | `1234321`, `3` | `Occurrences :  2` |
| `30_horloge_secondes.txt` | `Pour` imbriquées h/m/s (0-2, 0-1, 0-5) formatage | — | 36 temps en 108 lignes (3 `Afficher` par temps : `0 <h> :`, `0 <m> :`, `0 <s>`), de `0 0 :` à `0 5` |
| `31_operateurs_comparaison_chaines.txt` | `<`, `>`, `<=`, `>=`, `<>` chaînes (ordre lexicographique) | — | Pour `abc`/`abd` : `s1 = s2 :  Faux`, `s1 <> s2 :  Vrai`, `s1 < s2 :  Vrai`, `s1 > s2 :  Faux`, `s1 <= s2 :  Vrai`, `s1 >= s2 :  Faux` (puis `zebre`/`pomme` et `aa`/`aaa`) |
| `32_cas_limites_boucles_vides.txt` | Bornes vides, 1 itération, step 2, `TantQue` faux, `Repeter` 1 it. | — | `Iterations :  0  (attendu 0)`, `0`, `1`, `0`, `1`, `5` |
| `33_fonctions_carre_et_cube.txt` | deux `Fonction` entier, appels en expression et dans `Afficher` | — | `Carre de 4 :  16`, `Cube de 4 :  64`, `Resultat :  33` |
| `34_fonction_booleenne_majeur.txt` | `Fonction` booleen, appel en condition `Si` | — | `Alice majeure :  Vrai`, `Bob majeur :  Faux`, `Acces autorise`, `Acces refuse` |
| `35_fonction_chaine_salutation.txt` | `Fonction` chaîne, concaténation en retour, paramètres multiples | — | `Bonjour Alice`, `Bonjour Bob, tu as 15 ans` |
| `36_fonction_reelle_volume_cylindre.txt` | `Fonction` reel, variable locale, deux fonctions | — | `Aire de la base :  12.56`, `Volume :  62.8` |
| `37_fonctions_composees_pythagore.txt` | fonction appelant une fonction définie avant elle | — | `a au carre :  9`, `b au carre :  16`, `Somme des carres :  25` |
| `38_fonction_factorielle_recursive.txt` | récursion, branche de base `n <= 1` | — | `Factorielle de 10 :  3628800`, `Factorielle de 0 :  1` |
| `39_procedure_table_multiplication.txt` | `Procedure` avec boucle `Pour` dans le corps | — | `7 x 1 = 7`, `7 x 2 = 14`, `7 x 3 = 21` |
| `40_procedure_triangle_etoiles.txt` | `Procedure`, boucles imbriquées, chaîne construite | — | 4 lignes d'étoiles (`*` … `* * * *`, espace final par ligne) |
| `41_procedure_sans_parametre_menu.txt` | `Procedure` sans paramètre, appel nu | — | `=== Menu ===`, `1. Ajouter`, `2. Quitter`, `Vous avez choisi : Quitter` |
| `42_enregistrement_point.txt` | `Enregistrement` à champs scalaires, accès `p.x` | — | `x =  3`, `y =  4.5` |
| `43_enregistrement_etudiant.txt` | forme `Type ... est Enregistrement`, champ en condition | — | `Nom :  Alice`, `Age :  20`, `Moyenne :  14.5`, `Admis` |
| `44_fonction_distance_carree_points.txt` | enregistrement en paramètres d'une `Fonction` | — | `Distance au carre :  25` |
| `45_procedure_afficher_point.txt` | enregistrement en paramètre d'une `Procedure` | — | `x =  1.5`, `y =  2.5` |
| `46_article_valeur_stock.txt` | `Fonction` et `Procedure` sur un même enregistrement | — | `Nom :  Stylo`, `Prix :  2.5`, `Quantite :  12`, `Valeur :  30` |
| `47_geometrie_rectangle_complet.txt` | programme complet, fonctions + procédure sur enregistrement | — | `Longueur :  5`, `Largeur :  3`, `Perimetre :  16`, `Aire :  15`, `Grand rectangle` |
| `48_bulletin_classe_complet.txt` | (long) : 3 étudiants, fonctions en cascade, comptage, meilleur | — | fiches Alice (14, `Bien`), Bob (10, `Passable`), Chloe (8, `Non admis`), `Admis :  2`, `Moyenne de classe :  10.66666667`, `Meilleur :  Alice` |
| `49_stock_magasin_complet.txt` | (long) : 4 produits, seuils, totaux par fonctions | — | fiches Stylo/Cahier/Regle/Gomme (valeurs 30, 12, 30, 1), `Valeur totale :  73`, `Produits a recommander :  2` |
| `50_analyse_segments_complet.txt` | (long) : fonction retournant un enregistrement, procédure multi-paramètres | — | segments AB (25, milieu 1.5/2) et CD (16, milieu 1/3), `Le plus long : AB` |
| `51_recherche_dichotomique.txt` | Recherche binaire sur tableau trie (`TantQue`, indices debut/fin/milieu) | — | `Trouve a la position :  5` |
| `52_tri_insertion.txt` | Tri par insertion sur tableau `t[5]`, boucle `TantQue` interieure | — | `Avant tri :  5   2   8   1   9`, `Apres tri :  1   2   5   8   9` |
| `53_fibonacci_recursif.txt` | `Fonction` recursive double appel, branches de base n<=0 et n=1 | — | `Fibonacci de 10 :  55` |
| `54_tours_hanoi.txt` | `Procedure` recursive double appel (récursion multiple) | n en dur (3) | 7 deplacements : `Deplacer disque 1 de 1 vers 3` … `Deplacer disque 1 de 1 vers 3` |
| `55_crible_eratosthene.txt` | Tableau de `booleen`, élimination par multiples, boucles `Pour` imbriquees | — | `Nombres premiers jusqu a  30 :` puis `2`, `3`, `5`, `7`, `11`, `13`, `17`, `19`, `23`, `29` |
| `56_ppcm.txt` | `Fonction` PGCD + `Fonction` PPcm (`a * b div pgcd`), valeurs en dur | — | `Ppcm :  36` |
| `57_puissance_rapide.txt` | `Fonction` recursive par carres (exposant pair/impair), valeurs en dur | — | `Resultat :  1024` |
| `58_matrice_2x3_remplissage.txt` | Tableau 2D `m[2][3]`, boucles `Pour` imbriquees, accès `m[i][j]` | — | 6 lignes : `11`, `12`, `13`, `21`, `22`, `23` |
| `59_matrice_3x3_somme.txt` | Tableau 2D `m[3][3]`, remplissage et somme de tous les éléments | — | `45` |
| `60_matrice_indices_calcules.txt` | Tableau 2D `m[2][2]`, indices calculés `i + j`, accès `m[i][j]` | — | 4 lignes : `0`, `1`, `1`, `2` |
| `61_tableau_enregistrements.txt` | Tableau d'enregistrements `t[3] : Point`, accès `t[i].champ` | — | `1`, `2`, `3`, `4`, `5`, `6` (un par ligne) |

Tous les exemples `01` à `60` s'exécutent sans erreur en mode batch (code de
sortie `0`) avec les entrées ci-dessus, y compris en mode `--strict`
(aucune variable non declaree). Le mode batch et ses codes de sortie sont
couverts par `tests/integration.sh` (`make test-integration`).

### Syntaxe des exemples 33 à 60

Ces vingt-neuf fichiers utilisent les fonctions, procédures, enregistrements
et tableaux (1D et 2D) : chacun s'exécute en `--strict` avec le code `0` et le
résultat du tableau. Hors définition ou appel valide, ces constructions
restent des erreurs comptées (jamais d'échec silencieux) : routine
indéfinie, mauvais nombre ou mauvais type d'argument, champ inconnu,
`Retourner` hors fonction ou avec une valeur en procédure, définition en
double ou imbriquée, fermant orphelin.

La forme utilisée, uniforme dans les 28 fichiers :

- définitions en tête de programme, avant `Debut`, dans l'ordre
  d'utilisation (une routine peut appeler les routines définies avant
  elle) ;
- `Fonction nom(param : type, ...) : typeRetour`, corps en `Variable`
  locales puis instructions, `Retourner expression`, fermant
  `FinFonction` ;
- `Procedure nom(param : type, ...)` (paramètres optionnels : `()`),
  même corps sans `Retourner`, fermant `FinProcedure`, appel en
  instruction par `nom(arguments)` ;
- `Enregistrement Nom` suivi de champs `Variable champ : type` (forme
  équivalente : `Type Nom est Enregistrement`), fermant
  `FinEnregistrement` ; usage par `Variable p : Nom` et accès `p.champ`
  en expression, en affectation et en paramètre ;
- `Variable nom[d1][d2] : type` ou `Variable nom : tableau[d1][d2] d'un
  type` pour les tableaux bidimensionnels (d1 lignes, d2 colonnes),
  accès `nom[i][j]` ; les tableaux 1D restent `nom[d1]` /
  `tableau[d1] d'un type` avec accès `nom[i]` ;
- sémantique : paramètres et variables locales par appel (la récursion
  de `38` l'exige), propriétés par copie de valeur (paramètres,
  affectation et retour d'enregistrement de `50`), champs scalaires
  uniquement (ni enregistrement imbriqué dans ce panel) ; les corps de
  définitions ne s'exécutent pas à leur définition, seuls les appels les
  exécutent.
