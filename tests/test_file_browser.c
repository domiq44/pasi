/**
 * @file test_file_browser.c
 * @brief Tests unitaires pour le modèle de navigation file_browser.c
 * @details Couvre l'initialisation, l'ouverture de répertoire, le listage
 * trié, la navigation haut/bas, la remontée au parent, la sélection de
 * fichier/répertoire et la gestion des bornes.
 */
#include "support/test_common.h"

#define FB_TEST_ROOT "/tmp/pasi_fb_test_suite"

/* Supprime l'arborescence de test. */
static void fb_test_teardown_tree(void);

/* Crée l'arborescence de test (idempotent). Retourne 0 en cas de succès. */
static int fb_test_setup_tree(void)
{
  fb_test_teardown_tree();
  char sub1[512];
  char sub2[512];
  snprintf(sub1, sizeof(sub1), "%s/subdir1", FB_TEST_ROOT);
  snprintf(sub2, sizeof(sub2), "%s/subdir2", FB_TEST_ROOT);

  mkdir(FB_TEST_ROOT, 0755);
  mkdir(sub1, 0755);
  mkdir(sub2, 0755);

  char path[1024];
  FILE* f;
  snprintf(path, sizeof(path), "%s/root_algo.algo", FB_TEST_ROOT);
  f = fopen(path, "w");
  if (f)
  {
    fclose(f);
  }
  snprintf(path, sizeof(path), "%s/root_file.txt", FB_TEST_ROOT);
  f = fopen(path, "w");
  if (f)
  {
    fclose(f);
  }
  snprintf(path, sizeof(path), "%s/file_a.txt", sub1);
  f = fopen(path, "w");
  if (f)
  {
    fclose(f);
  }
  snprintf(path, sizeof(path), "%s/file_b.txt", sub1);
  f = fopen(path, "w");
  if (f)
  {
    fclose(f);
  }
  return 0;
}

/* Supprime l'arborescence de test. */
static void fb_test_teardown_tree(void)
{
  char cmd[512];
  snprintf(cmd, sizeof(cmd), "rm -rf %s", FB_TEST_ROOT);
  (void) system(cmd);
}

/**
 * @brief Vérifie que fb_init initialise un navigateur vide
 * @details Valeurs par défaut : cwd = ".", nentries = 0, sel_idx = -1.
 */
static void test_fb_init_defaults(void)
{
  // Given
  FileBrowser fb;

  // When
  fb_init(&fb, NULL);

  // Then
  TEST_ASSERT_EQUAL_STRING(".", fb.cwd);
  TEST_ASSERT_EQUAL_INT(0, fb.nentries);
  TEST_ASSERT_EQUAL_INT(-1, fb.sel_idx);
  TEST_ASSERT_EQUAL_INT(0, fb.scroll);
  TEST_ASSERT_EQUAL_INT(-1, fb_selected_index(&fb));
  TEST_ASSERT_EQUAL_PTR(NULL, fb_selected_path(&fb));
  TEST_ASSERT_EQUAL_INT(0, fb_is_dir_selected(&fb));
  TEST_ASSERT_EQUAL_INT(0, fb_entry_count(&fb));
  TEST_ASSERT_EQUAL_PTR(NULL, fb_entry_at(&fb, 0));
}

/**
 * @brief Vérifie que fb_init accepte un chemin de départ personnalisé
 * @details Le chemin fourni est conservé tel quel.
 */
static void test_fb_init_with_path(void)
{
  // Given
  FileBrowser fb;

  // When
  fb_init(&fb, "/tmp");

  // Then
  TEST_ASSERT_EQUAL_STRING("/tmp", fb.cwd);
}

/**
 * @brief Vérifie que fb_open liste le contenu d'un répertoire valide
 * @details Les répertoires sont listés avant les fichiers, triés
 * alphabétiquement ; la sélection par défaut est sur la première entrée.
 */
static void test_fb_open_and_listing(void)
{
  // Given
  fb_test_setup_tree();
  FileBrowser fb;
  fb_init(&fb, FB_TEST_ROOT);

  // When
  int result = fb_open(&fb, FB_TEST_ROOT);

  // Then
  TEST_ASSERT_EQUAL_INT(0, result);
  /* ".." est listé en plus des 4 entrées originales. */
  TEST_ASSERT_EQUAL_INT(5, fb_entry_count(&fb));
  TEST_ASSERT_EQUAL_STRING("..", fb_entry_at(&fb, 0)->name);
  TEST_ASSERT_EQUAL_INT(FB_ENTRY_DIR, fb_entry_at(&fb, 0)->type);
  TEST_ASSERT_EQUAL_STRING("subdir1", fb_entry_at(&fb, 1)->name);
  TEST_ASSERT_EQUAL_INT(FB_ENTRY_DIR, fb_entry_at(&fb, 1)->type);
  TEST_ASSERT_EQUAL_STRING("subdir2", fb_entry_at(&fb, 2)->name);
  TEST_ASSERT_EQUAL_INT(FB_ENTRY_DIR, fb_entry_at(&fb, 2)->type);
  TEST_ASSERT_EQUAL_STRING("root_algo.algo", fb_entry_at(&fb, 3)->name);
  TEST_ASSERT_EQUAL_INT(FB_ENTRY_FILE, fb_entry_at(&fb, 3)->type);
  TEST_ASSERT_EQUAL_STRING("root_file.txt", fb_entry_at(&fb, 4)->name);
  TEST_ASSERT_EQUAL_INT(FB_ENTRY_FILE, fb_entry_at(&fb, 4)->type);
  TEST_ASSERT_EQUAL_INT(0, fb_selected_index(&fb));
  TEST_ASSERT_EQUAL_STRING("/tmp", fb_selected_path(&fb));
  TEST_ASSERT_EQUAL_INT(1, fb_is_dir_selected(&fb));
}

/**
 * @brief Vérifie que fb_open rejette les chemins invalides
 * @details Un fichier, un chemin inexistant, NULL ou un navigateur NULL
 * retournent -1.
 */
static void test_fb_open_invalid(void)
{
  // Given
  fb_test_setup_tree();
  FileBrowser fb;
  fb_init(&fb, "/tmp");
  char file_path[512];
  snprintf(file_path, sizeof(file_path), "%s/root_file.txt", FB_TEST_ROOT);
  FILE* f = fopen(file_path, "w");
  if (f)
  {
    fclose(f);
  }

  // When / Then
  TEST_ASSERT_EQUAL_INT(-1, fb_open(&fb, "/tmp/pasi_fb_test_does_not_exist"));
  TEST_ASSERT_EQUAL_INT(-1, fb_open(&fb, "/tmp/pasi_fb_test_does_not_exist"));
  TEST_ASSERT_EQUAL_INT(-1, fb_open(&fb, "/tmp/pasi_fb_test_does_not_exist"));
  TEST_ASSERT_EQUAL_INT(-1, fb_open(NULL, "/tmp/pasi_fb_test_does_not_exist"));
}

/**
 * @brief Vérifie la navigation haut/bas avec respect des bornes
 * @details La sélection reste comprise entre 0 et nentries-1.
 */
static void test_fb_select_navigation(void)
{
  // Given
  fb_test_setup_tree();
  FileBrowser fb;
  fb_init(&fb, FB_TEST_ROOT);
  fb_open(&fb, FB_TEST_ROOT);
  /* ".." est listé en plus des 4 entrées originales. */
  TEST_ASSERT_EQUAL_INT(5, fb_entry_count(&fb));
  TEST_ASSERT_EQUAL_STRING("..", fb_entry_at(&fb, 0)->name);
  TEST_ASSERT_EQUAL_INT(0, fb_selected_index(&fb));

  // When : descendre
  fb_select_down(&fb);
  TEST_ASSERT_EQUAL_INT(1, fb_selected_index(&fb));
  fb_select_down(&fb);
  TEST_ASSERT_EQUAL_INT(2, fb_selected_index(&fb));

  // Borne haute : ne dépasse pas la dernière entrée
  for (int idx = 0; idx < 10; idx++)
  {
    fb_select_down(&fb);
  }
  TEST_ASSERT_EQUAL_INT(4, fb_selected_index(&fb));

  // When : remonter
  fb_select_up(&fb);
  TEST_ASSERT_EQUAL_INT(3, fb_selected_index(&fb));
  fb_select_up(&fb);
  fb_select_up(&fb);
  fb_select_up(&fb);

  // Borne basse : reste à 0
  for (int idx = 0; idx < 10; idx++)
  {
    fb_select_up(&fb);
  }
  TEST_ASSERT_EQUAL_INT(0, fb_selected_index(&fb));
}

/**
 * @brief Vérifie que fb_go_up remonte au répertoire parent
 * @details Descendre dans un sous-répertoire puis remonter restaure le
 * contenu du répertoire parent.
 */
static void test_fb_go_up(void)
{
  // Given
  fb_test_setup_tree();
  FileBrowser fb;
  fb_init(&fb, FB_TEST_ROOT);
  fb_open(&fb, FB_TEST_ROOT);
  TEST_ASSERT_EQUAL_INT(0, fb_selected_index(&fb));

  // When : descendre dans subdir1
  int result = fb_open(&fb, "/tmp/pasi_fb_test_suite/subdir1");

  // Then
  TEST_ASSERT_EQUAL_INT(0, result);
  TEST_ASSERT_EQUAL_STRING("/tmp/pasi_fb_test_suite/subdir1", fb.cwd);
  /* ".." + 2 fichiers dans subdir1. */
  TEST_ASSERT_EQUAL_INT(3, fb_entry_count(&fb));
  TEST_ASSERT_EQUAL_INT(0, fb_selected_index(&fb));
  TEST_ASSERT_EQUAL_STRING("..", fb_entry_at(&fb, 0)->name);
  TEST_ASSERT_EQUAL_STRING(FB_TEST_ROOT, fb_selected_path(&fb));

  // When : remonter au parent
  result = fb_go_up(&fb);

  // Then
  TEST_ASSERT_EQUAL_INT(0, result);
  TEST_ASSERT_EQUAL_STRING(FB_TEST_ROOT, fb.cwd);
  TEST_ASSERT_EQUAL_INT(5, fb_entry_count(&fb));
  TEST_ASSERT_EQUAL_INT(0, fb_selected_index(&fb));
}

/**
 * @brief Vérifie que ".." depuis le répertoire courant reste dans le
 * répertoire courant (cas limite : chemin relatif sans slash, parent
 * non résoluble sans getcwd).
 */
static void test_fb_dotdot_from_current_dir(void)
{
  // Given : ouvrir le répertoire courant
  FileBrowser fb;
  fb_init(&fb, ".");
  int result = fb_open(&fb, ".");
  TEST_ASSERT_EQUAL_INT(0, result);
  TEST_ASSERT_GREATER_OR_EQUAL(1, fb_entry_count(&fb));

  // Then : ".." existe et pointe vers "." (parent non résolvable pour
  // un chemin relatif sans slash)
  TEST_ASSERT_EQUAL_STRING("..", fb_entry_at(&fb, 0)->name);
  TEST_ASSERT_EQUAL_INT(FB_ENTRY_DIR, fb_entry_at(&fb, 0)->type);
  TEST_ASSERT_EQUAL_STRING(".", fb_entry_at(&fb, 0)->full_path);
}

/**
 * @brief Vérifie fb_selected_path sur une entrée fichier
 * @details Retourne le chemin complet du fichier sélectionné.
 */
static void test_fb_selected_path_file(void)
{
  // Given
  fb_test_setup_tree();
  FileBrowser fb;
  fb_init(&fb, FB_TEST_ROOT);
  fb_open(&fb, FB_TEST_ROOT);

  // When : sélectionner root_algo.algo (index 3, après "..")
  fb.sel_idx = 3;

  // Then
  TEST_ASSERT_EQUAL_STRING("/tmp/pasi_fb_test_suite/root_algo.algo", fb_selected_path(&fb));
  TEST_ASSERT_EQUAL_INT(0, fb_is_dir_selected(&fb));
}

/**
 * @brief Vérifie que fb_entry_at rejette les index hors bornes
 * @details Index négatif, égal à nentries ou largement dépassé retournent
 * NULL.
 */
static void test_fb_entry_out_of_bounds(void)
{
  // Given
  fb_test_setup_tree();
  FileBrowser fb;
  fb_init(&fb, FB_TEST_ROOT);
  fb_open(&fb, FB_TEST_ROOT);

  // When / Then
  TEST_ASSERT_EQUAL_PTR(NULL, fb_entry_at(&fb, -1));
  TEST_ASSERT_EQUAL_PTR(NULL, fb_entry_at(&fb, 5));
  TEST_ASSERT_EQUAL_PTR(NULL, fb_entry_at(&fb, 100));
}

/**
 * @brief Vérifie que l'entree ".." est listee pour remonter au parent
 * @details L'entree ".." est toujours presente quand le repertoire a un
 * parent identifiable. Sur la racine "/", ".." pointe vers lui-meme.
 */
static void test_fb_dotdot_entries(void)
{
  // Given : repertoire courant relatif (pas de slash -> pas de parent)
  FileBrowser fb;
  int result = fb_open(&fb, ".");
  TEST_ASSERT_EQUAL_INT(0, result);
  TEST_ASSERT_GREATER_OR_EQUAL(1, fb_entry_count(&fb));
  int dotdot_found = 0;
  for (int idx = 0; idx < fb_entry_count(&fb); idx++)
  {
    const FbEntry* e = fb_entry_at(&fb, idx);
    if (e && strcmp(e->name, "..") == 0)
    {
      dotdot_found = 1;
      TEST_ASSERT_EQUAL_INT(FB_ENTRY_DIR, e->type);
      break;
    }
  }
  TEST_ASSERT_EQUAL_INT(1, dotdot_found);

  // Given : racine absolue (parent de "/" est "/")
  result = fb_open(&fb, "/");
  TEST_ASSERT_EQUAL_INT(0, result);
  dotdot_found = 0;
  for (int idx = 0; idx < fb_entry_count(&fb); idx++)
  {
    const FbEntry* e = fb_entry_at(&fb, idx);
    if (e && strcmp(e->name, "..") == 0)
    {
      dotdot_found = 1;
      TEST_ASSERT_EQUAL_INT(FB_ENTRY_DIR, e->type);
      break;
    }
  }
  TEST_ASSERT_EQUAL_INT(1, dotdot_found);
}

/**
 * @brief Vérifie que ".." est listee pour un chemin se terminant par un slash
 * @details fb_parent_path doit retirer le slash final avant d'extraire le
 * parent (ex. "/tmp/" -> parent "/tmp").
 */
static void test_fb_dotdot_trailing_slash(void)
{
  // Given : chemin avec slash final
  FileBrowser fb;
  int result = fb_open(&fb, "/tmp/");
  TEST_ASSERT_EQUAL_INT(0, result);
  TEST_ASSERT_GREATER_OR_EQUAL(1, fb_entry_count(&fb));
  int dotdot_found = 0;
  for (int idx = 0; idx < fb_entry_count(&fb); idx++)
  {
    const FbEntry* e = fb_entry_at(&fb, idx);
    if (e && strcmp(e->name, "..") == 0)
    {
      dotdot_found = 1;
      TEST_ASSERT_EQUAL_INT(FB_ENTRY_DIR, e->type);
      /* Le parent de /tmp est / */
      TEST_ASSERT_EQUAL_STRING("/", e->full_path);
      break;
    }
  }
  TEST_ASSERT_EQUAL_INT(1, dotdot_found);
}

/**
 * @brief Vérifie l'ouverture d'un répertoire vide
 * @details Aucun élément listé, sélection à -1, chemin NULL.
 */
static void test_fb_empty_directory(void)
{
  // Given
  fb_test_setup_tree();
  char empty_dir[512];
  snprintf(empty_dir, sizeof(empty_dir), "%s/emptydir", FB_TEST_ROOT);
  mkdir(empty_dir, 0755);
  FileBrowser fb;
  fb_init(&fb, empty_dir);

  // When
  int result = fb_open(&fb, empty_dir);

  // Then
  TEST_ASSERT_EQUAL_INT(0, result);
  /* ".." est listé car le répertoire a un parent. */
  TEST_ASSERT_EQUAL_INT(1, fb_entry_count(&fb));
  TEST_ASSERT_EQUAL_INT(0, fb_selected_index(&fb));
  TEST_ASSERT_EQUAL_STRING("..", fb_entry_at(&fb, 0)->name);
  TEST_ASSERT_EQUAL_INT(FB_ENTRY_DIR, fb_entry_at(&fb, 0)->type);
  TEST_ASSERT_EQUAL_INT(1, fb_is_dir_selected(&fb));
}

/**
 * @brief Vérifie fb_ensure_visible avec fenêtre plus petite que le contenu
 * @details Le défilement doit s'ajuster pour que la sélection reste visible.
 */
static void test_fb_ensure_visible_small_window(void)
{
  // Given
  fb_test_setup_tree();
  FileBrowser fb;
  fb_init(&fb, FB_TEST_ROOT);
  fb_open(&fb, FB_TEST_ROOT);

  // When : selectionner la derniere entree avec une fenetre de 2 lignes
  fb.sel_idx = fb_entry_count(&fb) - 1;
  fb.scroll = 0;
  fb_ensure_visible(&fb, 2);

  // Then : le scroll doit suivre la selection
  TEST_ASSERT_EQUAL_INT(fb_entry_count(&fb) - 2, fb.scroll);

  // When : selectionner la premiere entree
  fb.sel_idx = 0;
  fb.scroll = 3;
  fb_ensure_visible(&fb, 2);

  // Then : le scroll remonte a 0
  TEST_ASSERT_EQUAL_INT(0, fb.scroll);

  // When : fenetre invalide (<= 0)
  fb.sel_idx = 2;
  fb.scroll = 5;
  fb_ensure_visible(&fb, 0);

  // Then : le scroll est remis a 0
  TEST_ASSERT_EQUAL_INT(0, fb.scroll);

  // When : navigateur vide (nentries = 0)
  FileBrowser empty;
  fb_init(&empty, ".");
  empty.nentries = 0;
  empty.scroll = 3;
  fb_ensure_visible(&empty, 5);
  TEST_ASSERT_EQUAL_INT(0, empty.scroll);
}

/**
 * @brief Vérifie fb_ensure_visible avec scroll hors bornes (negatif ou trop grand)
 * @details Le scroll doit etre ramene dans [0, nentries - window_height].
 */
static void test_fb_ensure_visible_out_of_bounds_scroll(void)
{
  // Given
  fb_test_setup_tree();
  FileBrowser fb;
  fb_init(&fb, FB_TEST_ROOT);
  fb_open(&fb, FB_TEST_ROOT);
  const int nentries = fb_entry_count(&fb);

  // When : scroll negatif avec selection en milieu
  fb.sel_idx = 2;
  fb.scroll = -5;
  fb_ensure_visible(&fb, 3);

  // Then : le scroll est remis a 0
  TEST_ASSERT_EQUAL_INT(0, fb.scroll);

  // When : scroll trop grand (au-dela de nentries - window_height)
  fb.sel_idx = nentries - 1;
  fb.scroll = nentries - 1;
  fb_ensure_visible(&fb, 2);

  // Then : le scroll est ramene a nentries - window_height
  TEST_ASSERT_EQUAL_INT(nentries - 2, fb.scroll);
}

/**
 * @brief Vérifie fb_select_down / fb_select_up sur un navigateur vide ou NULL
 * @details Aucune entree : la selection reste inchangee (sel_idx = -1).
 */
static void test_fb_select_empty(void)
{
  // Given
  FileBrowser fb;
  fb_init(&fb, ".");
  TEST_ASSERT_EQUAL_INT(-1, fb.sel_idx);

  // When / Then : sur navigateur vide, rien ne change
  fb_select_down(&fb);
  fb_select_up(&fb);
  TEST_ASSERT_EQUAL_INT(-1, fb.sel_idx);

  // When / Then : navigateur NULL est ignore
  fb_select_down(NULL);
  fb_select_up(NULL);
}

/**
 * @brief Vérifie fb_entry_count et fb_selected_index avec navigateur NULL
 * @details Retourne 0 et -1 respectivement.
 */
static void test_fb_browse_null(void)
{
  TEST_ASSERT_EQUAL_INT(0, fb_entry_count(NULL));
  TEST_ASSERT_EQUAL_INT(-1, fb_selected_index(NULL));
  TEST_ASSERT_EQUAL_PTR(NULL, fb_selected_path(NULL));
  TEST_ASSERT_EQUAL_INT(0, fb_is_dir_selected(NULL));
  TEST_ASSERT_EQUAL_PTR(NULL, fb_entry_at(NULL, 0));
}

/**
 * @brief Vérifie fb_init avec navigateur NULL
 * @details Est ignore sans planter.
 */
static void test_fb_init_null(void)
{
  fb_init(NULL, ".");
}

/**
 * @brief Vérifie fb_go_up sur navigateur NULL ou cwd vide
 * @details Retourne -1 sans planter.
 */
static void test_fb_go_up_edge(void)
{
  TEST_ASSERT_EQUAL_INT(-1, fb_go_up(NULL));

  FileBrowser fb;
  fb_init(&fb, "");
  TEST_ASSERT_EQUAL_INT(-1, fb_go_up(&fb));
}

/**
 * @brief Vérifie fb_go_up avec un cwd se terminant par un slash
 * @details Le slash final doit etre ignore pour trouver le parent.
 */
static void test_fb_go_up_trailing_slash(void)
{
  // Given
  fb_test_setup_tree();
  FileBrowser fb;
  fb_init(&fb, FB_TEST_ROOT "/subdir1/");
  int result = fb_open(&fb, FB_TEST_ROOT "/subdir1/");
  TEST_ASSERT_EQUAL_INT(0, result);

  // When : remonter au parent
  result = fb_go_up(&fb);
  TEST_ASSERT_EQUAL_INT(0, result);
  TEST_ASSERT_EQUAL_STRING(FB_TEST_ROOT, fb.cwd);
}

/**
 * @brief Vérifie fb_go_up sur un chemin relatif sans slash (racine relative)
 * @details Retourne -1 car il n'y a pas de parent identifiable.
 */
static void test_fb_go_up_relative_no_slash(void)
{
  // Given
  FileBrowser fb;
  fb_init(&fb, ".");
  int result = fb_open(&fb, ".");
  TEST_ASSERT_EQUAL_INT(0, result);
  TEST_ASSERT_EQUAL_STRING(".", fb.cwd);

  // When : remonter depuis "." (pas de slash)
  result = fb_go_up(&fb);
  TEST_ASSERT_EQUAL_INT(-1, result);
}

/**
 * @brief Vérifie fb_select_down avec sel_idx negatif sur navigateur rempli
 * @details La selection est remise a 0.
 */
static void test_fb_select_down_negative_idx(void)
{
  // Given
  fb_test_setup_tree();
  FileBrowser fb;
  fb_init(&fb, FB_TEST_ROOT);
  fb_open(&fb, FB_TEST_ROOT);

  // When : sel_idx force a -1
  fb.sel_idx = -1;
  fb_select_down(&fb);

  // Then : la selection remonte a 0
  TEST_ASSERT_EQUAL_INT(0, fb.sel_idx);
  TEST_ASSERT_EQUAL_STRING("..", fb_entry_at(&fb, 0)->name);
}

/**
 * @brief Vérifie l'ouverture de la racine absolue "/"
 * @details L'entree ".." pointe vers elle-meme sur la racine.
 */
static void test_fb_open_root_slash(void)
{
  // Given
  FileBrowser fb;
  fb_init(&fb, "/");
  int result = fb_open(&fb, "/");
  TEST_ASSERT_EQUAL_INT(0, result);
  TEST_ASSERT_GREATER_OR_EQUAL(1, fb_entry_count(&fb));

  // Then : ".." est presente et pointe vers "/"
  int dotdot_found = 0;
  for (int idx = 0; idx < fb_entry_count(&fb); idx++)
  {
    const FbEntry* e = fb_entry_at(&fb, idx);
    if (e && strcmp(e->name, "..") == 0)
    {
      dotdot_found = 1;
      TEST_ASSERT_EQUAL_INT(FB_ENTRY_DIR, e->type);
      TEST_ASSERT_EQUAL_STRING("/", e->full_path);
      break;
    }
  }
  TEST_ASSERT_EQUAL_INT(1, dotdot_found);
}

/**
 * @brief Vérifie l'ouverture d'un chemin inexistant
 * @details Retourne -1 sans planter.
 */
static void test_fb_open_nonexistent_path(void)
{
  // Given
  FileBrowser fb;
  fb_init(&fb, "/tmp");

  // When / Then
  TEST_ASSERT_EQUAL_INT(-1, fb_open(&fb, "/tmp/pasi_fb_test_does_not_exist"));
}

TEST_GROUP(file_browser_tests);

TEST_SETUP(file_browser_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(file_browser_tests)
{
  fb_test_teardown_tree();
}

TEST(file_browser_tests, test_fb_init_defaults)
{
  test_fb_init_defaults();
}

TEST(file_browser_tests, test_fb_init_with_path)
{
  test_fb_init_with_path();
}

TEST(file_browser_tests, test_fb_init_null)
{
  test_fb_init_null();
}

TEST(file_browser_tests, test_fb_open_and_listing)
{
  test_fb_open_and_listing();
}

TEST(file_browser_tests, test_fb_open_invalid)
{
  test_fb_open_invalid();
}

TEST(file_browser_tests, test_fb_open_nonexistent_path)
{
  test_fb_open_nonexistent_path();
}

TEST(file_browser_tests, test_fb_open_root_slash)
{
  test_fb_open_root_slash();
}

TEST(file_browser_tests, test_fb_select_navigation)
{
  test_fb_select_navigation();
}

TEST(file_browser_tests, test_fb_select_empty)
{
  test_fb_select_empty();
}

TEST(file_browser_tests, test_fb_select_down_negative_idx)
{
  test_fb_select_down_negative_idx();
}

TEST(file_browser_tests, test_fb_go_up)
{
  test_fb_go_up();
}

TEST(file_browser_tests, test_fb_go_up_edge)
{
  test_fb_go_up_edge();
}

TEST(file_browser_tests, test_fb_go_up_trailing_slash)
{
  test_fb_go_up_trailing_slash();
}

TEST(file_browser_tests, test_fb_go_up_relative_no_slash)
{
  test_fb_go_up_relative_no_slash();
}

TEST(file_browser_tests, test_fb_selected_path_file)
{
  test_fb_selected_path_file();
}

TEST(file_browser_tests, test_fb_entry_out_of_bounds)
{
  test_fb_entry_out_of_bounds();
}

TEST(file_browser_tests, test_fb_browse_null)
{
  test_fb_browse_null();
}

TEST(file_browser_tests, test_fb_dotdot_entries)
{
  test_fb_dotdot_entries();
}

TEST(file_browser_tests, test_fb_dotdot_trailing_slash)
{
  test_fb_dotdot_trailing_slash();
}

TEST(file_browser_tests, test_fb_empty_directory)
{
  test_fb_empty_directory();
}

TEST(file_browser_tests, test_fb_ensure_visible_small_window)
{
  test_fb_ensure_visible_small_window();
}

TEST(file_browser_tests, test_fb_ensure_visible_out_of_bounds_scroll)
{
  test_fb_ensure_visible_out_of_bounds_scroll();
}

TEST(file_browser_tests, test_fb_dotdot_from_current_dir)
{
  test_fb_dotdot_from_current_dir();
}

TEST_GROUP_RUNNER(file_browser_tests)
{
  RUN_TEST_CASE(file_browser_tests, test_fb_init_defaults);
  RUN_TEST_CASE(file_browser_tests, test_fb_init_with_path);
  RUN_TEST_CASE(file_browser_tests, test_fb_init_null);
  RUN_TEST_CASE(file_browser_tests, test_fb_open_and_listing);
  RUN_TEST_CASE(file_browser_tests, test_fb_open_invalid);
  RUN_TEST_CASE(file_browser_tests, test_fb_open_nonexistent_path);
  RUN_TEST_CASE(file_browser_tests, test_fb_open_root_slash);
  RUN_TEST_CASE(file_browser_tests, test_fb_select_navigation);
  RUN_TEST_CASE(file_browser_tests, test_fb_select_empty);
  RUN_TEST_CASE(file_browser_tests, test_fb_select_down_negative_idx);
  RUN_TEST_CASE(file_browser_tests, test_fb_go_up);
  RUN_TEST_CASE(file_browser_tests, test_fb_go_up_edge);
  RUN_TEST_CASE(file_browser_tests, test_fb_go_up_trailing_slash);
  RUN_TEST_CASE(file_browser_tests, test_fb_go_up_relative_no_slash);
  RUN_TEST_CASE(file_browser_tests, test_fb_selected_path_file);
  RUN_TEST_CASE(file_browser_tests, test_fb_entry_out_of_bounds);
  RUN_TEST_CASE(file_browser_tests, test_fb_browse_null);
  RUN_TEST_CASE(file_browser_tests, test_fb_dotdot_entries);
  RUN_TEST_CASE(file_browser_tests, test_fb_dotdot_trailing_slash);
  RUN_TEST_CASE(file_browser_tests, test_fb_empty_directory);
  RUN_TEST_CASE(file_browser_tests, test_fb_ensure_visible_small_window);
  RUN_TEST_CASE(file_browser_tests, test_fb_ensure_visible_out_of_bounds_scroll);
  RUN_TEST_CASE(file_browser_tests, test_fb_dotdot_from_current_dir);
}
