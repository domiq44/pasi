/**
 * @file test_expr_unary.c
 * @brief Tests unitaires pour les opérateurs unaires (expr_unary.c)
 * @details Couvre +, -, non/not
 */
#include "support/test_common.h"

static void test_eval_unary_minus(void)
{
  const char* input = "-5";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(-5, result.i);
}

static void test_eval_neg_unary_double(void)
{
  const char* input = "-3.5";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_DOUBLE, result.type);
  TEST_ASSERT_EQUAL_INT(1, result.d == -3.5);
}

static void test_eval_unary_plus(void)
{
  const char* input = ".5 + +2";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_DOUBLE, result.type);
  TEST_ASSERT_EQUAL_INT(25, (int) (result.d * 10));
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

static void test_eval_logical_not(void)
{
  const char* input = "non Vrai";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.b);
}

static void test_eval_not_double(void)
{
  const char* input = "non 0.0";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(1, result.b);
}

static void test_eval_not_int(void)
{
  const char* input = "non 5";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.b);
}

static void test_eval_not_double_truthy(void)
{
  const char* input = "non 0.5";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.b);
}

static void test_eval_logical_not_english(void)
{
  const char* input = "not Faux";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(1, result.b);
}

static void test_eval_not_string_type_error(void)
{
  app.error_count = 0;
  const char* input = "non \"a\"";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.b);
}

static void test_eval_not_numeric_operands(void)
{
  Value five = eval_expr(&app, "non 5");
  Value zero = eval_expr(&app, "non 0");
  Value real_val = eval_expr(&app, "non 2.5");

  TEST_ASSERT_EQUAL_INT(V_BOOL, five.type);
  TEST_ASSERT_EQUAL_INT(0, five.b);
  TEST_ASSERT_EQUAL_INT(1, zero.b);
  TEST_ASSERT_EQUAL_INT(0, real_val.b);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

static void test_eval_non_before_comparison(void)
{
  Var* var_ptr = add_var(&app, "x", V_INT);
  var_ptr->val.type = V_INT;
  var_ptr->val.i = 0;
  var_ptr->defined = 1;
  const char* input = "non x = 1";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(1, result.b);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

static void test_eval_overlong_literals_counted(void)
{
  static char long_string[700];
  long_string[0] = '"';
  memset(long_string + 1, 'a', 600);
  long_string[601] = '"';
  long_string[602] = '\0';
  static char long_number[220];
  memset(long_number, '1', 200);
  long_number[200] = '\0';
  static char long_ident[220];
  memset(long_ident, 'b', 200);
  long_ident[200] = '\0';

  Value text_result = eval_expr(&app, long_string);
  TEST_ASSERT_EQUAL_INT(V_STR, text_result.type);
  TEST_ASSERT_EQUAL_INT(511, (int) strlen(text_result.s));
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found_string = strstr(app_stored_error_message(&app, 0), "string literal too long") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found_string);

  eval_expr(&app, long_number);
  eval_expr(&app, long_ident);

  TEST_ASSERT_GREATER_THAN(1, app.error_count);
  int found_number = 0;
  int found_ident = 0;
  for (int err_idx = 0; err_idx < app.nerror_stored; err_idx++)
  {
    const char* message = app_stored_error_message(&app, err_idx);
    if (strstr(message, "numeric literal too long") != NULL)
    {
      found_number = 1;
    }
    if (strstr(message, "identifier too long") != NULL)
    {
      found_ident = 1;
    }
  }
  TEST_ASSERT_EQUAL_INT(1, found_number);
  TEST_ASSERT_EQUAL_INT(1, found_ident);
}

static void test_eval_invalid_real_literals_counted(void)
{
  Value malformed = eval_expr(&app, "1.2.3");
  Value out_of_range = eval_expr(&app, "1e999");

  TEST_ASSERT_EQUAL_INT(V_DOUBLE, malformed.type);
  TEST_ASSERT_DOUBLE_WITHIN(0.01, 1.2, malformed.d);
  TEST_ASSERT_EQUAL_INT(V_DOUBLE, out_of_range.type);
  TEST_ASSERT_EQUAL_INT(2, app.error_count);
  int found_malformed = strstr(app_stored_error_message(&app, 0), "invalid real literal") != NULL;
  int found_range = strstr(app_stored_error_message(&app, 1), "out of range") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found_malformed);
  TEST_ASSERT_EQUAL_INT(1, found_range);
}

TEST_GROUP(expr_unary_tests);

TEST_SETUP(expr_unary_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(expr_unary_tests)
{
}

TEST(expr_unary_tests, test_eval_unary_minus)
{
  test_eval_unary_minus();
}

TEST(expr_unary_tests, test_eval_neg_unary_double)
{
  test_eval_neg_unary_double();
}

TEST(expr_unary_tests, test_eval_unary_plus)
{
  test_eval_unary_plus();
}

TEST(expr_unary_tests, test_eval_logical_not)
{
  test_eval_logical_not();
}

TEST(expr_unary_tests, test_eval_not_double)
{
  test_eval_not_double();
}

TEST(expr_unary_tests, test_eval_not_int)
{
  test_eval_not_int();
}

TEST(expr_unary_tests, test_eval_not_double_truthy)
{
  test_eval_not_double_truthy();
}

TEST(expr_unary_tests, test_eval_logical_not_english)
{
  test_eval_logical_not_english();
}

TEST(expr_unary_tests, test_eval_not_string_type_error)
{
  test_eval_not_string_type_error();
}

TEST(expr_unary_tests, test_eval_not_numeric_operands)
{
  test_eval_not_numeric_operands();
}

TEST(expr_unary_tests, test_eval_non_before_comparison)
{
  test_eval_non_before_comparison();
}

TEST(expr_unary_tests, test_eval_overlong_literals_counted)
{
  test_eval_overlong_literals_counted();
}

TEST(expr_unary_tests, test_eval_invalid_real_literals_counted)
{
  test_eval_invalid_real_literals_counted();
}

TEST_GROUP_RUNNER(expr_unary_tests)
{
  RUN_TEST_CASE(expr_unary_tests, test_eval_unary_minus);
  RUN_TEST_CASE(expr_unary_tests, test_eval_neg_unary_double);
  RUN_TEST_CASE(expr_unary_tests, test_eval_unary_plus);
  RUN_TEST_CASE(expr_unary_tests, test_eval_logical_not);
  RUN_TEST_CASE(expr_unary_tests, test_eval_not_double);
  RUN_TEST_CASE(expr_unary_tests, test_eval_not_int);
  RUN_TEST_CASE(expr_unary_tests, test_eval_not_double_truthy);
  RUN_TEST_CASE(expr_unary_tests, test_eval_logical_not_english);
  RUN_TEST_CASE(expr_unary_tests, test_eval_not_string_type_error);
  RUN_TEST_CASE(expr_unary_tests, test_eval_not_numeric_operands);
  RUN_TEST_CASE(expr_unary_tests, test_eval_non_before_comparison);
  RUN_TEST_CASE(expr_unary_tests, test_eval_overlong_literals_counted);
  RUN_TEST_CASE(expr_unary_tests, test_eval_invalid_real_literals_counted);
}
