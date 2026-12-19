/**
 * @file test_parser.c
 * @brief Tests d'intégration pour le parser complet (parse_program)
 * @details Ces tests vérifient le flux complet de parsing via parse_program()
 * qui orchestre tous les sous-modules.
 */
#include "support/test_common.h"

/**
 * @brief Vérifie le parsing d'une déclaration de variables
 */
static void test_parse_decl_multiple(void)
{
  const char* src = "Algorithm Test\nVariable x, y : integer\nBegin\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(4, app.nstmts);
  TEST_ASSERT_EQUAL_INT(ST_DECL, app.stmts[1].type);
  TEST_ASSERT_EQUAL_STRING("Variable x, y : entier", app.stmts[1].expr);
}

/**
 * @brief Vérifie la ligne vide ignorée
 */
static void test_parse_empty_line_ignored(void)
{
  const char* src = "Algorithm Test\n\n   \nBegin\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(3, app.nstmts);
}

/**
 * @brief Vérifie le parsing complet d'un programme avec enregistrement
 */
static void test_parse_routine_and_record_registration(void)
{
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "Variable y : reel\nFinEnregistrement\n"
                    "Fonction carre(a : entier) : entier\nRetourner a * a\nFinFonction\n"
                    "Procedure affiche(p : Point)\nAfficher p.x\nFinProcedure\n"
                    "Variable p : Point\nBegin\nAfficher p.x\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(1, app.nrecord_types);
  TEST_ASSERT_EQUAL_INT(2, app.record_types[0].nfields);
  TEST_ASSERT_EQUAL_STRING("x", app.record_types[0].fields[0].name);
  TEST_ASSERT_EQUAL_STRING("y", app.record_types[0].fields[1].name);
  TEST_ASSERT_EQUAL_INT(2, app.nroutines);
  TEST_ASSERT_EQUAL_STRING("carre", app.routines[0].name);
  TEST_ASSERT_EQUAL_INT(1, app.routines[0].is_function);
  TEST_ASSERT_EQUAL_INT(1, app.routines[0].nparams);
  TEST_ASSERT_EQUAL_STRING("a", app.routines[0].params[0].name);
  TEST_ASSERT_GREATER_THAN(app.routines[0].body_start, app.routines[0].body_end);
  TEST_ASSERT_EQUAL_STRING("affiche", app.routines[1].name);
  TEST_ASSERT_EQUAL_INT(0, app.routines[1].is_function);
  TEST_ASSERT_EQUAL_INT(0, app.routines[1].params[0].record_type);
}

/**
 * @brief Vérifie le dépassement de MAX_STMTS
 */
static void test_parse_too_many_statements_reports_error(void)
{
  static char src[16384];
  int pos = 0;
  const char* header = "Algorithm Test\nDebut\n";
  strcpy(src + pos, header);
  pos += (int) strlen(header);
  for (int line_idx = 0; line_idx < 2100; line_idx++)
  {
    strcpy(src + pos, "x <- 1\n");
    pos += 7;
  }
  strcpy(src + pos, "Fin\n");

  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(MAX_STMTS, app.nstmts);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
}

/**
 * @brief Vérifie le commentaire en ligne
 */
static void test_inline_comments(void)
{
  const char* src = "Algorithm Test\nBegin\nx <- 1 // commentaire\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  // L'assignation doit être parsée correctement
  const Stmt* assign = NULL;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_ASSIGN)
      assign = &app.stmts[i];
  }
  TEST_ASSERT_GREATER_THAN(0, (int) (assign != NULL));
  TEST_ASSERT_EQUAL_STRING("x", assign->var);
  TEST_ASSERT_EQUAL_STRING("1", assign->expr);
}

/**
 * @brief Vérifie le diagnostic stderr avec ligne source
 */
static void test_diagnostic_stderr_with_line(void)
{
  const char* src = "Algorithm Test\nBegin\nFinSi\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  TEST_ASSERT_GREATER_THAN(0, app_stored_error_count(&app));
  TEST_ASSERT_EQUAL_INT(3, app_stored_error_line(&app, 0));
}

/**
 * @brief Vérifie identifiant accentué
 */
static void test_accented_identifier(void)
{
  const char* src = "Algorithm Test\nVariable café : entier\nBegin\ncafé <- 42\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

/**
 * @brief Vérifie Jusqu'a avec condition en a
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
 * @brief Vérifie un alias de type non-enregistrement
 */
static void test_parse_type_alias_counted(void)
{
  const char* src = "Algorithm Test\nType X est entier\nBegin\nAfficher 42\nEnd\n";
  int type = classify("Type X est entier");
  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(ST_UNSUPPORTED, type);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "type definitions") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie le commentaire après le Fin final
 */
static void test_parse_trailing_comment_after_fin_no_error(void)
{
  const char* src = "Algorithm Test\nBegin\nAfficher 42\nEnd\n// commentaire final\n";
  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

/**
 * @brief Vérifie le commentaire sur la ligne du Fin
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
 * @brief Vérifie la ligne source compte correctement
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
 * @brief Vérifie le fichier source trop grand rejeté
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
 * @brief Vérifie borne Pour trop longue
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
 * @brief Vérifie nom variable trop long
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
 * @brief Vérifie erreur bloc avec ligne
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
 * @brief Vérifie qu'un seul appel a parse_program produit un etat cohérent.
 * @details Appelle parse_program une fois sur une source valide et verifie
 * que le nombre de statements, de routines et d'enregistrements est correct.
 */
static void test_parse_program_single_call_isolated(void)
{
  // Given
  const char* src = "Algorithm Test\n"
                    "Variable x : entier\n"
                    "Debut\n"
                    "x <- 42\n"
                    "Afficher x\n"
                    "Fin\n";

  // When
  parse_program(&app, src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(6, app.nstmts);
  TEST_ASSERT_EQUAL_INT(0, app.nroutines);
  TEST_ASSERT_EQUAL_INT(0, app.nrecord_types);
  TEST_ASSERT_EQUAL_STRING("Algorithm Test", app.stmts[0].raw);
  TEST_ASSERT_EQUAL_STRING("Fin", app.stmts[app.nstmts - 1].raw);
}

/**
 * @brief Vérifie l'etat apres le premier appel a parse_program.
 * @details Un seul appel sur une source valide doit laisser un etat
 * propre (aucune erreur, compteurs reinitialises).
 */
static void test_parse_program_first_call_state_coherent(void)
{
  // Given
  const char* src = "Algorithm Un\n"
                    "Variable a : entier\n"
                    "Debut\n"
                    "Afficher a\n"
                    "Fin\n";

  // When
  parse_program(&app, src);

  // Then
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(5, app.nstmts);
  TEST_ASSERT_EQUAL_INT(0, app.nroutines);
  TEST_ASSERT_EQUAL_INT(0, app.nrecord_types);
  TEST_ASSERT_EQUAL_STRING("Algorithm Un", app.stmts[0].raw);
  TEST_ASSERT_EQUAL_STRING("Fin", app.stmts[app.nstmts - 1].raw);
}

/**
 * @brief Vérifie que le second appel ecrase l'etat du premier.
 * @details Deux appels successifs sur le meme App ne doivent pas laisser
 * de residue du premier parsing (buffers precedents liberez, compteurs
 * reinitialises).
 */
static void test_parse_program_second_call_overwrites_previous_state(void)
{
  // Given
  const char* src1 = "Algorithm Un\n"
                     "Variable a : entier\n"
                     "Debut\n"
                     "Afficher a\n"
                     "Fin\n";
  const char* src2 = "Algorithm Deux\n"
                     "Variable x : entier\n"
                     "Debut\n"
                     "x <- 42\n"
                     "Afficher x\n"
                     "Fin\n";

  // When : premier appel
  parse_program(&app, src1);

  // When : second appel sur le meme App
  parse_program(&app, src2);

  // Then : l'etat du premier parsing ne subsiste pas
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(6, app.nstmts);
  TEST_ASSERT_EQUAL_INT(0, app.nroutines);
  TEST_ASSERT_EQUAL_INT(0, app.nrecord_types);
  TEST_ASSERT_EQUAL_STRING("Algorithm Deux", app.stmts[0].raw);
  TEST_ASSERT_EQUAL_STRING("Fin", app.stmts[app.nstmts - 1].raw);
}

TEST_GROUP(parser_tests);

TEST_SETUP(parser_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(parser_tests)
{
}

TEST(parser_tests, test_parse_decl_multiple)
{
  test_parse_decl_multiple();
}

TEST(parser_tests, test_parse_empty_line_ignored)
{
  test_parse_empty_line_ignored();
}

TEST(parser_tests, test_parse_routine_and_record_registration)
{
  test_parse_routine_and_record_registration();
}

TEST(parser_tests, test_parse_too_many_statements_reports_error)
{
  test_parse_too_many_statements_reports_error();
}

TEST(parser_tests, test_inline_comments)
{
  test_inline_comments();
}

TEST(parser_tests, test_diagnostic_stderr_with_line)
{
  test_diagnostic_stderr_with_line();
}

TEST(parser_tests, test_accented_identifier)
{
  test_accented_identifier();
}

TEST(parser_tests, test_parse_until_condition_starting_with_a)
{
  test_parse_until_condition_starting_with_a();
}

TEST(parser_tests, test_parse_type_alias_counted)
{
  test_parse_type_alias_counted();
}

TEST(parser_tests, test_parse_trailing_comment_after_fin_no_error)
{
  test_parse_trailing_comment_after_fin_no_error();
}

TEST(parser_tests, test_parse_fin_with_trailing_comment_no_error)
{
  test_parse_fin_with_trailing_comment_no_error();
}

TEST(parser_tests, test_parse_src_lines_skip_blank_lines)
{
  test_parse_src_lines_skip_blank_lines();
}

TEST(parser_tests, test_parse_long_source_line_counted)
{
  test_parse_long_source_line_counted();
}

TEST(parser_tests, test_parse_for_end_bound_too_long_counted)
{
  test_parse_for_end_bound_too_long_counted();
}

TEST(parser_tests, test_parse_assign_var_name_too_long_counted)
{
  test_parse_assign_var_name_too_long_counted();
}

TEST(parser_tests, test_parse_block_error_stored_with_line)
{
  test_parse_block_error_stored_with_line();
}

TEST(parser_tests, test_parse_program_single_call_isolated)
{
  test_parse_program_single_call_isolated();
}

TEST(parser_tests, test_parse_program_first_call_state_coherent)
{
  test_parse_program_first_call_state_coherent();
}

TEST(parser_tests, test_parse_program_second_call_overwrites_previous_state)
{
  test_parse_program_second_call_overwrites_previous_state();
}

TEST_GROUP_RUNNER(parser_tests)
{
  RUN_TEST_CASE(parser_tests, test_parse_decl_multiple);
  RUN_TEST_CASE(parser_tests, test_parse_empty_line_ignored);
  RUN_TEST_CASE(parser_tests, test_parse_routine_and_record_registration);
  RUN_TEST_CASE(parser_tests, test_parse_too_many_statements_reports_error);
  RUN_TEST_CASE(parser_tests, test_inline_comments);
  RUN_TEST_CASE(parser_tests, test_diagnostic_stderr_with_line);
  RUN_TEST_CASE(parser_tests, test_accented_identifier);
  RUN_TEST_CASE(parser_tests, test_parse_until_condition_starting_with_a);
  RUN_TEST_CASE(parser_tests, test_parse_type_alias_counted);
  RUN_TEST_CASE(parser_tests, test_parse_trailing_comment_after_fin_no_error);
  RUN_TEST_CASE(parser_tests, test_parse_fin_with_trailing_comment_no_error);
  RUN_TEST_CASE(parser_tests, test_parse_src_lines_skip_blank_lines);
  RUN_TEST_CASE(parser_tests, test_parse_long_source_line_counted);
  RUN_TEST_CASE(parser_tests, test_parse_for_end_bound_too_long_counted);
  RUN_TEST_CASE(parser_tests, test_parse_assign_var_name_too_long_counted);
  RUN_TEST_CASE(parser_tests, test_parse_block_error_stored_with_line);
  RUN_TEST_CASE(parser_tests, test_parse_program_single_call_isolated);
  RUN_TEST_CASE(parser_tests, test_parse_program_first_call_state_coherent);
  RUN_TEST_CASE(parser_tests, test_parse_program_second_call_overwrites_previous_state);
}
