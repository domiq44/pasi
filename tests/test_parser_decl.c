/**
 * @file test_parser_decl.c
 * @brief Tests unitaires pour le pré-parsing des déclarations (parser_decl.c)
 * @details Couvre parse_decl_components en direct (champs decl_* du Stmt :
 * noms, type élémentaire, taille tableau du type, présence du ':') et son
 * câblage via extract_stmt_components dans parse_program. La résolution du
 * type et la création des variables sont couvertes par test_vm_vars.c et
 * test_vm_errors.c (exec_decl_stmt, vm_vars.c).
 */
#include "support/test_common.h"

/**
 * @brief Vérifie le découpage d'une déclaration scalaire multi-noms
 */
static void test_parse_decl_scalar_multiple_names(void)
{
  // Given
  Stmt stmt;
  memset(&stmt, 0, sizeof(stmt));

  // When
  parse_decl_components(&stmt, "Variable a, b : entier");

  // Then
  TEST_ASSERT_EQUAL_INT(1, stmt.decl_has_colon);
  TEST_ASSERT_EQUAL_STRING("a, b", stmt.decl_names);
  TEST_ASSERT_EQUAL_STRING("entier", stmt.decl_type);
  TEST_ASSERT_EQUAL_INT(0, stmt.decl_type_array_len);
}

/**
 * @brief Vérifie le préfixe tableau[N] d' dans le type
 */
static void test_parse_decl_tableau_type_prefix(void)
{
  // Given
  Stmt stmt;
  memset(&stmt, 0, sizeof(stmt));

  // When
  parse_decl_components(&stmt, "Variable t : tableau[10] d'entier");

  // Then
  TEST_ASSERT_EQUAL_INT(1, stmt.decl_has_colon);
  TEST_ASSERT_EQUAL_STRING("t", stmt.decl_names);
  TEST_ASSERT_EQUAL_STRING("entier", stmt.decl_type);
  TEST_ASSERT_EQUAL_INT(10, stmt.decl_type_array_len);
}

/**
 * @brief Vérifie la taille par nom, qui reste dans le segment des noms
 * @details exec_decl_stmt la parse token par token à l'exécution (elle
 * prime sur la taille du type) : le pré-parsing la conserve telle quelle.
 */
static void test_parse_decl_per_name_size_kept(void)
{
  // Given
  Stmt stmt;
  memset(&stmt, 0, sizeof(stmt));

  // When
  parse_decl_components(&stmt, "Variable t[10], u : reel");

  // Then
  TEST_ASSERT_EQUAL_STRING("t[10], u", stmt.decl_names);
  TEST_ASSERT_EQUAL_STRING("reel", stmt.decl_type);
  TEST_ASSERT_EQUAL_INT(0, stmt.decl_type_array_len);
}

/**
 * @brief Vérifie la forme anglaise array[N] of dans le type
 */
static void test_parse_decl_array_type_prefix_en(void)
{
  // Given
  Stmt stmt;
  memset(&stmt, 0, sizeof(stmt));

  // When
  parse_decl_components(&stmt, "Var t : array[5] of integer");

  // Then
  TEST_ASSERT_EQUAL_STRING("t", stmt.decl_names);
  TEST_ASSERT_EQUAL_STRING("integer", stmt.decl_type);
  TEST_ASSERT_EQUAL_INT(5, stmt.decl_type_array_len);
}

/**
 * @brief Vérifie une taille de type invalide, qui conserve le type complet
 * @details tableau[0] : decl_type_array_len = -1 et decl_type garde le
 * segment complet ; exec_decl_stmt compte alors l'erreur de taille
 * («invalid array size»), couverte par test_vm_vars.c.
 */
static void test_parse_decl_invalid_tableau_size(void)
{
  // Given
  Stmt stmt;
  memset(&stmt, 0, sizeof(stmt));

  // When
  parse_decl_components(&stmt, "Variable t : tableau[0] d'entier");

  // Then
  TEST_ASSERT_EQUAL_INT(-1, stmt.decl_type_array_len);
  TEST_ASSERT_EQUAL_STRING("tableau[0] d'entier", stmt.decl_type);
}

/**
 * @brief Vérifie une déclaration sans ':' avant le type
 */
static void test_parse_decl_without_colon(void)
{
  // Given
  Stmt stmt;
  memset(&stmt, 0, sizeof(stmt));

  // When
  parse_decl_components(&stmt, "Variable x entier");

  // Then
  TEST_ASSERT_EQUAL_INT(0, stmt.decl_has_colon);
  TEST_ASSERT_EQUAL_STRING("x entier", stmt.decl_names);
  TEST_ASSERT_EQUAL_STRING("", stmt.decl_type);
  TEST_ASSERT_EQUAL_INT(0, stmt.decl_type_array_len);
}

/**
 * @brief Vérifie un nom de type enregistrement conservé tel quel
 */
static void test_parse_decl_record_type_name(void)
{
  // Given
  Stmt stmt;
  memset(&stmt, 0, sizeof(stmt));

  // When
  parse_decl_components(&stmt, "Variable p : Point");

  // Then
  TEST_ASSERT_EQUAL_STRING("p", stmt.decl_names);
  TEST_ASSERT_EQUAL_STRING("Point", stmt.decl_type);
  TEST_ASSERT_EQUAL_INT(0, stmt.decl_type_array_len);
}

/**
 * @brief Vérifie le câblage parse_program -> extract -> parse_decl
 */
static void test_parse_decl_via_parse_program(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable a, b : entier\nBegin\nEnd\n";

  // When
  parse_program(&app, src);

  // Then : le ST_DECL créé porte les champs pré-parsés
  const Stmt* decl_stmt = NULL;
  for (int stmt_idx = 0; stmt_idx < app.nstmts; stmt_idx++)
  {
    if (app.stmts[stmt_idx].type == ST_DECL)
    {
      decl_stmt = &app.stmts[stmt_idx];
    }
  }
  TEST_ASSERT_GREATER_THAN(0, (int) (decl_stmt != NULL));
  TEST_ASSERT_EQUAL_INT(1, decl_stmt->decl_has_colon);
  TEST_ASSERT_EQUAL_STRING("a, b", decl_stmt->decl_names);
  TEST_ASSERT_EQUAL_STRING("entier", decl_stmt->decl_type);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

TEST_GROUP(parser_decl_tests);

TEST_SETUP(parser_decl_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(parser_decl_tests)
{
}

TEST(parser_decl_tests, test_parse_decl_scalar_multiple_names)
{
  test_parse_decl_scalar_multiple_names();
}

TEST(parser_decl_tests, test_parse_decl_tableau_type_prefix)
{
  test_parse_decl_tableau_type_prefix();
}

TEST(parser_decl_tests, test_parse_decl_per_name_size_kept)
{
  test_parse_decl_per_name_size_kept();
}

TEST(parser_decl_tests, test_parse_decl_array_type_prefix_en)
{
  test_parse_decl_array_type_prefix_en();
}

TEST(parser_decl_tests, test_parse_decl_invalid_tableau_size)
{
  test_parse_decl_invalid_tableau_size();
}

TEST(parser_decl_tests, test_parse_decl_without_colon)
{
  test_parse_decl_without_colon();
}

TEST(parser_decl_tests, test_parse_decl_record_type_name)
{
  test_parse_decl_record_type_name();
}

TEST(parser_decl_tests, test_parse_decl_via_parse_program)
{
  test_parse_decl_via_parse_program();
}

TEST_GROUP_RUNNER(parser_decl_tests)
{
  RUN_TEST_CASE(parser_decl_tests, test_parse_decl_scalar_multiple_names);
  RUN_TEST_CASE(parser_decl_tests, test_parse_decl_tableau_type_prefix);
  RUN_TEST_CASE(parser_decl_tests, test_parse_decl_per_name_size_kept);
  RUN_TEST_CASE(parser_decl_tests, test_parse_decl_array_type_prefix_en);
  RUN_TEST_CASE(parser_decl_tests, test_parse_decl_invalid_tableau_size);
  RUN_TEST_CASE(parser_decl_tests, test_parse_decl_without_colon);
  RUN_TEST_CASE(parser_decl_tests, test_parse_decl_record_type_name);
  RUN_TEST_CASE(parser_decl_tests, test_parse_decl_via_parse_program);
}
