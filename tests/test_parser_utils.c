/**
 * @file test_parser_utils.c
 * @brief Tests unitaires pour les utilitaires parser (parser_utils.h)
 */
#include "support/test_common.h"

/**
 * @brief Vérifie copy_next_token
 */
static void test_copy_next_token(void)
{
  const char* src = "foo bar";
  const char* cursor = src;
  char out[64];
  int ok = copy_next_token(&app, &cursor, out, sizeof(out), "test");
  TEST_ASSERT_EQUAL_INT(1, ok);
  TEST_ASSERT_EQUAL_STRING("foo", out);
  TEST_ASSERT_EQUAL_STRING(" bar", cursor);

  ok = copy_next_token(&app, &cursor, out, sizeof(out), "test");
  TEST_ASSERT_EQUAL_INT(1, ok);
  TEST_ASSERT_EQUAL_STRING("bar", out);
  TEST_ASSERT_EQUAL_STRING("", cursor);
}

/**
 * @brief Vérifie copy_next_token sur identifiant invalide
 */
static void test_copy_next_token_invalid(void)
{
  const char* src = "123invalid";
  const char* cursor = src;
  char out[64];
  int ok = copy_next_token(&app, &cursor, out, sizeof(out), "test");
  TEST_ASSERT_EQUAL_INT(0, ok);
}

/**
 * @brief Vérifie copy_trimmed_range
 */
static void test_copy_trimmed_range(void)
{
  char out[64];
  copy_trimmed_range(&app, "  hello world  ", 2, 13, out, sizeof(out), "test");
  TEST_ASSERT_EQUAL_STRING("hello world", out);
}

/**
 * @brief Vérifie count_truncation
 */
static void test_count_truncation(void)
{
  app.error_count = 0;
  count_truncation(&app, "test field");
  TEST_ASSERT_EQUAL_INT(1, app.error_count);
}

/**
 * @brief Vérifie scalar_type_from_name
 */
static void test_scalar_type_from_name(void)
{
  TEST_ASSERT_EQUAL_INT(V_INT, scalar_type_from_name("entier"));
  TEST_ASSERT_EQUAL_INT(V_INT, scalar_type_from_name("integer"));
  TEST_ASSERT_EQUAL_INT(V_DOUBLE, scalar_type_from_name("reel"));
  TEST_ASSERT_EQUAL_INT(V_DOUBLE, scalar_type_from_name("real"));
  TEST_ASSERT_EQUAL_INT(V_DOUBLE, scalar_type_from_name("double"));
  TEST_ASSERT_EQUAL_INT(V_STR, scalar_type_from_name("chaine"));
  TEST_ASSERT_EQUAL_INT(V_STR, scalar_type_from_name("string"));
  TEST_ASSERT_EQUAL_INT(V_STR, scalar_type_from_name("caractere"));
  TEST_ASSERT_EQUAL_INT(V_BOOL, scalar_type_from_name("booleen"));
  TEST_ASSERT_EQUAL_INT(V_BOOL, scalar_type_from_name("boolean"));
  TEST_ASSERT_EQUAL_INT(-1, scalar_type_from_name("inconnu"));
}

/**
 * @brief Vérifie is_unsupported_ident_start
 */
static void test_is_unsupported_ident_start(void)
{
  TEST_ASSERT_EQUAL_INT(1, is_unsupported_ident_start('a'));
  TEST_ASSERT_EQUAL_INT(1, is_unsupported_ident_start('Z'));
  TEST_ASSERT_EQUAL_INT(1, is_unsupported_ident_start('_'));
  TEST_ASSERT_EQUAL_INT(0, is_unsupported_ident_start('0'));
  TEST_ASSERT_EQUAL_INT(0, is_unsupported_ident_start(' '));
}

/**
 * @brief Vérifie is_unsupported_ident_char
 */
static void test_is_unsupported_ident_char(void)
{
  TEST_ASSERT_EQUAL_INT(1, is_unsupported_ident_char('a'));
  TEST_ASSERT_EQUAL_INT(1, is_unsupported_ident_char('Z'));
  TEST_ASSERT_EQUAL_INT(1, is_unsupported_ident_char('0'));
  TEST_ASSERT_EQUAL_INT(1, is_unsupported_ident_char('_'));
  TEST_ASSERT_EQUAL_INT(0, is_unsupported_ident_char(' '));
}

/**
 * @brief Vérifie skip_blanks
 */
static void test_skip_blanks(void)
{
  TEST_ASSERT_EQUAL_STRING("hello", skip_blanks("  hello"));
  TEST_ASSERT_EQUAL_STRING("world", skip_blanks("\t\tworld"));
  TEST_ASSERT_EQUAL_STRING("", skip_blanks(""));
}

/**
 * @brief Vérifie starts_definition_with
 */
static void test_starts_definition_with(void)
{
  TEST_ASSERT_EQUAL_INT(1, starts_definition_with("fonction foo(a : entier) : entier", "fonction"));
  TEST_ASSERT_EQUAL_INT(1, starts_definition_with("procedure foo(a : entier)", "procedure"));
  TEST_ASSERT_EQUAL_INT(1, starts_definition_with("enregistrement point", "enregistrement"));
  TEST_ASSERT_EQUAL_INT(1, starts_definition_with("variable x : entier", "variable"));
  TEST_ASSERT_EQUAL_INT(0, starts_definition_with("fonction <- 5", "fonction")); // assignment
}

/**
 * @brief Vérifie is_closing_line
 */
static void test_is_closing_line(void)
{
  TEST_ASSERT_EQUAL_INT(1, is_closing_line("finfonction", "finfonction"));
  TEST_ASSERT_EQUAL_INT(1, is_closing_line("finprocedure", "finprocedure"));
  TEST_ASSERT_EQUAL_INT(1, is_closing_line("finenregistrement", "finenregistrement"));
  TEST_ASSERT_EQUAL_INT(0, is_closing_line("fin fonction", "finfonction"));
}

/**
 * @brief Vérifie is_type_definition
 */
static void test_is_type_definition(void)
{
  TEST_ASSERT_EQUAL_INT(1, is_type_definition("type x est entier"));
  TEST_ASSERT_EQUAL_INT(1, is_type_definition("type x is entier"));
  TEST_ASSERT_EQUAL_INT(1, is_type_definition("type x : entier"));
  TEST_ASSERT_EQUAL_INT(1, is_type_definition("type x = entier"));
  TEST_ASSERT_EQUAL_INT(0, is_type_definition("type <- 5"));
}

/**
 * @brief Vérifie find_keyword_outside_string
 */
static void test_find_keyword_outside_string(void)
{
  const char* src = "si x > 0 alors";
  const char* found = find_keyword_outside_string(src, "alors");
  TEST_ASSERT_GREATER_THAN(0, (int) (found != NULL));

  found = find_keyword_outside_string(src, "si");
  TEST_ASSERT_GREATER_THAN(0, (int) (found != NULL));

  found = find_keyword_outside_string("afficher \"alors\"", "alors");
  TEST_ASSERT_EQUAL_INT(1, found == NULL);

  found = find_keyword_outside_string("x = \"si\"", "si");
  TEST_ASSERT_EQUAL_INT(1, found == NULL);
}

/**
 * @brief Vérifie is_comment_line
 */
static void test_is_comment_line(void)
{
  TEST_ASSERT_EQUAL_INT(1, is_comment_line("// commentaire"));
  TEST_ASSERT_EQUAL_INT(1, is_comment_line("# commentaire"));
  TEST_ASSERT_EQUAL_INT(1, is_comment_line("/* commentaire"));
  TEST_ASSERT_EQUAL_INT(1, is_comment_line("  // commentaire"));
  TEST_ASSERT_EQUAL_INT(0, is_comment_line("x <- 5"));
  TEST_ASSERT_EQUAL_INT(0, is_comment_line(""));
}

/**
 * @brief Vérifie trim
 */
static void test_trim(void)
{
  char str1[] = "  hello  ";
  trim(str1);
  TEST_ASSERT_EQUAL_STRING("hello", str1);

  char str2[] = "\tworld\n";
  trim(str2);
  TEST_ASSERT_EQUAL_STRING("world", str2);

  char str3[] = "";
  trim(str3);
  TEST_ASSERT_EQUAL_STRING("", str3);
}

/**
 * @brief Vérifie find_record_type
 */
static void test_find_record_type(void)
{
  const char* src = "Algorithm Test\nEnregistrement Point\nVariable x : entier\n"
                    "FinEnregistrement\nBegin\nEnd\n";
  parse_program(&app, src);
  int idx = find_record_type(&app, "Point");
  TEST_ASSERT_EQUAL_INT(0, idx);
  TEST_ASSERT_EQUAL_INT(-1, find_record_type(&app, "Inexistant"));
}

TEST_GROUP(parser_utils_tests);

TEST_SETUP(parser_utils_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(parser_utils_tests)
{
}

TEST(parser_utils_tests, test_copy_next_token)
{
  test_copy_next_token();
}

TEST(parser_utils_tests, test_copy_next_token_invalid)
{
  test_copy_next_token_invalid();
}

TEST(parser_utils_tests, test_copy_trimmed_range)
{
  test_copy_trimmed_range();
}

TEST(parser_utils_tests, test_count_truncation)
{
  test_count_truncation();
}

TEST(parser_utils_tests, test_scalar_type_from_name)
{
  test_scalar_type_from_name();
}

TEST(parser_utils_tests, test_is_unsupported_ident_start)
{
  test_is_unsupported_ident_start();
}

TEST(parser_utils_tests, test_is_unsupported_ident_char)
{
  test_is_unsupported_ident_char();
}

TEST(parser_utils_tests, test_skip_blanks)
{
  test_skip_blanks();
}

TEST(parser_utils_tests, test_starts_definition_with)
{
  test_starts_definition_with();
}

TEST(parser_utils_tests, test_is_closing_line)
{
  test_is_closing_line();
}

TEST(parser_utils_tests, test_is_type_definition)
{
  test_is_type_definition();
}

TEST(parser_utils_tests, test_find_keyword_outside_string)
{
  test_find_keyword_outside_string();
}

TEST(parser_utils_tests, test_is_comment_line)
{
  test_is_comment_line();
}

TEST(parser_utils_tests, test_trim)
{
  test_trim();
}

TEST(parser_utils_tests, test_find_record_type)
{
  test_find_record_type();
}

TEST_GROUP_RUNNER(parser_utils_tests)
{
  RUN_TEST_CASE(parser_utils_tests, test_copy_next_token);
  RUN_TEST_CASE(parser_utils_tests, test_copy_next_token_invalid);
  RUN_TEST_CASE(parser_utils_tests, test_copy_trimmed_range);
  RUN_TEST_CASE(parser_utils_tests, test_count_truncation);
  RUN_TEST_CASE(parser_utils_tests, test_scalar_type_from_name);
  RUN_TEST_CASE(parser_utils_tests, test_is_unsupported_ident_start);
  RUN_TEST_CASE(parser_utils_tests, test_is_unsupported_ident_char);
  RUN_TEST_CASE(parser_utils_tests, test_skip_blanks);
  RUN_TEST_CASE(parser_utils_tests, test_starts_definition_with);
  RUN_TEST_CASE(parser_utils_tests, test_is_closing_line);
  RUN_TEST_CASE(parser_utils_tests, test_is_type_definition);
  RUN_TEST_CASE(parser_utils_tests, test_find_keyword_outside_string);
  RUN_TEST_CASE(parser_utils_tests, test_is_comment_line);
  RUN_TEST_CASE(parser_utils_tests, test_trim);
  RUN_TEST_CASE(parser_utils_tests, test_find_record_type);
}
