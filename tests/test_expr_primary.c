/**
 * @file test_expr_primary.c
 * @brief Tests unitaires pour les expressions primaires (expr_primary.c)
 * @details Couvre les littéraux, variables, accès champs/tableaux, appels, parenthèses
 */
#include "support/test_common.h"

static void test_eval_int_literal(void)
{
  const char* input = "42";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(42, result.i);
}

static void test_eval_double_literal(void)
{
  const char* input = "3.5";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_DOUBLE, result.type);
  TEST_ASSERT_EQUAL_INT(1, result.d == 3.5);
}

static void test_eval_string_literal(void)
{
  const char* input = "\"hello\"";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_STR, result.type);
  TEST_ASSERT_EQUAL_STRING("hello", result.s);
}

static void test_eval_bool_true(void)
{
  const char* input = "Vrai";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(1, result.b);
}

static void test_eval_bool_false(void)
{
  const char* input = "Faux";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.b);
}

static void test_eval_parentheses(void)
{
  const char* input = "(2+3)*4";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(20, result.i);
}

static void test_eval_defined_variable(void)
{
  Var* v = add_var(&app, "test_var", V_INT);
  v->val.type = V_INT;
  v->val.i = 100;
  v->defined = 1;
  const char* input = "test_var + 5";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(105, result.i);
}

static void test_eval_undefined_var_strict_mode(void)
{
  app.strict_vars = 1;
  app.error_count = 0;
  const char* input = "x + 1";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(1, result.i);
  app.strict_vars = 0;
}

static void test_eval_accented_identifier(void)
{
  Var* var_ptr = add_var(&app, "café", V_INT);
  var_ptr->val.type = V_INT;
  var_ptr->val.i = 41;
  var_ptr->defined = 1;
  const char* input = "café + 1";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(42, result.i);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

static void test_eval_underscore_identifier(void)
{
  Var* var_ptr = add_var(&app, "_compteur", V_INT);
  var_ptr->val.type = V_INT;
  var_ptr->val.i = 41;
  var_ptr->defined = 1;
  const char* input = "_compteur + 1";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(42, result.i);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

static void test_eval_string_escapes(void)
{
  const char* input = "\"a\\tb\\nc\\\"d\\\\e\"";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_STR, result.type);
  TEST_ASSERT_EQUAL_STRING("a\tb\nc\"d\\e", result.s);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

static void test_eval_record_field_access(void)
{
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "Variable y : reel\nFinEnregistrement\nBegin\nEnd\n";
  parse_program(&app, src);
  reset_exec(&app);
  int record_type = find_record_type(&app, "Point");
  Var* point_ptr = add_record_var(&app, "p", record_type);
  point_ptr->elems[0].i = 7;
  point_ptr->elems[1].d = 0.5;

  Value result = eval_expr(&app, "p.x + 1");
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(8, result.i);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);

  Value unknown = eval_expr(&app, "p.zz");
  TEST_ASSERT_EQUAL_INT(0, unknown.i);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "unknown record field") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

static void test_eval_array_record_field_access(void)
{
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "Variable y : reel\nFinEnregistrement\nBegin\nEnd\n";
  parse_program(&app, src);
  reset_exec(&app);
  int record_type = find_record_type(&app, "Point");
  Var* tab_ptr = add_array_var(&app, "t", V_INT, 2, 0, record_type);
  TEST_ASSERT_GREATER_THAN(0, (int) (tab_ptr != NULL));
  /* record_len = 2 : x à l'offset i*2+0, y à l'offset i*2+1. */
  tab_ptr->elems[0 * 2 + 0].i = 10;  /* t[0].x */
  tab_ptr->elems[0 * 2 + 1].d = 0.5; /* t[0].y */
  tab_ptr->elems[1 * 2 + 0].i = 20;  /* t[1].x */
  tab_ptr->elems[1 * 2 + 1].d = 1.5; /* t[1].y */

  Value result = eval_expr(&app, "t[0].x + 1");
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(11, result.i);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);

  Value result2 = eval_expr(&app, "t[1].y + 2");
  TEST_ASSERT_EQUAL_INT(V_DOUBLE, result2.type);
  TEST_ASSERT_EQUAL_INT(1, result2.d == 3.5);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);

  /* t[0] seul (sans champ) est invalide pour un tableau d'enregistrements. */
  Value naked = eval_expr(&app, "t[0]");
  TEST_ASSERT_EQUAL_INT(0, naked.i);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "without a field name") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);

  /* Champ inconnu. */
  Value unknown = eval_expr(&app, "t[0].zz");
  TEST_ASSERT_EQUAL_INT(0, unknown.i);
  TEST_ASSERT_EQUAL_INT(2, app.error_count);
  int found2 = strstr(app_stored_error_message(&app, 1), "unknown record field") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found2);
}

static void test_eval_field_access_errors(void)
{
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "Variable y : reel\nFinEnregistrement\nBegin\nEnd\n";
  parse_program(&app, src);
  reset_exec(&app);
  int record_type = find_record_type(&app, "Point");
  add_record_var(&app, "p", record_type);
  Var* scalar_ptr = add_var(&app, "s", V_INT);
  scalar_ptr->val.i = 3;
  scalar_ptr->defined = 1;

  Value on_scalar = eval_expr(&app, "s.y");
  TEST_ASSERT_EQUAL_INT(0, on_scalar.i);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found_scalar = strstr(app_stored_error_message(&app, 0), "non-record variable") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found_scalar);

  Value missing = eval_expr(&app, "p.");
  TEST_ASSERT_EQUAL_INT(0, missing.i);
  TEST_ASSERT_EQUAL_INT(2, app.error_count);
  int found_missing = strstr(app_stored_error_message(&app, 1), "missing field name") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found_missing);

  Value naked = eval_expr(&app, "p");
  TEST_ASSERT_EQUAL_INT(0, naked.i);
  TEST_ASSERT_EQUAL_INT(3, app.error_count);
  int found_naked = strstr(app_stored_error_message(&app, 2), "without a field name") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found_naked);
}

static void test_eval_defined_function_call(void)
{
  const char* src = "Algorithm Test\nFonction carre(a : entier) : entier\n"
                    "Retourner a * a\nFinFonction\nBegin\nEnd\n";
  parse_program(&app, src);
  reset_exec(&app);

  Value result = eval_expr(&app, "carre(4) + 1");
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(17, result.i);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

static void test_eval_undefined_function_call_counted(void)
{
  const char* input = "foo(3, 4) + 1";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(1, result.i);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "undefined function") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

static void test_eval_record_function_as_scalar_counted(void)
{
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "FinEnregistrement\nFonction origine() : Point\nVariable q : Point\n"
                    "Retourner q\nFinFonction\nBegin\nEnd\n";
  parse_program(&app, src);
  reset_exec(&app);

  Value result = eval_expr(&app, "origine()");
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.i);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "scalar value") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

static void test_eval_too_many_call_arguments_counted(void)
{
  const char* src = "Algorithm Test\nFonction f(a : entier) : entier\n"
                    "Retourner a\nFinFonction\nBegin\nEnd\n";
  parse_program(&app, src);
  reset_exec(&app);
  static char input[256];
  int offset = snprintf(input, sizeof(input), "f(");
  for (int arg_idx = 1; arg_idx <= 17; arg_idx++)
  {
    snprintf(input + offset, sizeof(input) - (size_t) offset, "%s%d", arg_idx > 1 ? "," : "",
             arg_idx);
    offset += (int) strlen(input + offset);
  }
  snprintf(input + offset, sizeof(input) - (size_t) offset, ")");

  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.i);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "too many arguments") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

static void test_eval_deep_function_call_counted(void)
{
  char input[1024];
  int pos = 0;
  for (int idx = 0; idx < 200; idx++)
  {
    pos += snprintf(input + pos, sizeof(input) - (size_t) pos, "foo(");
  }
  pos += snprintf(input + pos, sizeof(input) - (size_t) pos, "1");
  for (int idx = 0; idx < 200; idx++)
  {
    pos += snprintf(input + pos, sizeof(input) - (size_t) pos, ")");
  }

  eval_expr(&app, input);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
}

static void test_eval_array_access_and_unary_errors(void)
{
  Var* scalar_ptr = add_var(&app, "s", V_INT);
  scalar_ptr->val.i = 3;
  scalar_ptr->defined = 1;
  add_array_var(&app, "t", V_INT, 3, 0, -1);

  Value on_scalar = eval_expr(&app, "s[1]");
  Value unclosed = eval_expr(&app, "t[1");
  Value negated = eval_expr(&app, "-\"abc\"");

  TEST_ASSERT_EQUAL_INT(0, on_scalar.i);
  TEST_ASSERT_EQUAL_INT(0, unclosed.i);
  TEST_ASSERT_EQUAL_INT(0, negated.i);
  TEST_ASSERT_EQUAL_INT(3, app.error_count);
  int found_scalar = strstr(app_stored_error_message(&app, 0), "not an array") != NULL;
  int found_bracket = strstr(app_stored_error_message(&app, 1), "missing closing bracket") != NULL;
  int found_unary = strstr(app_stored_error_message(&app, 2), "unary minus") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found_scalar);
  TEST_ASSERT_EQUAL_INT(1, found_bracket);
  TEST_ASSERT_EQUAL_INT(1, found_unary);
}

TEST_GROUP(expr_primary_tests);

TEST_SETUP(expr_primary_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(expr_primary_tests)
{
}

TEST(expr_primary_tests, test_eval_int_literal)
{
  test_eval_int_literal();
}

TEST(expr_primary_tests, test_eval_double_literal)
{
  test_eval_double_literal();
}

TEST(expr_primary_tests, test_eval_string_literal)
{
  test_eval_string_literal();
}

TEST(expr_primary_tests, test_eval_bool_true)
{
  test_eval_bool_true();
}

TEST(expr_primary_tests, test_eval_bool_false)
{
  test_eval_bool_false();
}

TEST(expr_primary_tests, test_eval_parentheses)
{
  test_eval_parentheses();
}

TEST(expr_primary_tests, test_eval_defined_variable)
{
  test_eval_defined_variable();
}

TEST(expr_primary_tests, test_eval_undefined_var_strict_mode)
{
  test_eval_undefined_var_strict_mode();
}

TEST(expr_primary_tests, test_eval_accented_identifier)
{
  test_eval_accented_identifier();
}

TEST(expr_primary_tests, test_eval_underscore_identifier)
{
  test_eval_underscore_identifier();
}

TEST(expr_primary_tests, test_eval_string_escapes)
{
  test_eval_string_escapes();
}

TEST(expr_primary_tests, test_eval_record_field_access)
{
  test_eval_record_field_access();
}

TEST(expr_primary_tests, test_eval_array_record_field_access)
{
  test_eval_array_record_field_access();
}

TEST(expr_primary_tests, test_eval_field_access_errors)
{
  test_eval_field_access_errors();
}

TEST(expr_primary_tests, test_eval_defined_function_call)
{
  test_eval_defined_function_call();
}

TEST(expr_primary_tests, test_eval_undefined_function_call_counted)
{
  test_eval_undefined_function_call_counted();
}

TEST(expr_primary_tests, test_eval_record_function_as_scalar_counted)
{
  test_eval_record_function_as_scalar_counted();
}

TEST(expr_primary_tests, test_eval_too_many_call_arguments_counted)
{
  test_eval_too_many_call_arguments_counted();
}

TEST(expr_primary_tests, test_eval_deep_function_call_counted)
{
  test_eval_deep_function_call_counted();
}

TEST(expr_primary_tests, test_eval_array_access_and_unary_errors)
{
  test_eval_array_access_and_unary_errors();
}

TEST_GROUP_RUNNER(expr_primary_tests)
{
  RUN_TEST_CASE(expr_primary_tests, test_eval_int_literal);
  RUN_TEST_CASE(expr_primary_tests, test_eval_double_literal);
  RUN_TEST_CASE(expr_primary_tests, test_eval_string_literal);
  RUN_TEST_CASE(expr_primary_tests, test_eval_bool_true);
  RUN_TEST_CASE(expr_primary_tests, test_eval_bool_false);
  RUN_TEST_CASE(expr_primary_tests, test_eval_parentheses);
  RUN_TEST_CASE(expr_primary_tests, test_eval_defined_variable);
  RUN_TEST_CASE(expr_primary_tests, test_eval_undefined_var_strict_mode);
  RUN_TEST_CASE(expr_primary_tests, test_eval_accented_identifier);
  RUN_TEST_CASE(expr_primary_tests, test_eval_underscore_identifier);
  RUN_TEST_CASE(expr_primary_tests, test_eval_string_escapes);
  RUN_TEST_CASE(expr_primary_tests, test_eval_record_field_access);
  RUN_TEST_CASE(expr_primary_tests, test_eval_array_record_field_access);
  RUN_TEST_CASE(expr_primary_tests, test_eval_field_access_errors);
  RUN_TEST_CASE(expr_primary_tests, test_eval_defined_function_call);
  RUN_TEST_CASE(expr_primary_tests, test_eval_undefined_function_call_counted);
  RUN_TEST_CASE(expr_primary_tests, test_eval_record_function_as_scalar_counted);
  RUN_TEST_CASE(expr_primary_tests, test_eval_too_many_call_arguments_counted);
  RUN_TEST_CASE(expr_primary_tests, test_eval_deep_function_call_counted);
  RUN_TEST_CASE(expr_primary_tests, test_eval_array_access_and_unary_errors);
}
