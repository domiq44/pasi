/**
 * @file test_parser_routines.c
 * @brief Tests unitaires pour le parsing de routines (parser_routines.c)
 */
#include "support/test_common.h"

/**
 * @brief Vérifie le parsing d'un en-tête de fonction
 */
static void test_parse_routine_header_function(void)
{
  Routine routine;
  parse_routine_header(&app, "Fonction carre(a : entier) : entier", &routine, 1);
  TEST_ASSERT_EQUAL_STRING("carre", routine.name);
  TEST_ASSERT_EQUAL_INT(1, routine.is_function);
  TEST_ASSERT_EQUAL_INT(1, routine.nparams);
  TEST_ASSERT_EQUAL_STRING("a", routine.params[0].name);
  TEST_ASSERT_EQUAL_STRING("entier", routine.params[0].type_name);
  TEST_ASSERT_EQUAL_STRING("entier", routine.ret_type_name);
}

/**
 * @brief Vérifie le parsing d'un en-tête de procédure
 */
static void test_parse_routine_header_procedure(void)
{
  Routine routine;
  parse_routine_header(&app, "Procedure affiche(p : Point)", &routine, 0);
  TEST_ASSERT_EQUAL_STRING("affiche", routine.name);
  TEST_ASSERT_EQUAL_INT(0, routine.is_function);
  TEST_ASSERT_EQUAL_INT(1, routine.nparams);
  TEST_ASSERT_EQUAL_STRING("p", routine.params[0].name);
  TEST_ASSERT_EQUAL_STRING("Point", routine.params[0].type_name);
}

/**
 * @brief Vérifie le parsing d'une fonction sans paramètre
 */
static void test_parse_routine_header_no_params(void)
{
  Routine routine;
  parse_routine_header(&app, "Fonction foo() : entier", &routine, 1);
  TEST_ASSERT_EQUAL_STRING("foo", routine.name);
  TEST_ASSERT_EQUAL_INT(0, routine.nparams);
  TEST_ASSERT_EQUAL_STRING("entier", routine.ret_type_name);
}

/**
 * @brief Vérifie le parsing d'une procédure sans paramètre
 */
static void test_parse_routine_header_proc_no_params(void)
{
  Routine routine;
  parse_routine_header(&app, "Procedure init", &routine, 0);
  TEST_ASSERT_EQUAL_STRING("init", routine.name);
  TEST_ASSERT_EQUAL_INT(0, routine.nparams);
  TEST_ASSERT_EQUAL_INT(0, routine.ret_type_name[0]);
}

/**
 * @brief Vérifie la résolution des types scalaires
 */
static void test_resolve_routine_types_scalar(void)
{
  const char* src = "Algorithm Test\nFonction carre(a : entier) : reel\n"
                    "Retourner a * a\nFinFonction\nBegin\nAfficher carre(2)\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_INT, app.routines[0].params[0].type);
  TEST_ASSERT_EQUAL_INT(-1, app.routines[0].params[0].record_type);
  TEST_ASSERT_EQUAL_INT(V_DOUBLE, app.routines[0].ret_type);
}

/**
 * @brief Vérifie la résolution des types enregistrement
 */
static void test_resolve_routine_types_record(void)
{
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "FinEnregistrement\n"
                    "Procedure affiche(p : Point)\nAfficher p.x\nFinProcedure\n"
                    "Begin\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(0, app.routines[0].params[0].record_type);
  TEST_ASSERT_EQUAL_INT(V_INT, app.routines[0].params[0].type); // default, not used for records
}

/**
 * @brief Vérifie qu'un type paramètre inconnu est compté
 */
static void test_parse_unknown_param_type_counted(void)
{
  const char* src = "Algorithm Test\nFonction f(a : Truc) : entier\n"
                    "Retourner 1\nFinFonction\nBegin\nAfficher 42\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "unknown parameter type") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie qu'un type retour inconnu est compté
 */
static void test_parse_unknown_return_type_counted(void)
{
  const char* src = "Algorithm Test\nFonction f(a : entier) : Truc\n"
                    "Retourner 1\nFinFonction\nBegin\nAfficher 42\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "unknown return type") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie qu'une routine dupliquée est comptée
 */
static void test_parse_duplicate_routine_counted(void)
{
  const char* src = "Algorithm Test\nFonction f(a : entier) : entier\nRetourner a\n"
                    "FinFonction\nFonction f(a : entier) : entier\nRetourner a + 1\n"
                    "FinFonction\nBegin\nAfficher f(2)\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "duplicate routine") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie qu'une définition imbriquée est comptée
 */
static void test_parse_nested_definition_counted(void)
{
  const char* src = "Algorithm Test\nFonction f(a : entier) : entier\n"
                    "Fonction g(a : entier) : entier\nRetourner a\nFinFonction\n"
                    "Retourner a\nFinFonction\nBegin\nAfficher f(2)\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "nested definitions") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie que trop de paramètres sont comptés
 */
static void test_parse_too_many_parameters_counted(void)
{
  static char src[2048];
  int offset = snprintf(src, sizeof(src), "Algorithm Test\nFonction f(");
  for (int param_idx = 0; param_idx < 17; param_idx++)
  {
    snprintf(src + offset, sizeof(src) - (size_t) offset, "%sp%d : entier",
             param_idx > 0 ? ", " : "", param_idx);
    offset += (int) strlen(src + offset);
  }
  snprintf(src + offset, sizeof(src) - (size_t) offset,
           ") : entier\nRetourner 1\nFinFonction\nBegin\nAfficher 42\nEnd\n");

  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "too many parameters") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

/**
 * @brief Vérifie que trop de routines sont comptées
 */
static void test_parse_too_many_routine_definitions_counted(void)
{
  static char src[8192];
  int offset = snprintf(src, sizeof(src), "Algorithm Test\n");
  for (int routine_idx = 0; routine_idx < 65; routine_idx++)
  {
    snprintf(src + offset, sizeof(src) - (size_t) offset,
             "Fonction f%d(a : entier) : entier\nRetourner a\nFinFonction\n", routine_idx);
    offset += (int) strlen(src + offset);
  }
  snprintf(src + offset, sizeof(src) - (size_t) offset, "Begin\nAfficher 42\nEnd\n");

  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "too many routine definitions") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  TEST_ASSERT_EQUAL_INT(MAX_ROUTINES, app.nroutines);
}

/**
 * @brief Vérifie les fermants orphelins routine
 */
static void test_parse_orphan_routine_end_counted(void)
{
  const char* src = "Algorithm Test\nBegin\nFinFonction\nEnd\n";
  parse_program(&app, src);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "routine closing") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

TEST_GROUP(parser_routines_tests);

TEST_SETUP(parser_routines_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(parser_routines_tests)
{
}

TEST(parser_routines_tests, test_parse_routine_header_function)
{
  test_parse_routine_header_function();
}

TEST(parser_routines_tests, test_parse_routine_header_procedure)
{
  test_parse_routine_header_procedure();
}

TEST(parser_routines_tests, test_parse_routine_header_no_params)
{
  test_parse_routine_header_no_params();
}

TEST(parser_routines_tests, test_parse_routine_header_proc_no_params)
{
  test_parse_routine_header_proc_no_params();
}

TEST(parser_routines_tests, test_resolve_routine_types_scalar)
{
  test_resolve_routine_types_scalar();
}

TEST(parser_routines_tests, test_resolve_routine_types_record)
{
  test_resolve_routine_types_record();
}

TEST(parser_routines_tests, test_parse_unknown_param_type_counted)
{
  test_parse_unknown_param_type_counted();
}

TEST(parser_routines_tests, test_parse_unknown_return_type_counted)
{
  test_parse_unknown_return_type_counted();
}

TEST(parser_routines_tests, test_parse_duplicate_routine_counted)
{
  test_parse_duplicate_routine_counted();
}

TEST(parser_routines_tests, test_parse_nested_definition_counted)
{
  test_parse_nested_definition_counted();
}

TEST(parser_routines_tests, test_parse_too_many_parameters_counted)
{
  test_parse_too_many_parameters_counted();
}

TEST(parser_routines_tests, test_parse_too_many_routine_definitions_counted)
{
  test_parse_too_many_routine_definitions_counted();
}

TEST(parser_routines_tests, test_parse_orphan_routine_end_counted)
{
  test_parse_orphan_routine_end_counted();
}

TEST_GROUP_RUNNER(parser_routines_tests)
{
  RUN_TEST_CASE(parser_routines_tests, test_parse_routine_header_function);
  RUN_TEST_CASE(parser_routines_tests, test_parse_routine_header_procedure);
  RUN_TEST_CASE(parser_routines_tests, test_parse_routine_header_no_params);
  RUN_TEST_CASE(parser_routines_tests, test_parse_routine_header_proc_no_params);
  RUN_TEST_CASE(parser_routines_tests, test_resolve_routine_types_scalar);
  RUN_TEST_CASE(parser_routines_tests, test_resolve_routine_types_record);
  RUN_TEST_CASE(parser_routines_tests, test_parse_unknown_param_type_counted);
  RUN_TEST_CASE(parser_routines_tests, test_parse_unknown_return_type_counted);
  RUN_TEST_CASE(parser_routines_tests, test_parse_duplicate_routine_counted);
  RUN_TEST_CASE(parser_routines_tests, test_parse_nested_definition_counted);
  RUN_TEST_CASE(parser_routines_tests, test_parse_too_many_parameters_counted);
  RUN_TEST_CASE(parser_routines_tests, test_parse_too_many_routine_definitions_counted);
  RUN_TEST_CASE(parser_routines_tests, test_parse_orphan_routine_end_counted);
}
