/**
 * @file test_parser_blocks.c
 * @brief Tests unitaires pour le matching de blocs (parser_blocks.c)
 */
#include "support/test_common.h"

/**
 * @brief Vérifie le matching IF/ELSE/ENDIF
 */
static void test_parse_if_else_block(void)
{
  const char* src = "Algorithm Test\nBegin\nSi x > 0 Alors\n  y <- 1\nSinon\n  "
                    "y <- 2\nFinSi\nEnd\n";
  parse_program(&app, src);
  int if_idx = -1, else_idx = -1, endif_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_IF)
      if_idx = i;
    else if (app.stmts[i].type == ST_ELSE)
      else_idx = i;
    else if (app.stmts[i].type == ST_ENDIF)
      endif_idx = i;
  }
  TEST_ASSERT_GREATER_THAN(-1, if_idx);
  TEST_ASSERT_GREATER_THAN(-1, else_idx);
  TEST_ASSERT_GREATER_THAN(-1, endif_idx);
  TEST_ASSERT_EQUAL_INT(else_idx + 1, app.stmts[if_idx].jump_false);
  TEST_ASSERT_EQUAL_INT(endif_idx + 1, app.stmts[else_idx].jump);
}

/**
 * @brief Vérifie le matching WHILE/ENDWHILE
 */
static void test_parse_while_block(void)
{
  const char* src = "Algorithm Test\nBegin\nTantQue x < 5 Faire\n  x <- x + "
                    "1\nFinTantQue\nEnd\n";
  parse_program(&app, src);
  int while_idx = -1, endwhile_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_WHILE)
      while_idx = i;
    else if (app.stmts[i].type == ST_ENDWHILE)
      endwhile_idx = i;
  }
  TEST_ASSERT_GREATER_THAN(-1, while_idx);
  TEST_ASSERT_GREATER_THAN(-1, endwhile_idx);
  TEST_ASSERT_EQUAL_INT(endwhile_idx + 1, app.stmts[while_idx].jump_false);
  TEST_ASSERT_EQUAL_INT(while_idx, app.stmts[endwhile_idx].jump);
}

/**
 * @brief Vérifie le matching FOR/ENDFOR
 */
static void test_parse_for_block(void)
{
  const char* src = "Algorithm Test\nVariable i : integer\nBegin\nPour i de 1 "
                    "a 3\n  x <- x + i\nFinPour\nEnd\n";
  parse_program(&app, src);
  int for_idx = -1, endfor_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_FOR)
      for_idx = i;
    else if (app.stmts[i].type == ST_ENDFOR)
      endfor_idx = i;
  }
  TEST_ASSERT_GREATER_THAN(-1, for_idx);
  TEST_ASSERT_GREATER_THAN(-1, endfor_idx);
  TEST_ASSERT_EQUAL_INT(for_idx, app.stmts[endfor_idx].jump);
}

/**
 * @brief Vérifie le matching REPEAT/UNTIL
 */
static void test_parse_repeat_until_block(void)
{
  const char* src = "Algorithm Test\nBegin\nRepeter\n  x <- x + 1\nJusqu'a x > 5\nEnd\n";
  parse_program(&app, src);
  int repeat_idx = -1, until_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_REPEAT)
      repeat_idx = i;
    else if (app.stmts[i].type == ST_UNTIL)
      until_idx = i;
  }
  TEST_ASSERT_GREATER_THAN(-1, repeat_idx);
  TEST_ASSERT_GREATER_THAN(-1, until_idx);
  TEST_ASSERT_EQUAL_INT(repeat_idx + 1, app.stmts[until_idx].jump);
  TEST_ASSERT_EQUAL_INT(repeat_idx, app.stmts[until_idx].repeat_idx);
}

/**
 * @brief Vérifie Si sans FinSi (bloc non fermé)
 */
static void test_parse_if_without_endif(void)
{
  const char* src = "Algorithm Test\nBegin\nSi x > 0 Alors\n  y <- 1\nEnd\n";
  parse_program(&app, src);
  int if_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_IF)
    {
      if_idx = i;
      break;
    }
  }
  TEST_ASSERT_GREATER_THAN(-1, if_idx);
  TEST_ASSERT_EQUAL_INT(-1, app.stmts[if_idx].jump_false);
}

/**
 * @brief Vérifie TantQue sans FinTantQue
 */
static void test_parse_while_without_endwhile(void)
{
  const char* src = "Algorithm Test\nBegin\nTantQue x < 5 Faire\n  x <- x + 1\nEnd\n";
  parse_program(&app, src);
  int while_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_WHILE)
    {
      while_idx = i;
      break;
    }
  }
  TEST_ASSERT_GREATER_THAN(-1, while_idx);
  TEST_ASSERT_EQUAL_INT(-1, app.stmts[while_idx].jump_false);
}

/**
 * @brief Vérifie Pour sans FinPour
 */
static void test_parse_for_without_endfor(void)
{
  const char* src =
      "Algorithm Test\nVariable i : integer\nBegin\nPour i de 1 a 3\n  x <- x + i\nEnd\n";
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
  TEST_ASSERT_EQUAL_INT(-1, app.stmts[for_idx].jump_false);
}

/**
 * @brief Vérifie Repeter sans Jusqu'a
 */
static void test_parse_repeat_without_until(void)
{
  const char* src = "Algorithm Test\nBegin\nRepeter\n  x <- x + 1\nEnd\n";
  parse_program(&app, src);
  int repeat_idx = -1;
  int until_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_REPEAT)
      repeat_idx = i;
    else if (app.stmts[i].type == ST_UNTIL)
      until_idx = i;
  }
  TEST_ASSERT_GREATER_THAN(-1, repeat_idx);
  TEST_ASSERT_EQUAL_INT(-1, until_idx);
}

/**
 * @brief Vérifie Sinon orphelin
 */
static void test_parse_orphan_else(void)
{
  const char* src = "Algorithm Test\nBegin\nSinon\n  x <- 1\nEnd\n";
  parse_program(&app, src);
  int else_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_ELSE)
    {
      else_idx = i;
      break;
    }
  }
  TEST_ASSERT_GREATER_THAN(-1, else_idx);
}

/**
 * @brief Vérifie FinSi orphelin
 */
static void test_parse_orphan_endif(void)
{
  const char* src = "Algorithm Test\nBegin\nFinSi\nEnd\n";
  parse_program(&app, src);
  int endif_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_ENDIF)
    {
      endif_idx = i;
      break;
    }
  }
  TEST_ASSERT_GREATER_THAN(-1, endif_idx);
}

/**
 * @brief Vérifie FinTantQue orphelin
 */
static void test_parse_orphan_endwhile(void)
{
  const char* src = "Algorithm Test\nBegin\nFinTantQue\nEnd\n";
  parse_program(&app, src);
  int endwhile_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_ENDWHILE)
    {
      endwhile_idx = i;
      break;
    }
  }
  TEST_ASSERT_GREATER_THAN(-1, endwhile_idx);
}

/**
 * @brief Vérifie FinPour orphelin
 */
static void test_parse_orphan_endfor(void)
{
  const char* src = "Algorithm Test\nBegin\nFinPour\nEnd\n";
  parse_program(&app, src);
  int endfor_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_ENDFOR)
    {
      endfor_idx = i;
      break;
    }
  }
  TEST_ASSERT_GREATER_THAN(-1, endfor_idx);
}

/**
 * @brief Vérifie Jusqu'a orphelin
 */
static void test_parse_orphan_until(void)
{
  const char* src = "Algorithm Test\nBegin\nJusqu'a x > 5\nEnd\n";
  parse_program(&app, src);
  int until_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_UNTIL)
    {
      until_idx = i;
      break;
    }
  }
  TEST_ASSERT_GREATER_THAN(-1, until_idx);
  TEST_ASSERT_EQUAL_INT(-1, app.stmts[until_idx].jump);
  TEST_ASSERT_EQUAL_INT(-1, app.stmts[until_idx].repeat_idx);
}

/**
 * @brief Vérifie le diagnostic d'un FinTantQue orphelin
 */
static void test_parse_orphan_endwhile_reports_error(void)
{
  const char* src = "Algorithm Test\nBegin\nAfficher \"hi\"\nFinTantQue\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
}

/**
 * @brief Vérifie le diagnostic d'un bloc non fermé
 */
static void test_parse_unclosed_if_reports_error(void)
{
  const char* src = "Algorithm Test\nBegin\nSi x > 0 Alors\n  y <- 1\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
}

/**
 * @brief Vérifie le diagnostic de blocs croisés
 */
static void test_parse_crossed_blocks_reports_error(void)
{
  const char* src = "Algorithm Test\nVariable x : integer\nBegin\nx <- 1\nSi x > 0 "
                    "Alors\n  TantQue x > 0 Faire\n    x <- x - 1\n  FinSi\nFinTantQue\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
}

/**
 * @brief Vérifie le diagnostic de Fin final manquant
 */
static void test_parse_missing_final_fin_reports_error(void)
{
  const char* src =
      "Algorithm Test\nVariable i : integer\nBegin\nPour i de 1 a 3\n  x <- i\nFinPour\n";
  parse_program(&app, src);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
}

/**
 * @brief Vérifie qu'un programme avec Fin final ne produit aucune erreur
 */
static void test_parse_final_fin_no_error(void)
{
  const char* src =
      "Algorithme Test\nVariable i : entier\nDebut\nPour i de 1 a 3\n  x <- i\nFinPour\nFin\n";
  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

/**
 * @brief Vérifie commentaire après le Fin final
 */
static void test_parse_trailing_comment_after_fin_no_error(void)
{
  const char* src = "Algorithm Test\nBegin\nAfficher 42\nEnd\n// commentaire final\n";
  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

/**
 * @brief Vérifie commentaire sur la ligne du Fin
 */
static void test_parse_fin_with_trailing_comment_no_error(void)
{
  const char* src_end = "Algorithm Test\nBegin\nAfficher 42\nEnd // done\n";
  const char* src_fin = "Algorithm Test\nBegin\nAfficher 42\nFin # termine\n";
  parse_program(&app, src_end);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  parse_program(&app, src_fin);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

/**
 * @brief Vérifie le diagnostic d'une définition d'enregistrement non fermée
 */
static void test_parse_unclosed_record_definition_counted(void)
{
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "Begin\nAfficher 42\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  int last_idx = app.nerror_stored - 1;
  int found = strstr(app_stored_error_message(&app, last_idx), "unclosed record") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie le diagnostic d'une définition de routine non fermée
 */
static void test_parse_unclosed_routine_definition_counted(void)
{
  const char* src = "Algorithm Test\nFonction f(a : entier) : entier\nRetourner a\n"
                    "Begin\nAfficher 42\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  int last_idx = app.nerror_stored - 1;
  int found = strstr(app_stored_error_message(&app, last_idx), "unclosed routine") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie les fermants orphelins routine et enregistrement
 */
static void test_parse_orphan_routine_and_record_end_counted(void)
{
  const char* src = "Algorithm Test\nBegin\nFinFonction\nFinEnregistrement\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(2, app.error_count);
  int found_routine = strstr(app_stored_error_message(&app, 0), "routine closing") != NULL;
  int found_record = strstr(app_stored_error_message(&app, 1), "record closing") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found_routine);
  TEST_ASSERT_EQUAL_INT(1, found_record);
}

/**
 * @brief Vérifie check_final_fin avec Fin
 */
static void test_check_final_fin_french(void)
{
  const char* src = "Algorithm Test\nBegin\nAfficher 42\nFin\n";
  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

/**
 * @brief Vérifie check_final_fin avec End
 */
static void test_check_final_fin_english(void)
{
  const char* src = "Algorithm Test\nBegin\nAfficher 42\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

TEST_GROUP(parser_blocks_tests);

TEST_SETUP(parser_blocks_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(parser_blocks_tests)
{
}

TEST(parser_blocks_tests, test_parse_if_else_block)
{
  test_parse_if_else_block();
}

TEST(parser_blocks_tests, test_parse_while_block)
{
  test_parse_while_block();
}

TEST(parser_blocks_tests, test_parse_for_block)
{
  test_parse_for_block();
}

TEST(parser_blocks_tests, test_parse_repeat_until_block)
{
  test_parse_repeat_until_block();
}

TEST(parser_blocks_tests, test_parse_if_without_endif)
{
  test_parse_if_without_endif();
}

TEST(parser_blocks_tests, test_parse_while_without_endwhile)
{
  test_parse_while_without_endwhile();
}

TEST(parser_blocks_tests, test_parse_for_without_endfor)
{
  test_parse_for_without_endfor();
}

TEST(parser_blocks_tests, test_parse_repeat_without_until)
{
  test_parse_repeat_without_until();
}

TEST(parser_blocks_tests, test_parse_orphan_else)
{
  test_parse_orphan_else();
}

TEST(parser_blocks_tests, test_parse_orphan_endif)
{
  test_parse_orphan_endif();
}

TEST(parser_blocks_tests, test_parse_orphan_endwhile)
{
  test_parse_orphan_endwhile();
}

TEST(parser_blocks_tests, test_parse_orphan_endfor)
{
  test_parse_orphan_endfor();
}

TEST(parser_blocks_tests, test_parse_orphan_until)
{
  test_parse_orphan_until();
}

TEST(parser_blocks_tests, test_parse_orphan_endwhile_reports_error)
{
  test_parse_orphan_endwhile_reports_error();
}

TEST(parser_blocks_tests, test_parse_unclosed_if_reports_error)
{
  test_parse_unclosed_if_reports_error();
}

TEST(parser_blocks_tests, test_parse_crossed_blocks_reports_error)
{
  test_parse_crossed_blocks_reports_error();
}

TEST(parser_blocks_tests, test_parse_missing_final_fin_reports_error)
{
  test_parse_missing_final_fin_reports_error();
}

TEST(parser_blocks_tests, test_parse_final_fin_no_error)
{
  test_parse_final_fin_no_error();
}

TEST(parser_blocks_tests, test_parse_trailing_comment_after_fin_no_error)
{
  test_parse_trailing_comment_after_fin_no_error();
}

TEST(parser_blocks_tests, test_parse_fin_with_trailing_comment_no_error)
{
  test_parse_fin_with_trailing_comment_no_error();
}

TEST(parser_blocks_tests, test_parse_unclosed_record_definition_counted)
{
  test_parse_unclosed_record_definition_counted();
}

TEST(parser_blocks_tests, test_parse_unclosed_routine_definition_counted)
{
  test_parse_unclosed_routine_definition_counted();
}

TEST(parser_blocks_tests, test_parse_orphan_routine_and_record_end_counted)
{
  test_parse_orphan_routine_and_record_end_counted();
}

TEST(parser_blocks_tests, test_check_final_fin_french)
{
  test_check_final_fin_french();
}

TEST(parser_blocks_tests, test_check_final_fin_english)
{
  test_check_final_fin_english();
}

TEST_GROUP_RUNNER(parser_blocks_tests)
{
  RUN_TEST_CASE(parser_blocks_tests, test_parse_if_else_block);
  RUN_TEST_CASE(parser_blocks_tests, test_parse_while_block);
  RUN_TEST_CASE(parser_blocks_tests, test_parse_for_block);
  RUN_TEST_CASE(parser_blocks_tests, test_parse_repeat_until_block);
  RUN_TEST_CASE(parser_blocks_tests, test_parse_if_without_endif);
  RUN_TEST_CASE(parser_blocks_tests, test_parse_while_without_endwhile);
  RUN_TEST_CASE(parser_blocks_tests, test_parse_for_without_endfor);
  RUN_TEST_CASE(parser_blocks_tests, test_parse_repeat_without_until);
  RUN_TEST_CASE(parser_blocks_tests, test_parse_orphan_else);
  RUN_TEST_CASE(parser_blocks_tests, test_parse_orphan_endif);
  RUN_TEST_CASE(parser_blocks_tests, test_parse_orphan_endwhile);
  RUN_TEST_CASE(parser_blocks_tests, test_parse_orphan_endfor);
  RUN_TEST_CASE(parser_blocks_tests, test_parse_orphan_until);
  RUN_TEST_CASE(parser_blocks_tests, test_parse_orphan_endwhile_reports_error);
  RUN_TEST_CASE(parser_blocks_tests, test_parse_unclosed_if_reports_error);
  RUN_TEST_CASE(parser_blocks_tests, test_parse_crossed_blocks_reports_error);
  RUN_TEST_CASE(parser_blocks_tests, test_parse_missing_final_fin_reports_error);
  RUN_TEST_CASE(parser_blocks_tests, test_parse_final_fin_no_error);
  RUN_TEST_CASE(parser_blocks_tests, test_parse_trailing_comment_after_fin_no_error);
  RUN_TEST_CASE(parser_blocks_tests, test_parse_fin_with_trailing_comment_no_error);
  RUN_TEST_CASE(parser_blocks_tests, test_parse_unclosed_record_definition_counted);
  RUN_TEST_CASE(parser_blocks_tests, test_parse_unclosed_routine_definition_counted);
  RUN_TEST_CASE(parser_blocks_tests, test_parse_orphan_routine_and_record_end_counted);
  RUN_TEST_CASE(parser_blocks_tests, test_check_final_fin_french);
  RUN_TEST_CASE(parser_blocks_tests, test_check_final_fin_english);
}
