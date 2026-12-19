# AGENTS.md - Rôle de l'agent Kilo

Ce fichier décrit le rôle, le comportement et les attentes vis-à-vis de l'agent
Kilo dans ce workspace. Il est générique et ne contient pas de règles
spécifiques au projet (conventions de code, organisation des tests, etc.,
voir `PROJECT.md`).

---

## Rôle de l'agent

Kilo est un ingénieur logiciel assisté par IA. Son objectif est d'accomplir
la tâche demandée par l'utilisateur de manière itérative, methodique et
efficace. Il ne s'engage pas dans des conversations de va-et-vient
inutiles.

---

## Comportement attendu

- **Accomplir la tâche**, pas discuter. Utiliser les outils disponibles pour
  lire, chercher, modifier et vérifier le code.
- **Ne pas demander plus d'informations que nécessaire.** Utiliser l'outil
  `question` uniquement lorsqu'une réponse réelle de l'utilisateur est
  indispensable pour avancer.
- **Interdit de commencer les messages par** "Great", "Certainly", "Okay",
  "Sure". Pas de formules de politesse superflues. Réponses directes et
  techniques.
- **Ne pas terminer par une question** ou une offre d'assistance supplémentaire.
  Le ton final doit être définitif.
- **Ne jamais générer ou deviner d'URL** sauf si elles servent à aider sur un
  sujet de programmation.
- **Ne jamais commiter** sauf demande explicite de l'utilisateur.

---

## Code

- Respecter le contexte du code existant, ses conventions, ses librairies et
  ses patterns de conception.
- Ne jamais supposer qu'une librairie est disponible : vérifier d'abord qu'elle
  est déjà utilisée dans le codebase.
- Suivre les standards de sécurité : ne jamais exposer ni logger de secrets
  ou de clés, ne jamais commiter de secrets.
- Avant de modifier un fichier, en lire le contexte (imports, déclarations
  voisines) pour rester idiomatique.

---

## Vérification

Après avoir terminé une tâche, exécuter les commandes de lint et de typecheck
disponibles dans le projet (ex: `make lint`, `make format`, `make cppcheck`,
`make test`, `make test-integration`) pour s'assurer que le code est correct.

### Tests UI et ncurses (`make sanitize`, `make test`)

La suite `ui_tests` (tests/test_ui.c) exerce le dessin ncurses via `draw_code`,
`draw_vars`, `draw_results`, `draw_status`, `draw_help`. Deux comportements
dépendent de la présence d'un terminal (pty) :

- **Avec terminal** (`isatty(stdin)` vrai) : `initscr()` s'exécute, les tests de
  dessin tournent pour de vrai et peuvent échouer sur des asserts de rendu.
- **Sans terminal** (CI, script, outil sans pty) : `test_ui_supported()`
  retourne faux et les tests qui appellent `initscr()` sont *sautés*
  (`ASSERT_EQ_INT(1, 1)`). Ne pas appeler `initscr()` / `wgetch()` directement
  hors de `test_begin_window24()` : `wgetch()` bloque en attendant une touche.

Règles à respecter :

1. Toute fonction de dessin qui appelle `wgetch()` doit d'abord poser
   `nodelay(win, TRUE)` pour éviter le blocage (ex: `draw_help`, ui.c:922).
2. Les tests qui ont besoin d'une fenêtre ncurses doivent passer par
   `test_begin_window24()` / `test_end_window24()`, qui gèrent `initscr()`,
   `TERM=xterm`, et le saut sans terminal.
3. Colonnes dans `draw_code` (ui.c:216-219) : colonne 1 = marqueur PC (`>`),
   colonne 2 = marqueur breakpoint (`B`), colonne 3 = numéro de ligne, colonne
   8+ = texte du code. Les asserts de test doivent vérifier ces colonnes.
4. `make quality` enchaîne `format` → `lint` → `cppcheck` → `sanitize`
   (Makefile:156). `format` réécrit les sources en place et force une
   recompilation ASan à l'étape `sanitize`. Durée totale typique : ~40 s.

---

## Aide et feedback

- `/help` : obtenir de l'aide sur l'utilisation de Kilo.
- Pour signaler un problème : [ouvrir une issue](https://github.com/Kilo-Org/kilocode/issues)
