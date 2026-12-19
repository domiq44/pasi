# Guide développeur

Documentation technique pour les contributeurs du projet `pasi`.

---

## Table des matières

- [Architecture](#architecture)
- [Structure du projet](#structure-du-projet)
- [Compilation](#compilation)
- [Tests unitaires](#tests-unitaires)
- [Qualité du code](#qualité-du-code)
- [Intégration continue (CI)](#intégration-continue-ci)
- [Conventions](#conventions)

---

## Architecture

L'application suit une architecture modulaire avec séparation des responsabilités :

| Module | Fichier | Responsabilité |
| -------- | --------- | ---------------- |
| Types et contexte | `include/app.h` | Structures `App`, `Stmt`, `Var`, `Value`, énumérations — **sans `<ncurses.h>`** : ni focus, ni pause/vitesse (notions d'UI, voir `ui.h`/`ui_event.c`) ; `App` porte le `Logger` injecté, les pointeurs `read_line` (saisie `Lire`) et `step_gate` (arrêt du pas à pas), et le champ `source_file[512]` (chemin du fichier source chargé, rempli par `file_load`) |
| Évaluateur d'expressions | `src/expr*.c` / `include/expr*.h` | Parseur descendant récursif, priorités d'opérateurs (`expr.c` orchestrateur, `eval_expr()` dans `expr_binary.c`) |
| Analyseur syntaxique | `src/parser*.c` / `include/parser*.h` | Classification, normalisation EN→FR, matching de blocs (`parser.c` orchestrateur) |
| Machine virtuelle (core) | `src/vm.c` / `include/vm.h` | Boucle `step_one()`, dispatch statements, délègue variables/routines/E-S/erreurs |
| Machine virtuelle (variables) | `src/vm_vars.c` / `include/vm_vars.h` | Recherche/creation variables, tableaux, enregistrements, frames lexicales |
| Machine virtuelle (routines) | `src/vm_routines.c` / `include/vm_routines.h` | Pile d'appels, frames, paramètres, valeurs retour, récursion |
| Machine virtuelle (E/S) | `src/vm_io.c` / `include/vm_io.h` | Affichage (`append_result`), saisie (`step_input`), affectation typée |
| Machine virtuelle (erreurs) | `src/vm_errors.c` / `include/vm_errors.h` | Anneau circulaire erreurs stockées (messages + lignes sources) |
| Journalisation | `src/log.c` / `include/log.h` | `Logger {file, app}` injecté dans `App`, variantes `log_*_at(logger, ...)` ; logs horodatés (INFO/WARN/ERROR/TRACE), aucun état global |
| Utilitaires | `src/utils.c` / `include/utils.h` | `safe_strcpy`, `safe_strcat` |
| Configuration | `src/config.c` / `include/config.h` | Fichier INI piloté par le tableau `config_fields[]` (section/clé/offset/type) ; constantes `CFG_COLOR_*` autonomes (aucun lien ncurses) ; valeur invalide = défaut conservé + `log_warn_at` |
| Interface ncurses (dessin) | `src/ui.c` / `include/ui.h` | Dessin panneaux, coloration syntaxique, barre de statut, écran d'aide, sélection texte |
| Interface ncurses (evenements) | `src/ui_event.c` / `include/ui.h` | Boucle d'evenements (touches, scroll, auto-run, resize, presse-papier), saisie de fichier, initialisation ncurses ; états `PanelState` locaux (+ pause/vitesse locales), `napms(50)` au repos, lecteur `Lire` injecté dans `App.read_line` |
| Contrôle d'exécution pas à pas | `src/exec_control.c` / `include/exec_control.h` | Thread worker qui exécute `step_one()` en se garant devant chaque instruction (hook `App.step_gate`, jetons, séquence d'arrêt `park_seq`) et remonte les demandes `Lire` au thread appelant (hand-off) ; pthread uniquement, **aucun ncurses** (SRP), testable sans terminal |
| Presse-papiers | `src/clipboard.c` / `include/clipboard.h` | Copie sélection vers presse-papiers système (xclip/pbcopy) ; dégradation silencieuse (sans effet) si aucun outil n'est installé |
| Redimensionnement | `src/resize.c` / `include/resize.h` | Gestion `SIGWINCH`, recalcul géométrie panneaux |
| Mode batch | `src/batch.c` / `include/batch.h` | Exécution sans UI, résultats sur stdout, code de sortie |
| Point d'entrée / CLI | `src/main.c` | Arguments (erreurs d'usage explicites pour `--log`/`--max-steps`), chargement fichier, orchestration, choix batch vs UI |
| Cœur sans UI (build) | `Makefile` (`-DALGO_NO_UI`) | `build/pasi-batch` et `build/tests/test_runner-core` : sources du cœur hors `ui`/`ui_event`/`exec_control`/`clipboard`/`resize`, compilées sans ncurses et liées sans `-lncurses` (vérifié par `ldd`) |

Le contexte `App*` est passé explicitement aux fonctions du cœur
(`expr`/`parser`/`vm`), de même que le `Logger` (`&app->logger`) et, pour
l'évaluateur, l'état d'analyse `ExprParser {ptr, skipping, depth}` local à
chaque appel `eval_expr` (plus aucun curseur global dans `expr.c` : deux
`App` peuvent être évaluées en alternance). La saisie `Lire` est injectée :
`App.read_line` (fonction + `read_ctx`) fourni par l'UI
(`echo`/`mvprintw`/`getnstr` dans `ui_event.c`) ou par un test ; `NULL`
signifie stdin (batch). De même, `App.step_gate` est appelé en tête de chaque
`step_one()` — y compris pour les instructions des corps appelés par la boucle
imbriquée de `vm_execute_call` — et doit rendre `1` pour continuer, `0` pour
avorter ; `reset_exec` et `parse_program` conservent les deux hooks, comme
`read_line`. Exceptions assumées, limitées au processus :
fichier de log global (`log.c`, repli des wrappers historiques), tampons
statiques de normalisation (`parser.c`) et instance `App` statique de
`main.c` (sa taille — plusieurs Mio de tableaux fixes — interdit la pile). Conséquence : un seul
programme à la fois par processus — les tests partagent donc une `App`
globale, réinitialisée entre cas (`test_reset_app` remet aussi
logger/lecteur injectés à `NULL`).

### Diagrammes d'architecture

Frontières entre modules et threads (les flèches étiquetées sont les
contrats : hooks injectés et allocation des jetons) :

```mermaid
flowchart TD
    subgraph UI["Thread UI : ui_event.c + ui.c, ncurses"]
        UIRUN["ui_run : touches, minuterie, dessin"]
        DRAW["draw_code / draw_vars / draw_results / draw_status"]
    end
    subgraph EC["exec_control.c : pthread, sans ncurses"]
        ECTL["ExecControl : thread worker, jetons, park_seq, hand-off Lire"]
    end
    subgraph COEUR["Coeur : vm.*, expr.c, parser.c, sans ncurses ni threads"]
        VM["step_one (dispatch)"]
        VMV["vm_vars : find/add_var, arrays, records"]
        VMR["vm_routines : frames, calls, returns"]
        VMI["vm_io : append_result, step_input, assign"]
        VME["vm_errors : ring buffer"]
        EXPR["eval_expr"]
        PARSE["parse_program"]
    end
    subgraph BATCH["Mode batch : main.c + batch.c"]
        MAIN["CLI : --batch, --strict, --log, --max-steps"]
        BATCH["run_batch : stdout, code de sortie"]
    end
    UIRUN -->|"grant_step, wait_parked_since"| ECTL
    ECTL -->|"worker : step_one en boucle"| VM
    VM -->|"hook step_gate : park avant instruction"| ECTL
    VM -->|"hook read_line : demande de saisie"| ECTL
    ECTL -->|"hand-off need_input"| UIRUN
    UIRUN --> DRAW
    DRAW -->|"lit App seulement worker garé ou terminé"| VM
    EXPR --> VM
    MAIN --> PARSE
    MAIN --> BATCH
    BATCH -->|"step_one direct, sans gate"| VM
```

Règle d'entretien : toute modification des frontières entre modules ou
threads met à jour ces diagrammes dans le même commit.

### Contrats internes à connaître

- `error_count` est remis à zéro en tête de `parse_program`, incrémenté par
  la validation de blocs et par les erreurs d'exécution, et conservé par
  `reset_exec` : `run_batch` s'en sert pour le code de sortie du mode batch
  (sémantique utilisateur dans le guide utilisateur).
- Le mode interactif n'exécute jamais `step_one()` sur le thread UI :
  `exec_control` pose `step_gate`/`read_line` et fait tourner un worker qui se
  gare devant chaque instruction (`park_seq` incrémenté à chaque arrêt) ;
  `ui_run` ne dessine ni ne lit `App` que worker garé ou terminé, distribue les
  jetons (pas manuel/auto, point d'arrêt `b` et pas par-dessus `n` locaux à la
  boucle : prédicats `ui_breakpoint_*`/`ui_step_over_should_stop` testés sans
  terminal) et répond aux demandes `Lire` sur le thread UI
  (hand-off `need_input`). Reset/chargement : `exec_control_stop()` (réveil +
  joint) avant `reset_exec()`, puis `exec_control_start()` ; le batch n'a ni
  thread ni gate.
- `classify()` teste les mots-clés de structure **avant** la détection
  d'assignation, et ses scans de `<-`/`=` ignorent les chaînes littérales :
  `Si x = 1 Alors` n'est pas une assignation.
- Les définitions de routines et d'enregistrements ont leurs propres
  types de statement (`ST_ROUTINE_DEF`/`ST_ROUTINE_END`,
  `ST_RECORD_DEF`/`ST_RECORD_END`, `ST_RETURN`, `ST_CALL`) :
  `parse_program` enregistre les routines (`App.routines`) et les types
  d'enregistrement (`App.record_types`, champs scalaires lus dans le
  corps), compte les définitions imbriquées, en double et les fermants
  orphelins, et résout les types de paramètres/retour après coup
  (`resolve_routine_types`). Les corps restent dans la liste de
  statements ; le flot principal les saute via le `jump` de l'en-tête,
  les appels y entrent avec une frame (params + locales au-dessus des
  globales). Les alias de types non-enregistrement (`Type X est entier`)
  restent `ST_UNSUPPORTED` et comptés. Les motifs de définition exigent
  une forme d'en-tête (`<mot-clé> <nom>` suivi de `(`, `:` ou fin de
  ligne) pour ne pas capturer les variables homonymes (`fonction <- 5`).
  En expression, un identifiant suivi de `(` exécute la routine via
  `vm_execute_call` (copie des arguments, frame poussée, corps déroulé
  par `step_one` récursif) ; routine indéfinie ou retour
  d'enregistrement en contexte scalaire comptent une erreur
  (`type_error`), et en court-circuit l'appel est parsé mais jamais
  exécuté. La syntaxe de `ST_DECL` est pré-parsée au parsing par
  `parser_decl.c` (champs `decl_*` du `Stmt` : noms, type élémentaire sans le
  préfixe `tableau[N] d'…`, taille du type, présence du `:`) ;
  `exec_decl_stmt` (`vm_vars.c`) résout le type et crée les
  variables à l'exécution, erreurs toujours comptées à l'exécution dans
  l'ordre du programme. `ST_DECL` accepte les types enregistrement et rejette les
  tableaux d'enregistrements ; l'accès `p.champ` est résolu côté VM
  (cible d'assignation/`Lire`) comme côté expression. Un type de
  déclaration inconnu (`type_from_str` renvoie -1, nom non enregistré)
  compte « unknown type in declaration » et ne crée pas la variable, au
  lieu du repli silencieux sur entier.
- L'appariement de blocs utilise une pile **typée et bornée** (1024) :
  fermetures orphelines, blocs croisés ou non fermés sont signalés et
  laissent les `jump` à `-1`, valeurs gardées côté VM (pas de saut hors
  tableau, exécution dégradée mais terminante).
- `/` et `%` par zéro sont gardés dans `expr.c` (log + résultat `0`).
- Les erreurs de type sont comptées dans `error_count` : arithmétique sur
  chaîne/booléen (`parse_add`/`parse_mul`), `%` non entier, comparaisons
  entre familles incompatibles, `et/ou/non` sur chaîne, condition chaîne
  (`value_truth` dans `vm.c`). Le résultat neutre (`0`/`Faux`) permet une
  exécution dégradée mais jamais silencieuse. Seul `+` avec une chaîne
  reste une concaténation (conversion texte de l'autre opérande).
- L'arithmétique entière passe par `checked_int` (`expr.c`) : calcul en
  64 bits, saturation à `INT_MAX`/`INT_MIN` + erreur comptée en cas de
  dépassement, jamais de wrap ni de débordement signé indéfini.
- L'assignation respecte le type déclaré (`assign_value` dans `vm.c`) :
  seules les conversions sans perte passent (entier → réel, réel intégral
  dans les bornes → entier) ; toute autre combinaison est une erreur
  comptée et la variable garde sa valeur. Une variable non déclarée en
  mode non strict adopte le type de la valeur assignée. Une déclaration
  sans `:` avant le type est comptée à l'exécution de `ST_DECL` (message
  diagnostiqué avec la ligne source), jamais ignorée silencieusement.
- La terminaison est bornée par un budget d'étapes : `steps` est remis à
  zéro par `reset_exec`, `max_steps` (0 = illimité) est fixé par
  `--max-steps` (défaut `DEFAULT_MAX_STEPS` dans `main.c`) ; dépassement
  = erreur comptée et arrêt. `Lire` en batch signale l'EOF (erreur
  comptée, exécution arrêtée pour ne pas boucler sur des EOF répétés) et
  les entrées invalides par `error_count` (valeur zéro du type déclaré,
  exécution poursuivie) ; une ligne batch plus longue que le tampon
  (510 caractères lus par `fgets`) est vidangée jusqu'à sa fin physique
  et comptée une fois, la valeur tronquée étant assignée — une ligne
  d'exactement 510 caractères ne fait que vidanger son `\n` et reste
  valide ; la virgule
  décimale est acceptée pour les réels.
- `et`/`ou` sont en court-circuit (`ExprParser.skipping` dans `expr.c`) : quand
  le membre gauche décide du résultat, le membre droit est toujours
  traversé syntaxiquement mais ses erreurs (division/modulo par zéro,
  erreurs de type, débordement, variable indéfinie en mode strict) ne
  sont pas comptées. La profondeur de récursion du parseur descendant
  (parenthèses, chaînes unaires) est bornée par `MAX_PARSE_DEPTH` :
  au-delà, erreur comptée au lieu d'un éventuel dépassement de pile.
- Le pas d'une boucle `Pour` est validé au parsing (`parser.c`) : pas
  nul, non numérique ou hors limites = erreur comptée, avec repli sur
  un pas de 1 (ou la borne saturée) pour garantir la terminaison. La
  borne de début est évaluée une fois à l'entrée (`ST_FOR.initialized`) ;
  la borne de fin est réévaluée à chaque itération.
- **Commentaires en ligne et recherches hors chaînes** (`parser.c`) :
  `strip_inline_comment` retire un commentaire `//`/`#` terminal hors
  chaîne littérale de la copie normalisée (la ligne affichée garde le
  commentaire ; une ligne de commentaire seule reste une instruction
  `COMMENT` visible). La recherche des mots-clés `alors`/`faire` lors de
  l'extraction des conditions se fait hors chaînes
  (`find_keyword_outside_string`, frontières de mots, quotes échappées
  ignorées), de même que la normalisation EN→FR et les tests flèche/`=`.
- **Opérateurs étendus** (`expr.c`) : `mod` est un alias mot-clé de `%`
  (même précédence, même exigence d'entiers) ; les littéraux chaîne
  décodent `\n`, `\t`, `\"`, `\\` (tout autre échappé vaut le caractère
  lui-même) ; `non`/`not` en tête de `parse_cmp` s'applique à toute la
  comparaison (`non x = 1` ≡ `non (x = 1)`), le chemin unaire restant en
  repli après un opérateur binaire. Les réels sont formatés en `%.10g`
  partout où ils sont affichés (`vm.c`, `ui.c`, `clipboard.c`,
  concaténation) : arrondi d'affichage uniquement.
- **Tableaux unidimensionnels et bidimensionnels** (`vm.c`/`expr.c`) :
  `Var.elems` (alloué par `add_array_var`, possédé par l'`App`, libéré par
  `app_release_arrays` à chaque `parse_program`/`reset_exec`) et
  `Var.array_dims[MAX_DIMS]` (`array_dims[0] == 0` = scalaire,
  `array_dims[1] == 0` = 1D), taille littérale 1..`MAX_ARRAY_LEN` (1024)
  par dimension en `t[n]` ou `tableau[n] d'<type>`, et
  `t[n1][n2]` / `tableau[n1][n2] d'<type>` pour le 2D.
  L'indice est une expression entière évaluée en accès comme en cible
  d'assignation/`Lire` (`resolve_array_slot`) ; indice non entier, hors
  bornes, seconde dimension sur un tableau 1D, scalaire indexé, tableau sans
  indice et taille invalide sont des erreurs comptées à valeur neutre de
  l'élément. Disposition row-major (`offset = i * colonnes + j`). La variable
  de boucle `Pour` reste scalaire ; pas de fonction/procédure dans ce
  sous-ensemble.
- Aucune troncature silencieuse : `file_load` (`file.c`) lit les fichiers
  sources par morceaux dans un buffer dynamique (plus de limite statique de
  1 Mio ; garde-fou contre l'allocation infinie par `FILE_MAX_SIZE`),
  dépassement de `MAX_STMTS` diagnostiqué au parsing,
  dépassement de `MAX_VARS` diagnostiqué en déclaration et à la création
  implicite en boucle `Pour` (`vm.c`, jamais de déréférence de `NULL`).
  En mode batch, les sorties `Afficher` partent en flux sur stdout
  (`App.output_fp`, sans limite) ; seul le tampon de résultats interactif
  (4 096 octets) peut tronquer, compté une seule fois (`results_truncated`
  dans `append_result`, réinitialisé par `reset_exec`). Les lignes source
  >511 caractères (y compris après expansion des mots-clés anglais), les
  noms de variables >63 caractères, les bornes `Pour` >127 caractères, les
  identifiants et littéraux numériques >127, les chaînes littérales >511
  et les résultats de concaténation >511 (`make_str` dans `expr.c`, erreur
  comptée sauf en branche court-circuitée `et`/`ou`) sont tronqués avec
  erreur comptée au parsing/à l'évaluation.
- **CLI stricte sur les arguments à valeur** (`main.c`) : `--log` ou
  `--max-steps` sans argument suivant, ou `--log` dont le fichier ne peut
  pas être ouvert, arrêtent le programme avant le chargement avec un
  message sur stderr et un code de sortie 1. Une option inconnue
  (tout `-…` non reconnu) et un second fichier pseudo-code sont rejetés
  de la même façon, sans écrasement silencieux du premier. Le fichier de log ouvert est
  fermé à la sortie du processus (`atexit`), quel que soit le chemin de
  retour.
- **Diagnostics conservés dans `App`** : chaque `log_error_at` est copié dans un
  anneau des `MAX_STORED_ERRORS` dernières erreurs (message + ligne source
  physique via `Stmt.src_line`, renseigné par `parse_program` y compris après
  des lignes vides) via `log_error_at(&app->logger, ...)`
  (`parse_program`, `step_one` et `eval_expr` appellent d'abord
  `logger_bind_app(&app->logger, app)`). Le batch
  imprime cet anneau sur stderr (`line N: message`, `batch.c`) en plus du
  résumé de `main.c`, et la barre de statut UI affiche `ERR=<n>` + la dernière
  erreur. L'anneau est vidé par `parse_program` uniquement (les diagnostics
  de parsing survivent donc à `reset_exec`, comme `error_count`).
- **Boucles `Pour` imbriquées dans `TantQue` / `Repeter`** : au redémarrage
  de la boucle extérieure (`ST_ENDWHILE`, `ST_UNTIL`), les drapeaux
  `FOR.initialized` des `Pour` internes sont remis à zéro afin que chaque
  itération réinitialise correctement l'indice de boucle (correction
  `vm.c` lignes ~528-540 et ~670-690).
- **`fb_list_dir` (`file.c`/`file_browser.c`) : `path` est copié dans un
  buffer local `path_buf` avant d'être utilisé (ouverture du répertoire,
  calcul du parent `..`, jointure des chemins) car `path` peut pointer
  vers `browser->entries[sel_idx].full_path`, lequel est réécrit pendant
  la boucle de listage et corromprait sinon `path` lui-même.

### Coloration syntaxique (ncurses UI)

La fonction `draw_code()` dans `src/ui.c` implémente un lexeur complet
pour la coloration syntaxique style IDE. Elle utilise 13 paires de
couleurs ncurses (paires 5–13), toutes configurables via `config.ini`
(section `[colors]`):

| Paire | Option config | Défaut | Catégorie |
| ----- | ------------- | ------ | --------- |
| 5 | `kw_fg` / `kw_bg` | cyan / black | Mots-clés de contrôle (`Si`, `Alors`, `TantQue`, `Pour`, `Repeter`, `Variable`, `Afficher`, `Lire`, etc.) et définitions de routines/enregistrements (`Fonction`, `Procedure`, `Enregistrement`, `Retourner`, `Type` et fermants `FinFonction`/`EndFunction`…, FR/EN) — sauvegardés/restaurés comme les autres couleurs via `config_save`/`config_load` (aller-retour `kw_fg`/`kw_bg` couvert par `test_config_save_load`) |
| 6 | `type_fg` / `type_bg` | magenta / black | Types (`entier`, `reel`, `chaine`, `booleen`, `integer`, `real`, `string`, `boolean`) |
| 7 | `str_fg` / `str_bg` | green / black | Chaînes littérales (`"texte"`) |
| 8 | `num_fg` / `num_bg` | yellow / black | Nombres (entiers, réels, notation scientifique) |
| 9 | `op_fg` / `op_bg` | red / black | Opérateurs (`<-`, `<>`, `<=`, `>=`, `+`, `-`, `*`, `/`, `%`, `=`, `<`, `>`) |
| 10 | `var_fg2` / `var_bg2` | white / black | Identificateurs de variables |
| 11 | `bool_fg` / `bool_bg` | cyan / black | Booléens (`Vrai`, `Faux`, `True`, `False`) |
| 12 | `builtin_fg` / `builtin_bg` | magenta / black | Opérateurs logiques en mots (`et`, `ou`, `non`, `and`, `or`, `not`, `mod`) |
| 13 | `comment_fg` / `comment_bg` | blue / black | Commentaires (`#`, `//`) |

Le lexeur reconnaît :

- Mots-clés par catégories (contrôle, types, booléens, builtins) via
  `ui_highlight_token()` (dans `ui.h`, testable sans ncurses) — matching
  insensible à la casse, accents `É`/`À` repliés sur `é`/`à` (le lexeur
  couvre aussi les mots-clés des exemples `data/33` à `50`)
- Chaînes avec guillemets doubles (guillemets échappés `\"` inclus, sans fermer la chaîne)
- Nombres entiers, décimaux, notation scientifique (`1e10`, `3.5E-2`)
- Opérateurs multi-caractères (`<-`, `<>`, `<=`, `>=`) détectés avant les mono-caractères
- Ponctuation (`()`, `:`, `;`, `,`)
- Commentaires à partir de `#` ou `//` jusqu'à la fin de ligne
- Identificateurs non reconnus comme mots-clés → coloration variable
  (un nom de type d'enregistrement utilisateur, ex. `Point`, reste en
  catégorie variable : l'UI n'a pas de table des types définis)

La sélection de la couleur se fait via un tableau de correspondance
`token_colors[]` évitant les `switch` répétitifs (lint `bugprone-branch-clone`).
Les attributs `A_BOLD` s'appliquent aux mots-clés et booléens.

### Interface ncurses

L'interface propose trois panneaux : Code (gauche), Variables (haut-droit),
Résultats (bas-droit), plus une barre de statut en bas.

#### Panneaux scrollables et focalisables

- Navigation : `Tab` / `Shift+Tab` pour cycler le focus
- Défilement par panneau : `Up`/`Down`, `PgUp`/`PgDn`, `Home`/`End`
- Indicateurs visuels : titre du panneau focalisé en **gras** avec flèches `^v`,
  ligne sélectionnée en vidéo inverse

#### Sélection de texte et copie

- `Shift+Up` / `Shift+Down` : étendre la sélection (lignes)
- `Escape` : effacer la sélection
- `Ctrl+C` : copier les lignes sélectionnées vers le presse-papiers système
  (`xclip -selection clipboard` sur Linux, `pbcopy` sur macOS ; sans effet si
  aucun des deux n'est installé)
- La sélection est effacée automatiquement au changement de focus ou au replay
- Wrap optionnel (`w`, panneaux Variables/Résultats focalisés) : les longues
  lignes sont tronquées (`...`) par défaut ; `w` bascule un rendu multi-lignes
  dont les continuations sont préfixées du marqueur `>` (état local `wrap_lines` dans
  `ui_run`, jamais dans `App` ; scroll/sélection restent en items, l'attribut
  inverse du curseur couvre toutes les lignes de l'item) ; rendu testé dans
  `test_ui.c` (`test_draw_vars_wraps_long_record_line`,
  `test_draw_results_wraps_long_line`, `test_draw_vars_truncates_long_record_line`)

#### Barre de statut minimaliste

Format : `[Focus] speed=Xms pc=Y/Z [STRICT] [frames=N] [file=<chemin>] [h]help [ERR=n last: ...]`

- Focus : Code / Variables / Resultats
- Vitesse d'exécution courante
- Compteur d'instructions (PC / total)
- Indicateur mode strict si actif
- `ERR=<total>` + dernière erreur stockée (ligne source + message) dès qu'une
  erreur est comptée
- Troncature par ellipsis si largeur insuffisante

#### Écran d'aide modal

- `h` ou `?` : affiche une superposition avec raccourcis classés
  (Navigation, Exécution, Sélection/Copie, Panneaux, Divers)
- Attend une touche pour fermer (toute touche = retour)

#### Enum `FocusPanel` et état `PanelState`

Déclarée dans `include/ui.h` (avec `<ncurses.h>`) pour éviter les
avertissements `clang-tidy` `bugprone-easily-swappable-parameters` sur les
paramètres `int` adjacents des fonctions de dessin ; `app.h` ne la connaît
plus. Chaque panneau a son `PanelState {scroll, sel_start, sel_end,
selecting}` **local à `ui_run`** (`ui_event.c`), manipulé par les helpers
communs `panel_extend_up/down` (bornes + suivi du scroll),
`panel_reset`/`panel_clear_selection` et `ui_count_result_lines`
(testés dans `test_ui_event.c`), ainsi que les prédicats de points d'arrêt
(`ui_breakpoint_toggle/at/count/should_pause`) et de pas par-dessus
(`ui_step_over_should_stop`) de la même TU. Pause et vitesse (`paused`/`speed_ms`) sont
aussi des variables locales de la boucle d'événements, pas des champs de
`App`. Au repos, la boucle fait `napms(50)` (pas de busy-loop à 100 % de
CPU) ; les fenêtres sont créées bornées au terminal et les `draw_*`
tolèrent `NULL`.

#### Thread d'exécution pas à pas (`exec_control`)

Le pas à pas interactif descend **dans** les corps de routines et la récursion :
`vm_execute_call` déroulant le callee par `step_one()` imbriqués, garder le
worker devant chaque instruction du callee suffit à observer highlight et
variables de frame. Le module `exec_control` (SRP : synchronisation thread/gate
uniquement, aucun ncurses) fournit un `ExecControl` opaque : `start` installe
`App.step_gate`/`App.read_line` et lance le worker ; le gate gare le worker
(`park_seq++`) devant chaque instruction et attend un jeton
(`grant_step`/`discard_tokens`). Le thread appelant n'observe `App` que worker
garé ou terminé (`wait_parked`/`is_done`) ; pour échantillonner après chaque
pas sans rater un arrêt périmé, capturer `park_seq`, accorder le jeton, puis
`wait_parked_since(seq)` jusqu'au prochain arrêt. `Lire` est délégué au thread
appelant : le worker pose `need_input` et attend `provide_input` (le prompt
ncurses `ui_read_line` reste donc sur le thread UI). `stop` réveille le worker
(`shutdown`), l'avorte au gate suivant et le joint ; reset/chargement de fichier
passent par `stop` → `reset_exec` → `start` pour qu'aucun ancien `step_one()`
ne reprenne sur le nouvel état. Côté affichage, `draw_vars` préfixe les slots de
frame `[f<profondeur+1>]` (globales sans préfixe, mapping ligne↔index inchangé)
et la barre de statut ajoute `frames=<n>` pendant un appel. Tests du module :
`tests/test_exec_control.c` (thread réel sans terminal : entrée en fonction,
récursion, hand-off `Lire`, arrêt propre) ; le hook nu est testé dans
`test_vm.c` (`GateProbe`). Séquence d'un pas manuel (simplifié) :

```mermaid
sequenceDiagram
    participant UI as Thread UI ui_event
    participant EC as ExecControl
    participant W as Worker
    participant VM as VM step_one
    UI->>EC: start, hooks step_gate et read_line posés
    EC->>W: démarre le thread
    W->>VM: step_one
    VM->>W: step_gate avant la 1re instruction
    W->>EC: park, park_seq incrémenté
    EC-->>UI: wait_parked_since rend la nouvelle séquence
    UI->>UI: redessine les panneaux, App stable
    UI->>EC: grant_step, un jeton
    EC-->>W: réveille
    W->>VM: exécute l'instruction, step_one suivant
    VM->>W: step_gate avant l'instruction suivante
    W->>EC: park, park_seq incrémenté
    EC-->>UI: wait_parked_since rend la nouvelle séquence
    alt Instruction Lire atteinte, y compris en callee
        VM->>EC: hook read_line, need_input posé
        EC-->>UI: demande de saisie
        UI->>EC: provide_input, ligne tapée au clavier
        EC-->>W: réponse consommée par step_input
    end
    opt Reset ou chargement de fichier
        UI->>EC: stop, shutdown et broadcast
        EC->>W: gate avorte au prochain arrêt
        W-->>EC: thread joint
        UI->>VM: reset_exec sur le worker arrêté
        UI->>EC: start, nouveau worker
    end
```

## Structure du projet

```text
├── include/              # En-têtes publics
│   ├── app.h             # Types et structures (prototypes dans les en-têtes de module)
│   ├── expr*.h           # eval_expr() et sous-modules (utils/primary/unary/binary)
│   ├── parser*.h         # parse_program(), classify() et sous-modules
│   ├── vm*.h             # find_var(), add_var(), reset_exec(), step_one() et sous-modules
│   ├── log.h             # Logger {file, app}, variantes log_*_at(logger, ...), aucun etat global
│   ├── utils.h           # safe_strcpy(), safe_strcat()
│   ├── config.h          # config_load(), config_save(), config_color_from_name()
│   ├── exec_control.h    # exec_control_create/start/stop, jetons, hand-off Lire
│   ├── ui.h              # ui_init(), ui_run(), ui_cleanup(), ui_prompt_load(), draw_code(), draw_vars(), draw_results(), draw_status(), draw_help()
│   ├── clipboard.h       # clipboard_copy(), clipboard_available()
│   └── resize.h          # resize_handle()
├── src/                  # Implémentation
│   ├── expr.c / expr_*.c # Évaluateur d'expressions (orchestrateur + utils/primary/unary/binary)
│   ├── parser.c / parser_*.c # Analyseur syntaxique (orchestrateur + classify/normalize/extract/decl/blocks/routines/records/utils)
│   ├── vm.c              # Machine virtuelle (core: step_one, dispatch)
│   ├── vm_vars.c         # VM: variables, tableaux, enregistrements, frames lexicales
│   ├── vm_routines.c     # VM: pile d'appels, frames, paramètres, retour, récursion
│   ├── vm_io.c           # VM: E/S (Afficher, Lire, assignation typée)
│   ├── vm_errors.c       # VM: anneau erreurs stockées
│   ├── log.c             # Implémentation logging
│   ├── main.c            # CLI, chargement fichier, orchestration, choix batch vs UI
│   ├── utils.c           # Utilitaires de chaînes
│   ├── config.c          # Configuration INI utilisateur
│   ├── ui.c              # Dessin ncurses (panneaux, coloration, statut, aide, sélection)
│   ├── ui_event.c        # Boucle d'évenements ncurses (touches, scroll, auto-run, resize, presse-papier, saisie fichier)
│   ├── exec_control.c    # Thread worker pas à pas (gate, jetons, hand-off Lire) ; pthread, sans ncurses
│   ├── clipboard.c       # Presse-papiers système (xclip/pbcopy)
│   ├── resize.c          # Gestion redimensionnement terminal (SIGWINCH)
│   ├── file.c            # Chargement de fichiers de pseudo-code
│   └── batch.c           # Exécution mode batch (sans UI)
├── tests/                # Tests unitaires et d'intégration
│   ├── support/          # Support Unity (test_common.h, unity_support.c)
│   │   ├── test_common.h
│   │   └── unity_support.c
│   ├── test_expr.c / test_expr_*.c # Tests expressions (un fichier par sous-module expr_*)
│   ├── test_parser.c / test_parser_*.c # Tests parser (un fichier par sous-module parser_*)
│   ├── test_vm.c / test_vm_*.c   # Tests VM (un fichier par sous-module vm_*)
│   ├── test_log.c        # Tests logging
│   ├── test_config.c     # Tests configuration
│   ├── test_ui.c         # Tests dessin ncurses + coloration
│   ├── test_ui_event.c   # Tests PanelState + comptage de lignes
│   ├── test_exec_control.c # Tests thread pas à pas
│   ├── test_clipboard.c  # Tests presse-papiers
│   ├── test_resize.c     # Tests redimensionnement
│   ├── test_batch.c      # Tests mode batch (code de sortie)
│   ├── test_utils.c      # Tests utilitaires chaînes
│   ├── test_file.c       # Tests chargement fichiers
│   ├── integration.sh    # Tests d'intégration du mode batch (codes de sortie)
│   ├── fuzz_parser.c     # Harnais de fuzzing libFuzzer (make fuzz)
│   └── test_runner.c     # Runner principal
├── data/                 # Exemples de pseudo-code
│   ├── 01_…32_*.txt      # Série ordonnée (catalogue : data/README.md)
│   └── README.md         # Catalogue des exemples et résultats attendus
├── docs/
│   ├── USER_GUIDE.md     # Guide utilisateur
│   └── DEVELOPER_GUIDE.md # Ce document
├── Makefile
├── .clang-format         # Configuration clang-format (LLVM, 2 espaces, 100 col)
├── .clang-tidy           # Configuration clang-tidy
├── PROJECT.md            # Standards du projet (tests, conventions)
├── AGENTS.md             # Rôle de l'agent Kilo dans ce workspace
├── .markdownlint.json    # Configuration markdownlint
└── build/                # Artefacts de compilation (généré)
```

## Compilation

```bash
# Build principal
make

# Binaire batch autonome, sans UI ni lien ncurses (branche -DALGO_NO_UI)
make build/pasi-batch

# Nettoyage
make clean
```

Le binaire principal est généré dans `build/pasi`. Les objets et binaires sont
dans `build/`. `build/pasi-batch` rejoue exactement le même mode `--batch`
(sans `--batch`, il refuse explicitement : l'interface n'existe pas dans ce
build) ; les objets correspondants vivent dans `build/obj-batch/`.

## Tests unitaires

```bash
# Lancer tous les tests unitaires : runner complet, puis runner cœur sans
# ncurses (suites UI exclues) ; chaque runner affiche son total d'assertions
make test
make test-core

# Tests d'intégration du batch, rejoués sur pasi ET pasi-batch
make test-integration

# Smoke test de l'interface ncurses dans un pseudo-terminal (python3)
make test-ui

# Tests headless (sans terminal requis) : cœur uniquement, suites UI ignorées
make test-headless
# Ou forcer le mode headless même avec un terminal :
ALGO_HEADLESS=1 make test

# Couverture de lignes (gcov, hors main.c)
make coverage

# Tests avec AddressSanitizer + UBSan
make sanitize

# Tests avec ThreadSanitizer (thread pas à pas, sans terminal)
make tsan
```

Le framework de test est Unity (vendored dans `vendor/unity/`, support dans `tests/support/`). Chaque module a son fichier de test (`test_<module>.c`). Les tests suivent le pattern AAA (Arrange, Act, Assert) avec les macros `TEST_ASSERT_EQUAL_INT`, `TEST_ASSERT_EQUAL_STRING`, `TEST_ASSERT_GREATER_THAN_INT`, etc.

Les tests sont isolés : `app_destroy`/`app_init` sont appelés dans `TEST_SETUP`/`TEST_TEAR_DOWN` de chaque `TEST_GROUP` pour réinitialiser l'état `App` et libérer la mémoire posée (tableaux, `record_retval`). Les messages d'échec des assertions incluent `fichier:ligne` et l'expression fautive, et le runner annonce le total (`X Tests Y Failures Z Ignored`).

Les tests d'intégration (`tests/integration.sh`, cible `make test-integration`)
exécutent les binaires réels en mode batch (`pasi` **et** `pasi-batch`, branche
`-DALGO_NO_UI`) et vérifient stdout **et** code de sortie : c'est le seul
endroit qui couvre `main.c` (chemin batch et CLI). `make test` lance aussi
`test_runner-core`, qui lie les mêmes TU cœur (`test_<module>.c`) sans les
suites ui/ui_event/exec_control/clipboard/resize et sans `-lncurses` : toute modification du cœur
doit rester verte dans les deux runners.

**Comportement sans terminal** : `make test` détecte l'absence de terminal
(`[ -t 0 ]`) et exécute alors uniquement le runner cœur (`test_runner-core`),
en ignorant les suites UI (`test_ui.c`, `test_ui_event.c`, `test_exec_control.c`)
qui nécessitent ncurses/pty. Un message informe que les tests UI sont ignorés.
Pour forcer ce comportement même avec un terminal, définissez `ALGO_HEADLESS=1`.
La cible `make test-headless` est un alias explicite de `test-core` pour cet usage.
L'interface ncurses est couverte par des tests unitaires dédiés
(`tests/test_ui.c` : fonctions de dessin et coloration syntaxique ;
`tests/test_ui_event.c` : helpers `PanelState`/comptage de lignes ;
`tests/test_exec_control.c` : thread pas à pas hors terminal) et par un
smoke test pty (`tests/ui_smoke.py`, cible `make test-ui`) : écran initial,
lancement automatique, résultat affiché, sortie propre.

### Fuzzing (parseur + VM)

Le harnais `tests/fuzz_parser.c` joue chaque entrée comme un programme
pseudo-code complet (parsing puis exécution batch avec budget
d'étapes borné) sous libFuzzer/AddressSanitizer :

```bash
make fuzz   # nécessite clang (libFuzzer), 30 s, corpus initial = data/
```

Les entrées fautives éventuelles sont écrites dans
`build/fuzz_corpus/` (et le cas échéant un rapport `crash-*`).
En CI, le fuzzing tourne dans un job dédié sur push et chaque semaine
lundi (hors PR, pour garder un retour rapide) : voir
[la section CI](#intégration-continue-ci). Pour reproduire un crash sans
libFuzzer, compiler le harnais en mode autonome (gcc suffit) et lui
fournir l'entrée fautive sur stdin :

```bash
gcc -DFUZZ_STANDALONE -Iinclude -fsanitize=address,undefined \
  tests/fuzz_parser.c src/expr*.c src/parser*.c src/vm*.c src/log.c \
  src/utils.c src/config.c -o /tmp/fuzz_harness
/tmp/fuzz_harness < build/fuzz_corpus/crash-xxxxxxxx
```

La liste des sources du harnais suit le découpage actuel du cœur
(`src/expr*.c`, `src/parser*.c`, `src/vm*.c` : un fichier par sous-module,
plus `log`/`utils`/`config`) ; la référence exhaustive reste
`BATCH_CORE_SRC`/`CORE_SRC` dans le `Makefile`, dont la cible `make fuzz`
est la forme complète (libFuzzer + `--batch` borné).

Le fuzzing complète les tests unitaires : il explore des entrées adverses
que les cas écrits à la main ne couvrent pas, en particulier sur le parseur.

### Couverture par module

| Module | Fichier de test | Contenu |
| ------ | --------------- | ------- |
| `expr.c` / `expr_utils.c` / `expr_primary.c` / `expr_unary.c` / `expr_binary.c` | `test_expr.c`, `test_expr_utils.c`, `test_expr_primary.c`, `test_expr_unary.c`, `test_expr_binary.c` | Littéraux dont notation scientifique, opérateurs dont `and/or/not`, comparaisons, concaténation, gardes `/ 0` et `% 0`, erreurs de type, débordements entiers, court-circuit `et/ou`, imbrication profonde, fins d'expression non consommées rejetées, identifiants accentués, enregistrement des diagnostics, **états `ExprParser` indépendants entre deux `App`**, **identifiant préfixé `_`**, **troncation de concaténation comptée (ignorée en court-circuit)**, **mod mot-clé**, **échappements de chaînes**, **`non` devant les comparaisons**, **format %.10g**, **appels de fonction définis exécutés, routine indéfinie comptée (dont imbriqués profonds)**, **accès champ d'enregistrement**, **erreurs de champs (scalaire, nom manquant, enregistrement nu)**, **fonction retournant un enregistrement en contexte scalaire**, **trop d'arguments**, **`non` sur nombres**, **littéraux et identifiants trop longs comptés**, **réels invalides ou hors plage**, **`INT_MIN % -1` compté sans UB** |
| `parser.c` / `parser_classify.c` / `parser_normalize.c` / `parser_records.c` / `parser_routines.c` / `parser_blocks.c` / `parser_extract.c` / `parser_decl.c` / `parser_utils.c` | `test_parser.c`, `test_parser_classify.c`, `test_parser_normalize.c`, `test_parser_records.c`, `test_parser_routines.c`, `test_parser_blocks.c`, `test_parser_extract.c`, `test_parser_decl.c`, `test_parser_utils.c` | Classification dont `Si/TantQue/Jusqu'a` avec `=`, frontières de mots-clés et capitales accentuées (`Écrire`), normalisation EN→FR, matching typé et diagnostics de blocs avec lignes physiques, `Fin` suivi de commentaires, lignes/bornes/noms trop longs comptés, dépassement de `MAX_STMTS`, **classification des définitions de routines/enregistrements (`ST_ROUTINE_DEF`…, variables homonymes libres), enregistrement des routines/types au parsing, fermants orphelins, définitions imbriquées et en double comptées**, **champs d'enregistrement malformés, non scalaires ou en double**, **définition d'enregistrement non fermée**, **types de paramètres/retour inconnus**, **dépassements comptés (`MAX_ROUTINES`, `MAX_RECORD_TYPES`, paramètres, champs)**, **alias `Type` non-enregistrement compté** |
| `vm.c` / `vm_vars.c` / `vm_routines.c` / `vm_io.c` / `vm_errors.c` | `test_vm.c`, `test_vm_vars.c`, `test_vm_routines.c`, `test_vm_io.c`, `test_vm_errors.c` | Assignation typée, boucles (dont pas invalide et longs tokens), conditions, E/S batch (`Lire` : EOF, invalide, virgule décimale, débordement), **saisie `Lire` via `read_line` injecté (valeur et EOF)**, plafond d'étapes, dépassements `MAX_VARS` (y compris variable de `Pour`), tampon de résultats interactif, mode strict, `Afficher` avec virgules en chaîne et longues chaînes, types accentués via `Lire`, identifiants accentués, programmes anglais, diagnostics d'exécution stockés, **réinitialisation `FOR` dans boucles externes**, **déclaration sans `:` comptée (y compris indentée)**, **ligne `Lire` trop longue vidangée et comptée**, **commentaires en ligne**, **tableaux (`t[n]`, `tableau[n] d'…`, accès/bornes/`Lire` élément)**, **borne de fin `Pour` réévaluée**, **fonctions (expression, condition, récursion, chute sans `Retourner`), procédures (appel nu, boucle interne), portée locale masquant la globale, enregistrements (champs, `Lire` champ, copie par valeur, paramètre/retour par valeur)**, **erreurs comptées : mauvais nombre/type d'arguments, champ inconnu, scalaire vers enregistrement, tableau d'enregistrements, `Retourner` avec valeur en procédure, appel court-circuité non exécuté**, **type inconnu compté**, **tableaux multidimensionnels comptés**, **variables nommées comme des mots-clés absents**, **profondeur d'appel bornée (`MAX_CALL_DEPTH`) et table des variables pleine à l'appel comptées**, **retour d'enregistrement invalide**, **argument enregistrement vers paramètre scalaire**, **réel entier accepté en paramètre entier**, **appel nu malformé, trop d'arguments ou chaînes à ponctuation interne**, **cibles de champ invalides**, **`Lire` invalides (réel/booléen) et `Lire` tableau sans indice**, **hook `step_gate` (comptage des pas imbriqués en callee, avortement)** |
| `log.c` | `test_log.c` | Initialisation, niveaux, timestamp, NULL, enregistrement dans l'anneau de l'App liée, **`Logger` explicite (`log_error_at`, NULL-safe)** |
| `config.c` | `test_config.c` | Valeurs par défaut, aller-retour de toutes les couleurs, repli blanc, chargement INI personnalisé, création du fichier par défaut (répertoires inclus), **validation : couleur inconnue/raccourci vide = défaut conservé**, **aller-retour fichier `config_save`/`config_load` des couleurs de mots-clés (`kw_fg`/`kw_bg`)** ; `ui_event.c` (helpers `PanelState`, comptage de lignes) est couvert par `test_ui_event.c`, la coloration (`ui_highlight_token`, mots-clés routines/enregistrements inclus) par `test_ui.c`, `exec_control.c` (thread pas à pas : entrée en fonction, récursion, hand-off `Lire`, arrêt propre) par `test_exec_control.c`, `batch.c` par `test_batch.c` (dont `Lire` injecté), `clipboard.c` (dont `clipboard_format_var`, formatage des variables sur `FILE*`, enregistrements inclus) par `test_clipboard.c` |
| `utils.c` / `file.c` / `resize.c` | `test_utils.c`, `test_file.c`, `test_resize.c` | Copies/concaténations bornées et leurs troncatures comptées (`utils.c`) ; chargement de fichiers (`file.c`) ; géométrie de redimensionnement (`resize.c`) |

Les compteurs de cas et d'assertions sont volatils : ils sont affichés par
chaque runner à l'exécution (`make test`, `make test-core`) et détaillables
par fichier (`grep -c TEST_CASE tests/test_*.c`) ; ils ne sont donc pas
recopiés dans ce guide.

La couverture de lignes (`make coverage`, gcov) suit tous les modules `CORE_SRC` (`main.c` exclu) et affiche le détail par module à l'exécution ; qualitativement, le cœur (`expr`/`parser`/`vm`/`config`/`log`/`utils`) est le mieux couvert, `exec_control.c` et `clipboard.c` sont intermédiaires, `ui.c` est faiblement couvert (panneaux dessinés et wrappés par les TU sous `TERM=xterm` forcé, tronqués à la largeur intérieure) et `ui_event.c` reste l'angle mort connu (boucle `ui_run` seulement exercée par le smoke test pty non instrumenté). Elle ne garantit pas les combinaisons sémantiques (ex. `Si` + opérateur `=`), d'où les tests d'exécution de bout en bout dans les fichiers `test_vm*.c`. Chaque module a ses TU dans `test_<module>.c` (un fichier par sous-module `expr_*`/`parser_*`/`vm_*`) et nulle part ailleurs. Le gate de `make coverage` (`tests/coverage_check.py`) est bloquant : cœur (`expr`/`parser`/`vm`/`log`/`config`/`utils`) ≥ 88 % et global `CORE_SRC` ≥ 69 % de lignes couvertes, seuils fixés avec ~2 points de marge sous la mesure courante.

### Écrire un nouveau test

```c
/**
 * @brief Description courte du test
 * @details Détails sur ce que fait le test
 */
TEST_GROUP(expr_tests);

TEST_SETUP(expr_tests)
{
  app_destroy(&app);
  app_init(&app);
}

TEST_TEAR_DOWN(expr_tests)
{
}

TEST(expr_tests, test_nom_du_test)
{
  // Given
  const char *input = "42";

  // When
  Value result = eval_expr(&app, input);

  // Then
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(42, result.i);
}

TEST_GROUP_RUNNER(expr_tests)
{
  RUN_TEST_CASE(expr_tests, test_nom_du_test);
}
```

## Qualité du code

```bash
# Formatage (clang-format)
make format

# Analyse statique (clang-tidy, utilise .clang-tidy)
make lint

# Analyse statique (cppcheck)
make cppcheck

# Toutes les vérifications
make quality
```

Le CI GitHub Actions exécute `make format && git diff --exit-code` pour vérifier que le code est déjà formaté.

### Cibles Makefile

| Cible | Description |
| ------- | ------------- |
| `make` | Compilation du binaire principal |
| `make clean` | Suppression de `build/` |
| `make run` | Exécution interactive sans fichier (choix interactif) |
| `make run-log` | Exécution avec journalisation |
| `make run-batch` | Exécution batch sans fichier |
| `make test` | Lancement de tous les tests unitaires (runner cœur sans ncurses toujours ; runner complet avec tests UI uniquement si un terminal est détecté, sinon ignorés avec un message) |
| `make test-core` | Tests unitaires du cœur seul, sans `-lncurses` (`test_runner-core`) |
| `make test-headless` | Alias explicite de `test-core` : exécution headless, utilisable sans terminal |
| `make test-integration` | Tests d'intégration batch sur `pasi` **et** `pasi-batch` (`tests/integration.sh`) |
| `make test-ui` | Smoke test ncurses dans un pty (`tests/ui_smoke.py`) |
| `make coverage` | Rapport de couverture gcov par module, gate bloquant (`tests/coverage_check.py` : cœur ≥ 88 %, global ≥ 69 %) |
| `make quality` | format + lint + cppcheck + sanitize |
| `make format` | clang-format sur tous les fichiers |
| `make lint` | clang-tidy avec `.clang-tidy` |
| `make cppcheck` | cppcheck avec `--enable=all` |
| `make sanitize` | Build + tests avec ASan + UBSan (exécute aussi `pasi-san`) |
| `make tsan` | Tests avec ThreadSanitizer (runner complet, thread pas à pas inclus) |
| `make fuzz` | Fuzzing libFuzzer du parseur + VM (nécessite clang, 30 s) |

## Intégration continue (CI)

Le projet utilise **GitHub Actions** (`.github/workflows/ci.yml`) avec les jobs :

- `build-and-test` — étapes séquentielles : build, `make test` (runners complet et cœur),
  `make test-integration` (sur `pasi` et `pasi-batch`, codes de sortie batch), `make test-ui`
  (smoke ncurses pty), format bloquant
  (`make format && git diff --exit-code`), lint **bloquant**
  (`WarningsAsErrors: '*'` dans `.clang-tidy`, code de sortie propagé),
  `cppcheck`, `make sanitize`, `make coverage` (gate bloquant, seuils ci-dessous),
  `markdownlint-cli@0.50.1` épinglé ;
  permissions du workflow limitées à `contents: read` ;
- `sanitize-from-clean` — `make clean && make sanitize` en job autonome,
  pour que la cible `sanitize` fonctionne depuis un arbre propre sans
  dépendre de l'ordre des étapes du job principal ;
- `tsan` — `make tsan` (ThreadSanitizer) en job autonome ;
- `test-matrix` — build + tests unitaires sous `gcc` et `clang` ;
- `fuzz` — `make fuzz` (libFuzzer/ASan, 30 s) sur push et chaque semaine
  lundi 06:00 UTC, hors PR ; corpus restauré entre runs (`actions/cache`,
  clé unique par run + préfixe de restauration) et artefact uploadé en
  cas d'échec (`actions/upload-artifact`, 30 jours).

Les actions sont épinglées par SHA de commit (`actions/checkout@11bd719…`
= v4.2.2). Le workflow se déclenche aussi chaque semaine (lundi 06:00 UTC)
et manuellement (`workflow_dispatch`).

Le workflow se déclenche sur chaque `push` et `pull_request` vers `main`
(la branche `develop`, déclarée dans le workflow, n'existe pas encore).

## Conventions

Voir `PROJECT.md` pour les standards complets. Résumé :

- **Cartouche de fichier** obligatoire (`@file`, `@brief`, `@details`)
- **Commentaire de fonction** obligatoire (`@brief`, `@details`)
- **Pattern AAA** dans les tests (Given / When / Then)
- **1 fonction par scénario de test**
- **Un fichier de test par module**
- **Accolades obligatoires** sur toutes les structures de contrôle (`if`, `else if`, `else`, `for`, `while`, `do-while`) — même pour une seule instruction (lint `readability-braces-around-statements`, `readability-inconsistent-ifelse-braces` traités comme erreurs via `-warnings-as-errors`)
- Formatage : LLVM, 2 espaces, 100 colonnes, Allman braces
- Documentation : format Markdown, validée par `markdownlint`
