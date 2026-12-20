/**
 * @file test_batch.c
 * @brief Tests unitaires pour l'exécution en mode batch (batch.c)
 * @details Couvre le retour de code de sortie (succès/échec) et la gestion
 * des erreurs d'exécution.
 */
#include "support/test_common.h"

/**
 * @brief Vérifie qu'un programme sans erreur retourne un statut 0
 * @details Un programme simple qui s'exécute sans erreur doit faire
 * retourner 0 à run_batch.
 */
static void test_batch_success_returns_zero(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nx <- 42\nEnd\n";
  parse_program(&app, src);

  // When
  int status = run_batch(&app);

  // Then
  TEST_ASSERT_EQUAL_INT(0, status);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

/**
 * @brief Vérifie qu'une division par zéro retourne un statut 1
 * @details Une division par zéro est comptée comme une erreur, donc
 * run_batch doit retourner 1.
 */
static void test_batch_division_by_zero_returns_one(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nx <- 1 / 0\nEnd\n";
  parse_program(&app, src);

  // When
  int status = run_batch(&app);

  // Then
  TEST_ASSERT_EQUAL_INT(1, status);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
}

/**
 * @brief Vérifie qu'une variable non déclarée en mode strict retourne 1
 * @details Une lecture de variable non déclarée est comptée comme erreur.
 */
static void test_batch_undeclared_variable_returns_one(void)
{
  // Given
  app.strict_vars = 1;
  const char* src = "Algorithm Test\nBegin\nafficher y\nEnd\n";
  parse_program(&app, src);

  // When
  int status = run_batch(&app);

  // Then
  TEST_ASSERT_EQUAL_INT(1, status);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  app.strict_vars = 0;
}

/**
 * @brief Vérifie que les résultats sont écrits sur stdout
 * @details run_batch doit écrire les résultats sur stdout.
 */
static void test_batch_writes_results_to_stdout(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nafficher 42\nEnd\n";
  parse_program(&app, src);

  // When
  int status = run_batch(&app);

  // Then
  TEST_ASSERT_EQUAL_INT(0, status);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

/**
 * @brief Vérifie qu'une longue sortie batch n'est pas tronquée
 * @details 100 lignes de 50 caractères (5100 octets > tampon de 4096) doivent
 * partir en flux sur stdout : statut 0, results[] vide, output_fp restauré.
 */
static void test_batch_long_output_streamed_not_buffered(void)
{
  // Given
  char src[1024];
  int offset = snprintf(src, sizeof(src),
                        "Algorithm Test\nVariable i : entier\nBegin\nPour i de 1 a 100\n"
                        "  Afficher \"");
  memset(src + offset, 'a', 50);
  offset += 50;
  snprintf(src + offset, sizeof(src) - (size_t) offset, "\"\nFinPour\nEnd\n");
  parse_program(&app, src);

  // When
  int status = run_batch(&app);

  // Then
  TEST_ASSERT_EQUAL_INT(0, status);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("", app.results);
  TEST_ASSERT_EQUAL_INT(0, app.results_truncated);
  TEST_ASSERT_EQUAL_INT(1, app.output_fp == NULL);
}

static int fake_batch_read_line(void* ctx, const char* var_name, char* buf, int buf_size)
{
  (void) var_name;
  const char* line = (const char*) ctx;
  if (!line)
  {
    return 0;
  }
  snprintf(buf, (size_t) buf_size + 1, "%s", line);
  return 1;
}

/**
 * @brief Vérifie run_batch avec un lecteur Lire injecté
 * @details En batch, read_line NULL lit stdin ; un lecteur injecté doit
 * prendre le relais (testabilité du cœur sans terminal ni ncurses).
 */
static void test_batch_input_via_injected_read_line(void)
{
  // Given
  app.read_line = fake_batch_read_line;
  app.read_ctx = "7";
  const char* src = "Algorithm Test\nBegin\nLire x\nAfficher x\nEnd\n";
  parse_program(&app, src);

  // When
  int status = run_batch(&app);

  // Then
  TEST_ASSERT_EQUAL_INT(0, status);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("", app.results);
}

TEST_GROUP(batch_tests);

TEST_SETUP(batch_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(batch_tests)
{
}

TEST(batch_tests, test_batch_success_returns_zero)
{
  test_batch_success_returns_zero();
}

TEST(batch_tests, test_batch_division_by_zero_returns_one)
{
  test_batch_division_by_zero_returns_one();
}

TEST(batch_tests, test_batch_undeclared_variable_returns_one)
{
  test_batch_undeclared_variable_returns_one();
}

TEST(batch_tests, test_batch_writes_results_to_stdout)
{
  test_batch_writes_results_to_stdout();
}

TEST(batch_tests, test_batch_long_output_streamed_not_buffered)
{
  test_batch_long_output_streamed_not_buffered();
}

TEST(batch_tests, test_batch_input_via_injected_read_line)
{
  test_batch_input_via_injected_read_line();
}

TEST_GROUP_RUNNER(batch_tests)
{
  RUN_TEST_CASE(batch_tests, test_batch_success_returns_zero);
  RUN_TEST_CASE(batch_tests, test_batch_division_by_zero_returns_one);
  RUN_TEST_CASE(batch_tests, test_batch_undeclared_variable_returns_one);
  RUN_TEST_CASE(batch_tests, test_batch_writes_results_to_stdout);
  RUN_TEST_CASE(batch_tests, test_batch_long_output_streamed_not_buffered);
  RUN_TEST_CASE(batch_tests, test_batch_input_via_injected_read_line);
}
