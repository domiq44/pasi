/**
 * @file test_utils.c
 * @brief Tests unitaires pour les utilitaires de manipulation de chaînes (utils.c)
 * @details Couvre safe_strcpy et safe_strcat, y compris les cas de troncature
 * et de tampon de destination vide.
 */
#include "support/test_common.h"

/**
 * @brief Vérifie que safe_strcpy copie une chaîne courte sans troncature
 * @details Lorsque la chaîne source est plus courte que la destination,
 * safe_strcpy doit la copier complètement et retourner 0.
 */
static void test_safe_strcpy_short_source(void)
{
  // Given
  char dst[32] = "old value";

  // When
  int truncated = safe_strcpy(dst, "hello", sizeof(dst));

  // Then
  TEST_ASSERT_EQUAL_INT(0, truncated);
  TEST_ASSERT_EQUAL_STRING("hello", dst);
}

/**
 * @brief Vérifie que safe_strcpy tronque une chaîne trop longue
 * @details Lorsque la chaîne source est plus longue que la destination,
 * safe_strcpy doit tronquer et retourner 1.
 */
static void test_safe_strcpy_truncation(void)
{
  // Given
  char dst[16] = "old value";

  // When
  int truncated = safe_strcpy(dst, "this is too long", 8);

  // Then
  TEST_ASSERT_EQUAL_INT(1, truncated);
  TEST_ASSERT_EQUAL_STRING("this is", dst);
  TEST_ASSERT_EQUAL_INT('\0', dst[7]);
}

/**
 * @brief Vérifie que safe_strcpy avec dstsize=0 ne fait rien
 * @details Lorsque dstsize est 0, safe_strcpy ne doit pas écrire et
 * retourner 0.
 */
static void test_safe_strcpy_zero_size(void)
{
  // Given
  char dst[8] = "old";

  // When
  int truncated = safe_strcpy(dst, "hello", 0);

  // Then
  TEST_ASSERT_EQUAL_INT(0, truncated);
  TEST_ASSERT_EQUAL_STRING("old", dst);
}

/**
 * @brief Vérifie que safe_strcpy copie une chaîne vide
 * @details Une chaîne source vide doit aboutir à une chaîne vide dans
 * la destination.
 */
static void test_safe_strcpy_empty_source(void)
{
  // Given
  char dst[32] = "old value";

  // When
  int truncated = safe_strcpy(dst, "", sizeof(dst));

  // Then
  TEST_ASSERT_EQUAL_INT(0, truncated);
  TEST_ASSERT_EQUAL_STRING("", dst);
}

/**
 * @brief Vérifie que safe_strcat concatène sans troncature
 * @details Lorsque il y a assez d'espace, safe_strcat doit ajouter la
 * chaîne source à la fin de la destination et retourner 0.
 */
static void test_safe_strcat_normal(void)
{
  // Given
  char dst[32] = "hello";

  // When
  int truncated = safe_strcat(dst, " world", sizeof(dst));

  // Then
  TEST_ASSERT_EQUAL_INT(0, truncated);
  TEST_ASSERT_EQUAL_STRING("hello world", dst);
}

/**
 * @brief Vérifie que safe_strcat tronque quand le résultat est trop long
 * @details Lorsque le résultat combiné dépasse la taille, safe_strcat
 * doit tronquer et retourner 1.
 */
static void test_safe_strcat_truncation(void)
{
  // Given
  char dst[12] = "hello";

  // When
  int truncated = safe_strcat(dst, " beautiful world", sizeof(dst));

  // Then
  TEST_ASSERT_EQUAL_INT(1, truncated);
  TEST_ASSERT_EQUAL_STRING("hello beaut", dst);
  TEST_ASSERT_EQUAL_INT('\0', dst[11]);
}

/**
 * @brief Vérifie que safe_strcat retourne 1 quand dst est déjà plein
 * @details Quand dst est déjà rempli jusqu'à dstsize-1, safe_strcat
 * ne doit rien ajouter et retourner 1.
 */
static void test_safe_strcat_full_dst(void)
{
  // Given
  char dst[5] = "abcd";

  // When
  int truncated = safe_strcat(dst, "efg", sizeof(dst));

  // Then
  TEST_ASSERT_EQUAL_INT(1, truncated);
  TEST_ASSERT_EQUAL_STRING("abcd", dst);
}

/**
 * @brief Vérifie que safe_strcat ajoute une chaîne vide
 * @details Concaténer une chaîne vide ne doit rien changer.
 */
static void test_safe_strcat_empty_source(void)
{
  // Given
  char dst[32] = "hello";

  // When
  int truncated = safe_strcat(dst, "", sizeof(dst));

  // Then
  TEST_ASSERT_EQUAL_INT(0, truncated);
  TEST_ASSERT_EQUAL_STRING("hello", dst);
}

TEST_GROUP(utils_tests);

TEST_SETUP(utils_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(utils_tests)
{
}

TEST(utils_tests, test_safe_strcpy_short_source)
{
  test_safe_strcpy_short_source();
}

TEST(utils_tests, test_safe_strcpy_truncation)
{
  test_safe_strcpy_truncation();
}

TEST(utils_tests, test_safe_strcpy_zero_size)
{
  test_safe_strcpy_zero_size();
}

TEST(utils_tests, test_safe_strcpy_empty_source)
{
  test_safe_strcpy_empty_source();
}

TEST(utils_tests, test_safe_strcat_normal)
{
  test_safe_strcat_normal();
}

TEST(utils_tests, test_safe_strcat_truncation)
{
  test_safe_strcat_truncation();
}

TEST(utils_tests, test_safe_strcat_full_dst)
{
  test_safe_strcat_full_dst();
}

TEST(utils_tests, test_safe_strcat_empty_source)
{
  test_safe_strcat_empty_source();
}

TEST_GROUP_RUNNER(utils_tests)
{
  RUN_TEST_CASE(utils_tests, test_safe_strcpy_short_source);
  RUN_TEST_CASE(utils_tests, test_safe_strcpy_truncation);
  RUN_TEST_CASE(utils_tests, test_safe_strcpy_zero_size);
  RUN_TEST_CASE(utils_tests, test_safe_strcpy_empty_source);
  RUN_TEST_CASE(utils_tests, test_safe_strcat_normal);
  RUN_TEST_CASE(utils_tests, test_safe_strcat_truncation);
  RUN_TEST_CASE(utils_tests, test_safe_strcat_full_dst);
  RUN_TEST_CASE(utils_tests, test_safe_strcat_empty_source);
}
