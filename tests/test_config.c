/**
 * @file test_config.c
 * @brief Tests unitaires pour le module de configuration (config.c)
 */
#include "support/test_common.h"

static Logger* null_logger(void)
{
  static Logger logger = {NULL, NULL};
  return &logger;
}

static void test_config_defaults(void)
{
  // Given
  Config cfg;

  // When
  config_defaults(&cfg);

  // Then
  TEST_ASSERT_EQUAL_INT(CFG_COLOR_BLUE, cfg.code_fg);
  TEST_ASSERT_EQUAL_INT(' ', cfg.key_step);
  TEST_ASSERT_EQUAL_INT('q', cfg.key_quit);
  TEST_ASSERT_EQUAL_INT('a', cfg.key_run);
  TEST_ASSERT_EQUAL_INT('p', cfg.key_pause);
  TEST_ASSERT_EQUAL_INT('r', cfg.key_reset);
  TEST_ASSERT_EQUAL_INT('o', cfg.key_open);
  TEST_ASSERT_EQUAL_INT('b', cfg.key_breakpoint);
  TEST_ASSERT_EQUAL_INT('B', cfg.key_clear_breakpoints);
  TEST_ASSERT_EQUAL_INT('n', cfg.key_step_over);
  TEST_ASSERT_EQUAL_INT('+', cfg.key_speed_up);
  TEST_ASSERT_EQUAL_INT('-', cfg.key_speed_down);
  TEST_ASSERT_EQUAL_INT('w', cfg.key_wrap);
  TEST_ASSERT_EQUAL_INT('h', cfg.key_help);
  TEST_ASSERT_EQUAL_INT('1', cfg.key_copy_code);
  TEST_ASSERT_EQUAL_INT('2', cfg.key_copy_vars);
  TEST_ASSERT_EQUAL_INT('3', cfg.key_copy_results);
  TEST_ASSERT_EQUAL_INT(3, cfg.key_copy_selection);
  TEST_ASSERT_EQUAL_INT(27, cfg.key_clear_selection);
}

static void test_config_color_roundtrip(void)
{
  // Given
  const char* name = "green";

  // When
  int c = config_color_from_name(name);
  const char* back = config_color_name(c);

  // Then
  TEST_ASSERT_EQUAL_STRING("green", back);
}

static void test_config_save_load(void)
{
  // Given
  char path[256];
  snprintf(path, sizeof(path), "/tmp/kilo/test_config_%d.ini", (int) getpid());
  setenv("XDG_CONFIG_HOME", "/tmp/kilo", 1);
  mkdir("/tmp/kilo", 0755);
  mkdir("/tmp/kilo/pasi", 0755);

  Config cfg;
  config_defaults(&cfg);
  cfg.code_fg = CFG_COLOR_RED;
  cfg.kw_fg = CFG_COLOR_YELLOW;
  cfg.kw_bg = CFG_COLOR_BLUE;
  cfg.key_run = 'x';
  cfg.key_open = 'O';
  cfg.key_breakpoint = 'B';
  cfg.key_clear_breakpoints = 'C';
  cfg.key_step_over = 's';
  cfg.key_speed_up = '=';
  cfg.key_speed_down = '_';
  cfg.key_wrap = 'W';
  cfg.key_help = '?';
  cfg.key_copy_code = '7';
  cfg.key_copy_vars = '8';
  cfg.key_copy_results = '9';
  cfg.key_copy_selection = 1;    /* Ctrl+A */
  cfg.key_clear_selection = 127; /* Backspace */

  // When
  config_save(&cfg, null_logger());
  Config loaded;
  config_load(&loaded, null_logger());

  // Then
  TEST_ASSERT_EQUAL_INT(CFG_COLOR_RED, loaded.code_fg);
  TEST_ASSERT_EQUAL_INT(CFG_COLOR_YELLOW, loaded.kw_fg);
  TEST_ASSERT_EQUAL_INT(CFG_COLOR_BLUE, loaded.kw_bg);
  TEST_ASSERT_EQUAL_INT('x', loaded.key_run);
  TEST_ASSERT_EQUAL_INT('O', loaded.key_open);
  TEST_ASSERT_EQUAL_INT('B', loaded.key_breakpoint);
  TEST_ASSERT_EQUAL_INT('C', loaded.key_clear_breakpoints);
  TEST_ASSERT_EQUAL_INT('s', loaded.key_step_over);
  TEST_ASSERT_EQUAL_INT('=', loaded.key_speed_up);
  TEST_ASSERT_EQUAL_INT('_', loaded.key_speed_down);
  TEST_ASSERT_EQUAL_INT('W', loaded.key_wrap);
  TEST_ASSERT_EQUAL_INT('?', loaded.key_help);
  TEST_ASSERT_EQUAL_INT('7', loaded.key_copy_code);
  TEST_ASSERT_EQUAL_INT('8', loaded.key_copy_vars);
  TEST_ASSERT_EQUAL_INT('9', loaded.key_copy_results);
  TEST_ASSERT_EQUAL_INT(1, loaded.key_copy_selection);
  TEST_ASSERT_EQUAL_INT(127, loaded.key_clear_selection);

  unlink(path);
}

static void test_config_last_dir_roundtrip(void)
{
  // Given
  char path[256];
  snprintf(path, sizeof(path), "/tmp/kilo/test_config_last_dir_%d.ini", (int) getpid());
  setenv("XDG_CONFIG_HOME", "/tmp/kilo", 1);
  mkdir("/tmp/kilo", 0755);
  mkdir("/tmp/kilo/pasi", 0755);

  Config cfg;
  config_defaults(&cfg);
  TEST_ASSERT_EQUAL_STRING(".", config_get_last_dir(&cfg));

  // When
  TEST_ASSERT_EQUAL_INT(0, config_set_last_dir(&cfg, "/tmp/mon/repertoire", null_logger()));
  Config loaded;
  config_load(&loaded, null_logger());

  // Then
  TEST_ASSERT_EQUAL_STRING("/tmp/mon/repertoire", config_get_last_dir(&loaded));
  unlink(path);
}

static void test_config_last_dir_empty_value(void)
{
  // Given
  char base_dir[256];
  snprintf(base_dir, sizeof(base_dir), "/tmp/kilo_cfg_empty_%d", (int) getpid());
  char pasi_dir[512];
  snprintf(pasi_dir, sizeof(pasi_dir), "%s/pasi", base_dir);
  char path[1024];
  snprintf(path, sizeof(path), "%s/config.ini", pasi_dir);
  setenv("XDG_CONFIG_HOME", base_dir, 1);
  mkdir(base_dir, 0755);
  mkdir(pasi_dir, 0755);
  FILE* file = fopen(path, "w");
  fprintf(file, "[browser]\nlast_dir=\n");
  fclose(file);

  // When
  Config cfg;
  config_load(&cfg, null_logger());

  // Then : valeur vide ignoree, defaut conserve
  TEST_ASSERT_EQUAL_STRING(".", config_get_last_dir(&cfg));
  unlink(path);
  rmdir(pasi_dir);
  rmdir(base_dir);
}

static void test_config_path_home_fallback(void)
{
  // Given : pas de XDG_CONFIG_HOME, seulement HOME
  unsetenv("XDG_CONFIG_HOME");
  setenv("HOME", "/tmp/kilo_home_cfg", 1);
  mkdir("/tmp/kilo_home_cfg", 0755);
  mkdir("/tmp/kilo_home_cfg/.config", 0755);

  // When
  const char* cfg_path = config_get_path();

  // Then
  TEST_ASSERT_EQUAL_STRING("/tmp/kilo_home_cfg/.config/pasi/config.ini", cfg_path);
}

static void test_config_get_last_dir_empty(void)
{
  // Given
  Config cfg;
  config_defaults(&cfg);
  cfg.last_dir[0] = '\0';

  // When
  const char* dir = config_get_last_dir(&cfg);

  // Then : repli sur "." quand vide
  TEST_ASSERT_EQUAL_STRING(".", dir);
}

static void test_config_set_last_dir_invalid(void)
{
  // Given
  Config cfg;
  config_defaults(&cfg);

  // When / Then : arguments invalides rejetes
  TEST_ASSERT_EQUAL_INT(-1, config_set_last_dir(NULL, NULL, null_logger()));
  TEST_ASSERT_EQUAL_INT(-1, config_set_last_dir(&cfg, NULL, null_logger()));
  TEST_ASSERT_EQUAL_INT(-1, config_set_last_dir(&cfg, "", null_logger()));
}

/**
 * @brief Vérifie le repli des couleurs inconnues sur blanc
 * @details Teste que config_color_from_name() retourne CFG_COLOR_WHITE pour
 * un nom inconnu et pour NULL
 */
static void test_config_color_unknown_fallback(void)
{
  // Given
  const char* unknown_name = "notacolor";

  // When
  int unknown_color = config_color_from_name(unknown_name);
  int null_color = config_color_from_name(NULL);

  // Then
  TEST_ASSERT_EQUAL_INT(CFG_COLOR_WHITE, unknown_color);
  TEST_ASSERT_EQUAL_INT(CFG_COLOR_WHITE, null_color);
}

/**
 * @brief Vérifie l'aller-retour de toutes les couleurs nommées
 * @details Teste que chaque nom (black..white) survit à
 * config_color_from_name + config_color_name
 */
static void test_config_color_all_roundtrip(void)
{
  // Given
  const char* names[] = {"black", "red", "green", "yellow", "blue", "magenta", "cyan", "white"};

  // When / Then
  for (int name_idx = 0; name_idx < 8; name_idx++)
  {
    TEST_ASSERT_EQUAL_STRING(names[name_idx],
                             config_color_name(config_color_from_name(names[name_idx])));
  }
}

/**
 * @brief Vérifie le parsing des noms symboliques de touches dans le fichier INI
 * @details Teste que "space", "escape" et "ctrl_c" sont reconnus comme valeurs
 * de raccourcis, et qu'un raccourci vide conserve la valeur par défaut.
 */
static void test_config_load_shortcut_symbolic_names(void)
{
  // Given
  char base_dir[256];
  snprintf(base_dir, sizeof(base_dir), "/tmp/kilo_cfg_sym_%d", (int) getpid());
  char pasi_dir[512];
  snprintf(pasi_dir, sizeof(pasi_dir), "%s/pasi", base_dir);
  char path[1024];
  snprintf(path, sizeof(path), "%s/config.ini", pasi_dir);
  setenv("XDG_CONFIG_HOME", base_dir, 1);
  mkdir(base_dir, 0755);
  mkdir(pasi_dir, 0755);
  FILE* file = fopen(path, "w");
  fprintf(file, "[shortcuts]\n");
  fprintf(file, "step=space\n");
  fprintf(file, "quit=escape\n");
  fprintf(file, "copy_selection=ctrl_c\n");
  fprintf(file, "clear_selection=\n");
  fclose(file);

  // When
  Config cfg;
  config_load(&cfg, null_logger());

  // Then
  TEST_ASSERT_EQUAL_INT(' ', cfg.key_step);
  TEST_ASSERT_EQUAL_INT(27, cfg.key_quit);
  TEST_ASSERT_EQUAL_INT(3, cfg.key_copy_selection);
  /* clear_selection vide => défaut conservé (Escape = 27) */
  TEST_ASSERT_EQUAL_INT(27, cfg.key_clear_selection);
  unlink(path);
}

/**
 * @brief Vérifie le chargement de raccourcis personnalisés pour toutes les touches
 * @details Chaque touche configurable doit pouvoir être surchargée via le fichier INI.
 */
static void test_config_load_all_shortcuts_custom(void)
{
  // Given
  char base_dir[256];
  snprintf(base_dir, sizeof(base_dir), "/tmp/kilo_cfg_all_%d", (int) getpid());
  char pasi_dir[512];
  snprintf(pasi_dir, sizeof(pasi_dir), "%s/pasi", base_dir);
  char path[1024];
  snprintf(path, sizeof(path), "%s/config.ini", pasi_dir);
  setenv("XDG_CONFIG_HOME", base_dir, 1);
  mkdir(base_dir, 0755);
  mkdir(pasi_dir, 0755);
  FILE* file = fopen(path, "w");
  fprintf(file, "[shortcuts]\n");
  fprintf(file, "step=1\n");
  fprintf(file, "run=2\n");
  fprintf(file, "pause=3\n");
  fprintf(file, "reset=4\n");
  fprintf(file, "quit=5\n");
  fprintf(file, "open=6\n");
  fprintf(file, "breakpoint=7\n");
  fprintf(file, "clear_breakpoints=8\n");
  fprintf(file, "step_over=9\n");
  fprintf(file, "speed_up=+\n");
  fprintf(file, "speed_down=-\n");
  fprintf(file, "wrap=w\n");
  fprintf(file, "help=?\n");
  fprintf(file, "copy_code=q\n");
  fprintf(file, "copy_vars=w\n");
  fprintf(file, "copy_results=e\n");
  fclose(file);

  // When
  Config cfg;
  config_load(&cfg, null_logger());

  // Then
  TEST_ASSERT_EQUAL_INT('1', cfg.key_step);
  TEST_ASSERT_EQUAL_INT('2', cfg.key_run);
  TEST_ASSERT_EQUAL_INT('3', cfg.key_pause);
  TEST_ASSERT_EQUAL_INT('4', cfg.key_reset);
  TEST_ASSERT_EQUAL_INT('5', cfg.key_quit);
  TEST_ASSERT_EQUAL_INT('6', cfg.key_open);
  TEST_ASSERT_EQUAL_INT('7', cfg.key_breakpoint);
  TEST_ASSERT_EQUAL_INT('8', cfg.key_clear_breakpoints);
  TEST_ASSERT_EQUAL_INT('9', cfg.key_step_over);
  TEST_ASSERT_EQUAL_INT('+', cfg.key_speed_up);
  TEST_ASSERT_EQUAL_INT('-', cfg.key_speed_down);
  TEST_ASSERT_EQUAL_INT('w', cfg.key_wrap);
  TEST_ASSERT_EQUAL_INT('?', cfg.key_help);
  TEST_ASSERT_EQUAL_INT('q', cfg.key_copy_code);
  TEST_ASSERT_EQUAL_INT('w', cfg.key_copy_vars);
  TEST_ASSERT_EQUAL_INT('e', cfg.key_copy_results);
  unlink(path);
}

/**
 * @brief Vérifie la création du fichier par défaut au premier lancement
 * @details Teste que config_load() sans fichier existant retourne 1,
 * applique les défauts et crée le fichier de configuration
 */
static void test_config_load_missing_creates_defaults(void)
{
  // Given
  char base_dir[256];
  snprintf(base_dir, sizeof(base_dir), "/tmp/kilo_cfg_missing_%d", (int) getpid());
  char path[512];
  snprintf(path, sizeof(path), "%s/pasi/config.ini", base_dir);
  setenv("XDG_CONFIG_HOME", base_dir, 1);

  // When
  Config cfg;
  int created = config_load(&cfg, null_logger());

  // Then
  TEST_ASSERT_EQUAL_INT(1, created);
  TEST_ASSERT_EQUAL_INT(CFG_COLOR_BLUE, cfg.code_fg);
  TEST_ASSERT_EQUAL_INT('q', cfg.key_quit);
  TEST_ASSERT_EQUAL_INT(0, access(path, F_OK));
  unlink(path);
}

/**
 * @brief Vérifie la validation du chargement : valeur invalide = défaut gardé
 * @details Une couleur inconnue et un raccourci vide dans le .ini ne doivent
 * pas écraser les valeurs par défaut (avertissement loggé), alors que les
 * valeurs valides du même fichier s'appliquent.
 */
static void test_config_load_invalid_values_keep_defaults(void)
{
  // Given
  char base_dir[256];
  snprintf(base_dir, sizeof(base_dir), "/tmp/kilo_cfg_invalid_%d", (int) getpid());
  char pasi_dir[512];
  snprintf(pasi_dir, sizeof(pasi_dir), "%s/pasi", base_dir);
  char path[1024];
  snprintf(path, sizeof(path), "%s/config.ini", pasi_dir);
  setenv("XDG_CONFIG_HOME", base_dir, 1);
  mkdir(base_dir, 0755);
  mkdir(pasi_dir, 0755);
  FILE* file = fopen(path, "w");
  fprintf(file, "[colors]\ncode_fg=notacolor\nresult_fg=cyan\n");
  fprintf(file, "[shortcuts]\nstep=\nrun=z\n");
  fclose(file);

  // When
  Config cfg;
  config_load(&cfg, null_logger());

  // Then
  TEST_ASSERT_EQUAL_INT(CFG_COLOR_BLUE, cfg.code_fg);
  TEST_ASSERT_EQUAL_INT(CFG_COLOR_CYAN, cfg.result_fg);
  TEST_ASSERT_EQUAL_INT(' ', cfg.key_step);
  TEST_ASSERT_EQUAL_INT('z', cfg.key_run);
  TEST_ASSERT_EQUAL_INT(1, config_color_is_valid("red"));
  TEST_ASSERT_EQUAL_INT(0, config_color_is_valid("notacolor"));
  TEST_ASSERT_EQUAL_INT(0, config_color_is_valid(NULL));
  unlink(path);
}

/**
 * @brief Vérifie le repli de config_color_name pour une valeur inconnue
 * @details Un code couleur hors table retourne "white" (jamais NULL ni
 * chaîne vide), pour que config_save reste toujours produisible.
 */
static void test_config_color_name_unknown_fallback(void)
{
  TEST_ASSERT_EQUAL_STRING("white", config_color_name(999));
  TEST_ASSERT_EQUAL_STRING("white", config_color_name(-1));
}

TEST_GROUP(config_tests);

TEST_SETUP(config_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(config_tests)
{
}

TEST(config_tests, test_config_defaults)
{
  test_config_defaults();
}

TEST(config_tests, test_config_color_roundtrip)
{
  test_config_color_roundtrip();
}

TEST(config_tests, test_config_save_load)
{
  test_config_save_load();
}

TEST(config_tests, test_config_last_dir_roundtrip)
{
  test_config_last_dir_roundtrip();
}

TEST(config_tests, test_config_last_dir_empty_value)
{
  test_config_last_dir_empty_value();
}

TEST(config_tests, test_config_path_home_fallback)
{
  test_config_path_home_fallback();
}

TEST(config_tests, test_config_get_last_dir_empty)
{
  test_config_get_last_dir_empty();
}

TEST(config_tests, test_config_set_last_dir_invalid)
{
  test_config_set_last_dir_invalid();
}

TEST(config_tests, test_config_color_unknown_fallback)
{
  test_config_color_unknown_fallback();
}

TEST(config_tests, test_config_color_all_roundtrip)
{
  test_config_color_all_roundtrip();
}

TEST(config_tests, test_config_load_shortcut_symbolic_names)
{
  test_config_load_shortcut_symbolic_names();
}

TEST(config_tests, test_config_load_all_shortcuts_custom)
{
  test_config_load_all_shortcuts_custom();
}

TEST(config_tests, test_config_load_missing_creates_defaults)
{
  test_config_load_missing_creates_defaults();
}

TEST(config_tests, test_config_load_invalid_values_keep_defaults)
{
  test_config_load_invalid_values_keep_defaults();
}

TEST(config_tests, test_config_color_name_unknown_fallback)
{
  test_config_color_name_unknown_fallback();
}

TEST_GROUP_RUNNER(config_tests)
{
  RUN_TEST_CASE(config_tests, test_config_defaults);
  RUN_TEST_CASE(config_tests, test_config_color_roundtrip);
  RUN_TEST_CASE(config_tests, test_config_save_load);
  RUN_TEST_CASE(config_tests, test_config_last_dir_roundtrip);
  RUN_TEST_CASE(config_tests, test_config_last_dir_empty_value);
  RUN_TEST_CASE(config_tests, test_config_path_home_fallback);
  RUN_TEST_CASE(config_tests, test_config_get_last_dir_empty);
  RUN_TEST_CASE(config_tests, test_config_set_last_dir_invalid);
  RUN_TEST_CASE(config_tests, test_config_color_unknown_fallback);
  RUN_TEST_CASE(config_tests, test_config_color_all_roundtrip);
  RUN_TEST_CASE(config_tests, test_config_load_shortcut_symbolic_names);
  RUN_TEST_CASE(config_tests, test_config_load_all_shortcuts_custom);
  RUN_TEST_CASE(config_tests, test_config_load_missing_creates_defaults);
  RUN_TEST_CASE(config_tests, test_config_load_invalid_values_keep_defaults);
  RUN_TEST_CASE(config_tests, test_config_color_name_unknown_fallback);
}
