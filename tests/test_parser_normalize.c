/**
 * @file test_parser_normalize.c
 * @brief Tests unitaires pour la normalisation (parser_normalize.c)
 */
#include "support/test_common.h"

/**
 * @brief Vérifie la normalisation des mots-clés anglais
 */
static void test_normalize_keywords(void)
{
  char dst[512];
  normalize_keywords("Algorithm Test\nVariable x : integer\nBegin\nFor i from 1 to 10\n  If x = 1 "
                     "Then\n    Print x\n  EndIf\n  While x > 0 Do\n    x = x - 1\n  EndWhile\n  "
                     "Repeat\n    Read y\n  Until y > 0\nEnd\n",
                     dst, sizeof(dst));
  TEST_ASSERT_EQUAL_STRING(
      "algorithme Test\nVariable x : entier\ndebut\npour i de 1 a 10\n  si x = 1 "
      "alors\n    afficher x\n  finsi\n  tantque x > 0 faire\n    x = x - 1\n  "
      "fintantque\n  repeter\n    lire y\n  jusqu'a y > 0\nfin\n",
      dst);
}

/**
 * @brief Vérifie la normalisation sans modification si déjà français
 */
static void test_normalize_already_french(void)
{
  char dst[512];
  normalize_keywords("Algorithme Test\nVariable x : entier\nDebut\nPour i de 1 a 10\n  Si x = 1 "
                     "Alors\n    Afficher x\n  FinSi\nFin\n",
                     dst, sizeof(dst));
  TEST_ASSERT_EQUAL_STRING(
      "Algorithme Test\nVariable x : entier\nDebut\nPour i de 1 a 10\n  Si x = 1 "
      "Alors\n    Afficher x\n  FinSi\nFin\n",
      dst);
}

/**
 * @brief Vérifie la normalisation ne touche pas aux chaînes
 */
static void test_normalize_string_literals(void)
{
  char dst[512];
  normalize_keywords("Algorithm Test\nPrint \"Algorithm\"\nEnd\n", dst, sizeof(dst));
  TEST_ASSERT_EQUAL_STRING("algorithme Test\nafficher \"Algorithm\"\nfin\n", dst);
}

/**
 * @brief Vérifie la troncature sur source trop grande
 */
static void test_normalize_truncation(void)
{
  char dst[64];
  char src[200];
  memset(src, 'x', sizeof(src) - 1);
  src[sizeof(src) - 1] = 0;
  int truncated = normalize_keywords(src, dst, sizeof(dst));
  TEST_ASSERT_EQUAL_INT(1, truncated);
  TEST_ASSERT_EQUAL_INT(0, dst[sizeof(dst) - 1]);
}

/**
 * @brief Vérifie la normalisation de "Then" -> "Alors"
 */
static void test_normalize_then(void)
{
  char dst[512];
  normalize_keywords("If x Then\nEndIf\n", dst, sizeof(dst));
  TEST_ASSERT_EQUAL_STRING("si x alors\nfinsi\n", dst);
}

/**
 * @brief Vérifie la normalisation de "Do" -> "Faire"
 */
static void test_normalize_do(void)
{
  char dst[512];
  normalize_keywords("While x Do\nEndWhile\n", dst, sizeof(dst));
  TEST_ASSERT_EQUAL_STRING("tantque x faire\nfintantque\n", dst);
}

/**
 * @brief Vérifie la normalisation de "End" -> "Fin"
 */
static void test_normalize_end(void)
{
  char dst[512];
  normalize_keywords("Algorithm Test\nEnd\n", dst, sizeof(dst));
  TEST_ASSERT_EQUAL_STRING("algorithme Test\nfin\n", dst);
}

/**
 * @brief Vérifie la normalisation de "Integer" -> "Entier"
 */
static void test_normalize_integer(void)
{
  char dst[512];
  normalize_keywords("Variable x : Integer\n", dst, sizeof(dst));
  TEST_ASSERT_EQUAL_STRING("Variable x : entier\n", dst);
}

/**
 * @brief Vérifie la normalisation de "Real" -> "Reel"
 */
static void test_normalize_real(void)
{
  char dst[512];
  normalize_keywords("Variable x : Real\n", dst, sizeof(dst));
  TEST_ASSERT_EQUAL_STRING("Variable x : reel\n", dst);
}

/**
 * @brief Vérifie la normalisation de "String" -> "Chaine"
 */
static void test_normalize_string(void)
{
  char dst[512];
  normalize_keywords("Variable x : String\n", dst, sizeof(dst));
  TEST_ASSERT_EQUAL_STRING("Variable x : chaine\n", dst);
}

/**
 * @brief Vérifie la normalisation de "Boolean" -> "Booleen"
 */
static void test_normalize_boolean(void)
{
  char dst[512];
  normalize_keywords("Variable x : Boolean\n", dst, sizeof(dst));
  TEST_ASSERT_EQUAL_STRING("Variable x : booleen\n", dst);
}

/**
 * @brief Vérifie la normalisation de "Declare" -> "Variable"
 */
static void test_normalize_declare(void)
{
  char dst[512];
  normalize_keywords("Declare x : integer\n", dst, sizeof(dst));
  TEST_ASSERT_EQUAL_STRING("variable x : entier\n", dst);
}

/**
 * @brief Vérifie la normalisation de "To" -> "a"
 */
static void test_normalize_to(void)
{
  char dst[512];
  normalize_keywords("For i = 1 To 10\nNext\n", dst, sizeof(dst));
  TEST_ASSERT_EQUAL_STRING("pour i = 1 a 10\nfinpour\n", dst);
}

/**
 * @brief Vérifie la normalisation de "Step" -> "pas"
 */
static void test_normalize_step(void)
{
  char dst[512];
  normalize_keywords("For i = 1 To 10 Step 2\nNext\n", dst, sizeof(dst));
  TEST_ASSERT_EQUAL_STRING("pour i = 1 a 10 pas 2\nfinpour\n", dst);
}

/**
 * @brief Vérifie que normalize_keywords ne tronque pas quand des mots-clés
 * anglais s'allongent (print -> afficher, then -> alors, etc.).
 * @details Anciennement, le buffer de destination était dimensionne sur
 * src_len + 1, insuffisant quand la normalisation agrandit la source.
 * Le test alloue un buffer sur src_len * 2 + 1 et verifie qu'aucune
 * troncation n'a lieu (valeur de retour 0) et que le texte est complet.
 */
static void test_normalize_no_truncation_on_expansion(void)
{
  // Given
  const char* src = "Algorithm Test\n"
                    "Declare x : integer\n"
                    "Begin\n"
                    "If x = 1 Then\n"
                    "  Print x\n"
                    "  While x > 0 Do\n"
                    "    Print x\n"
                    "  EndWhile\n"
                    "EndIf\n"
                    "End\n";
  size_t src_len = strlen(src);
  char* dst = malloc((src_len * 2) + 1);

  // When
  int truncated = normalize_keywords(src, dst, (src_len * 2) + 1);

  // Then
  TEST_ASSERT_EQUAL_INT(0, truncated);
  TEST_ASSERT_EQUAL_STRING("algorithme Test\n"
                           "variable x : entier\n"
                           "debut\n"
                           "si x = 1 alors\n"
                           "  afficher x\n"
                           "  tantque x > 0 faire\n"
                           "    afficher x\n"
                           "  fintantque\n"
                           "finsi\n"
                           "fin\n",
                           dst);
  free(dst);
}

TEST_GROUP(parser_normalize_tests);

TEST_SETUP(parser_normalize_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(parser_normalize_tests)
{
}

TEST(parser_normalize_tests, test_normalize_keywords)
{
  test_normalize_keywords();
}

TEST(parser_normalize_tests, test_normalize_already_french)
{
  test_normalize_already_french();
}

TEST(parser_normalize_tests, test_normalize_string_literals)
{
  test_normalize_string_literals();
}

TEST(parser_normalize_tests, test_normalize_truncation)
{
  test_normalize_truncation();
}

TEST(parser_normalize_tests, test_normalize_then)
{
  test_normalize_then();
}

TEST(parser_normalize_tests, test_normalize_do)
{
  test_normalize_do();
}

TEST(parser_normalize_tests, test_normalize_end)
{
  test_normalize_end();
}

TEST(parser_normalize_tests, test_normalize_integer)
{
  test_normalize_integer();
}

TEST(parser_normalize_tests, test_normalize_real)
{
  test_normalize_real();
}

TEST(parser_normalize_tests, test_normalize_string)
{
  test_normalize_string();
}

TEST(parser_normalize_tests, test_normalize_boolean)
{
  test_normalize_boolean();
}

TEST(parser_normalize_tests, test_normalize_declare)
{
  test_normalize_declare();
}

TEST(parser_normalize_tests, test_normalize_to)
{
  test_normalize_to();
}

TEST(parser_normalize_tests, test_normalize_step)
{
  test_normalize_step();
}

TEST(parser_normalize_tests, test_normalize_no_truncation_on_expansion)
{
  test_normalize_no_truncation_on_expansion();
}

TEST_GROUP_RUNNER(parser_normalize_tests)
{
  RUN_TEST_CASE(parser_normalize_tests, test_normalize_keywords);
  RUN_TEST_CASE(parser_normalize_tests, test_normalize_already_french);
  RUN_TEST_CASE(parser_normalize_tests, test_normalize_string_literals);
  RUN_TEST_CASE(parser_normalize_tests, test_normalize_truncation);
  RUN_TEST_CASE(parser_normalize_tests, test_normalize_then);
  RUN_TEST_CASE(parser_normalize_tests, test_normalize_do);
  RUN_TEST_CASE(parser_normalize_tests, test_normalize_end);
  RUN_TEST_CASE(parser_normalize_tests, test_normalize_integer);
  RUN_TEST_CASE(parser_normalize_tests, test_normalize_real);
  RUN_TEST_CASE(parser_normalize_tests, test_normalize_string);
  RUN_TEST_CASE(parser_normalize_tests, test_normalize_boolean);
  RUN_TEST_CASE(parser_normalize_tests, test_normalize_declare);
  RUN_TEST_CASE(parser_normalize_tests, test_normalize_to);
  RUN_TEST_CASE(parser_normalize_tests, test_normalize_step);
  RUN_TEST_CASE(parser_normalize_tests, test_normalize_no_truncation_on_expansion);
}
