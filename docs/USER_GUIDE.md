# Guide utilisateur

Interpréteur de pseudo-code avec interface ncurses interactive et mode batch.

---

## Table des matières

- [Fonctionnalités](#fonctionnalités)
- [Installation](#installation)
- [Syntaxe du pseudo-code](#syntaxe-du-pseudo-code)
- [Exécution](#exécution)
- [Interface interactive](#interface-interactive)
- [Configuration](#configuration)
- [Mode batch](#mode-batch)
- [Exemples](#exemples)

---

## Fonctionnalités

- **Variables typées** : entier, réel, chaîne, booléen
- **Structures de contrôle** : `Si/Alors/Sinon/FinSi`, `TantQue/Faire/FinTantQue`,
  `Pour/FinPour`, `Repeter/Jusqu'a`
- **Opérateurs** : arithmétiques (`+ - * / %` et le mot-clé `mod`), comparaison (`= <> < > <= >=`),
  logique (`et`, `ou`, `non`)
- **Concaténation de chaînes** avec `+`
- **Tableaux unidimensionnels** : déclaration `Variable t[10] : entier`, accès `t[i]`
- **Fonctions et procédures** : `Fonction nom(params typés) : typeRetour` et
  `Procedure nom(params typés)`, variables locales par appel (récursion
  incluse), appels en expression, en condition et en instruction
- **Enregistrements** : `Enregistrement Nom` à champs scalaires, accès
  `p.champ` en expression, affectation, `Lire` et paramètre (par valeur,
  retour par valeur inclus)
- **Entrées/sorties** : `Afficher`, `Lire`
- **Mots-clés bilingues** : français et anglais
- **Mode strict** : détection des variables non déclarées
- **Journalisation** : fichier de log avec horodatage et niveaux (INFO/WARN/ERROR/TRACE)

**Limites du sous-ensemble** : pas de tableaux multidimensionnels, pas
d'enregistrements imbriqués (champs scalaires uniquement), pas de
définitions de routines ou d'enregistrements imbriquées, et les alias de
types non-enregistrement (`Type X est entier`) restent non supportés.
Tout dépassement est détecté comme une erreur comptée, jamais silencieuse :
définition en double ou imbriquée, fermant orphelin, appel à une routine
indéfinie, mauvais nombre ou mauvais type d'argument, champ inconnu,
`Retourner` hors fonction ou avec une valeur dans une procédure, et type
inconnu en déclaration (`Variable p : Point` sans enregistrement `Point`
défini — aucune variable n'est créée dans ce cas). Les définitions sont en
tête de programme, avant `Debut` : leur corps ne s'exécute pas à la
définition, seuls les appels l'exécutent. Les exemples `33` à `57` de
[`data/README.md`](../data/README.md) illustrent ces constructions, dont
trois programmes longs (`48` à `50`).

## Installation

### Prérequis

- `gcc` ou `clang`
- `libncurses-dev` (ou `ncurses-devel`) — uniquement pour le build interactif complet : `make build/pasi-batch` produit le binaire batch sans cette dépendance
- `make`

### Compilation

```bash
make
```

Le binaire est généré dans `build/pasi`. Variante sans interface (aucune
dépendance ncurses, même mode `--batch`) : `make build/pasi-batch`.

## Syntaxe du pseudo-code

```text
Algorithm NomAlgorithme
Variable x, y : integer
Variable s : real
Variable nom : string
Variable ok : boolean
Begin
    x <- 42
    s <- 3.14
    nom <- "Alice"
    ok <- Vrai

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

Le `Fin` (ou `End`) final est **obligatoire** : c'est la dernière instruction
non commentée du programme. Des lignes de commentaire (`//`, `#`) après le
`Fin`, ou un commentaire sur la même ligne (`Fin // terminé`), sont acceptées.
Les commentaires en fin de ligne (`//` ou `#`) sont également acceptés
après n'importe quelle instruction, hors chaîne littérale :
`Afficher 1 // un` affiche `1`, et `"a//b"` reste du texte.

Les identifiants peuvent contenir des lettres accentuées (`café`, `prénom`) :
elles font partie du nom comme les lettres ASCII. Ils peuvent aussi
commencer par `_` (ex: `_compteur`).

Limites du langage (tout dépassement est une erreur comptée, jamais une
troncature silencieuse) : ligne source de 511 caractères, nom de variable de
63 caractères (127 dans une expression), bornes de boucle `Pour` de 127
caractères, chaîne littérale ou résultat de concaténation de 511 caractères,
ligne lue par `Lire` en batch de 510 caractères (le reste de la ligne est
vidangé et une erreur est comptée), 256 variables (tableaux de 1 à 1024
éléments inclus, emplacements de paramètres et de variables locales des
appels en cours inclus), 64 routines et 32 types d'enregistrement à 16
paramètres et 16 champs au plus, profondeur d'appel de 64 au plus et
2 000 instructions. En
mode interactif, le tampon de résultats mesure 4 096 octets
(dépassement compté une fois) ; en mode batch, la sortie est écrite en flux
sans limite (voir [Mode batch](#mode-batch)).

### Types

| Mot-clé | Type | Alias anglais |
| --------- | ------ | --------------- |
| `entier` | Entier | `integer` |
| `reel` | Réel | `real`, `double` |
| `chaine` | Chaîne | `string` |
| `booleen` | Booléen | `boolean` |

Les formes accentuées `réel`, `chaîne` et `booléen` sont également acceptées.

La déclaration suit la forme `Variable nom(s) : type` : le `:` avant le
type est obligatoire. Une déclaration sans `:` (ex: `Variable x entier`)
est une erreur comptée à l'exécution de l'instruction ; l'exécution
dégradée se poursuit — en mode non strict, une assignation ultérieure crée
alors la variable avec le type de la valeur assignée. Un type inconnu
(ex: `Variable p : Point` sans enregistrement `Point` défini) est de
même une erreur comptée et ne crée pas la variable.

#### Tableaux (unidimensionnels)

Deux formes de déclaration, équivalentes : `Variable t[10] : entier`
et `Variable t : tableau[10] d'entier` (indices de `0` à `9`). La taille
est un littéral entier de 1 à 1024 : toute autre taille est une erreur
comptée à la déclaration. L'accès `t[i]` prend une expression entière
pour indice (constante, variable, calcul) ; l'élément a le type déclaré
et les assignations d'éléments suivent les mêmes conversions sans perte
que les scalaires. Sont des erreurs comptées (valeur neutre du type de
l'élément) : un indice non entier ou hors bornes, un indice appliqué à
un scalaire, et un tableau utilisé sans indice (`Afficher t`,
`t <- 5`, `Lire t`). La variable d'une boucle `Pour` reste un scalaire.

#### Fonctions, procédures et enregistrements

Les définitions se placent en tête de programme, avant `Debut`, et ne
s'exécutent pas à leur définition :

```text
Fonction carre(a : entier) : entier
    Variable b : entier
    b <- a * a
    Retourner b
FinFonction

Procedure affiche_x(p : Point)
    Afficher p.x
FinProcedure

Enregistrement Point
    Variable x : reel
    Variable y : reel
FinEnregistrement
```

La forme `Type Point est Enregistrement` est équivalente à
`Enregistrement Point`. Une variable d'enregistrement se déclare comme
n'importe quelle variable (`Variable p : Point`) et ses champs scalaires
s'utilisent partout où un scalaire va : expression (`p.x + 1`),
affectation (`p.x <- 3`), `Lire p.x`, paramètre et retour de routine par
valeur. Affecter un enregistrement à un autre du même type copie tous
les champs (les deux variables restent indépendantes).

Chaque appel crée une **portée locale** : paramètres et variables
déclarées dans le corps appartiennent à l'appel et disparaissent au
retour ; une locale masque la globale de même nom sans la modifier, et
la récursion fonctionne. L'appel d'une fonction est une expression
(`y <- carre(4)`, `Afficher carre(4)`, `Si majeur(20) Alors`) ; l'appel
d'une procédure est une instruction (`affiche_x(p)`). `Retourner expr`
termine une fonction en rendant `expr` (sans `Retourner`, la valeur par
défaut du type de retour est rendue) ; dans une procédure, `Retourner`
sans valeur est admis, avec une valeur c'est une erreur comptée. Sont
des erreurs comptées : routine indéfinie (résultat neutre du type
attendu), mauvais nombre ou mauvais type d'argument (le corps n'est pas
exécuté), champ inconnu, accès à un champ d'une variable non
enregistrement, enregistrement utilisé sans nom de champ
(`Afficher p`), affectation d'un scalaire à un enregistrement, tableau
d'enregistrements et enregistrement imbriqué dans un autre. Dans un
court-circuit (`et`/`ou`), un appel du membre droit non évalué n'est
pas exécuté.

#### Règles de typage

Une variable garde le type de sa déclaration. À l'assignation, seules les
conversions sans perte sont acceptées : un entier peut être affecté à un
réel, et un réel de valeur entière (ex. `6.0`) à un entier. Toute autre
combinaison (chaîne vers entier, réel non entier vers entier, entier vers
booléen ou chaîne…) est une **erreur comptée** : la variable conserve sa
valeur précédente. Il en va de même pour les opérations incompatibles —
arithmétique sur une chaîne ou un booléen (`"a" - "b"`, `Vrai + 1`),
`%` sur un réel, comparaison entre types différents (`"a" = 1`),
condition de type chaîne — qui produisent un résultat neutre (`0`/`Faux`)
avec erreur comptée, jamais de valeur silencieuse. Exception : `+` avec
au moins une chaîne est la concaténation. Les bornes d'une boucle `Pour`
doivent être des entiers, et son pas (`pas …`) un entier non nul : un pas
nul ou non numérique est une erreur comptée dès le parsing (un pas de
`1` est alors appliqué pour que l'exécution termine). Le pas peut être une
expression entière (ex: `pas i`, `pas (2 + 1)`), réévaluée à chaque itération.
La borne de début d'un `Pour` est évaluée une seule fois à l'entrée ; sa borne
de fin est réévaluée à chaque itération : modifier dans le corps la variable qui
sert de borne de fin prolonge ou raccourcit donc la boucle.

Les opérateurs `et`/`ou` sont en **court-circuit** : si le membre gauche
décide déjà du résultat (`Faux et …`, `Vrai ou …`), le membre droit n'est
pas évalué et ses erreurs éventuelles (division par zéro, variable
indéfinie…) ne sont pas comptées.

Un entier qui dépasse les bornes (addition, multiplication, littéral,
`Lire`) **sature** à la valeur extrême avec une erreur comptée, au lieu
de basculer silencieusement en négatif. En mode batch, chaque erreur
comptée fait passer le code de sortie à `1` (voir
[Mode batch](#mode-batch)).

`Lire` valide la saisie selon le type déclaré : un texte non numérique
est une erreur comptée (valeur `0`), la virgule décimale est acceptée
pour les réels (`3,14`), et les booléens lisent `Vrai`/`Faux`/`True`/
`False` ou un nombre (0 = faux). En batch, une ligne d'entrée de plus de
510 caractères est tronquée à 510 caractères avec une erreur comptée, et
le reste de la ligne physique est vidangé pour que le `Lire` suivant lise
la ligne suivante (une ligne d'exactement 510 caractères reste valide).
Une fin de fichier (EOF)
sur stdin est une erreur comptée qui **arrête l'exécution**, pas une
valeur devinée.

### Mots-clés principaux

| Français | Anglais | Description |
| ---------- | --------- | ------------- |
| `Algorithme` | `Algorithm` | Déclaration de l'algorithme |
| `Variable` | `Declare` | Déclaration de variable(s) |
| `Debut` | `Begin` | Début du bloc principal |
| `Fin` | `End` | Fin du bloc principal |
| `Si … Alors` | `If … Then` | Condition |
| `Sinon` | `Else` | Branche alternative |
| `FinSi` | `EndIf` | Fin de condition |
| `Pour … de … a …` | `For … from … to …` | Boucle Pour |
| `FinPour` | `EndFor`, `Next` | Fin de boucle Pour |
| `TantQue … Faire` | `While … Do` | Boucle TantQue |
| `FinTantQue` | `EndWhile` | Fin de boucle TantQue |
| `Repeter` | `Repeat` | Boucle Repeter |
| `Jusqu'a` | `Until` | Condition de sortie |
| `Afficher` | `Output` | Affichage (expressions séparées par virgule) |
| `Lire` | `Read` | Saisie utilisateur |
| `Fonction … FinFonction` | `Function … EndFunction` | Définition de fonction (rend une valeur via `Retourner`) |
| `Procedure … FinProcedure` | `Procedure … EndProcedure` | Définition de procédure (appel en instruction) |
| `Enregistrement … FinEnregistrement` | `Record … EndRecord` | Définition de type enregistrement à champs scalaires |
| `Retourner` | `Return` | Retour de valeur depuis une fonction |
| `pas` | `step` | Pas de la boucle Pour (optionnel) |

### Opérateurs

| Catégorie | Opérateurs |
| ----------- | ----------- |
| Arithmétiques | `+`, `-`, `*`, `/`, `%`, `mod` (mot-clé), `div` (mot-clé) |
| Comparaison | `=`, `<>`, `<`, `>`, `<=`, `>=` |
| Logiques | `et` (and), `ou` (or), `non` (not) |
| Concaténation | `+` (entre chaînes) |

Les formes anglaises `and`, `or` et `not` sont également acceptées comme
synonymes de `et`, `ou` et `non`. `non` s'applique à toute la comparaison
qui suit : `non x = 1` se lit `non (x = 1)`.

La division `/` produit toujours un réel (`7 / 2` vaut `3.5`, même entre
entiers) ; le modulo `%` (ou le mot-clé `mod`, même précédence) est
l'entier du reste (`7 % 2` et `7 mod 2` valent `1`) — une
division ou un modulo par zéro signale une erreur et vaut `0`. Le modulo
exige deux entiers. La division entière `div` (même précédence que
`*`/`/`/`%`) exige deux entiers et tronque vers zéro (`10 div 3` vaut `3`,
`-10 div 3` vaut `-3`) ; une division par zéro ou un dépassement signale
une erreur et vaut `0`. Les littéraux réels acceptent la notation scientifique
(`1e3` vaut `1000.0`, `3.5E-2` vaut `0.035`). Les chaînes acceptent les
échappements `\n` (saut de ligne), `\t` (tabulation), `\"` (guillemet)
et `\\` (antislash) ; tout autre caractère échappé vaut lui-même. Les
réels s'affichent avec 10 chiffres significatifs (`1/3` donne
`0.3333333333`) : c'est un arrondi d'affichage, la valeur interne reste
un double. Entiers hors limites, opérations sur types
incompatibles et conditions de type chaîne sont des erreurs comptées
(voir [Règles de typage](#règles-de-typage)).

`Afficher` évalue chaque argument séparé par une virgule hors chaîne et hors
parenthèses : `Afficher "a,b", ("x,y")` affiche deux arguments, `a,b` et
`x,y`, sans découper les chaînes.

### Valeurs booléennes

`Vrai` / `True` / `Faux` / `False`

## Exécution

```bash
# Exécution interactive sur l'exemple 04
make run

# Exécution avec journalisation
make run-log

# Exécution batch (sans interface, sortie sur stdout)
make run-batch
```

Ou directement :

```bash
# Mode interactif
./build/pasi data/04_table_multiplication_paires_pour.txt

# Mode batch
./build/pasi --batch data/04_table_multiplication_paires_pour.txt

# Avec journalisation
./build/pasi --log trace.log data/04_table_multiplication_paires_pour.txt

# Mode strict (erreurs sur variables non déclarées)
./build/pasi --strict data/04_table_multiplication_paires_pour.txt

# Plafond d'étapes d'exécution (0 = illimité, défaut 1000000)
./build/pasi --batch --max-steps 100000 data/04_table_multiplication_paires_pour.txt

# Aide
./build/pasi --help
```

`--log` et `--max-steps` exigent un argument : sans argument, ou si le
fichier de log ne peut pas être ouvert, le programme s'arrête avant
l'exécution avec un message sur stderr et un code de sortie 1. Une
option inconnue ou un second fichier pseudo-code sont rejetés de la
même façon, au lieu d'être traités comme un nom de fichier. Le fichier
de log est fermé proprement à la sortie du programme.

## Interface interactive

Vue d'ensemble :

```mermaid
flowchart LR
    U["Utilisateur"] -->|"pasi fichier"| M["main : choix du mode"]
    M -->|"batch"| B["Exécution batch : stdout, code de sortie"]
    M -->|"interactif"| I["Interface ncurses : Code, Variables, Résultats"]
    I -->|"Espace : pas, a : auto, p : pause, r : replay, b : arrêt, n : pas-dessus"| I
    I -->|"Lire : saisie au clavier"| I
    I -->|"pages, sélection, copie presse-papiers"| I
    I -->|"q"| U
```

Pour l'architecture interne (VM, thread d'exécution pas à pas dans les
routines), voir la section Architecture du guide développeur
(`docs/DEVELOPER_GUIDE.md`).

| Touche | Action |
| -------- | -------- |
| `Tab` / `Shift+Tab` | Changer le panneau actif (Code → Variables → Résultats) |
| `↑` / `↓` | Défiler le panneau actif (ligne par ligne) |
| `Shift+↑` / `Shift+↓` | Sélectionner du texte (étendre la sélection) |
| `Page↑` / `Page↓` | Défiler le panneau actif (page par page) |
| `Origine` / `Fin` | Aller au début / à la fin du panneau actif |
| `Ctrl+C` | Copier la sélection dans le presse-papier |
| `Échap` | Effacer la sélection |
| `w` (panneau Variables/Résultats focalisé) | Basculer le wrap des longues lignes (marqueur `>` en continuation) |
| `Espace` | Exécuter une étape |
| `a` | Lancer l'auto-exécution |
| `p` | Pause / reprise |
| `r` | Replay (réinitialiser) |
| `b` | Poser / retirer un point d'arrêt sur la ligne sélectionnée (marqueur `B` en marge du panneau Code) |
| `B` | Effacer **tous** les points d'arrêt du fichier courant |
| `n` | Pas par-dessus : exécuter l'appel de la ligne sans s'arrêter dans son corps |
| `+` / `-` | Accélérer / ralentir |
| `1` / `2` / `3` | Copier tout le code / variables / résultats dans le presse-papier |
| `h` / `?` | Afficher l'aide complète (fenêtre modale) |
| `o` | Ouvrir / charger un autre fichier pseudo-code (chemin saisi ; `Echap` ou Entrée vide pour annuler) |
| `q` | Quitter |

La barre de statut affiche l'essentiel : panneau actif, vitesse, PC, mode strict,
`frames=<profondeur>` dès qu'un appel de routine est actif, `bp=<nombre>` dès qu'un
point d'arrêt est posé, `file=<chemin>` dès qu'un fichier pseudo-code est chargé,
et — dès qu'une erreur est comptée — `ERR=<nombre>` suivi de la dernière erreur
avec sa ligne source, pour repérer les échecs pendant le pas-à-pas sans journal.
L'aide complète (tous les raccourcis, navigation, exécution, presse-papier) s'affiche via `h` ou `?`
dans une fenêtre modale centrée. Fermez-la avec n'importe quelle touche.

L'interface affiche trois panneaux : le code (avec surbrillance de la ligne courante
et des mots-clés français et anglais — y compris ceux des définitions de
routines et d'enregistrements : `Fonction`, `Procedure`, `Enregistrement`, `Retourner` et
leurs fermants, comme dans les exemples `33` à `57` de `data/`), les variables et leurs valeurs, les
résultats (sorties `Afficher`). Le panneau actif est indiqué en gras dans son
titre avec l'indicateur `^v`. Les lignes sélectionnées apparaissent en vidéo
inverse. Les raccourcis `1`/`2`/`3` copient **tout** le contenu du panneau
correspondant, tandis que `Ctrl+C` ne copie que la **sélection en cours**
(presse-papier système via `xclip` sous Linux, `pbcopy` sous macOS ; sans effet
si aucun des deux n'est installé).

Le pas à pas (`Espace`) exécute une instruction à la fois, **y compris dans les
corps de fonctions et de procédures** : l'exécution se gare devant chaque
instruction du corps appelé, et ses paramètres et variables locales sont visibles
dans le panneau Variables, préfixés `[f1]`, `[f2]`… selon la profondeur d'appel
(sans préfixe pour les globales). En récursion, chaque appel ajoute sa couche
`[fN]` : on peut observer les appels imbriqués un par un, mettre en pause (`p`)
dans une frame, reprendre, ou réinitialiser (`r`) depuis n'importe quelle frame.
Un `Lire` placé dans une routine demande la saisie comme ailleurs.

Deux aides à la navigation s'ajoutent au pas-à-pas : `b` pose ou retire un point
d'arrêt sur la ligne courante (marqueur `B` en marge du panneau Code) — l'auto-exécution
(`a`) s'y arrête et met en pause, et la reprise (pas, `a`, `p`) consomme cet arrêt pour
ne pas boucler dessus ; `n` exécute « par-dessus » la ligne courante : si elle appelle
une routine, le corps appelé défile sans arrêt jusqu'au retour à l'appelant, sauf si un
point d'arrêt y est rencontré (le pas s'annule alors et la pause prend le relais). Un pas
manuel (`Espace`) ou un nouvel auto-run (`a`) annule aussi un pas par-dessus en cours.
Les points d'arrêt survivent au replay (`r`) mais sont effacés au chargement d'un autre
fichier (`o`) ; `b` et `n` ne sont pas configurables (comme `h`, `w` ou `+`/`-`).

Les lignes trop longues des panneaux Variables et Résultats sont tronquées avec
`...` par défaut. Focalisez l'un de ces panneaux et appuyez sur `w` pour
basculer le **wrap** : la ligne se poursuit sur les lignes suivantes, préfixées
du marqueur `>` pour signaler qu'il s'agit de la même variable ou du même résultat — la
valeur complète devient lisible sans élargir le terminal (retour à `w` pour
revenir à la troncature). Élargir la fenêtre rend de toute façon la ligne
entière dès qu'elle tient dans la largeur.

Tous les raccourcis sont personnalisables via la section `[shortcuts]` de
`config.ini` (ex: `step=space`, `run=a`, `pause=p`, `reset=r`,
`quit=q`). L'aide affiche les touches effectives selon votre configuration.

## Configuration

Au premier lancement interactif, un fichier de configuration est créé avec
les valeurs par défaut dans `$XDG_CONFIG_HOME/pasi/config.ini` si la
variable `XDG_CONFIG_HOME` est définie, sinon dans
`$HOME/.config/pasi/config.ini`. Il est relu à chaque démarrage
interactif ; les modifications sont prises en compte au lancement suivant.
Le mode batch ne lit pas ce fichier.

**Effet de bord au premier lancement :** si le fichier n'existe pas encore,
`pasi` l'écrit silencieusement sur le disque avec les valeurs par défaut
(aucune interaction utilisateur n'est requise). C'est le seul accès en
écriture que `pasi` effectue en dehors du fichier de log (`--log`) et du
fichier source lu en entrée. Si vous préférez ne pas avoir de fichier de
configuration, vous pouvez supprimer `config.ini` après le premier lancement :
il sera régénéré identiquement au prochain démarrage interactif.

```ini
[colors]
code_fg=blue
code_bg=black
var_fg=green
var_bg=black
result_fg=yellow
result_bg=black
status_fg=white
status_bg=black
kw_fg=cyan
kw_bg=black
type_fg=magenta
type_bg=black
str_fg=green
str_bg=black
num_fg=yellow
num_bg=black
op_fg=red
op_bg=black
var_fg2=white
var_bg2=black
bool_fg=cyan
bool_bg=black
builtin_fg=magenta
builtin_bg=black
comment_fg=blue
comment_bg=black

[shortcuts]
step=space
run=a
pause=p
reset=r
quit=q

[browser]
last_dir=/home/utilisateur
```

Les valeurs de couleur acceptées sont `black`, `red`, `green`, `yellow`,
`blue`, `magenta`, `cyan` et `white`. Une valeur invalide (couleur inconnue,
raccourci vide) est ignorée : la valeur par défaut est conservée et un
avertissement est journalisé si `--log` est actif.
Chaque raccourci est un caractère unique, sauf `space` pour la barre
d'espace (`step`). Si le fichier est absent, il est régénéré avec les
défauts ci-dessus.

**Toutes les touches de commande à caractère simple sont reconfigurables** via
`[shortcuts]` dans `config.ini`. Les noms de clé et leurs valeurs par défaut :

| Commande | Clé config.ini | Touche par défaut |
| --- | --- | --- |
| Pas à pas | `step` | Espace |
| Auto-exécution | `run` | `a` |
| Pause / reprise | `pause` | `p` |
| Replay / réinitialiser | `reset` | `r` |
| Quitter | `quit` | `q` |
| Ouvrir un fichier | `open` | `o` |
| Point d'arrêt | `breakpoint` | `b` |
| Effacer tous les points d'arrêt | `clear_breakpoints` | `B` |
| Pas par-dessus | `step_over` | `n` |
| Vitesse + | `speed_up` | `+` |
| Vitesse - | `speed_down` | `-` |
| Wrap lignes longues | `wrap` | `w` |
| Aide complète | `help` | `h` (ou `?`) |
| Copier tout le code | `copy_code` | `1` |
| Copier toutes les variables | `copy_vars` | `2` |
| Copier tous les résultats | `copy_results` | `3` |
| Copier la sélection | `copy_selection` | `Ctrl+C` |
| Effacer la sélection | `clear_selection` | `Échap` |

Valeurs spéciales acceptées : `space` (barre d'espace), `escape` (Échap),
`ctrl_c` (Ctrl+C). Une valeur vide conserve la valeur par défaut.

Les touches de navigation spéciales (Tab/Shift+Tab, flèches, PageHaut/
PageBas, Origine/Fin) ne sont pas configurables car elles utilisent des
codes de touches ncurses non représentables par un caractère simple.

La barre de statut affiche toujours les touches par défaut même si les
raccourcis reconfigurés sont personnalisés — les nouvelles touches sont
bien actives, seul leur affichage n'est pas mis à jour.

### Navigateur de fichiers (section `[browser]`)

L'option `last_dir` stocke le dernier répertoire ouvert par le navigateur de
fichiers (`o` dans l'interface interactive). À l'ouverture suivante, le
navigateur s'affiche dans ce répertoire ; s'il n'existe plus, le répertoire
courant est utilisé. Ce champ est persistant : il est écrit dans `config.ini`
à la fermeture et relu au lancement.

**Entrée `..`** : le navigateur liste une entrée `..` (sauf pour `.`) qui
permet de remonter au répertoire parent. Sélectionner `..` recharge le
navigateur dans le parent, de sorte qu'on peut parcourir l'arborescence
vers le haut comme vers le bas.

**Coloration syntaxique** (section `[colors]`): l'interface interactive
utilise 13 paires de couleurs pour la coloration du code, toutes
configurables :

| Option | Défaut | Éléments concernés |
| -------- | ------- | ------------------- |
| `code_fg` / `code_bg` | blue / black | Panneau code (arrière-plan) |
| `var_fg` / `var_bg` | green / black | Panneau variables |
| `result_fg` / `result_bg` | yellow / black | Panneau résultats |
| `status_fg` / `status_bg` | white / black | Barre de statut |
| `kw_fg` / `kw_bg` | cyan / black | Mots-clés de contrôle (`Si`, `Alors`, `TantQue`, `Pour`, `Repeter`, `Variable`, `Afficher`, `Lire`, etc.) |
| `type_fg` / `type_bg` | magenta / black | Noms de types (`entier`, `reel`, `chaine`, `booleen`, `integer`, `real`, `string`, `boolean`) |
| `str_fg` / `str_bg` | green / black | Chaînes littérales (`"texte"`) |
| `num_fg` / `num_bg` | yellow / black | Nombres (entiers, réels, notation scientifique) |
| `op_fg` / `op_bg` | red / black | Opérateurs (`<-`, `<>`, `<=`, `>=`, `+`, `-`, `*`, `/`, `%`, `=`, `<`, `>`) |
| `var_fg2` / `var_bg2` | white / black | Identificateurs de variables |
| `bool_fg` / `bool_bg` | cyan / black | Booléens (`Vrai`, `Faux`, `True`, `False`) |
| `builtin_fg` / `builtin_bg` | magenta / black | Opérateurs logiques en mots (`et`, `ou`, `non`, `and`, `or`, `not`, `mod`) |
| `comment_fg` / `comment_bg` | blue / black | Commentaires (`#`, `//`) |

## Mode batch

Le mode `--batch` exécute l'algorithme sans interface ncurses et écrit les sorties
`Afficher` sur stdout **en flux**, au fil de l'exécution : aucune limite de taille
(la limite de 4 096 octets ne concerne que le tampon de résultats de l'interface
interactive). Les instructions `Lire` lisent depuis stdin. Idéal pour les
tests automatisés et les pipelines CI.

```bash
echo "42" | ./build/pasi --batch mon_algo.txt
```

Le binaire `build/pasi-batch` (voir [Installation](#prérequis)) offre
exactement le même mode `--batch`, sans dépendre de ncurses ; lancé sans
`--batch`, il refuse explicitement (pas d'interface dans ce build).

Ici, `"42"` est envoyé sur stdin et lu par l'instruction `Lire x` du pseudo-code.
La valeur `42` est affectée à la variable `x`.

Le code de sortie du mode batch vaut `0` si aucune erreur n'a été détectée
(parsing ou exécution : variable non déclarée en mode `--strict`, division ou
modulo par zéro, erreur de type, débordement entier, bloc non fermé ou
orphelin, déclaration sans `:`, appel à une routine indéfinie, mauvais
nombre ou mauvais type d'argument, champ inconnu, construction non
supportée (alias de type…), chaîne tronquée, ligne `Lire` trop longue…), et `1` sinon. Chaque erreur comptée est d'abord détaillée sur
stderr — une ligne par erreur, au format `line <ligne>: <message>` avec la
ligne source réelle — suivie du résumé du nombre d'erreurs. Cela permet de conditionner un pipeline CI,
par exemple :

```bash
./build/pasi --batch --strict mon_algo.txt > sortie.txt || echo "échec"
```

Un plafond d'étapes d'exécution garantit la terminaison, même sur une
boucle infinie : par défaut `1000000` étapes, modifiable par
`--max-steps n` (`0` = illimité). Le dépassement du plafond est une erreur
comptée (code de sortie `1`). Les `Lire` sur une entrée épuisée (EOF)
sont aussi des erreurs comptées qui arrêtent l'exécution.

## Exemples

Cinquante-sept exemples numérotés exécutables sont fournis dans `data/`
(`01_…` à `57_…`), de l'algorithme le plus court au programme complet
combinant toutes les structures. Vingt-cinq autres fichiers (`33` à `57`)
illustrent les fonctions, procédures et enregistrements, jusqu'à trois
programmes complets (`48` à `50`) qui les combinent.

Le catalogue détaillé — notions couvertes par chaque fichier, entrées à
fournir sur stdin en mode batch et résultats attendus — se trouve dans
[`data/README.md`](../data/README.md), qui fait foi pour les exemples.
