# PROJECT.md - Standards et conventions du projet

Ce fichier rassemble les règles spécifiques au projet `pasi` (interpréteur de
pseudo-code en C11). Il est la référence pour toute contribution ou modification
de code.

---

## Couverture de tests obligatoire

**Tout code de production doit être couvert par des tests unitaires.**

Chaque nouveau module de production doit s'accompagner d'un fichier de tests
unitaires correspondant dans `./tests/`.

---

## Organisation

- Tests unitaires : `./tests/`
- Framework de test maison : `./tests/support/`
- **Un fichier de test par module** (ex: `test_expr.c`, `test_parser.c`, `test_vm.c`)

---

## Conventions de code

### Cartouche de fichier (header)

**Chaque fichier de code (production et test) doit commencer par un cartouche décrivant son rôle.**

```c
/**
 * @file test_expr.c
 * @brief Tests unitaires pour le module d'évaluation d'expressions (expr.c)
 * @details Couvre les littéraux, opérateurs arithmétiques, comparaisons, logique, concaténation
 */
```

### Commentaire de fonction de test

**Chaque fonction de test unitaire doit commencer par un commentaire décrivant ce que fait ce test.**

```c
/**
 * @brief Vérifie l'évaluation d'un littéral entier
 * @details Teste que "42" retourne un Value de type V_INT avec valeur 42
 */
static void test_eval_int_literal(void) {
```

### Accolades obligatoires (braces)

**Toutes les structures de contrôle (`if`, `else if`, `else`, `for`, `while`, `do-while`) doivent utiliser des accolades `{}`, même pour une seule instruction.**

Cela évite les erreurs `readability-braces-around-statements` et `readability-inconsistent-ifelse-braces` de clang-tidy (traitées comme erreurs via `-warnings-as-errors`).

```c
/* ✓ Correct */
if (condition) {
    action();
}
else if (other) {
    other_action();
}
else {
    default_action();
}

/* ✗ Incorrect - pas d'accolades */
if (condition)
    action();
else if (other)
    other_action();
```

Pour les boucles :

```c
/* ✓ Correct */
for (int i = 0; i < n; i++) {
    do_something();
}

while (condition) {
    iterate();
}

/* ✗ Incorrect */
for (int i = 0; i < n; i++)
    do_something();
```

Cette règle s'applique aussi au code généré automatiquement (ex: snippets, templates).

---

## Structure des fonctions de test

- **1 fonction par scénario de test**
- Respecter le pattern **AAA** (Arrange, Act, Assert)
- Dans chaque fonction, **séparer visuellement** les 3 phases :
  - `// Given` - Préparation des données/état initial
  - `// When` - Exécution du code testé
  - `// Then` - Vérifications/assertions

---

## Exemple de structure

```c
// tests/test_expr.c

#include "support/test_common.h"
#include "expr.h"

static void test_eval_int_literal(void) {
    // Given
    const char *input = "42";

    // When
    Value result = eval_expr(input);

    // Then
    TEST_ASSERT_EQUAL_INT(V_INT, result.type);
    TEST_ASSERT_EQUAL_INT(42, result.i);
}

static void test_eval_addition(void) {
    // Given
    const char *input = "2+3*4";

    // When
    Value result = eval_expr(input);

    // Then
    TEST_ASSERT_EQUAL_INT(V_INT, result.type);
    TEST_ASSERT_EQUAL_INT(14, result.i);  // priorité * avant +
}

static void test_eval_undefined_var_strict_mode(void) {
    // Given
    strict_vars = 1;
    error_count = 0;
    const char *input = "x + 1";

    // When
    Value result = eval_expr(input);

    // Then
    TEST_ASSERT_GREATER_THAN_INT(0, error_count);
    TEST_ASSERT_EQUAL_INT(V_INT, result.type);
    TEST_ASSERT_EQUAL_INT(0, result.i);
    strict_vars = 0;
}

// Registration
TEST_GROUP_RUNNER(expr_tests)
{
    RUN_TEST_CASE(expr_tests, test_eval_int_literal);
    RUN_TEST_CASE(expr_tests, test_eval_addition);
    RUN_TEST_CASE(expr_tests, test_eval_undefined_var_strict_mode);
}
```

---

## Fichiers requis

| Module | Fichier de test |
| -------- | ----------------- |
| expr.c / expr_utils.c / expr_primary.c / expr_unary.c / expr_binary.c | tests/test_expr.c, tests/test_expr_utils.c, tests/test_expr_primary.c, tests/test_expr_unary.c, tests/test_expr_binary.c |
| parser.c / parser_classify.c / parser_normalize.c / parser_records.c / parser_routines.c / parser_blocks.c / parser_extract.c / parser_decl.c / parser_utils.c | tests/test_parser.c, tests/test_parser_classify.c, tests/test_parser_normalize.c, tests/test_parser_records.c, tests/test_parser_routines.c, tests/test_parser_blocks.c, tests/test_parser_extract.c, tests/test_parser_decl.c, tests/test_parser_utils.c |
| vm.c / vm_vars.c / vm_routines.c / vm_io.c / vm_errors.c | tests/test_vm.c, tests/test_vm_vars.c, tests/test_vm_routines.c, tests/test_vm_io.c, tests/test_vm_errors.c |
| log.c | tests/test_log.c |
| config.c | tests/test_config.c |
| ui.c (dessin) | tests/test_ui.c |
| ui_event.c (evenements) | tests/test_ui_event.c (helpers `PanelState`/`ui_count_result_lines`) + test de fumée `tests/ui_smoke.py` |
| exec_control.c (thread pas à pas) | tests/test_exec_control.c |
| clipboard.c | tests/test_clipboard.c |
| resize.c | tests/test_resize.c |
| utils.c | tests/test_utils.c |
| file.c | tests/test_file.c |
| batch.c | tests/test_batch.c |
| main.c (batch/CLI) | tests/integration.sh (`make test-integration`, sur `pasi` et `pasi-batch`) |

---

## Framework de test (./tests/support/, vendor/unity/)

Le projet utilise Unity (vendored dans `vendor/unity/`) comme framework de
tests C.

Fichiers de support :

- `tests/support/test_common.h` — inclut `unity.h`, `unity_fixture.h`,
  `unity_memory.h`, tous les headers du projet, et déclare `app` +
  `app_init()` / `app_destroy()` pour l'isolation entre tests.
- `tests/support/unity_support.c` — implémente `app_init()` / `app_destroy()`
  et la réhydratation de `stdin` après redirection de pipe.

Assertions : `TEST_ASSERT_EQUAL_INT`, `TEST_ASSERT_EQUAL_STRING`,
`TEST_ASSERT_TRUE`, `TEST_ASSERT_FALSE`, `TEST_ASSERT_NULL`,
`TEST_ASSERT_NOT_NULL`, `TEST_ASSERT_GREATER_THAN`, etc.

Déclaration des cas :

```c
TEST_GROUP(GroupeNom);

TEST_SETUP(GroupeNom)
{
    app_destroy(&app);
    app_init(&app);
}

TEST_TEAR_DOWN(GroupeNom)
{
}

TEST(GroupeNom, nom_du_cas)
{
    // Given / When / Then
    TEST_ASSERT_EQUAL_INT(42, valeur);
}

TEST_GROUP_RUNNER(GroupeNom)
{
    RUN_TEST_CASE(GroupeNom, nom_du_cas);
}
```

Le runner automatique exécute tous les groupes et annonce le total
(`X Tests Y Failures Z Ignored`).

---

## Exécution

```bash
make test
make test-core
make test-integration
```

Doit compiler et exécuter tous les tests sans échec. Toute modification de
code doit être couverte par un test unitaire dans le `test_<module>.c`
correspondant (les suites tournent dans le runner complet **et**, pour le
cœur, dans `test_runner-core` sans ncurses via `make test-core`).

---

## Documentation Markdown

**Toute documentation du projet doit être au format Markdown.**

- Tous les fichiers `.md` doivent passer `markdownlint` sans erreur avant commit.
- Configuration dans `.markdownlint.json`.
- Vérification : `markdownlint "**/*.md"`
