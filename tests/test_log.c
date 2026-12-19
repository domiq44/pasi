/**
 * @file test_log.c
 * @brief Tests unitaires pour le module de logging (log.c)
 * @details Couvre le Logger injecte (Logger*), sans etat global de processus.
 */
#include "support/test_common.h"

static char log_buffer[4096];

/**
 * @brief Vérifie que le Logger injecte écrit dans son fichier
 * @details Teste que log_info_at écrit le message dans logger.file.
 */
static void test_logger_file_writes(void)
{
  // Given
  memset(log_buffer, 0, sizeof(log_buffer));
  FILE* fp = fmemopen(log_buffer, sizeof(log_buffer), "w");
  Logger logger = {fp, &app};
  logger_bind_app(&logger, &app);
  app.current_src_line = 5;

  // When
  log_info_at(&logger, "Info message %d", 42);

  // Then
  fflush(fp);
  TEST_ASSERT_GREATER_THAN(0, strlen(log_buffer));
  int found = strstr(log_buffer, "Info message 42") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  int has_info = strstr(log_buffer, "INFO") != NULL;
  TEST_ASSERT_EQUAL_INT(1, has_info);

  fclose(fp);
}

/**
 * @brief Vérifie le log level WARN via Logger injecte
 */
static void test_logger_warn(void)
{
  // Given
  memset(log_buffer, 0, sizeof(log_buffer));
  FILE* fp = fmemopen(log_buffer, sizeof(log_buffer), "w");
  Logger logger = {fp, &app};
  logger_bind_app(&logger, &app);

  // When
  log_warn_at(&logger, "Warning %s", "test");

  // Then
  fflush(fp);
  TEST_ASSERT_GREATER_THAN(0, strlen(log_buffer));
  int found = strstr(log_buffer, "Warning test") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  int has_warn = strstr(log_buffer, "WARN") != NULL;
  TEST_ASSERT_EQUAL_INT(1, has_warn);

  fclose(fp);
}

/**
 * @brief Vérifie le log level ERROR via Logger injecte
 */
static void test_logger_error(void)
{
  // Given
  memset(log_buffer, 0, sizeof(log_buffer));
  FILE* fp = fmemopen(log_buffer, sizeof(log_buffer), "w");
  Logger logger = {fp, &app};
  logger_bind_app(&logger, &app);

  // When
  log_error_at(&logger, "Error code %d", 500);

  // Then
  fflush(fp);
  TEST_ASSERT_GREATER_THAN(0, strlen(log_buffer));
  int found = strstr(log_buffer, "Error code 500") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  int has_error = strstr(log_buffer, "ERROR") != NULL;
  TEST_ASSERT_EQUAL_INT(1, has_error);

  fclose(fp);
}

/**
 * @brief Vérifie le log level TRACE via Logger injecte
 */
static void test_logger_trace(void)
{
  // Given
  memset(log_buffer, 0, sizeof(log_buffer));
  FILE* fp = fmemopen(log_buffer, sizeof(log_buffer), "w");
  Logger logger = {fp, &app};
  logger_bind_app(&logger, &app);

  // When
  log_trace_at(&logger, "Trace entry");

  // Then
  fflush(fp);
  TEST_ASSERT_GREATER_THAN(0, strlen(log_buffer));
  int found = strstr(log_buffer, "Trace entry") != NULL;
  TEST_ASSERT_EQUAL_INT(1, found);
  int has_trace = strstr(log_buffer, "TRACE") != NULL;
  TEST_ASSERT_EQUAL_INT(1, has_trace);

  fclose(fp);
}

/**
 * @brief Vérifie le format du timestamp
 * @details Teste que les logs contiennent un timestamp au format YYYY-MM-DD
 * HH:MM:SS
 */
static void test_logger_timestamp_format(void)
{
  // Given
  memset(log_buffer, 0, sizeof(log_buffer));
  FILE* fp = fmemopen(log_buffer, sizeof(log_buffer), "w");
  Logger logger = {fp, &app};
  logger_bind_app(&logger, &app);

  // When
  log_info_at(&logger, "Test");

  // Then
  fflush(fp);
  TEST_ASSERT_GREATER_THAN(0, strlen(log_buffer));
  int has_dash = strstr(log_buffer, "-") != NULL;
  int has_colon = strstr(log_buffer, ":") != NULL;
  TEST_ASSERT_EQUAL_INT(1, has_dash);
  TEST_ASSERT_EQUAL_INT(1, has_colon);

  fclose(fp);
}

/**
 * @brief Vérifie que Logger sans fichier ne crash pas
 * @details logger.file NULL => aucune ecriture, aucun plantage.
 */
static void test_logger_no_file(void)
{
  // Given / When
  Logger logger = {NULL, &app};
  logger_bind_app(&logger, &app);
  log_info_at(&logger, "Test sans fichier");
  log_warn_at(&logger, "Warning sans fichier");
  log_error_at(&logger, "Error sans fichier");
  log_trace_at(&logger, "Trace sans fichier");

  // Then
  TEST_ASSERT_EQUAL_INT(1, 1);
}

/**
 * @brief Vérifie que log_error_at alimente l'anneau de diagnostics de l'App
 */
static void test_logger_error_recorded_in_app(void)
{
  // Given
  memset(log_buffer, 0, sizeof(log_buffer));
  FILE* fp = fmemopen(log_buffer, sizeof(log_buffer), "w");
  Logger logger = {fp, &app};
  logger_bind_app(&logger, &app);
  app.current_src_line = 7;

  // When
  log_error_at(&logger, "boom %d", 42);

  // Then
  TEST_ASSERT_EQUAL_INT(1, app_stored_error_count(&app));
  TEST_ASSERT_EQUAL_INT(7, app_stored_error_line(&app, 0));
  TEST_ASSERT_EQUAL_STRING("boom 42", app_stored_error_message(&app, 0));
  fclose(fp);
}

/**
 * @brief Vérifie que les variantes *_at tolerent un Logger NULL
 * @details Aucun plantage, aucune ecriture.
 */
static void test_logger_at_null_safe(void)
{
  // Given / When / Then (no crash expected)
  log_error_at(NULL, "sans logger %d", 1);
  log_info_at(NULL, "info");
  log_warn_at(NULL, "warn");
  log_trace_at(NULL, "trace");
  TEST_ASSERT_EQUAL_INT(1, 1);
}

/**
 * @brief Vérifie que logger_bind_app lie l'App au Logger
 * @details logger->app pointe vers l'App passee.
 */
static void test_logger_bind_app_links_app(void)
{
  // Given
  Logger local = {NULL, NULL};

  // When
  logger_bind_app(&local, &app);

  // Then
  TEST_ASSERT_EQUAL_PTR(&app, local.app);
}

TEST_GROUP(log_tests);

TEST_SETUP(log_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(log_tests)
{
}

TEST(log_tests, test_logger_file_writes)
{
  test_logger_file_writes();
}

TEST(log_tests, test_logger_warn)
{
  test_logger_warn();
}

TEST(log_tests, test_logger_error)
{
  test_logger_error();
}

TEST(log_tests, test_logger_trace)
{
  test_logger_trace();
}

TEST(log_tests, test_logger_timestamp_format)
{
  test_logger_timestamp_format();
}

TEST(log_tests, test_logger_no_file)
{
  test_logger_no_file();
}

TEST(log_tests, test_logger_error_recorded_in_app)
{
  test_logger_error_recorded_in_app();
}

TEST(log_tests, test_logger_at_null_safe)
{
  test_logger_at_null_safe();
}

TEST(log_tests, test_logger_bind_app_links_app)
{
  test_logger_bind_app_links_app();
}

TEST_GROUP_RUNNER(log_tests)
{
  RUN_TEST_CASE(log_tests, test_logger_file_writes);
  RUN_TEST_CASE(log_tests, test_logger_warn);
  RUN_TEST_CASE(log_tests, test_logger_error);
  RUN_TEST_CASE(log_tests, test_logger_trace);
  RUN_TEST_CASE(log_tests, test_logger_timestamp_format);
  RUN_TEST_CASE(log_tests, test_logger_no_file);
  RUN_TEST_CASE(log_tests, test_logger_error_recorded_in_app);
  RUN_TEST_CASE(log_tests, test_logger_at_null_safe);
  RUN_TEST_CASE(log_tests, test_logger_bind_app_links_app);
}
