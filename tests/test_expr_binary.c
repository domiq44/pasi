/**
 * @file test_expr_binary.c
 * @brief Tests unitaires pour les opérateurs binaires (expr_binary.c)
 * @details Couvre *, /, %, +, -, comparaisons, et/and, ou/or
 */
#include "support/test_common.h"

static void test_eval_precedence(void)
{
  const char* input = "2+3*4";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(14, result.i);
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

static void test_eval_div_word_basic(void)
{
  const char* input = "10 div 3";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(3, result.i);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

static void test_eval_div_word_truncation_toward_zero(void)
{
  const char* input = "-10 div 3";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(-3, result.i);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

static void test_eval_div_word_by_zero(void)
{
  app.error_count = 0;
  const char* input = "5 div 0";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.i);
}

static void test_eval_div_word_double_operand_rejected(void)
{
  app.error_count = 0;
  const char* input = "7.5 div 2";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_GREATER_THAN(0, app.error_count);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.i);
}

static void test_eval_div_word_precedence(void)
{
  const char* input = "2 + 10 div 3";
  Value result = eval_expr(&app, input);
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(5, result.i);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

static void test_eval_div_word_overflow_intmin(void)
{
  Value result = eval_expr(&app, "((0 - 2147483647) - 1) div -1");
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(INT_MIN, result.i);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "overflow in div") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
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

static void test_eval_modulo_intmin_overflow_counted(void)
{
  Value result = eval_expr(&app, "((0 - 2147483647) - 1) % -1");
  TEST_ASSERT_EQUAL_INT(V_INT, result.type);
  TEST_ASSERT_EQUAL_INT(0, result.i);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
  int found = strstr(app_stored_error_message(&app, 0), "overflow in modulo") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
}

TEST_GROUP(expr_binary_tests);

TEST_SETUP(expr_binary_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(expr_binary_tests)
{
}

TEST(expr_binary_tests, test_eval_precedence)
{
  test_eval_precedence();
}

TEST(expr_binary_tests, test_eval_modulo)
{
  test_eval_modulo();
}

TEST(expr_binary_tests, test_eval_division_double)
{
  test_eval_division_double();
}

TEST(expr_binary_tests, test_eval_string_concat)
{
  test_eval_string_concat();
}

TEST(expr_binary_tests, test_eval_comparison)
{
  test_eval_comparison();
}

TEST(expr_binary_tests, test_eval_logical_and)
{
  test_eval_logical_and();
}

TEST(expr_binary_tests, test_eval_logical_or)
{
  test_eval_logical_or();
}

TEST(expr_binary_tests, test_eval_comparison_operators)
{
  test_eval_comparison_operators();
}

TEST(expr_binary_tests, test_eval_division_by_zero)
{
  test_eval_division_by_zero();
}

TEST(expr_binary_tests, test_eval_modulo_by_zero)
{
  test_eval_modulo_by_zero();
}

TEST(expr_binary_tests, test_eval_string_concat_int)
{
  test_eval_string_concat_int();
}

TEST(expr_binary_tests, test_eval_string_concat_double)
{
  test_eval_string_concat_double();
}

TEST(expr_binary_tests, test_eval_string_concat_bool)
{
  test_eval_string_concat_bool();
}

TEST(expr_binary_tests, test_eval_subtraction)
{
  test_eval_subtraction();
}

TEST(expr_binary_tests, test_eval_subtraction_double)
{
  test_eval_subtraction_double();
}

TEST(expr_binary_tests, test_eval_comparison_lt_gt)
{
  test_eval_comparison_lt_gt();
}

TEST(expr_binary_tests, test_eval_comparison_le_ge)
{
  test_eval_comparison_le_ge();
}

TEST(expr_binary_tests, test_eval_logical_and_int)
{
  test_eval_logical_and_int();
}

TEST(expr_binary_tests, test_eval_logical_and_double)
{
  test_eval_logical_and_double();
}

TEST(expr_binary_tests, test_eval_logical_and_double_truthy)
{
  test_eval_logical_and_double_truthy();
}

TEST(expr_binary_tests, test_eval_logical_or_int)
{
  test_eval_logical_or_int();
}

TEST(expr_binary_tests, test_eval_logical_or_double)
{
  test_eval_logical_or_double();
}

TEST(expr_binary_tests, test_eval_logical_or_double_falsy)
{
  test_eval_logical_or_double_falsy();
}

TEST(expr_binary_tests, test_eval_mixed_concat)
{
  test_eval_mixed_concat();
}

TEST(expr_binary_tests, test_eval_logical_and_english)
{
  test_eval_logical_and_english();
}

TEST(expr_binary_tests, test_eval_logical_or_english)
{
  test_eval_logical_or_english();
}

TEST(expr_binary_tests, test_eval_string_subtraction_type_error)
{
  test_eval_string_subtraction_type_error();
}

TEST(expr_binary_tests, test_eval_string_multiplication_type_error)
{
  test_eval_string_multiplication_type_error();
}

TEST(expr_binary_tests, test_eval_bool_addition_type_error)
{
  test_eval_bool_addition_type_error();
}

TEST(expr_binary_tests, test_eval_modulo_double_type_error)
{
  test_eval_modulo_double_type_error();
}

TEST(expr_binary_tests, test_eval_mixed_comparison_type_error)
{
  test_eval_mixed_comparison_type_error();
}

TEST(expr_binary_tests, test_eval_bool_int_comparison_type_error)
{
  test_eval_bool_int_comparison_type_error();
}

TEST(expr_binary_tests, test_eval_string_and_type_error)
{
  test_eval_string_and_type_error();
}

TEST(expr_binary_tests, test_eval_overflow_addition)
{
  test_eval_overflow_addition();
}

TEST(expr_binary_tests, test_eval_overflow_multiplication)
{
  test_eval_overflow_multiplication();
}

TEST(expr_binary_tests, test_eval_overflow_subtraction)
{
  test_eval_overflow_subtraction();
}

TEST(expr_binary_tests, test_eval_overflow_literal)
{
  test_eval_overflow_literal();
}

TEST(expr_binary_tests, test_eval_valid_ops_no_error)
{
  test_eval_valid_ops_no_error();
}

TEST(expr_binary_tests, test_eval_and_short_circuit_div_zero)
{
  test_eval_and_short_circuit_div_zero();
}

TEST(expr_binary_tests, test_eval_or_short_circuit_div_zero)
{
  test_eval_or_short_circuit_div_zero();
}

TEST(expr_binary_tests, test_eval_and_true_evaluates_rhs)
{
  test_eval_and_true_evaluates_rhs();
}

TEST(expr_binary_tests, test_eval_or_false_evaluates_rhs)
{
  test_eval_or_false_evaluates_rhs();
}

TEST(expr_binary_tests, test_eval_or_short_circuit_nested_and)
{
  test_eval_or_short_circuit_nested_and();
}

TEST(expr_binary_tests, test_eval_and_short_circuit_chain)
{
  test_eval_and_short_circuit_chain();
}

TEST(expr_binary_tests, test_eval_and_short_circuit_undefined_strict)
{
  test_eval_and_short_circuit_undefined_strict();
}

TEST(expr_binary_tests, test_eval_deep_nesting_rejected)
{
  test_eval_deep_nesting_rejected();
}

TEST(expr_binary_tests, test_eval_scientific_notation)
{
  test_eval_scientific_notation();
}

TEST(expr_binary_tests, test_eval_trailing_garbage_counted)
{
  test_eval_trailing_garbage_counted();
}

TEST(expr_binary_tests, test_eval_unexpected_character_counted)
{
  test_eval_unexpected_character_counted();
}

TEST(expr_binary_tests, test_eval_missing_closing_paren_counted)
{
  test_eval_missing_closing_paren_counted();
}

TEST(expr_binary_tests, test_eval_unterminated_string_counted)
{
  test_eval_unterminated_string_counted();
}

TEST(expr_binary_tests, test_eval_empty_expression_counted)
{
  test_eval_empty_expression_counted();
}

TEST(expr_binary_tests, test_eval_incomplete_exponent_counted)
{
  test_eval_incomplete_exponent_counted();
}

TEST(expr_binary_tests, test_eval_error_recorded_with_current_line)
{
  test_eval_error_recorded_with_current_line();
}

TEST(expr_binary_tests, test_eval_independent_parser_states)
{
  test_eval_independent_parser_states();
}

TEST(expr_binary_tests, test_eval_string_concat_truncation_counted)
{
  test_eval_string_concat_truncation_counted();
}

TEST(expr_binary_tests, test_eval_string_concat_truncation_skipped)
{
  test_eval_string_concat_truncation_skipped();
}

TEST(expr_binary_tests, test_eval_modulo_word_operator)
{
  test_eval_modulo_word_operator();
}

TEST(expr_binary_tests, test_eval_modulo_word_real_rejected)
{
  test_eval_modulo_word_real_rejected();
}

TEST(expr_binary_tests, test_eval_div_word_basic)
{
  test_eval_div_word_basic();
}

TEST(expr_binary_tests, test_eval_div_word_truncation_toward_zero)
{
  test_eval_div_word_truncation_toward_zero();
}

TEST(expr_binary_tests, test_eval_div_word_by_zero)
{
  test_eval_div_word_by_zero();
}

TEST(expr_binary_tests, test_eval_div_word_double_operand_rejected)
{
  test_eval_div_word_double_operand_rejected();
}

TEST(expr_binary_tests, test_eval_div_word_precedence)
{
  test_eval_div_word_precedence();
}

TEST(expr_binary_tests, test_eval_div_word_overflow_intmin)
{
  test_eval_div_word_overflow_intmin();
}

TEST(expr_binary_tests, test_eval_real_concat_precision)
{
  test_eval_real_concat_precision();
}

TEST(expr_binary_tests, test_eval_modulo_intmin_overflow_counted)
{
  test_eval_modulo_intmin_overflow_counted();
}

TEST_GROUP_RUNNER(expr_binary_tests)
{
  RUN_TEST_CASE(expr_binary_tests, test_eval_precedence);
  RUN_TEST_CASE(expr_binary_tests, test_eval_modulo);
  RUN_TEST_CASE(expr_binary_tests, test_eval_division_double);
  RUN_TEST_CASE(expr_binary_tests, test_eval_string_concat);
  RUN_TEST_CASE(expr_binary_tests, test_eval_comparison);
  RUN_TEST_CASE(expr_binary_tests, test_eval_logical_and);
  RUN_TEST_CASE(expr_binary_tests, test_eval_logical_or);
  RUN_TEST_CASE(expr_binary_tests, test_eval_comparison_operators);
  RUN_TEST_CASE(expr_binary_tests, test_eval_division_by_zero);
  RUN_TEST_CASE(expr_binary_tests, test_eval_modulo_by_zero);
  RUN_TEST_CASE(expr_binary_tests, test_eval_string_concat_int);
  RUN_TEST_CASE(expr_binary_tests, test_eval_string_concat_double);
  RUN_TEST_CASE(expr_binary_tests, test_eval_string_concat_bool);
  RUN_TEST_CASE(expr_binary_tests, test_eval_subtraction);
  RUN_TEST_CASE(expr_binary_tests, test_eval_subtraction_double);
  RUN_TEST_CASE(expr_binary_tests, test_eval_comparison_lt_gt);
  RUN_TEST_CASE(expr_binary_tests, test_eval_comparison_le_ge);
  RUN_TEST_CASE(expr_binary_tests, test_eval_logical_and_int);
  RUN_TEST_CASE(expr_binary_tests, test_eval_logical_and_double);
  RUN_TEST_CASE(expr_binary_tests, test_eval_logical_and_double_truthy);
  RUN_TEST_CASE(expr_binary_tests, test_eval_logical_or_int);
  RUN_TEST_CASE(expr_binary_tests, test_eval_logical_or_double);
  RUN_TEST_CASE(expr_binary_tests, test_eval_logical_or_double_falsy);
  RUN_TEST_CASE(expr_binary_tests, test_eval_mixed_concat);
  RUN_TEST_CASE(expr_binary_tests, test_eval_logical_and_english);
  RUN_TEST_CASE(expr_binary_tests, test_eval_logical_or_english);
  RUN_TEST_CASE(expr_binary_tests, test_eval_string_subtraction_type_error);
  RUN_TEST_CASE(expr_binary_tests, test_eval_string_multiplication_type_error);
  RUN_TEST_CASE(expr_binary_tests, test_eval_bool_addition_type_error);
  RUN_TEST_CASE(expr_binary_tests, test_eval_modulo_double_type_error);
  RUN_TEST_CASE(expr_binary_tests, test_eval_mixed_comparison_type_error);
  RUN_TEST_CASE(expr_binary_tests, test_eval_bool_int_comparison_type_error);
  RUN_TEST_CASE(expr_binary_tests, test_eval_string_and_type_error);
  RUN_TEST_CASE(expr_binary_tests, test_eval_overflow_addition);
  RUN_TEST_CASE(expr_binary_tests, test_eval_overflow_multiplication);
  RUN_TEST_CASE(expr_binary_tests, test_eval_overflow_subtraction);
  RUN_TEST_CASE(expr_binary_tests, test_eval_overflow_literal);
  RUN_TEST_CASE(expr_binary_tests, test_eval_valid_ops_no_error);
  RUN_TEST_CASE(expr_binary_tests, test_eval_and_short_circuit_div_zero);
  RUN_TEST_CASE(expr_binary_tests, test_eval_or_short_circuit_div_zero);
  RUN_TEST_CASE(expr_binary_tests, test_eval_and_true_evaluates_rhs);
  RUN_TEST_CASE(expr_binary_tests, test_eval_or_false_evaluates_rhs);
  RUN_TEST_CASE(expr_binary_tests, test_eval_or_short_circuit_nested_and);
  RUN_TEST_CASE(expr_binary_tests, test_eval_and_short_circuit_chain);
  RUN_TEST_CASE(expr_binary_tests, test_eval_and_short_circuit_undefined_strict);
  RUN_TEST_CASE(expr_binary_tests, test_eval_deep_nesting_rejected);
  RUN_TEST_CASE(expr_binary_tests, test_eval_scientific_notation);
  RUN_TEST_CASE(expr_binary_tests, test_eval_trailing_garbage_counted);
  RUN_TEST_CASE(expr_binary_tests, test_eval_unexpected_character_counted);
  RUN_TEST_CASE(expr_binary_tests, test_eval_missing_closing_paren_counted);
  RUN_TEST_CASE(expr_binary_tests, test_eval_unterminated_string_counted);
  RUN_TEST_CASE(expr_binary_tests, test_eval_empty_expression_counted);
  RUN_TEST_CASE(expr_binary_tests, test_eval_incomplete_exponent_counted);
  RUN_TEST_CASE(expr_binary_tests, test_eval_error_recorded_with_current_line);
  RUN_TEST_CASE(expr_binary_tests, test_eval_independent_parser_states);
  RUN_TEST_CASE(expr_binary_tests, test_eval_string_concat_truncation_counted);
  RUN_TEST_CASE(expr_binary_tests, test_eval_string_concat_truncation_skipped);
  RUN_TEST_CASE(expr_binary_tests, test_eval_modulo_word_operator);
  RUN_TEST_CASE(expr_binary_tests, test_eval_modulo_word_real_rejected);
  RUN_TEST_CASE(expr_binary_tests, test_eval_div_word_basic);
  RUN_TEST_CASE(expr_binary_tests, test_eval_div_word_truncation_toward_zero);
  RUN_TEST_CASE(expr_binary_tests, test_eval_div_word_by_zero);
  RUN_TEST_CASE(expr_binary_tests, test_eval_div_word_double_operand_rejected);
  RUN_TEST_CASE(expr_binary_tests, test_eval_div_word_precedence);
  RUN_TEST_CASE(expr_binary_tests, test_eval_div_word_overflow_intmin);
  RUN_TEST_CASE(expr_binary_tests, test_eval_real_concat_precision);
  RUN_TEST_CASE(expr_binary_tests, test_eval_modulo_intmin_overflow_counted);
}
