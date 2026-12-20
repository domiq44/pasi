/**
 * @file test_file.c
 * @brief Tests unitaires pour le chargement de fichiers (file.c)
 * @details Couvre le chargement réussi, le fichier inexistant et le rejet
 * des fichiers trop volumineux.
 */
#include "support/test_common.h"

static char temp_path[256];

static void create_temp_file(const char* content)
{
  snprintf(temp_path, sizeof(temp_path), "/tmp/pseudo_test_XXXXXX");
  int fd = mkstemp(temp_path);
  if (fd >= 0)
  {
    FILE* f = fdopen(fd, "w");
    if (f)
    {
      fputs(content, f);
      fclose(f);
    }
    else
    {
      close(fd);
    }
  }
}

static void remove_temp_file(void)
{
  remove(temp_path);
}

/**
 * @brief Vérifie que file_load charge un fichier valide
 * @details Un fichier contenant un programme valide doit être chargé et
 * parsé sans erreur.
 */
static void test_file_load_valid(void)
{
  // Given
  create_temp_file("Algorithm Test\nBegin\nx <- 42\nEnd\n");

  // When
  int result = file_load(temp_path, &app);

  // Then
  TEST_ASSERT_EQUAL_INT(0, result);
  TEST_ASSERT_GREATER_THAN(0, app.nstmts);

  remove_temp_file();
}

/**
 * @brief Vérifie que file_load accepte un fichier vide
 * @details Un fichier vide (0 octet) doit être chargé sans rejet :
 * fread retourne 0 immédiatement, la boucle de lecture ne s'exécute pas,
 * et parse_program reçoit une chaîne vide.
 */
static void test_file_load_empty_file(void)
{
  // Given
  create_temp_file("");

  // When
  int result = file_load(temp_path, &app);

  // Then
  TEST_ASSERT_EQUAL_INT(0, result);

  remove_temp_file();
}

/**
 * @brief Vérifie que file_load retourne -1 pour un fichier inexistant
 * @details Un chemin vers un fichier qui n'existe pas doit provoquer
 * un retour à -1.
 */
static void test_file_load_missing_file(void)
{
  // Given
  const char* missing = "/tmp/pseudo_nonexistent_xyz123.txt";

  // When
  int result = file_load(missing, &app);

  // Then
  TEST_ASSERT_EQUAL_INT(-1, result);
}

/**
 * @brief Vérifie que file_load parse correctement le contenu du fichier
 * @details Après un chargement réussi, le programme doit être parsé
 * dans app (nstmts > 0).
 */
static void test_file_load_parses_content(void)
{
  // Given
  create_temp_file("Algorithm Test\nVariable x : integer\nBegin\nx <- 100\nEnd\n");

  // When
  int result = file_load(temp_path, &app);

  // Then
  TEST_ASSERT_EQUAL_INT(0, result);
  TEST_ASSERT_GREATER_THAN(0, app.nstmts);

  remove_temp_file();
}

/**
 * @brief Vérifie que file_load lit un fichier de taille significative sans rejet
 * @details L'ancienne limite statique de 1 Mio (buffer de 1048576 octets) dans
 * file_load est levee : la lecture par morceaux dans un buffer dynamique permet
 * de charger des fichiers sources plus volumineux. Ce test utilise un fichier
 * de taille moyenne (25 000 lignes) pour verifier que file_load lit le contenu
 * complet sans rejeter pour cause de taille.
 */
static void test_file_load_large_file(void)
{
  // Given : fichier de ~175 Ko (25 000 lignes de "x <- 1")
  snprintf(temp_path, sizeof(temp_path), "/tmp/pseudo_test_XXXXXX");
  int fd = mkstemp(temp_path);
  if (fd < 0)
  {
    TEST_ASSERT_EQUAL_INT(0, 1);
    return;
  }
  FILE* f = fdopen(fd, "w");
  if (!f)
  {
    close(fd);
    remove(temp_path);
    TEST_ASSERT_EQUAL_INT(0, 1);
    return;
  }
  const char* line = "x <- 1\n";
  for (int i = 0; i < 25000; i++)
    fputs(line, f);
  fclose(f);

  // When
  int result = file_load(temp_path, &app);

  // Then : lecture reussie, contenu parse
  TEST_ASSERT_EQUAL_INT(0, result);
  TEST_ASSERT_GREATER_THAN(1000, app.nstmts);

  remove_temp_file();
}

TEST_GROUP(file_tests);

TEST_SETUP(file_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(file_tests)
{
}

TEST(file_tests, test_file_load_valid)
{
  test_file_load_valid();
}

TEST(file_tests, test_file_load_empty_file)
{
  test_file_load_empty_file();
}

TEST(file_tests, test_file_load_missing_file)
{
  test_file_load_missing_file();
}

TEST(file_tests, test_file_load_parses_content)
{
  test_file_load_parses_content();
}

TEST(file_tests, test_file_load_large_file)
{
  test_file_load_large_file();
}

TEST_GROUP_RUNNER(file_tests)
{
  RUN_TEST_CASE(file_tests, test_file_load_valid);
  RUN_TEST_CASE(file_tests, test_file_load_empty_file);
  RUN_TEST_CASE(file_tests, test_file_load_missing_file);
  RUN_TEST_CASE(file_tests, test_file_load_parses_content);
  RUN_TEST_CASE(file_tests, test_file_load_large_file);
}
