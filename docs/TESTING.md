# Tests, qualité et intégration continue

## Tests unitaires

Le projet utilise un framework de test maison (`tests/support/`).
Chaque module de production a son fichier de test unitaire dans `tests/`
(un fichier par sous-module `expr_*` / `parser_*` / `vm_*`).

Conventions :

- Pattern AAA (Given / When / Then)
- Une fonction par scénario de test
- Cartouche de fichier et commentaire de fonction obligatoires
- Accolades obligatoires sur toutes les structures de contrôle

### Exécution

```bash
# Tous les tests unitaires (runner complet + runner cœur sans ncurses)
make test

# Runner cœur seul (sans ncurses, headless)
make test-core

# Alias headless explicite
make test-headless

# Forcer le mode headless même avec un terminal
ALGO_HEADLESS=1 make test
```

Sans terminal détecté, seuls les tests du cœur s'exécutent ; les suites UI
(`test_ui.c`, `test_ui_event.c`, `test_exec_control.c`) sont ignorées avec un
message.

## Framework de tests Unity

Le projet utilise Unity (vendored dans `vendor/unity/`) comme framework de
tests C. Unity n'est pas disponible dans les dépôts officiels de Fedora ;
il s'intègre en copiant les sources directement dans le projet.

### Installation (Fedora 45)

```bash
cd ~/tmp
git clone https://github.com/ThrowTheSwitch/Unity.git

cd /home/dcretel/dev/CProjects/pasi

mkdir -p vendor/unity
cp ~/tmp/Unity/src/* vendor/unity/

# Fixture (groupes de tests / setUp / tearDown partagés)
cp ~/tmp/Unity/extras/fixture/src/* vendor/unity/

# Mémoire (requis par unity_fixture)
cp ~/tmp/Unity/extras/memory/src/* vendor/unity/
```

Fichiers attendus dans `vendor/unity/` :

```text
unity.c
unity.h
unity_internals.h
unity_fixture.c
unity_fixture.h
unity_fixture_internals.h
unity_memory.c
unity_memory.h
```

### Test d'installation

```bash
cat > tests/test_unity_install.c <<'EOF'
#include "unity.h"
#include "unity_fixture.h"

TEST_GROUP(MonGroupe);

TEST_SETUP(MonGroupe)
{
}

TEST_TEAR_DOWN(MonGroupe)
{
}

TEST(MonGroupe, addition)
{
  TEST_ASSERT_EQUAL_INT(4, 2 + 2);
}

TEST(MonGroupe, chaine_vide)
{
  TEST_ASSERT_EQUAL_STRING("", "");
}

TEST_GROUP_RUNNER(MonGroupe)
{
  RUN_TEST_CASE(MonGroupe, addition);
  RUN_TEST_CASE(MonGroupe, chaine_vide);
}

static void run_all_tests(void)
{
  RUN_TEST_GROUP(MonGroupe);
}

int main(void)
{
  UNITY_BEGIN();
  run_all_tests();
  return UNITY_END();
}
EOF

gcc -Iinclude -Ivendor/unity tests/test_unity_install.c \
    vendor/unity/unity.c vendor/unity/unity_fixture.c vendor/unity/unity_memory.c \
    -o build/test_unity_install

./build/test_unity_install
```

Sortie attendue :

```text
tests/test_unity_install.c:22:TEST(MonGroupe, addition):PASS
tests/test_unity_install.c:26:TEST(MonGroupe, chaine_vide):PASS

-----------------------
2 Tests 0 Failures 0 Ignored
OK
```

### Intégration dans le Makefile

Ajouter à la compilation des tests :

```make
CFLAGS_TESTS += -Ivendor/unity
```

et compiler `vendor/unity/unity.c` (et `vendor/unity/unity_fixture.c` +
`vendor/unity/unity_memory.c` si vous utilisez les groupes) avec les objets
de tests.

## Tests d'intégration

```bash
make test-integration
```

Exécute les binaires réels en mode batch sur `pasi` et `pasi-batch` et vérifie
stdout et code de sortie. C'est le seul endroit qui couvre `main.c` (chemin
batch et CLI).

## Smoke test UI

```bash
make test-ui
```

Exécute un smoke test ncurses dans un pseudo-terminal (python3) :
écran initial, lancement automatique, résultat affiché, sortie propre.

## Couverture de code (gcov)

```bash
make coverage
```

Génère les objets en mode coverage, exécute le runner, calcule le taux par
module avec `gcov --json`, puis invoque le gate bloquant
`tests/coverage_check.py`.

Seuils :

- Cœur (`expr`/`parser`/`vm`/`log`/`config`/`utils`) : ≥ 88 %
- Global (`CORE_SRC`) : ≥ 69 %

Le gate est bloquant : aucun JSON lu = échec (jamais de passe silencieuse).

## Analyse statique

```bash
# Formatage (clang-format, style LLVM, 2 espaces, 100 col, Allman)
make format

# Lint (clang-tidy, WarningsAsErrors: '*')
make lint

# Cppcheck (--enable=all)
make cppcheck

# Toutes les vérifications qualité
make quality
```

La CI exécute `make format && git diff --exit-code` pour vérifier que le code
est déjà formaté. Le lint est bloquant (code de sortie propagé).

## Sanitizers

```bash
# AddressSanitizer + UBSan (objets dédiés, tests + pasi-san)
make sanitize

# ThreadSanitizer (runner complet, thread pas à pas inclus)
make tsan
```

## Fuzzing (libFuzzer)

```bash
make fuzz
```

Nécessite `clang` (libFuzzer). 30 secondes, corpus initial = `data/`.
Les entrées fautives sont écrites dans `build/fuzz_corpus/`.

## CI (GitHub Actions)

Jobs : `build-and-test`, `sanitize-from-clean`, `tsan`, `test-matrix`
(gcc + clang), `fuzz` (push + lundi hebdo). Actions épinglées par SHA,
permissions limitées à `contents: read`.

## Déclencheurs

Le workflow se déclenche sur chaque `push` et `pull_request` vers `main`
et `develop`, chaque semaine (lundi 06:00 UTC) et manuellement
(`workflow_dispatch`).
