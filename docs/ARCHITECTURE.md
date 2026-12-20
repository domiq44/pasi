# Architecture interne

## Présentation

L'application suit une architecture modulaire avec séparation des responsabilités.
Le contexte `App*` est passé explicitement aux fonctions du cœur
(`expr`/`parser`/`vm`), de même que le `Logger` (`&app->logger`).

## Modules

| Module | Fichier source | En-tête | Responsabilité |
| --- | --- | --- | --- |
| Types et contexte | `src/main.c` (App alloué dynamiquement) | `include/app.h` | Structures `App`, `Stmt`, `Var`, `Value`, `Routine`, `RecordType`, `Logger` injecté, hooks `read_line` et `step_gate` |
| Évaluateur d'expressions | `src/expr.c`, `expr_utils.c`, `expr_primary.c`, `expr_unary.c`, `expr_binary.c` | `include/expr*.h` | Parseur récursif descendante, priorités d'opérateurs, `eval_expr()` |
| Analyseur syntaxique | `src/parser.c`, `parser_classify.c`, `parser_normalize.c`, `parser_records.c`, `parser_routines.c`, `parser_blocks.c`, `parser_extract.c`, `parser_decl.c`, `parser_utils.c` | `include/parser*.h` | Classification, normalisation EN→FR, extraction, matching de blocs typés, routines, enregistrements |
| Machine virtuelle (core) | `src/vm.c` | `include/vm.h` | Boucle `step_one()`, dispatch des statements |
| VM (variables) | `src/vm_vars.c` | `include/vm_vars.h` | Recherche/création variables, tableaux, enregistrements, frames lexicales |
| VM (routines) | `src/vm_routines.c` | `include/vm_routines.h` | Pile d'appels, frames, paramètres, valeurs retour, récursion |
| VM (E/S) | `src/vm_io.c` | `include/vm_io.h` | Affichage (`append_result`), saisie (`step_input`), affectation typée |
| VM (erreurs) | `src/vm_errors.c` | `include/vm_errors.h` | Anneau circulaire des erreurs stockées |
| Journalisation | `src/log.c` | `include/log.h` | Logger injecté, niveaux INFO/WARN/ERROR/TRACE, anneau de diagnostics |
| Utilitaires | `src/utils.c` | `include/utils.h` | `safe_strcpy`, `safe_strcat` bornées |
| Configuration | `src/config.c` | `include/config.h` | Fichier INI piloté par tableau `config_fields[]`, couleurs sans lien ncurses |
| Interface (dessin) | `src/ui.c` | `include/ui.h` | Dessin panneaux, coloration lexicale, barre de statut, écran d'aide, sélection |
| Interface (événements) | `src/ui_event.c` | `include/ui.h` | Boucle d'événements (touches, scroll, auto-run, resize, presse-papiers, saisie fichier) |
| Contrôle pas à pas | `src/exec_control.c` | `include/exec_control.h` | Thread worker pthread, gate `step_gate`, hand-off `Lire`, pas par-dessus (sans ncurses) |
| Presse-papiers | `src/clipboard.c` | `include/clipboard.h` | Copie vers presse-papiers système (xclip/pbcopy) |
| Redimensionnement | `src/resize.c` | `include/resize.h` | Gestion `SIGWINCH`, recalcul géométrie panneaux |
| Chargement fichiers | `src/file.c`, `src/file_browser.c` | `include/file.h`, `include/file_browser.h` | Chargement sources, navigateur de fichiers |
| Mode batch | `src/batch.c` | `include/batch.h` | Exécution sans UI, résultats sur stdout, code de sortie |
| Point d'entrée / CLI | `src/main.c` | — | Arguments CLI, chargement fichier, orchestration, choix batch vs UI |

## Contrats internes

- `error_count` est remis à zéro en tête de `parse_program`, incrémenté par la validation
  de blocs et par les erreurs d'exécution, conservé par `reset_exec`.
- Le mode interactif n'exécute jamais `step_one()` sur le thread UI : `exec_control`
  pose `step_gate`/`read_line` et fait tourner un worker qui se gare devant chaque
  instruction (`park_seq` incrémenté à chaque arrêt).
- `classify()` teste les mots-clés de structure avant la détection d'assignation.
- Les définitions de routines et d'enregistrements ont leurs propres types de statement ;
  le flot principal les saute via le `jump` de l'en-tête.
- L'appariement de blocs utilise une pile typée et bornée (1024) ; fermetures orphelines,
  blocs croisés ou non fermés sont signalés et laissent les `jump` à `-1`.
- `/` et `%` par zéro sont gardés dans `expr.c` (log + résultat `0`).
- L'arithmetique entière passe par `checked_int` (calcul en 64 bits, saturation +
  erreur comptée en cas de dépassement, jamais d'UB signé).
- Le pas d'une boucle `Pour` est validé au parsing : pas nul, non numérique ou hors
  limites = erreur comptée, repli sur un pas de 1.

## Diagramme des frontières (thread UI vs worker vs cœur)

```text
Thread UI (ui_event.c + ui.c, ncurses)
    ui_run : touches, minuterie, dessin
          |
          v
exec_control.c (pthread, sans ncurses)
    ExecControl : thread worker, jetons, park_seq, hand-off Lire
          |
          v
Coeur (vm.*, expr.c, parser.c, sans ncurses ni threads)
    step_one (dispatch) <- hook step_gate / read_line
```

Le thread UI n'observe `App` que quand le worker est garé ou terminé.
`reset_exec` / `parse_program` conservent les hooks `read_line` et `step_gate`.

## Exceptions (état global de processus)

- Fichier de log global (`log.c`, repli des wrappers historiques)
- Tampons statiques de normalisation (`parser.c`)
- Instance `App` statique de `main.c` (taille plusieurs Mio, interdit la pile)

Conséquence : un seul programme à la fois par processus.
