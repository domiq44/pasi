/**
 * @file test_parser_classify.c
 * @brief Tests unitaires pour la classification (parser_classify.c)
 * @details Couvre classify(), unsupported_block_kind(), unsupported_closer_kind(),
 * starts_with_keyword(), is_return_statement(), is_call_statement()
 */
#include "support/test_common.h"

/**
 * @brief Vérifie la classification d'une déclaration de variable
 * @details Teste que "Variable x : integer" est classé ST_DECL
 */
static void test_classify_decl(void)
{
  const char* line = "Variable x : integer";
  int type = classify(line);
  TEST_ASSERT_EQUAL_INT(ST_DECL, type);
}

/**
 * @brief Vérifie la classification d'une assignation avec <-
 * @details Teste que "x <- 5" est classé ST_ASSIGN
 */
static void test_classify_assign_arrow(void)
{
  const char* line = "x <- 5";
  int type = classify(line);
  TEST_ASSERT_EQUAL_INT(ST_ASSIGN, type);
}

/**
 * @brief Vérifie la classification d'une assignation avec =
 * @details Teste que "x = 5" est classé ST_ASSIGN
 */
static void test_classify_assign_equal(void)
{
  const char* line = "x = 5";
  int type = classify(line);
  TEST_ASSERT_EQUAL_INT(ST_ASSIGN, type);
}

/**
 * @brief Vérifie la classification d'un Si
 * @details Teste que "Si x > 0 Alors" est classé ST_IF
 */
static void test_classify_if(void)
{
  const char* line = "Si x > 0 Alors";
  int type = classify(line);
  TEST_ASSERT_EQUAL_INT(ST_IF, type);
}

/**
 * @brief Vérifie la classification d'un Si avec égalité
 * @details Teste que "Si x = 1 Alors" est classé ST_IF et non ST_ASSIGN
 */
static void test_classify_if_with_equality(void)
{
  const char* line = "Si x = 1 Alors";
  int type = classify(line);
  TEST_ASSERT_EQUAL_INT(ST_IF, type);
}

/**
 * @brief Vérifie la classification d'un TantQue avec égalité
 * @details Teste que "TantQue x = 0 Faire" est classé ST_WHILE et non ST_ASSIGN
 */
static void test_classify_while_with_equality(void)
{
  const char* line = "TantQue x = 0 Faire";
  int type = classify(line);
  TEST_ASSERT_EQUAL_INT(ST_WHILE, type);
}

/**
 * @brief Vérifie la classification d'un Jusqu'a avec égalité
 * @details Teste que "Jusqu'a x = 2" est classé ST_UNTIL et non ST_ASSIGN
 */
static void test_classify_until_with_equality(void)
{
  const char* line = "Jusqu'a x = 2";
  int type = classify(line);
  TEST_ASSERT_EQUAL_INT(ST_UNTIL, type);
}

/**
 * @brief Vérifie la classification d'un Affichage contenant =
 * @details Teste que "Afficher \"a=b\"" est classé ST_PRINT
 */
static void test_classify_print_with_equals_in_string(void)
{
  const char* line = "Afficher \"a=b\"";
  int type = classify(line);
  TEST_ASSERT_EQUAL_INT(ST_PRINT, type);
}

/**
 * @brief Vérifie la classification d'un Repeat anglais
 * @details Teste que "Repeat" est classé ST_REPEAT
 */
static void test_classify_repeat_english(void)
{
  const char* line = "Repeat";
  int type = classify(line);
  TEST_ASSERT_EQUAL_INT(ST_REPEAT, type);
}

/**
 * @brief Vérifie la classification d'un Until anglais
 * @details Teste que "Until x > 5" est classé ST_UNTIL
 */
static void test_classify_until_english(void)
{
  const char* line = "Until x > 5";
  int type = classify(line);
  TEST_ASSERT_EQUAL_INT(ST_UNTIL, type);
}

/**
 * @brief Vérifie la classification d'un Read anglais
 * @details Teste que "Read x" est classé ST_INPUT
 */
static void test_classify_read_english(void)
{
  const char* line = "Read x";
  int type = classify(line);
  TEST_ASSERT_EQUAL_INT(ST_INPUT, type);
}

/**
 * @brief Vérifie la classification de Sinon
 */
static void test_classify_else(void)
{
  const char* line = "Sinon";
  int type = classify(line);
  TEST_ASSERT_EQUAL_INT(ST_ELSE, type);
}

/**
 * @brief Vérifie la classification de FinSi
 */
static void test_classify_endif(void)
{
  const char* line = "FinSi";
  int type = classify(line);
  TEST_ASSERT_EQUAL_INT(ST_ENDIF, type);
}

/**
 * @brief Vérifie la classification de TantQue
 */
static void test_classify_while(void)
{
  const char* line = "TantQue x < 10 Faire";
  int type = classify(line);
  TEST_ASSERT_EQUAL_INT(ST_WHILE, type);
}

/**
 * @brief Vérifie la classification de FinTantQue
 */
static void test_classify_endwhile(void)
{
  const char* line = "FinTantQue";
  int type = classify(line);
  TEST_ASSERT_EQUAL_INT(ST_ENDWHILE, type);
}

/**
 * @brief Vérifie la classification de Pour
 */
static void test_classify_for(void)
{
  const char* line = "Pour i de 1 a 10";
  int type = classify(line);
  TEST_ASSERT_EQUAL_INT(ST_FOR, type);
}

/**
 * @brief Vérifie la classification de FinPour
 */
static void test_classify_endfor(void)
{
  const char* line = "FinPour";
  int type = classify(line);
  TEST_ASSERT_EQUAL_INT(ST_ENDFOR, type);
}

/**
 * @brief Vérifie la classification de Repeter
 */
static void test_classify_repeat(void)
{
  const char* line = "Repeter";
  int type = classify(line);
  TEST_ASSERT_EQUAL_INT(ST_REPEAT, type);
}

/**
 * @brief Vérifie la classification de Jusqu'à
 */
static void test_classify_until(void)
{
  const char* line = "Jusqu'a x > 5";
  int type = classify(line);
  TEST_ASSERT_EQUAL_INT(ST_UNTIL, type);
}

/**
 * @brief Vérifie la classification d'Afficher
 */
static void test_classify_print(void)
{
  const char* line = "Afficher x";
  int type = classify(line);
  TEST_ASSERT_EQUAL_INT(ST_PRINT, type);
}

/**
 * @brief Vérifie la classification de Lire
 */
static void test_classify_input(void)
{
  const char* line = "Lire x";
  int type = classify(line);
  TEST_ASSERT_EQUAL_INT(ST_INPUT, type);
}

/**
 * @brief Vérifie la classification d'une ligne inconnue
 */
static void test_classify_unknown(void)
{
  const char* line = "Ceci est une ligne inconnue";
  int type = classify(line);
  TEST_ASSERT_EQUAL_INT(ST_NOP, type);
}

/**
 * @brief Vérifie que les identifiants préfixés par un mot-clé sont des assignations
 * @details "format", "lireMontant", "pourquoi"... commencent par un mot-clé mais
 * doivent être classés ST_ASSIGN (frontière de mot-clé obligatoire).
 */
static void test_classify_keyword_prefix_assignment(void)
{
  TEST_ASSERT_EQUAL_INT(ST_ASSIGN, classify("format <- 9"));
  TEST_ASSERT_EQUAL_INT(ST_ASSIGN, classify("lireMontant <- 5"));
  TEST_ASSERT_EQUAL_INT(ST_ASSIGN, classify("affichage <- 1"));
  TEST_ASSERT_EQUAL_INT(ST_ASSIGN, classify("pourquoi <- 1"));
  TEST_ASSERT_EQUAL_INT(ST_ASSIGN, classify("nextval <- 3"));
}

/**
 * @brief Vérifie que les vrais mots-clés restent reconnus
 */
static void test_classify_keywords_still_recognized(void)
{
  TEST_ASSERT_EQUAL_INT(ST_FOR, classify("Pour i de 1 a 3"));
  TEST_ASSERT_EQUAL_INT(ST_FOR, classify("For i from 1 to 3"));
  TEST_ASSERT_EQUAL_INT(ST_INPUT, classify("Lire x"));
  TEST_ASSERT_EQUAL_INT(ST_INPUT, classify("Read x"));
  TEST_ASSERT_EQUAL_INT(ST_PRINT, classify("Afficher x"));
  TEST_ASSERT_EQUAL_INT(ST_IF, classify("Si x > 0 Alors"));
  TEST_ASSERT_EQUAL_INT(ST_WHILE, classify("TantQue x > 0 Faire"));
  TEST_ASSERT_EQUAL_INT(ST_ENDIF, classify("FinSi"));
  TEST_ASSERT_EQUAL_INT(ST_ENDFOR, classify("FinPour"));
  TEST_ASSERT_EQUAL_INT(ST_DECL, classify("Variable x : entier"));
  TEST_ASSERT_EQUAL_INT(ST_DECL, classify("Variables x : entier"));
}

/**
 * @brief Vérifie la classification de Écrire en capitale accentuée
 */
static void test_classify_accented_ecrire_capital(void)
{
  TEST_ASSERT_EQUAL_INT(ST_PRINT, classify("Écrire x"));
  TEST_ASSERT_EQUAL_INT(ST_PRINT, classify("ÉCRIRE x"));
  TEST_ASSERT_EQUAL_INT(ST_PRINT, classify("écrire x"));
}

/**
 * @brief Vérifie qu'un identifiant accentué préfixé d'un mot-clé reste une assignation
 */
static void test_classify_accented_identifier_assignment(void)
{
  TEST_ASSERT_EQUAL_INT(ST_ASSIGN, classify("lireé <- 5"));
  TEST_ASSERT_EQUAL_INT(ST_ASSIGN, classify("café <- 5"));
}

/**
 * @brief Vérifie la classification des définitions de routines
 */
static void test_classify_routine_definition_and_closer(void)
{
  TEST_ASSERT_EQUAL_INT(ST_ROUTINE_DEF, classify("Fonction foo(a : entier) : entier"));
  TEST_ASSERT_EQUAL_INT(ST_ROUTINE_DEF, classify("Procedure foo(a : entier)"));
  TEST_ASSERT_EQUAL_INT(ST_ROUTINE_DEF, classify("Function foo(a : integer) : integer"));
  TEST_ASSERT_EQUAL_INT(ST_ROUTINE_END, classify("FinFonction"));
  TEST_ASSERT_EQUAL_INT(ST_ROUTINE_END, classify("FinProcedure"));
  TEST_ASSERT_EQUAL_INT(ST_ROUTINE_END, classify("EndFunction"));
}

/**
 * @brief Vérifie la classification enregistrements, retour et appel
 */
static void test_classify_record_return_and_call(void)
{
  TEST_ASSERT_EQUAL_INT(ST_RECORD_DEF, classify("Enregistrement Point"));
  TEST_ASSERT_EQUAL_INT(ST_RECORD_DEF, classify("Type Point est enregistrement"));
  TEST_ASSERT_EQUAL_INT(ST_RECORD_END, classify("FinEnregistrement"));
  TEST_ASSERT_EQUAL_INT(ST_RECORD_END, classify("EndRecord"));
  TEST_ASSERT_EQUAL_INT(ST_RETURN, classify("Retourner x"));
  TEST_ASSERT_EQUAL_INT(ST_RETURN, classify("Return x"));
  TEST_ASSERT_EQUAL_INT(ST_CALL, classify("foo(x)"));
}

/**
 * @brief Vérifie que les variables homonymes des mots-clés restent libres
 */
static void test_classify_keyword_named_variables_assign(void)
{
  TEST_ASSERT_EQUAL_INT(ST_ASSIGN, classify("fonction <- 5"));
  TEST_ASSERT_EQUAL_INT(ST_ASSIGN, classify("retourner <- 5"));
  TEST_ASSERT_EQUAL_INT(ST_ASSIGN, classify("type <- 5"));
  TEST_ASSERT_EQUAL_INT(ST_ASSIGN, classify("finfonction <- 5"));
  TEST_ASSERT_EQUAL_INT(ST_ASSIGN, classify("enregistrement <- 5"));
}

/**
 * @brief Vérifie starts_with_keyword
 */
static void test_starts_with_keyword(void)
{
  TEST_ASSERT_EQUAL_INT(1, starts_with_keyword("si x", "si"));
  TEST_ASSERT_EQUAL_INT(0, starts_with_keyword("sisi x", "si"));
  TEST_ASSERT_EQUAL_INT(0, starts_with_keyword("sinon", "si"));
  TEST_ASSERT_EQUAL_INT(0, starts_with_keyword("x si", "si"));
}

/**
 * @brief Vérifie unsupported_block_kind
 */
static void test_unsupported_block_kind(void)
{
  TEST_ASSERT_EQUAL_INT(1, unsupported_block_kind("fonction foo(a : entier) : entier"));
  TEST_ASSERT_EQUAL_INT(1, unsupported_block_kind("procedure foo(a : entier)"));
  TEST_ASSERT_EQUAL_INT(2, unsupported_block_kind("enregistrement Point"));
  TEST_ASSERT_EQUAL_INT(2, unsupported_block_kind("type Point est enregistrement"));
  TEST_ASSERT_EQUAL_INT(0, unsupported_block_kind("variable x : entier"));
}

/**
 * @brief Vérifie unsupported_closer_kind
 */
static void test_unsupported_closer_kind(void)
{
  TEST_ASSERT_EQUAL_INT(1, unsupported_closer_kind("finfonction"));
  TEST_ASSERT_EQUAL_INT(1, unsupported_closer_kind("finprocedure"));
  TEST_ASSERT_EQUAL_INT(2, unsupported_closer_kind("finenregistrement"));
  TEST_ASSERT_EQUAL_INT(1, unsupported_closer_kind("endfunction"));
  TEST_ASSERT_EQUAL_INT(1, unsupported_closer_kind("endprocedure"));
  TEST_ASSERT_EQUAL_INT(2, unsupported_closer_kind("endrecord"));
  TEST_ASSERT_EQUAL_INT(0, unsupported_closer_kind("finsi"));
}

/**
 * @brief Vérifie is_return_statement
 */
static void test_is_return_statement(void)
{
  TEST_ASSERT_EQUAL_INT(1, is_return_statement("retourner x"));
  TEST_ASSERT_EQUAL_INT(1, is_return_statement("return x"));
  TEST_ASSERT_EQUAL_INT(0, is_return_statement("retourner <- 5"));
  TEST_ASSERT_EQUAL_INT(0, is_return_statement("return <- 5"));
  TEST_ASSERT_EQUAL_INT(0, is_return_statement("x = 5"));
}

/**
 * @brief Vérifie is_call_statement
 */
static void test_is_call_statement(void)
{
  TEST_ASSERT_EQUAL_INT(1, is_call_statement("foo(x)"));
  TEST_ASSERT_EQUAL_INT(1, is_call_statement("foo (x)"));
  TEST_ASSERT_EQUAL_INT(1, is_call_statement("foo(x) y)"));
  TEST_ASSERT_EQUAL_INT(0, is_call_statement("x <- 5"));
  TEST_ASSERT_EQUAL_INT(0, is_call_statement("foo"));
}

TEST_GROUP(parser_classify_tests);

TEST_SETUP(parser_classify_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(parser_classify_tests)
{
}

TEST(parser_classify_tests, test_classify_decl)
{
  test_classify_decl();
}

TEST(parser_classify_tests, test_classify_assign_arrow)
{
  test_classify_assign_arrow();
}

TEST(parser_classify_tests, test_classify_assign_equal)
{
  test_classify_assign_equal();
}

TEST(parser_classify_tests, test_classify_if)
{
  test_classify_if();
}

TEST(parser_classify_tests, test_classify_if_with_equality)
{
  test_classify_if_with_equality();
}

TEST(parser_classify_tests, test_classify_while_with_equality)
{
  test_classify_while_with_equality();
}

TEST(parser_classify_tests, test_classify_until_with_equality)
{
  test_classify_until_with_equality();
}

TEST(parser_classify_tests, test_classify_print_with_equals_in_string)
{
  test_classify_print_with_equals_in_string();
}

TEST(parser_classify_tests, test_classify_repeat_english)
{
  test_classify_repeat_english();
}

TEST(parser_classify_tests, test_classify_until_english)
{
  test_classify_until_english();
}

TEST(parser_classify_tests, test_classify_read_english)
{
  test_classify_read_english();
}

TEST(parser_classify_tests, test_classify_else)
{
  test_classify_else();
}

TEST(parser_classify_tests, test_classify_endif)
{
  test_classify_endif();
}

TEST(parser_classify_tests, test_classify_while)
{
  test_classify_while();
}

TEST(parser_classify_tests, test_classify_endwhile)
{
  test_classify_endwhile();
}

TEST(parser_classify_tests, test_classify_for)
{
  test_classify_for();
}

TEST(parser_classify_tests, test_classify_endfor)
{
  test_classify_endfor();
}

TEST(parser_classify_tests, test_classify_repeat)
{
  test_classify_repeat();
}

TEST(parser_classify_tests, test_classify_until)
{
  test_classify_until();
}

TEST(parser_classify_tests, test_classify_print)
{
  test_classify_print();
}

TEST(parser_classify_tests, test_classify_input)
{
  test_classify_input();
}

TEST(parser_classify_tests, test_classify_unknown)
{
  test_classify_unknown();
}

TEST(parser_classify_tests, test_classify_keyword_prefix_assignment)
{
  test_classify_keyword_prefix_assignment();
}

TEST(parser_classify_tests, test_classify_keywords_still_recognized)
{
  test_classify_keywords_still_recognized();
}

TEST(parser_classify_tests, test_classify_accented_ecrire_capital)
{
  test_classify_accented_ecrire_capital();
}

TEST(parser_classify_tests, test_classify_accented_identifier_assignment)
{
  test_classify_accented_identifier_assignment();
}

TEST(parser_classify_tests, test_classify_routine_definition_and_closer)
{
  test_classify_routine_definition_and_closer();
}

TEST(parser_classify_tests, test_classify_record_return_and_call)
{
  test_classify_record_return_and_call();
}

TEST(parser_classify_tests, test_classify_keyword_named_variables_assign)
{
  test_classify_keyword_named_variables_assign();
}

TEST(parser_classify_tests, test_starts_with_keyword)
{
  test_starts_with_keyword();
}

TEST(parser_classify_tests, test_unsupported_block_kind)
{
  test_unsupported_block_kind();
}

TEST(parser_classify_tests, test_unsupported_closer_kind)
{
  test_unsupported_closer_kind();
}

TEST(parser_classify_tests, test_is_return_statement)
{
  test_is_return_statement();
}

TEST(parser_classify_tests, test_is_call_statement)
{
  test_is_call_statement();
}

TEST_GROUP_RUNNER(parser_classify_tests)
{
  RUN_TEST_CASE(parser_classify_tests, test_classify_decl);
  RUN_TEST_CASE(parser_classify_tests, test_classify_assign_arrow);
  RUN_TEST_CASE(parser_classify_tests, test_classify_assign_equal);
  RUN_TEST_CASE(parser_classify_tests, test_classify_if);
  RUN_TEST_CASE(parser_classify_tests, test_classify_if_with_equality);
  RUN_TEST_CASE(parser_classify_tests, test_classify_while_with_equality);
  RUN_TEST_CASE(parser_classify_tests, test_classify_until_with_equality);
  RUN_TEST_CASE(parser_classify_tests, test_classify_print_with_equals_in_string);
  RUN_TEST_CASE(parser_classify_tests, test_classify_repeat_english);
  RUN_TEST_CASE(parser_classify_tests, test_classify_until_english);
  RUN_TEST_CASE(parser_classify_tests, test_classify_read_english);
  RUN_TEST_CASE(parser_classify_tests, test_classify_else);
  RUN_TEST_CASE(parser_classify_tests, test_classify_endif);
  RUN_TEST_CASE(parser_classify_tests, test_classify_while);
  RUN_TEST_CASE(parser_classify_tests, test_classify_endwhile);
  RUN_TEST_CASE(parser_classify_tests, test_classify_for);
  RUN_TEST_CASE(parser_classify_tests, test_classify_endfor);
  RUN_TEST_CASE(parser_classify_tests, test_classify_repeat);
  RUN_TEST_CASE(parser_classify_tests, test_classify_until);
  RUN_TEST_CASE(parser_classify_tests, test_classify_print);
  RUN_TEST_CASE(parser_classify_tests, test_classify_input);
  RUN_TEST_CASE(parser_classify_tests, test_classify_unknown);
  RUN_TEST_CASE(parser_classify_tests, test_classify_keyword_prefix_assignment);
  RUN_TEST_CASE(parser_classify_tests, test_classify_keywords_still_recognized);
  RUN_TEST_CASE(parser_classify_tests, test_classify_accented_ecrire_capital);
  RUN_TEST_CASE(parser_classify_tests, test_classify_accented_identifier_assignment);
  RUN_TEST_CASE(parser_classify_tests, test_classify_routine_definition_and_closer);
  RUN_TEST_CASE(parser_classify_tests, test_classify_record_return_and_call);
  RUN_TEST_CASE(parser_classify_tests, test_classify_keyword_named_variables_assign);
  RUN_TEST_CASE(parser_classify_tests, test_starts_with_keyword);
  RUN_TEST_CASE(parser_classify_tests, test_unsupported_block_kind);
  RUN_TEST_CASE(parser_classify_tests, test_unsupported_closer_kind);
  RUN_TEST_CASE(parser_classify_tests, test_is_return_statement);
  RUN_TEST_CASE(parser_classify_tests, test_is_call_statement);
}
