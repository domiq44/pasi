/**
 * @file test_parser_extract.c
 * @brief Tests unitaires pour l'extraction de composants (parser_extract.c)
 */
#include "support/test_common.h"

/**
 * @brief Vérifie l'extraction FOR avec step
 */
static void test_parse_for_with_step(void)
{
  const char* src = "Algorithm Test\nVariable i : integer\nBegin\nPour i de 1 "
                    "a 10 pas 2\nFinPour\nEnd\n";
  parse_program(&app, src);
  int for_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_FOR)
    {
      for_idx = i;
      break;
    }
  }
  TEST_ASSERT_GREATER_THAN(-1, for_idx);
  TEST_ASSERT_EQUAL_INT(2, app.stmts[for_idx].step);
  TEST_ASSERT_EQUAL_STRING("1", app.stmts[for_idx].start);
  TEST_ASSERT_EQUAL_STRING("10", app.stmts[for_idx].end);
}

/**
 * @brief Vérifie l'extraction FOR avec un pas expression contenant des espaces
 */
static void test_parse_for_with_step_expr_spaces(void)
{
  const char* src = "Algorithm Test\nVariable i : integer\nBegin\nPour i de 1 "
                    "a 10 pas 2 * i\nFinPour\nEnd\n";
  parse_program(&app, src);
  int for_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_FOR)
    {
      for_idx = i;
      break;
    }
  }
  TEST_ASSERT_GREATER_THAN(-1, for_idx);
  /* Expression non littérale : le parser force step a 1 et garde le texte. */
  TEST_ASSERT_EQUAL_INT(1, app.stmts[for_idx].step);
  TEST_ASSERT_EQUAL_STRING("2 * i", app.stmts[for_idx].step_expr);
  TEST_ASSERT_EQUAL_STRING("1", app.stmts[for_idx].start);
  TEST_ASSERT_EQUAL_STRING("10", app.stmts[for_idx].end);
}

/**
 * @brief Vérifie l'extraction FOR avec un pas expression "1 + 1"
 */
static void test_parse_for_with_step_plus_spaces(void)
{
  const char* src = "Algorithm Test\nVariable i : integer\nBegin\nPour i de 1 "
                    "a 10 pas 1 + 1\nFinPour\nEnd\n";
  parse_program(&app, src);
  int for_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_FOR)
    {
      for_idx = i;
      break;
    }
  }
  TEST_ASSERT_GREATER_THAN(-1, for_idx);
  TEST_ASSERT_EQUAL_INT(1, app.stmts[for_idx].step);
  TEST_ASSERT_EQUAL_STRING("1 + 1", app.stmts[for_idx].step_expr);
  TEST_ASSERT_EQUAL_STRING("1", app.stmts[for_idx].start);
  TEST_ASSERT_EQUAL_STRING("10", app.stmts[for_idx].end);
}

/**
 * @brief Vérifie l'extraction FOR avec un pas littéral (pas d'espace)
 */
static void test_parse_for_with_step_literal(void)
{
  const char* src = "Algorithm Test\nVariable i : integer\nBegin\nPour i de 1 "
                    "a 10 pas 3\nFinPour\nEnd\n";
  parse_program(&app, src);
  int for_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_FOR)
    {
      for_idx = i;
      break;
    }
  }
  TEST_ASSERT_GREATER_THAN(-1, for_idx);
  TEST_ASSERT_EQUAL_INT(3, app.stmts[for_idx].step);
  TEST_ASSERT_EQUAL_STRING("3", app.stmts[for_idx].step_expr);
  TEST_ASSERT_EQUAL_STRING("1", app.stmts[for_idx].start);
  TEST_ASSERT_EQUAL_STRING("10", app.stmts[for_idx].end);
}

/**
 * @brief Vérifie l'extraction condition Jusqu'a commençant par 'a'
 */
static void test_parse_until_condition_starting_with_a(void)
{
  const char* src = "Algorithm Test\nBegin\nRepeter\n  alpha <- alpha + 1\n"
                    "Jusqu'a alpha >= 3\nEnd\n";
  parse_program(&app, src);
  const Stmt* until_stmt = NULL;
  for (int stmt_idx = 0; stmt_idx < app.nstmts; stmt_idx++)
  {
    if (app.stmts[stmt_idx].type == ST_UNTIL)
    {
      until_stmt = &app.stmts[stmt_idx];
    }
  }
  TEST_ASSERT_GREATER_THAN(0, (int) (until_stmt != NULL));
  TEST_ASSERT_EQUAL_STRING("alpha >= 3", until_stmt->cond);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

/**
 * @brief Vérifie la forme espacée "Jusqu' a"
 */
static void test_parse_until_spaced_spelling(void)
{
  const char* src = "Algorithm Test\nBegin\nRepeter\n  x <- x + 1\n"
                    "Jusqu' a x > 2\nEnd\n";
  parse_program(&app, src);
  const Stmt* until_stmt = NULL;
  for (int stmt_idx = 0; stmt_idx < app.nstmts; stmt_idx++)
  {
    if (app.stmts[stmt_idx].type == ST_UNTIL)
    {
      until_stmt = &app.stmts[stmt_idx];
    }
  }
  TEST_ASSERT_GREATER_THAN(0, (int) (until_stmt != NULL));
  TEST_ASSERT_EQUAL_STRING("x > 2", until_stmt->cond);
}

/**
 * @brief Vérifie les numéros de ligne physiques malgré les lignes vides
 */
static void test_parse_src_lines_skip_blank_lines(void)
{
  const char* src = "Algorithm Test\n\nBegin\n\nx <- 1\nEnd\n";
  parse_program(&app, src);
  const Stmt* assign_stmt = NULL;
  for (int stmt_idx = 0; stmt_idx < app.nstmts; stmt_idx++)
  {
    if (app.stmts[stmt_idx].type == ST_ASSIGN)
    {
      assign_stmt = &app.stmts[stmt_idx];
    }
  }
  TEST_ASSERT_GREATER_THAN(0, (int) (assign_stmt != NULL));
  TEST_ASSERT_EQUAL_INT(5, assign_stmt->src_line);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

/**
 * @brief Vérifie qu'une ligne source trop longue est une erreur comptée
 */
static void test_parse_long_source_line_counted(void)
{
  char src[2048];
  int offset = snprintf(src, sizeof(src), "//");
  memset(src + offset, 'a', 600);
  offset += 600;
  snprintf(src + offset, sizeof(src) - (size_t) offset, "\nAlgorithm Test\nBegin\nx <- 1\nEnd\n");

  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  TEST_ASSERT_EQUAL_INT(1, app_stored_error_count(&app));
  TEST_ASSERT_EQUAL_INT(1, app_stored_error_line(&app, 0));
}

/**
 * @brief Vérifie qu'une borne Pour trop longue est une erreur comptée
 */
static void test_parse_for_end_bound_too_long_counted(void)
{
  char src[1024];
  int offset =
      snprintf(src, sizeof(src), "Algorithm Test\nVariable i : entier\nBegin\nPour i de 1 a ");
  memset(src + offset, '9', 150);
  offset += 150;
  snprintf(src + offset, sizeof(src) - (size_t) offset, "\nAfficher i\nFinPour\nEnd\n");

  parse_program(&app, src);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
}

/**
 * @brief Vérifie qu'un nom de variable trop long à l'assignation est compté
 */
static void test_parse_assign_var_name_too_long_counted(void)
{
  char src[512];
  int offset = snprintf(src, sizeof(src), "Algorithm Test\nBegin\n");
  memset(src + offset, 'a', 70);
  offset += 70;
  snprintf(src + offset, sizeof(src) - (size_t) offset, " <- 5\nEnd\n");

  parse_program(&app, src);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
}

/**
 * @brief Vérifie qu'une erreur de bloc est conservée avec sa ligne réelle
 */
static void test_parse_block_error_stored_with_line(void)
{
  const char* src = "Algorithm Test\nBegin\nFinSi\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  TEST_ASSERT_GREATER_THAN(0, app_stored_error_count(&app));
  TEST_ASSERT_EQUAL_INT(3, app_stored_error_line(&app, 0));
}

/**
 * @brief Vérifie l'extraction d'assignation avec <-
 */
static void test_extract_assign_arrow(void)
{
  const char* src = "Algorithm Test\nBegin\nx <- 42\nEnd\n";
  parse_program(&app, src);
  const Stmt* assign = NULL;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_ASSIGN)
    {
      assign = &app.stmts[i];
    }
  }
  TEST_ASSERT_GREATER_THAN(0, (int) (assign != NULL));
  TEST_ASSERT_EQUAL_STRING("x", assign->var);
  TEST_ASSERT_EQUAL_STRING("42", assign->expr);
}

/**
 * @brief Vérifie l'extraction d'assignation avec =
 */
static void test_extract_assign_equal(void)
{
  const char* src = "Algorithm Test\nBegin\nx = 42\nEnd\n";
  parse_program(&app, src);
  const Stmt* assign = NULL;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_ASSIGN)
    {
      assign = &app.stmts[i];
    }
  }
  TEST_ASSERT_GREATER_THAN(0, (int) (assign != NULL));
  TEST_ASSERT_EQUAL_STRING("x", assign->var);
  TEST_ASSERT_EQUAL_STRING("42", assign->expr);
}

/**
 * @brief Vérifie l'extraction condition Si
 */
static void test_extract_if_condition(void)
{
  const char* src = "Algorithm Test\nBegin\nSi x > 5 Alors\n  y <- 1\nFinSi\nEnd\n";
  parse_program(&app, src);
  const Stmt* if_stmt = NULL;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_IF)
    {
      if_stmt = &app.stmts[i];
    }
  }
  TEST_ASSERT_GREATER_THAN(0, (int) (if_stmt != NULL));
  TEST_ASSERT_EQUAL_STRING("x > 5", if_stmt->cond);
}

/**
 * @brief Vérifie l'extraction condition TantQue
 */
static void test_extract_while_condition(void)
{
  const char* src = "Algorithm Test\nBegin\nTantQue x < 10 Faire\n  x <- x + 1\nFinTantQue\nEnd\n";
  parse_program(&app, src);
  const Stmt* while_stmt = NULL;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_WHILE)
    {
      while_stmt = &app.stmts[i];
    }
  }
  TEST_ASSERT_GREATER_THAN(0, (int) (while_stmt != NULL));
  TEST_ASSERT_EQUAL_STRING("x < 10", while_stmt->cond);
}

/**
 * @brief Vérifie l'extraction expression Afficher
 */
static void test_extract_print_expr(void)
{
  const char* src = "Algorithm Test\nBegin\nAfficher x + y\nEnd\n";
  parse_program(&app, src);
  const Stmt* print_stmt = NULL;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_PRINT)
    {
      print_stmt = &app.stmts[i];
    }
  }
  TEST_ASSERT_GREATER_THAN(0, (int) (print_stmt != NULL));
  TEST_ASSERT_EQUAL_STRING("x + y", print_stmt->expr);
}

/**
 * @brief Vérifie l'extraction variable Lire
 */
static void test_extract_input_var(void)
{
  const char* src = "Algorithm Test\nBegin\nLire x\nEnd\n";
  parse_program(&app, src);
  const Stmt* input_stmt = NULL;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_INPUT)
    {
      input_stmt = &app.stmts[i];
    }
  }
  TEST_ASSERT_GREATER_THAN(0, (int) (input_stmt != NULL));
  TEST_ASSERT_EQUAL_STRING("x", input_stmt->var);
}

/**
 * @brief Vérifie l'extraction expression Retourner
 */
static void test_extract_return_expr(void)
{
  const char* src =
      "Algorithm Test\nFonction f() : entier\nRetourner 42\nFinFonction\nBegin\nEnd\n";
  parse_program(&app, src);
  const Stmt* return_stmt = NULL;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_RETURN)
    {
      return_stmt = &app.stmts[i];
    }
  }
  TEST_ASSERT_GREATER_THAN(0, (int) (return_stmt != NULL));
  TEST_ASSERT_EQUAL_STRING("42", return_stmt->expr);
}

/**
 * @brief Vérifie l'extraction déclaration variables
 */
static void test_extract_decl_expr(void)
{
  const char* src = "Algorithm Test\nVariable x, y : entier\nBegin\nEnd\n";
  parse_program(&app, src);
  const Stmt* decl_stmt = NULL;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_DECL)
    {
      decl_stmt = &app.stmts[i];
    }
  }
  TEST_ASSERT_GREATER_THAN(0, (int) (decl_stmt != NULL));
  TEST_ASSERT_EQUAL_STRING("Variable x, y : entier", decl_stmt->expr);
}

TEST_GROUP(parser_extract_tests);

TEST_SETUP(parser_extract_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(parser_extract_tests)
{
}

TEST(parser_extract_tests, test_parse_for_with_step)
{
  test_parse_for_with_step();
}

TEST(parser_extract_tests, test_parse_for_with_step_expr_spaces)
{
  test_parse_for_with_step_expr_spaces();
}

TEST(parser_extract_tests, test_parse_for_with_step_plus_spaces)
{
  test_parse_for_with_step_plus_spaces();
}

TEST(parser_extract_tests, test_parse_for_with_step_literal)
{
  test_parse_for_with_step_literal();
}

TEST(parser_extract_tests, test_parse_until_condition_starting_with_a)
{
  test_parse_until_condition_starting_with_a();
}

TEST(parser_extract_tests, test_parse_until_spaced_spelling)
{
  test_parse_until_spaced_spelling();
}

TEST(parser_extract_tests, test_parse_src_lines_skip_blank_lines)
{
  test_parse_src_lines_skip_blank_lines();
}

TEST(parser_extract_tests, test_parse_long_source_line_counted)
{
  test_parse_long_source_line_counted();
}

TEST(parser_extract_tests, test_parse_for_end_bound_too_long_counted)
{
  test_parse_for_end_bound_too_long_counted();
}

TEST(parser_extract_tests, test_parse_assign_var_name_too_long_counted)
{
  test_parse_assign_var_name_too_long_counted();
}

TEST(parser_extract_tests, test_parse_block_error_stored_with_line)
{
  test_parse_block_error_stored_with_line();
}

TEST(parser_extract_tests, test_extract_assign_arrow)
{
  test_extract_assign_arrow();
}

TEST(parser_extract_tests, test_extract_assign_equal)
{
  test_extract_assign_equal();
}

TEST(parser_extract_tests, test_extract_if_condition)
{
  test_extract_if_condition();
}

TEST(parser_extract_tests, test_extract_while_condition)
{
  test_extract_while_condition();
}

TEST(parser_extract_tests, test_extract_print_expr)
{
  test_extract_print_expr();
}

TEST(parser_extract_tests, test_extract_input_var)
{
  test_extract_input_var();
}

TEST(parser_extract_tests, test_extract_return_expr)
{
  test_extract_return_expr();
}

TEST(parser_extract_tests, test_extract_decl_expr)
{
  test_extract_decl_expr();
}

TEST_GROUP_RUNNER(parser_extract_tests)
{
  RUN_TEST_CASE(parser_extract_tests, test_parse_for_with_step);
  RUN_TEST_CASE(parser_extract_tests, test_parse_for_with_step_expr_spaces);
  RUN_TEST_CASE(parser_extract_tests, test_parse_for_with_step_plus_spaces);
  RUN_TEST_CASE(parser_extract_tests, test_parse_for_with_step_literal);
  RUN_TEST_CASE(parser_extract_tests, test_parse_until_condition_starting_with_a);
  RUN_TEST_CASE(parser_extract_tests, test_parse_until_spaced_spelling);
  RUN_TEST_CASE(parser_extract_tests, test_parse_src_lines_skip_blank_lines);
  RUN_TEST_CASE(parser_extract_tests, test_parse_long_source_line_counted);
  RUN_TEST_CASE(parser_extract_tests, test_parse_for_end_bound_too_long_counted);
  RUN_TEST_CASE(parser_extract_tests, test_parse_assign_var_name_too_long_counted);
  RUN_TEST_CASE(parser_extract_tests, test_parse_block_error_stored_with_line);
  RUN_TEST_CASE(parser_extract_tests, test_extract_assign_arrow);
  RUN_TEST_CASE(parser_extract_tests, test_extract_assign_equal);
  RUN_TEST_CASE(parser_extract_tests, test_extract_if_condition);
  RUN_TEST_CASE(parser_extract_tests, test_extract_while_condition);
  RUN_TEST_CASE(parser_extract_tests, test_extract_print_expr);
  RUN_TEST_CASE(parser_extract_tests, test_extract_input_var);
  RUN_TEST_CASE(parser_extract_tests, test_extract_return_expr);
  RUN_TEST_CASE(parser_extract_tests, test_extract_decl_expr);
}
