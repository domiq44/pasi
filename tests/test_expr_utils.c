/**
 * @file test_expr_utils.c
 * @brief Tests unitaires pour les utilitaires d'expressions (expr_utils.c)
 * @details Couvre skipws, make_*, type_error, is_numeric, as_double, checked_int, etc.
 */
#include "support/test_common.h"

static void test_skipws(void)
{
  ExprParser parser = {"  42", 0, 0};
  skipws(&parser);
  TEST_ASSERT_EQUAL_INT('4', *parser.ptr);
}

static void test_skipws_empty(void)
{
  ExprParser parser = {"", 0, 0};
  skipws(&parser);
  TEST_ASSERT_EQUAL_INT('\0', *parser.ptr);
}

static void test_make_int(void)
{
  Value v = make_int(42);
  TEST_ASSERT_EQUAL_INT(V_INT, v.type);
  TEST_ASSERT_EQUAL_INT(42, v.i);
}

static void test_make_dbl(void)
{
  Value v = make_dbl(3.5);
  TEST_ASSERT_EQUAL_INT(V_DOUBLE, v.type);
  TEST_ASSERT_EQUAL_INT(1, v.d == 3.5);
}

static void test_make_bool(void)
{
  Value v = make_bool(1);
  TEST_ASSERT_EQUAL_INT(V_BOOL, v.type);
  TEST_ASSERT_EQUAL_INT(1, v.b);
}

static void test_is_numeric(void)
{
  Value vint = make_int(5);
  Value vdbl = make_dbl(3.5);
  Value vstr = make_str(NULL, NULL, "test");
  Value vbool = make_bool(1);

  TEST_ASSERT_EQUAL_INT(1, is_numeric(vint));
  TEST_ASSERT_EQUAL_INT(1, is_numeric(vdbl));
  TEST_ASSERT_EQUAL_INT(0, is_numeric(vstr));
  TEST_ASSERT_EQUAL_INT(0, is_numeric(vbool));
}

static void test_as_double(void)
{
  Value vint = make_int(5);
  Value vdbl = make_dbl(3.5);
  Value vstr = make_str(NULL, NULL, "test");

  TEST_ASSERT_EQUAL_INT(1, as_double(vint) == 5.0);
  TEST_ASSERT_EQUAL_INT(1, as_double(vdbl) == 3.5);
  TEST_ASSERT_EQUAL_INT(1, as_double(vstr) == 0.0);
}

static void test_checked_int_no_overflow(void)
{
  ExprParser parser = {"", 0, 0};
  App app = {0};
  Value v = checked_int(&parser, &app, 42LL, "test");
  TEST_ASSERT_EQUAL_INT(V_INT, v.type);
  TEST_ASSERT_EQUAL_INT(42, v.i);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

static void test_checked_int_overflow_max(void)
{
  ExprParser parser = {"", 0, 0};
  App app = {0};
  Value v = checked_int(&parser, &app, (long long) INT_MAX + 1, "test");
  TEST_ASSERT_EQUAL_INT(V_INT, v.type);
  TEST_ASSERT_EQUAL_INT(INT_MAX, v.i);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
}

static void test_checked_int_overflow_min(void)
{
  ExprParser parser = {"", 0, 0};
  App app = {0};
  Value v = checked_int(&parser, &app, (long long) INT_MIN - 1, "test");
  TEST_ASSERT_EQUAL_INT(V_INT, v.type);
  TEST_ASSERT_EQUAL_INT(INT_MIN, v.i);
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
}

static void test_checked_int_skipping(void)
{
  ExprParser parser = {"", 1, 0};
  App app = {0};
  Value v = checked_int(&parser, &app, (long long) INT_MAX + 1, "test");
  TEST_ASSERT_EQUAL_INT(V_INT, v.type);
  TEST_ASSERT_EQUAL_INT(INT_MAX, v.i);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

static void test_make_zero(void)
{
  ExprParser parser = {"", 0, 0};
  App app = {0};

  Value vint = make_zero(&parser, &app, V_INT);
  TEST_ASSERT_EQUAL_INT(V_INT, vint.type);
  TEST_ASSERT_EQUAL_INT(0, vint.i);

  Value vdbl = make_zero(&parser, &app, V_DOUBLE);
  TEST_ASSERT_EQUAL_INT(V_DOUBLE, vdbl.type);
  TEST_ASSERT_EQUAL_INT(1, vdbl.d == 0.0);

  Value vstr = make_zero(&parser, &app, V_STR);
  TEST_ASSERT_EQUAL_INT(V_STR, vstr.type);
  TEST_ASSERT_EQUAL_STRING("", vstr.s);

  Value vbool = make_zero(&parser, &app, V_BOOL);
  TEST_ASSERT_EQUAL_INT(V_BOOL, vbool.type);
  TEST_ASSERT_EQUAL_INT(0, vbool.b);
}

static void test_logic_truth_bool(void)
{
  ExprParser parser = {"", 0, 0};
  App app = {0};
  Value vtrue = make_bool(1);
  Value vfalse = make_bool(0);
  TEST_ASSERT_EQUAL_INT(1, logic_truth(&parser, &app, vtrue, "test"));
  TEST_ASSERT_EQUAL_INT(0, logic_truth(&parser, &app, vfalse, "test"));
}

static void test_logic_truth_int(void)
{
  ExprParser parser = {"", 0, 0};
  App app = {0};
  Value vpos = make_int(5);
  Value vneg = make_int(-3);
  Value vzero = make_int(0);
  TEST_ASSERT_EQUAL_INT(1, logic_truth(&parser, &app, vpos, "test"));
  TEST_ASSERT_EQUAL_INT(1, logic_truth(&parser, &app, vneg, "test"));
  TEST_ASSERT_EQUAL_INT(0, logic_truth(&parser, &app, vzero, "test"));
}

static void test_logic_truth_double(void)
{
  ExprParser parser = {"", 0, 0};
  App app = {0};
  Value vpos = make_dbl(2.5);
  Value vneg = make_dbl(-1.0);
  Value vzero = make_dbl(0.0);
  TEST_ASSERT_EQUAL_INT(1, logic_truth(&parser, &app, vpos, "test"));
  TEST_ASSERT_EQUAL_INT(1, logic_truth(&parser, &app, vneg, "test"));
  TEST_ASSERT_EQUAL_INT(0, logic_truth(&parser, &app, vzero, "test"));
}

static void test_logic_truth_string_error(void)
{
  ExprParser parser = {"", 0, 0};
  App app = {0};
  Value vstr = make_str(&parser, &app, "test");
  app.error_count = 0;
  TEST_ASSERT_EQUAL_INT(0, logic_truth(&parser, &app, vstr, "test"));
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
}

static void test_consume_keyword(void)
{
  ExprParser parser = {"non x", 0, 0};
  TEST_ASSERT_EQUAL_INT(1, consume_keyword(&parser, "non"));
  TEST_ASSERT_EQUAL_INT(0, strncmp(parser.ptr, " x", 2));
}

static void test_consume_keyword_not_match(void)
{
  ExprParser parser = {"nonsense", 0, 0};
  TEST_ASSERT_EQUAL_INT(0, consume_keyword(&parser, "non"));
  TEST_ASSERT_EQUAL_INT(0, strncmp(parser.ptr, "nonsense", 8));
}

static void test_consume_keyword_english(void)
{
  ExprParser parser = {"not x", 0, 0};
  TEST_ASSERT_EQUAL_INT(1, consume_keyword(&parser, "not"));
  TEST_ASSERT_EQUAL_INT(0, strncmp(parser.ptr, " x", 2));
}

static void test_is_ident_char(void)
{
  TEST_ASSERT_EQUAL_INT(1, is_ident_char('a'));
  TEST_ASSERT_EQUAL_INT(1, is_ident_char('Z'));
  TEST_ASSERT_EQUAL_INT(1, is_ident_char('0'));
  TEST_ASSERT_EQUAL_INT(1, is_ident_char('_'));
  TEST_ASSERT_EQUAL_INT(0, is_ident_char('@'));
  TEST_ASSERT_EQUAL_INT(0, is_ident_char(' '));
}

static void test_type_error(void)
{
  ExprParser parser = {"", 0, 0};
  App app = {0};
  type_error(&parser, &app, "test message");
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
}

static void test_type_error_skipping(void)
{
  ExprParser parser = {"", 1, 0};
  App app = {0};
  type_error(&parser, &app, "test message");
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
}

static void test_type_error_null(void)
{
  App app = {0};
  type_error(NULL, &app, "test message");
  TEST_ASSERT_EQUAL_INT(0, app.error_count);

  // clang-format off
  type_error(&(ExprParser){"", 0, 0}, NULL, "test message");
  // clang-format on
}

TEST_GROUP(expr_utils_tests);

TEST_SETUP(expr_utils_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(expr_utils_tests)
{
}

TEST(expr_utils_tests, test_skipws)
{
  test_skipws();
}

TEST(expr_utils_tests, test_skipws_empty)
{
  test_skipws_empty();
}

TEST(expr_utils_tests, test_make_int)
{
  test_make_int();
}

TEST(expr_utils_tests, test_make_dbl)
{
  test_make_dbl();
}

TEST(expr_utils_tests, test_make_bool)
{
  test_make_bool();
}

TEST(expr_utils_tests, test_is_numeric)
{
  test_is_numeric();
}

TEST(expr_utils_tests, test_as_double)
{
  test_as_double();
}

TEST(expr_utils_tests, test_checked_int_no_overflow)
{
  test_checked_int_no_overflow();
}

TEST(expr_utils_tests, test_checked_int_overflow_max)
{
  test_checked_int_overflow_max();
}

TEST(expr_utils_tests, test_checked_int_overflow_min)
{
  test_checked_int_overflow_min();
}

TEST(expr_utils_tests, test_checked_int_skipping)
{
  test_checked_int_skipping();
}

TEST(expr_utils_tests, test_make_zero)
{
  test_make_zero();
}

TEST(expr_utils_tests, test_logic_truth_bool)
{
  test_logic_truth_bool();
}

TEST(expr_utils_tests, test_logic_truth_int)
{
  test_logic_truth_int();
}

TEST(expr_utils_tests, test_logic_truth_double)
{
  test_logic_truth_double();
}

TEST(expr_utils_tests, test_logic_truth_string_error)
{
  test_logic_truth_string_error();
}

TEST(expr_utils_tests, test_consume_keyword)
{
  test_consume_keyword();
}

TEST(expr_utils_tests, test_consume_keyword_not_match)
{
  test_consume_keyword_not_match();
}

TEST(expr_utils_tests, test_consume_keyword_english)
{
  test_consume_keyword_english();
}

TEST(expr_utils_tests, test_is_ident_char)
{
  test_is_ident_char();
}

TEST(expr_utils_tests, test_type_error)
{
  test_type_error();
}

TEST(expr_utils_tests, test_type_error_skipping)
{
  test_type_error_skipping();
}

TEST(expr_utils_tests, test_type_error_null)
{
  test_type_error_null();
}

TEST_GROUP_RUNNER(expr_utils_tests)
{
  RUN_TEST_CASE(expr_utils_tests, test_skipws);
  RUN_TEST_CASE(expr_utils_tests, test_skipws_empty);
  RUN_TEST_CASE(expr_utils_tests, test_make_int);
  RUN_TEST_CASE(expr_utils_tests, test_make_dbl);
  RUN_TEST_CASE(expr_utils_tests, test_make_bool);
  RUN_TEST_CASE(expr_utils_tests, test_is_numeric);
  RUN_TEST_CASE(expr_utils_tests, test_as_double);
  RUN_TEST_CASE(expr_utils_tests, test_checked_int_no_overflow);
  RUN_TEST_CASE(expr_utils_tests, test_checked_int_overflow_max);
  RUN_TEST_CASE(expr_utils_tests, test_checked_int_overflow_min);
  RUN_TEST_CASE(expr_utils_tests, test_checked_int_skipping);
  RUN_TEST_CASE(expr_utils_tests, test_make_zero);
  RUN_TEST_CASE(expr_utils_tests, test_logic_truth_bool);
  RUN_TEST_CASE(expr_utils_tests, test_logic_truth_int);
  RUN_TEST_CASE(expr_utils_tests, test_logic_truth_double);
  RUN_TEST_CASE(expr_utils_tests, test_logic_truth_string_error);
  RUN_TEST_CASE(expr_utils_tests, test_consume_keyword);
  RUN_TEST_CASE(expr_utils_tests, test_consume_keyword_not_match);
  RUN_TEST_CASE(expr_utils_tests, test_consume_keyword_english);
  RUN_TEST_CASE(expr_utils_tests, test_is_ident_char);
  RUN_TEST_CASE(expr_utils_tests, test_type_error);
  RUN_TEST_CASE(expr_utils_tests, test_type_error_skipping);
  RUN_TEST_CASE(expr_utils_tests, test_type_error_null);
}
