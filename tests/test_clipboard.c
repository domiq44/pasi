/**
 * @file test_clipboard.c
 * @brief Tests unitaires pour le module presse-papiers (clipboard.c)
 * @details Couvre la copie vers le presse-papiers système
 */
#include "support/test_common.h"

static void test_reset(void)
{
}

static void test_copy_selection_code_no_crash(void)
{
  // Given
  test_reset();
  app.ncode = 1;
  strcpy(app.code_lines[0], "test");

  // When/Then - ne doit pas planter même sans presse-papiers
  copy_selection_to_clipboard(FOCUS_CODE, &app, 0, 0);
}

static void test_copy_selection_vars_no_crash(void)
{
  // Given
  test_reset();
  app.nvars = 1;
  strcpy(app.vars[0].name, "x");
  app.vars[0].type = V_INT;
  app.vars[0].val.i = 42;
  app.vars[0].defined = 1;

  // When/Then
  copy_selection_to_clipboard(FOCUS_VARS, &app, 0, 0);
}

static void test_copy_selection_results_no_crash(void)
{
  // Given
  test_reset();
  strcpy(app.results, "output");

  // When/Then
  copy_selection_to_clipboard(FOCUS_RESULTS, &app, 0, 0);
}

static void test_handle_clipboard_invalid_key_no_crash(void)
{
  // Given
  test_reset();
  Config cfg;
  config_defaults(&cfg);

  // When/Then - touche non gérée (ex: 'x')
  handle_clipboard(&app, 'x', &cfg);
}

/**
 * @brief Vérifie la copie d'un tableau vers le presse-papiers
 * @details Les branches tableau de la copie par sélection et de la copie
 * complète des variables ne doivent pas planter.
 */
static void test_copy_array_vars_no_crash(void)
{
  // Given
  test_reset();
  Config cfg;
  config_defaults(&cfg);
  Var* tab_ptr = add_array_var(&app, "t", V_DOUBLE, 3, 0, -1);
  tab_ptr->elems[1].d = 2.5;

  // When / Then - ne doit pas planter, presse-papiers présent ou non
  copy_selection_to_clipboard(FOCUS_VARS, &app, 0, 0);
  handle_clipboard(&app, '2', &cfg);
  TEST_ASSERT_EQUAL_INT(3, tab_ptr->array_dims[0]);
}

/**
 * @brief Vérifie le formatage presse-papiers des variables
 * @details clipboard_format_var sur fichier temporaire : enregistrement
 * en name:Type{champ=valeur,...}, scalaire en name=valeur et tableau en
 * name[len]=valeur,... — réutilisé par la sélection et la copie complète.
 */
static void test_clipboard_format_var_record_scalar_array(void)
{
  // Given
  test_reset();
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "Variable y : reel\nFinEnregistrement\nBegin\nEnd\n";
  parse_program(&app, src);
  reset_exec(&app);
  Var* point_ptr = add_record_var(&app, "p", find_record_type(&app, "Point"));
  point_ptr->elems[0].i = 3;
  point_ptr->elems[1].d = 4.5;
  Var* scalar_ptr = add_var(&app, "x", V_INT);
  scalar_ptr->val.i = 42;
  scalar_ptr->defined = 1;
  Var* tab_ptr = add_array_var(&app, "t", V_DOUBLE, 3, 0, -1);
  tab_ptr->elems[1].d = 2.5;
  FILE* clip = tmpfile();
  TEST_ASSERT_GREATER_THAN(0, (int) (clip != NULL));
  char buf[256];

  // When
  clipboard_format_var(clip, &app, point_ptr);
  clipboard_format_var(clip, &app, scalar_ptr);
  clipboard_format_var(clip, &app, tab_ptr);
  fflush(clip);
  rewind(clip);
  size_t amount = fread(buf, 1, sizeof(buf) - 1, clip);
  buf[amount] = '\0';
  fclose(clip);

  // Then
  TEST_ASSERT_EQUAL_STRING("p:Point{x=3,y=4.5}\nx=42\nt[3]=0,2.5,0\n", buf);
}

/**
 * @brief Vérifie le formatage d'un enregistrement au type invalide
 * @details Index de type hors registre : la ligne dégradée
 * "name:<record>" est produite sans accès mémoire invalide.
 */
static void test_clipboard_format_var_invalid_record_type(void)
{
  // Given
  test_reset();
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "FinEnregistrement\nBegin\nEnd\n";
  parse_program(&app, src);
  reset_exec(&app);
  Var* point_ptr = add_record_var(&app, "p", find_record_type(&app, "Point"));
  point_ptr->record_type = 99;
  FILE* clip = tmpfile();
  TEST_ASSERT_GREATER_THAN(0, (int) (clip != NULL));
  char buf[64];

  // When
  clipboard_format_var(clip, &app, point_ptr);
  fflush(clip);
  rewind(clip);
  size_t amount = fread(buf, 1, sizeof(buf) - 1, clip);
  buf[amount] = '\0';
  fclose(clip);

  // Then
  TEST_ASSERT_EQUAL_STRING("p:<record>\n", buf);
}

/**
 * @brief Vérifie la dégradation gracieuse sans presse-papiers système
 * @details Aucun xclip/pbcopy disponible : copy_selection_to_clipboard et
 * handle_clipboard doivent retourner sans planter ni écrire de fichier.
 */
static void test_clipboard_no_system_tool_no_crash(void)
{
  // Given
  test_reset();
  Config cfg;
  config_defaults(&cfg);
  app.ncode = 1;
  strcpy(app.code_lines[0], "test");
  app.nvars = 1;
  strcpy(app.vars[0].name, "x");
  app.vars[0].type = V_INT;
  app.vars[0].val.i = 42;
  app.vars[0].defined = 1;
  strcpy(app.results, "output");

  // When / Then : aucun presse-papiers système, aucun crash, silent return
  copy_selection_to_clipboard(FOCUS_CODE, &app, 0, 0);
  copy_selection_to_clipboard(FOCUS_VARS, &app, 0, 0);
  copy_selection_to_clipboard(FOCUS_RESULTS, &app, 0, 0);
  handle_clipboard(&app, '1', &cfg);
  handle_clipboard(&app, '2', &cfg);
  handle_clipboard(&app, '3', &cfg);
}

TEST_GROUP(clipboard_tests);

TEST_SETUP(clipboard_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(clipboard_tests)
{
}

TEST(clipboard_tests, test_copy_selection_code_no_crash)
{
  test_copy_selection_code_no_crash();
}

TEST(clipboard_tests, test_copy_selection_vars_no_crash)
{
  test_copy_selection_vars_no_crash();
}

TEST(clipboard_tests, test_copy_selection_results_no_crash)
{
  test_copy_selection_results_no_crash();
}

TEST(clipboard_tests, test_handle_clipboard_invalid_key_no_crash)
{
  test_handle_clipboard_invalid_key_no_crash();
}

TEST(clipboard_tests, test_copy_array_vars_no_crash)
{
  test_copy_array_vars_no_crash();
}

TEST(clipboard_tests, test_clipboard_format_var_record_scalar_array)
{
  test_clipboard_format_var_record_scalar_array();
}

TEST(clipboard_tests, test_clipboard_format_var_invalid_record_type)
{
  test_clipboard_format_var_invalid_record_type();
}

TEST(clipboard_tests, test_clipboard_no_system_tool_no_crash)
{
  test_clipboard_no_system_tool_no_crash();
}

TEST_GROUP_RUNNER(clipboard_tests)
{
  RUN_TEST_CASE(clipboard_tests, test_copy_selection_code_no_crash);
  RUN_TEST_CASE(clipboard_tests, test_copy_selection_vars_no_crash);
  RUN_TEST_CASE(clipboard_tests, test_copy_selection_results_no_crash);
  RUN_TEST_CASE(clipboard_tests, test_handle_clipboard_invalid_key_no_crash);
  RUN_TEST_CASE(clipboard_tests, test_copy_array_vars_no_crash);
  RUN_TEST_CASE(clipboard_tests, test_clipboard_format_var_record_scalar_array);
  RUN_TEST_CASE(clipboard_tests, test_clipboard_format_var_invalid_record_type);
  RUN_TEST_CASE(clipboard_tests, test_clipboard_no_system_tool_no_crash);
}
