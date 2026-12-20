/**
 * @file test_expr.c
 * @brief Tests d'intégration pour le module d'évaluation d'expressions
 * @details Tests de bout en bout via eval_expr()
 */
#include "support/test_common.h"

static void test_eval_precedence(void)
{
  const char* input = "2+3*4";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(14, result.i);
}

static void test_eval_parentheses(void)
{
  const char* input = "(2+3)*4";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(20, result.i);
}

static void test_eval_modulo(void)
{
  const char* input = "10%3";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(1, result.i);
}

static void test_eval_division_double(void)
{
  const char* input = "10/4";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_DOUBLE, result.type);
  TEST_ASSERT_EQUAL_INT(1, result.d == 2.5);
}

static void test_eval_string_concat(void)
{
  const char* input = "\"a\"+\"b\"";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_STR, result.type);
  TEST_ASSERT_EQUAL_STRING("ab", result.s);
}

static void test_eval_comparison(void)
{
  const char* input = "2>1";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(1, result.b);
}

static void test_eval_logical_and(void)
{
  const char* input = "1=1 et 2>3";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.b);
}

static void test_eval_logical_or(void)
{
  const char* input = "1=2 ou 3=3";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(1, result.b);
}

static void test_eval_logical_not(void)
{
  const char* input = "non Vrai";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.b);
}

static void test_eval_unary_minus(void)
{
  const char* input = "-5";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(-5, result.i);
}

static void test_eval_comparison_operators(void)
{
  Value r;
  r = eval_expr(&app, "1<>2");
  TEST_ASSERT_EQUAL_INT(V_BOOL, r.type);
  TEST_ASSERT_EQUAL_INT(1, r.b);

  r = eval_expr(&app, "2<=2");
  TEST_ASSERT_EQUAL_INT(V_BOOL, r.type);
  TEST_ASSERT_EQUAL_INT(1, r.b);

  r = eval_expr(&app, "3>=2");
  TEST_ASSERT_EQUAL_INT(V_BOOL, r.type);
  TEST_ASSERT_EQUAL_INT(1, r.b);

  r = eval_expr(&app, "\"a\"=\"a\"");
  TEST_ASSERT_EQUAL_INT(V_BOOL, r.type);
  TEST_ASSERT_EQUAL_INT(1, r.b);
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

static void test_eval_division_by_zero(void)
{
  app.error_count = 0;
  const char* input = "5/0";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_DOUBLE, result.type);
  TEST_ASSERT_EQUAL_INT(1, result.d == 0.0);
}

static void test_eval_modulo_by_zero(void)
{
  app.error_count = 0;
  const char* input = "10 % 0";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.i);
}

static void test_eval_neg_unary_double(void)
{
  const char* input = "-3.5";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_DOUBLE, result.type);
  TEST_ASSERT_EQUAL_INT(1, result.d == -3.5);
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

static void test_eval_string_concat_int(void)
{
  const char* input = "\"a\"+1";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_STR, result.type);
  TEST_ASSERT_EQUAL_STRING("a1", result.s);
}

static void test_eval_string_concat_double(void)
{
  const char* input = "\"val=\" + 3.14";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_STR, result.type);
  TEST_ASSERT_EQUAL_STRING("val=3.14", result.s);
}

static void test_eval_string_concat_bool(void)
{
  const char* input = "Vrai+\" et Faux\"";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_STR, result.type);
  TEST_ASSERT_EQUAL_STRING("Vrai et Faux", result.s);
}

static void test_eval_subtraction(void)
{
  const char* input = "10-3";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(7, result.i);
}

static void test_eval_subtraction_double(void)
{
  const char* input = "5.5-2.0";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_DOUBLE, result.type);
  TEST_ASSERT_EQUAL_INT(1, result.d == 3.5);
}

static void test_eval_comparison_lt_gt(void)
{
  Value r;
  r = eval_expr(&app, "1<2");
  TEST_ASSERT_EQUAL_INT(V_BOOL, r.type);
  TEST_ASSERT_EQUAL_INT(1, r.b);

  r = eval_expr(&app, "3>2");
  TEST_ASSERT_EQUAL_INT(V_BOOL, r.type);
  TEST_ASSERT_EQUAL_INT(1, r.b);

  r = eval_expr(&app, "\"a\"<\"b\"");
  TEST_ASSERT_EQUAL_INT(V_BOOL, r.type);
  TEST_ASSERT_EQUAL_INT(1, r.b);

  r = eval_expr(&app, "\"b\">\"a\"");
  TEST_ASSERT_EQUAL_INT(V_BOOL, r.type);
  TEST_ASSERT_EQUAL_INT(1, r.b);
}

static void test_eval_comparison_le_ge(void)
{
  Value r;
  r = eval_expr(&app, "2<=2");
  TEST_ASSERT_EQUAL_INT(V_BOOL, r.type);
  TEST_ASSERT_EQUAL_INT(1, r.b);

  r = eval_expr(&app, "3>=2");
  TEST_ASSERT_EQUAL_INT(V_BOOL, r.type);
  TEST_ASSERT_EQUAL_INT(1, r.b);

  r = eval_expr(&app, "\"a\"<=\"a\"");
  TEST_ASSERT_EQUAL_INT(V_BOOL, r.type);
  TEST_ASSERT_EQUAL_INT(1, r.b);

  r = eval_expr(&app, "\"b\">=\"a\"");
  TEST_ASSERT_EQUAL_INT(V_BOOL, r.type);
  TEST_ASSERT_EQUAL_INT(1, r.b);
}

static void test_eval_logical_and_int(void)
{
  const char* input = "5 et 0";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.b);
}

static void test_eval_logical_and_double(void)
{
  const char* input = "1.5 et 0";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.b);
}

static void test_eval_logical_and_double_truthy(void)
{
  const char* input = "1.5 et 1";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(1, result.b);
}

static void test_eval_logical_or_int(void)
{
  const char* input = "0 ou 5";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(1, result.b);
}

static void test_eval_logical_or_double(void)
{
  const char* input = "0 ou 1.5";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(1, result.b);
}

static void test_eval_logical_or_double_falsy(void)
{
  const char* input = "0.0 ou 0.0";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.b);
}

static void test_eval_mixed_concat(void)
{
  const char* input = "1+\"test\"";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_STR, result.type);
  TEST_ASSERT_EQUAL_STRING("1test", result.s);
}

static void test_eval_logical_and_english(void)
{
  const char* input = "Vrai and Faux";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.b);
}

static void test_eval_logical_or_english(void)
{
  const char* input = "Faux or Vrai";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(1, result.b);
}

static void test_eval_logical_not_english(void)
{
  const char* input = "not Faux";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(1, result.b);
}

static void test_eval_string_subtraction_type_error(void)
{
  app.error_count = 0;
  const char* input = "\"a\" - \"b\"";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.i);
}

static void test_eval_string_multiplication_type_error(void)
{
  app.error_count = 0;
  const char* input = "\"a\" * 2";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.i);
}

static void test_eval_bool_addition_type_error(void)
{
  app.error_count = 0;
  const char* input = "Vrai + Vrai";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.i);
}

static void test_eval_modulo_double_type_error(void)
{
  app.error_count = 0;
  const char* input = "5.5 % 2";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.i);
}

static void test_eval_mixed_comparison_type_error(void)
{
  app.error_count = 0;
  const char* input = "\"a\" = 1";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.b);
}

static void test_eval_bool_int_comparison_type_error(void)
{
  app.error_count = 0;
  const char* input = "Vrai = 1";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.b);
}

static void test_eval_string_and_type_error(void)
{
  app.error_count = 0;
  const char* input = "\"a\" et Vrai";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.b);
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

static void test_eval_overflow_addition(void)
{
  app.error_count = 0;
  const char* input = "2147483647 + 1";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(INT_MAX, result.i);
}

static void test_eval_overflow_multiplication(void)
{
  app.error_count = 0;
  const char* input = "2000000000 * 2";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(INT_MAX, result.i);
}

static void test_eval_overflow_subtraction(void)
{
  app.error_count = 0;
  const char* input = "-2000000000 - 2000000000";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(INT_MIN, result.i);
}

static void test_eval_overflow_literal(void)
{
  app.error_count = 0;
  const char* input = "9999999999";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(INT_MAX, result.i);
}

static void test_eval_valid_ops_no_error(void)
{
  app.error_count = 0;
  const char* input = "2 + 3 * 4 - 1";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(13, result.i);
}

static void test_eval_and_short_circuit_div_zero(void)
{
  app.error_count = 0;
  const char* input = "Faux et (1/0=0)";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.b);
}

static void test_eval_or_short_circuit_div_zero(void)
{
  app.error_count = 0;
  const char* input = "Vrai ou (1/0=0)";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(1, result.b);
}

static void test_eval_and_true_evaluates_rhs(void)
{
  app.error_count = 0;
  const char* input = "Vrai et (1/0=0)";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
}

static void test_eval_or_false_evaluates_rhs(void)
{
  app.error_count = 0;
  const char* input = "Faux ou (1/0=0)";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
}

static void test_eval_or_short_circuit_nested_and(void)
{
  app.error_count = 0;
  const char* input = "Vrai ou Faux et (1/0=0)";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(1, result.b);
}

static void test_eval_and_short_circuit_chain(void)
{
  app.error_count = 0;
  const char* input = "Faux et (1/0=0) et Vrai";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.b);
}

static void test_eval_and_short_circuit_undefined_strict(void)
{
  app.error_count = 0;
  app.strict_vars = 1;
  const char* input = "Faux et y";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.b);
  app.strict_vars = 0;
}

static void test_eval_deep_nesting_rejected(void)
{
  app.error_count = 0;
  static char input[2048];
  int pos = 0;
  for (int level = 0; level < 600; level++)
  {
    input[pos++] = '(';
  }
  input[pos++] = '1';
  for (int level = 0; level < 600; level++)
  {
    input[pos++] = ')';
  }
  input[pos] = '\0';

  Value result = eval_expr(&app, input);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.i);
}

static void test_eval_scientific_notation(void)
{
  const char* input_thousand = "1e3";
  const char* input_small = "3.5E-2";

  Value thousand = eval_expr(&app, input_thousand);
  Value small = eval_expr(&app, input_small);

  TEST_ASSERT_EQUAL_INT(V_DOUBLE, thousand.type);
  TEST_ASSERT_EQUAL_INT(1000, (int) thousand.d);
  TEST_ASSERT_EQUAL_INT(V_DOUBLE, small.type);
  TEST_ASSERT_EQUAL_INT(35, (int) (small.d * 1000));
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

static void test_eval_trailing_garbage_counted(void)
{
  const char* input = "2abc";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(2, result.i);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
}

static void test_eval_unexpected_character_counted(void)
{
  const char* input = "@";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.i);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
}

static void test_eval_missing_closing_paren_counted(void)
{
  const char* input = "(2 + 3";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(5, result.i);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
}

static void test_eval_unterminated_string_counted(void)
{
  const char* input = "\"abc";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_STR, result.type);
  TEST_ASSERT_EQUAL_STRING("abc", result.s);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
}

static void test_eval_empty_expression_counted(void)
{
  const char* input = "";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.i);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
}

static void test_eval_incomplete_exponent_counted(void)
{
  const char* input = "1e";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(1, result.i);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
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

static void test_eval_error_recorded_with_current_line(void)
{
  app.current_src_line = 9;
  const char* input = "@";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(0, result.i);
  TEST_ASSERT_EQUAL_INT(1, app_stored_error_count(&app));
  TEST_ASSERT_EQUAL_INT(9, app_stored_error_line(&app, 0));
  TEST_ASSERT_EQUAL_STRING("type error: unexpected character in expression",
                           app_stored_error_message(&app, 0));
}

static void test_eval_independent_parser_states(void)
{
  App other;
  memset(&other, 0, sizeof(other));

  Value first = eval_expr(&other, "1 + 2");
  TEST_ASSERT_EQUAL_INT(3, first.i);
  Value second = eval_expr(&app, "10 - 4");
  TEST_ASSERT_EQUAL_INT(6, second.i);
  Value third = eval_expr(&other, "2 * 3");
  TEST_ASSERT_EQUAL_INT(6, third.i);
  Value nested = eval_expr(&app, "((((1 + 2))))");
  TEST_ASSERT_EQUAL_INT(3, nested.i);
  TEST_ASSERT_EQUAL_INT(0, other.error_count);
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

static void test_eval_string_concat_truncation_counted(void)
{
  char input[1024];
  int pos = snprintf(input, sizeof(input), "\"");
  for (int idx = 0; idx < 400; idx++)
  {
    input[pos++] = 'a';
  }
  pos += snprintf(input + pos, sizeof(input) - (size_t) pos, "\" + \"");
  for (int idx = 0; idx < 200; idx++)
  {
    input[pos++] = 'b';
  }
  snprintf(input + pos, sizeof(input) - (size_t) pos, "\"");

  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_STR, result.type);
  TEST_ASSERT_EQUAL_INT(MAX_STR - 1, (int) strlen(result.s));
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
}

static void test_eval_string_concat_truncation_skipped(void)
{
  char input[1024];
  int pos = snprintf(input, sizeof(input), "Faux et (\"");
  for (int idx = 0; idx < 400; idx++)
  {
    input[pos++] = 'a';
  }
  pos += snprintf(input + pos, sizeof(input) - (size_t) pos, "\" + \"");
  for (int idx = 0; idx < 200; idx++)
  {
    input[pos++] = 'b';
  }
  snprintf(input + pos, sizeof(input) - (size_t) pos, "\")");

  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_BOOL, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.b);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

static void test_eval_modulo_word_operator(void)
{
  const char* input = "2 + 7 mod 2";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(3, result.i);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

static void test_eval_modulo_word_real_rejected(void)
{
  const char* input = "7.5 mod 2";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.i);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
}

static void test_eval_string_escapes(void)
{
  const char* input = "\"a\\tb\\nc\\\"d\\\\e\"";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_STR, result.type);
  TEST_ASSERT_EQUAL_STRING("a\tb\nc\"d\\e", result.s);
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

static void test_eval_real_concat_precision(void)
{
  const char* left_input = "1/3 + \"!\"";
  const char* right_input = "\"!\" + 1/3";

  Value left_result = eval_expr(&app, left_input);
  Value right_result = eval_expr(&app, right_input);

  TEST_ASSERT_EQUAL_STRING("0.3333333333!", left_result.s);
  TEST_ASSERT_EQUAL_STRING("!0.3333333333", right_result.s);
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

static void test_eval_modulo_intmin_overflow_counted(void)
{
  Value result = eval_expr(&app, "((0 - 2147483647) - 1) % -1");
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.i);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "overflow in modulo") != NULL;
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

TEST_GROUP(expr_tests);

TEST_SETUP(expr_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(expr_tests)
{
}

TEST(expr_tests, test_eval_precedence)
{
  test_eval_precedence();
}

TEST(expr_tests, test_eval_parentheses)
{
  test_eval_parentheses();
}

TEST(expr_tests, test_eval_modulo)
{
  test_eval_modulo();
}

TEST(expr_tests, test_eval_division_double)
{
  test_eval_division_double();
}

TEST(expr_tests, test_eval_string_concat)
{
  test_eval_string_concat();
}

TEST(expr_tests, test_eval_comparison)
{
  test_eval_comparison();
}

TEST(expr_tests, test_eval_logical_and)
{
  test_eval_logical_and();
}

TEST(expr_tests, test_eval_logical_or)
{
  test_eval_logical_or();
}

TEST(expr_tests, test_eval_logical_not)
{
  test_eval_logical_not();
}

TEST(expr_tests, test_eval_unary_minus)
{
  test_eval_unary_minus();
}

TEST(expr_tests, test_eval_comparison_operators)
{
  test_eval_comparison_operators();
}

TEST(expr_tests, test_eval_undefined_var_strict_mode)
{
  test_eval_undefined_var_strict_mode();
}

TEST(expr_tests, test_eval_defined_variable)
{
  test_eval_defined_variable();
}

TEST(expr_tests, test_eval_division_by_zero)
{
  test_eval_division_by_zero();
}

TEST(expr_tests, test_eval_modulo_by_zero)
{
  test_eval_modulo_by_zero();
}

TEST(expr_tests, test_eval_neg_unary_double)
{
  test_eval_neg_unary_double();
}

TEST(expr_tests, test_eval_not_double)
{
  test_eval_not_double();
}

TEST(expr_tests, test_eval_not_int)
{
  test_eval_not_int();
}

TEST(expr_tests, test_eval_not_double_truthy)
{
  test_eval_not_double_truthy();
}

TEST(expr_tests, test_eval_string_concat_int)
{
  test_eval_string_concat_int();
}

TEST(expr_tests, test_eval_string_concat_double)
{
  test_eval_string_concat_double();
}

TEST(expr_tests, test_eval_string_concat_bool)
{
  test_eval_string_concat_bool();
}

TEST(expr_tests, test_eval_subtraction)
{
  test_eval_subtraction();
}

TEST(expr_tests, test_eval_subtraction_double)
{
  test_eval_subtraction_double();
}

TEST(expr_tests, test_eval_comparison_lt_gt)
{
  test_eval_comparison_lt_gt();
}

TEST(expr_tests, test_eval_comparison_le_ge)
{
  test_eval_comparison_le_ge();
}

TEST(expr_tests, test_eval_logical_and_int)
{
  test_eval_logical_and_int();
}

TEST(expr_tests, test_eval_logical_and_double)
{
  test_eval_logical_and_double();
}

TEST(expr_tests, test_eval_logical_and_double_truthy)
{
  test_eval_logical_and_double_truthy();
}

TEST(expr_tests, test_eval_logical_or_int)
{
  test_eval_logical_or_int();
}

TEST(expr_tests, test_eval_logical_or_double)
{
  test_eval_logical_or_double();
}

TEST(expr_tests, test_eval_logical_or_double_falsy)
{
  test_eval_logical_or_double_falsy();
}

TEST(expr_tests, test_eval_mixed_concat)
{
  test_eval_mixed_concat();
}

TEST(expr_tests, test_eval_logical_and_english)
{
  test_eval_logical_and_english();
}

TEST(expr_tests, test_eval_logical_or_english)
{
  test_eval_logical_or_english();
}

TEST(expr_tests, test_eval_logical_not_english)
{
  test_eval_logical_not_english();
}

TEST(expr_tests, test_eval_string_subtraction_type_error)
{
  test_eval_string_subtraction_type_error();
}

TEST(expr_tests, test_eval_string_multiplication_type_error)
{
  test_eval_string_multiplication_type_error();
}

TEST(expr_tests, test_eval_bool_addition_type_error)
{
  test_eval_bool_addition_type_error();
}

TEST(expr_tests, test_eval_modulo_double_type_error)
{
  test_eval_modulo_double_type_error();
}

TEST(expr_tests, test_eval_mixed_comparison_type_error)
{
  test_eval_mixed_comparison_type_error();
}

TEST(expr_tests, test_eval_bool_int_comparison_type_error)
{
  test_eval_bool_int_comparison_type_error();
}

TEST(expr_tests, test_eval_string_and_type_error)
{
  test_eval_string_and_type_error();
}

TEST(expr_tests, test_eval_not_string_type_error)
{
  test_eval_not_string_type_error();
}

TEST(expr_tests, test_eval_overflow_addition)
{
  test_eval_overflow_addition();
}

TEST(expr_tests, test_eval_overflow_multiplication)
{
  test_eval_overflow_multiplication();
}

TEST(expr_tests, test_eval_overflow_subtraction)
{
  test_eval_overflow_subtraction();
}

TEST(expr_tests, test_eval_overflow_literal)
{
  test_eval_overflow_literal();
}

TEST(expr_tests, test_eval_valid_ops_no_error)
{
  test_eval_valid_ops_no_error();
}

TEST(expr_tests, test_eval_and_short_circuit_div_zero)
{
  test_eval_and_short_circuit_div_zero();
}

TEST(expr_tests, test_eval_or_short_circuit_div_zero)
{
  test_eval_or_short_circuit_div_zero();
}

TEST(expr_tests, test_eval_and_true_evaluates_rhs)
{
  test_eval_and_true_evaluates_rhs();
}

TEST(expr_tests, test_eval_or_false_evaluates_rhs)
{
  test_eval_or_false_evaluates_rhs();
}

TEST(expr_tests, test_eval_or_short_circuit_nested_and)
{
  test_eval_or_short_circuit_nested_and();
}

TEST(expr_tests, test_eval_and_short_circuit_chain)
{
  test_eval_and_short_circuit_chain();
}

TEST(expr_tests, test_eval_and_short_circuit_undefined_strict)
{
  test_eval_and_short_circuit_undefined_strict();
}

TEST(expr_tests, test_eval_deep_nesting_rejected)
{
  test_eval_deep_nesting_rejected();
}

TEST(expr_tests, test_eval_scientific_notation)
{
  test_eval_scientific_notation();
}

TEST(expr_tests, test_eval_trailing_garbage_counted)
{
  test_eval_trailing_garbage_counted();
}

TEST(expr_tests, test_eval_unexpected_character_counted)
{
  test_eval_unexpected_character_counted();
}

TEST(expr_tests, test_eval_missing_closing_paren_counted)
{
  test_eval_missing_closing_paren_counted();
}

TEST(expr_tests, test_eval_unterminated_string_counted)
{
  test_eval_unterminated_string_counted();
}

TEST(expr_tests, test_eval_empty_expression_counted)
{
  test_eval_empty_expression_counted();
}

TEST(expr_tests, test_eval_incomplete_exponent_counted)
{
  test_eval_incomplete_exponent_counted();
}

TEST(expr_tests, test_eval_accented_identifier)
{
  test_eval_accented_identifier();
}

TEST(expr_tests, test_eval_error_recorded_with_current_line)
{
  test_eval_error_recorded_with_current_line();
}

TEST(expr_tests, test_eval_independent_parser_states)
{
  test_eval_independent_parser_states();
}

TEST(expr_tests, test_eval_underscore_identifier)
{
  test_eval_underscore_identifier();
}

TEST(expr_tests, test_eval_string_concat_truncation_counted)
{
  test_eval_string_concat_truncation_counted();
}

TEST(expr_tests, test_eval_string_concat_truncation_skipped)
{
  test_eval_string_concat_truncation_skipped();
}

TEST(expr_tests, test_eval_modulo_word_operator)
{
  test_eval_modulo_word_operator();
}

TEST(expr_tests, test_eval_modulo_word_real_rejected)
{
  test_eval_modulo_word_real_rejected();
}

TEST(expr_tests, test_eval_string_escapes)
{
  test_eval_string_escapes();
}

TEST(expr_tests, test_eval_non_before_comparison)
{
  test_eval_non_before_comparison();
}

TEST(expr_tests, test_eval_real_concat_precision)
{
  test_eval_real_concat_precision();
}

TEST(expr_tests, test_eval_undefined_function_call_counted)
{
  test_eval_undefined_function_call_counted();
}

TEST(expr_tests, test_eval_defined_function_call)
{
  test_eval_defined_function_call();
}

TEST(expr_tests, test_eval_record_field_access)
{
  test_eval_record_field_access();
}

TEST(expr_tests, test_eval_field_access_errors)
{
  test_eval_field_access_errors();
}

TEST(expr_tests, test_eval_record_function_as_scalar_counted)
{
  test_eval_record_function_as_scalar_counted();
}

TEST(expr_tests, test_eval_too_many_call_arguments_counted)
{
  test_eval_too_many_call_arguments_counted();
}

TEST(expr_tests, test_eval_not_numeric_operands)
{
  test_eval_not_numeric_operands();
}

TEST(expr_tests, test_eval_overlong_literals_counted)
{
  test_eval_overlong_literals_counted();
}

TEST(expr_tests, test_eval_invalid_real_literals_counted)
{
  test_eval_invalid_real_literals_counted();
}

TEST(expr_tests, test_eval_array_access_and_unary_errors)
{
  test_eval_array_access_and_unary_errors();
}

TEST(expr_tests, test_eval_modulo_intmin_overflow_counted)
{
  test_eval_modulo_intmin_overflow_counted();
}

TEST(expr_tests, test_eval_deep_function_call_counted)
{
  test_eval_deep_function_call_counted();
}

TEST_GROUP_RUNNER(expr_tests)
{
  RUN_TEST_CASE(expr_tests, test_eval_precedence);
  RUN_TEST_CASE(expr_tests, test_eval_parentheses);
  RUN_TEST_CASE(expr_tests, test_eval_modulo);
  RUN_TEST_CASE(expr_tests, test_eval_division_double);
  RUN_TEST_CASE(expr_tests, test_eval_string_concat);
  RUN_TEST_CASE(expr_tests, test_eval_comparison);
  RUN_TEST_CASE(expr_tests, test_eval_logical_and);
  RUN_TEST_CASE(expr_tests, test_eval_logical_or);
  RUN_TEST_CASE(expr_tests, test_eval_logical_not);
  RUN_TEST_CASE(expr_tests, test_eval_unary_minus);
  RUN_TEST_CASE(expr_tests, test_eval_comparison_operators);
  RUN_TEST_CASE(expr_tests, test_eval_undefined_var_strict_mode);
  RUN_TEST_CASE(expr_tests, test_eval_defined_variable);
  RUN_TEST_CASE(expr_tests, test_eval_division_by_zero);
  RUN_TEST_CASE(expr_tests, test_eval_modulo_by_zero);
  RUN_TEST_CASE(expr_tests, test_eval_neg_unary_double);
  RUN_TEST_CASE(expr_tests, test_eval_not_double);
  RUN_TEST_CASE(expr_tests, test_eval_not_int);
  RUN_TEST_CASE(expr_tests, test_eval_not_double_truthy);
  RUN_TEST_CASE(expr_tests, test_eval_string_concat_int);
  RUN_TEST_CASE(expr_tests, test_eval_string_concat_double);
  RUN_TEST_CASE(expr_tests, test_eval_string_concat_bool);
  RUN_TEST_CASE(expr_tests, test_eval_subtraction);
  RUN_TEST_CASE(expr_tests, test_eval_subtraction_double);
  RUN_TEST_CASE(expr_tests, test_eval_comparison_lt_gt);
  RUN_TEST_CASE(expr_tests, test_eval_comparison_le_ge);
  RUN_TEST_CASE(expr_tests, test_eval_logical_and_int);
  RUN_TEST_CASE(expr_tests, test_eval_logical_and_double);
  RUN_TEST_CASE(expr_tests, test_eval_logical_and_double_truthy);
  RUN_TEST_CASE(expr_tests, test_eval_logical_or_int);
  RUN_TEST_CASE(expr_tests, test_eval_logical_or_double);
  RUN_TEST_CASE(expr_tests, test_eval_logical_or_double_falsy);
  RUN_TEST_CASE(expr_tests, test_eval_mixed_concat);
  RUN_TEST_CASE(expr_tests, test_eval_logical_and_english);
  RUN_TEST_CASE(expr_tests, test_eval_logical_or_english);
  RUN_TEST_CASE(expr_tests, test_eval_logical_not_english);
  RUN_TEST_CASE(expr_tests, test_eval_string_subtraction_type_error);
  RUN_TEST_CASE(expr_tests, test_eval_string_multiplication_type_error);
  RUN_TEST_CASE(expr_tests, test_eval_bool_addition_type_error);
  RUN_TEST_CASE(expr_tests, test_eval_modulo_double_type_error);
  RUN_TEST_CASE(expr_tests, test_eval_mixed_comparison_type_error);
  RUN_TEST_CASE(expr_tests, test_eval_bool_int_comparison_type_error);
  RUN_TEST_CASE(expr_tests, test_eval_string_and_type_error);
  RUN_TEST_CASE(expr_tests, test_eval_not_string_type_error);
  RUN_TEST_CASE(expr_tests, test_eval_overflow_addition);
  RUN_TEST_CASE(expr_tests, test_eval_overflow_multiplication);
  RUN_TEST_CASE(expr_tests, test_eval_overflow_subtraction);
  RUN_TEST_CASE(expr_tests, test_eval_overflow_literal);
  RUN_TEST_CASE(expr_tests, test_eval_valid_ops_no_error);
  RUN_TEST_CASE(expr_tests, test_eval_and_short_circuit_div_zero);
  RUN_TEST_CASE(expr_tests, test_eval_or_short_circuit_div_zero);
  RUN_TEST_CASE(expr_tests, test_eval_and_true_evaluates_rhs);
  RUN_TEST_CASE(expr_tests, test_eval_or_false_evaluates_rhs);
  RUN_TEST_CASE(expr_tests, test_eval_or_short_circuit_nested_and);
  RUN_TEST_CASE(expr_tests, test_eval_and_short_circuit_chain);
  RUN_TEST_CASE(expr_tests, test_eval_and_short_circuit_undefined_strict);
  RUN_TEST_CASE(expr_tests, test_eval_deep_nesting_rejected);
  RUN_TEST_CASE(expr_tests, test_eval_scientific_notation);
  RUN_TEST_CASE(expr_tests, test_eval_trailing_garbage_counted);
  RUN_TEST_CASE(expr_tests, test_eval_unexpected_character_counted);
  RUN_TEST_CASE(expr_tests, test_eval_missing_closing_paren_counted);
  RUN_TEST_CASE(expr_tests, test_eval_unterminated_string_counted);
  RUN_TEST_CASE(expr_tests, test_eval_empty_expression_counted);
  RUN_TEST_CASE(expr_tests, test_eval_incomplete_exponent_counted);
  RUN_TEST_CASE(expr_tests, test_eval_accented_identifier);
  RUN_TEST_CASE(expr_tests, test_eval_error_recorded_with_current_line);
  RUN_TEST_CASE(expr_tests, test_eval_independent_parser_states);
  RUN_TEST_CASE(expr_tests, test_eval_underscore_identifier);
  RUN_TEST_CASE(expr_tests, test_eval_string_concat_truncation_counted);
  RUN_TEST_CASE(expr_tests, test_eval_string_concat_truncation_skipped);
  RUN_TEST_CASE(expr_tests, test_eval_modulo_word_operator);
  RUN_TEST_CASE(expr_tests, test_eval_modulo_word_real_rejected);
  RUN_TEST_CASE(expr_tests, test_eval_string_escapes);
  RUN_TEST_CASE(expr_tests, test_eval_non_before_comparison);
  RUN_TEST_CASE(expr_tests, test_eval_real_concat_precision);
  RUN_TEST_CASE(expr_tests, test_eval_undefined_function_call_counted);
  RUN_TEST_CASE(expr_tests, test_eval_defined_function_call);
  RUN_TEST_CASE(expr_tests, test_eval_record_field_access);
  RUN_TEST_CASE(expr_tests, test_eval_field_access_errors);
  RUN_TEST_CASE(expr_tests, test_eval_record_function_as_scalar_counted);
  RUN_TEST_CASE(expr_tests, test_eval_too_many_call_arguments_counted);
  RUN_TEST_CASE(expr_tests, test_eval_not_numeric_operands);
  RUN_TEST_CASE(expr_tests, test_eval_overlong_literals_counted);
  RUN_TEST_CASE(expr_tests, test_eval_invalid_real_literals_counted);
  RUN_TEST_CASE(expr_tests, test_eval_array_access_and_unary_errors);
  RUN_TEST_CASE(expr_tests, test_eval_modulo_intmin_overflow_counted);
  RUN_TEST_CASE(expr_tests, test_eval_deep_function_call_counted);
}
