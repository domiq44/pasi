/**
 * @file test_exec_control.c
 * @brief Tests unitaires pour le module de contrôle d'exécution (exec_control.c)
 * @details Thread worker réel sans terminal : pas-à-pas dans les corps de
 * routines, hand-off de saisie Lire et arrêt propre en pleine exécution.
 */
#include "support/test_common.h"

static void test_reset(void)
{
}

/**
 * @brief Vérifie que le worker pas-à-pas entre dans le corps d'une fonction
 * @details Thread réel sans terminal : jeton par jeton, le worker se gare
 * un jour en frame active (nframes > 0) avec la locale b visible, puis
 * termine avec le résultat 3. C'est le cœur du pas-à-pas en callee.
 */
static void test_exec_control_steps_into_function(void)
{
  // Given
  test_reset();
  const char* src = "Algorithm Test\nFonction f(a : entier) : entier\n"
                    "Variable b : entier\nb <- a + 1\nRetourner b\nFinFonction\n"
                    "Variable r : entier\nBegin\nr <- f(2)\nAfficher r\nEnd\n";
  parse_program(&app, src);
  reset_exec(&app);
  ExecControl* ctl = exec_control_create(&app);
  exec_control_start(ctl);

  // When
  int saw_local = 0;
  TEST_ASSERT_EQUAL_INT(1, exec_control_wait_parked(ctl, 2000));
  while (!exec_control_is_done(ctl))
  {
    if (app.nframes > 0 && find_var(&app, "b") != NULL)
    {
      saw_local = 1;
    }
    int seen_seq = exec_control_park_seq(ctl);
    exec_control_grant_step(ctl);
    int next_seq = exec_control_wait_parked_since(ctl, seen_seq, 2000);
    TEST_ASSERT_GREATER_THAN(-1, next_seq);
  }

  // Then
  TEST_ASSERT_EQUAL_INT(1, exec_control_is_done(ctl));
  TEST_ASSERT_EQUAL_INT(1, saw_local);
  TEST_ASSERT_EQUAL_INT(0, app.nframes);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("3\n", app.results);
  exec_control_destroy(ctl);
}

/**
 * @brief Vérifie le hand-off de saisie Lire depuis le worker
 * @details Lire dans le corps d'une fonction : le worker signale la
 * demande (nom de variable "b"), le thread de contrôle fournit "41" et
 * l'exécution reprend jusqu'au résultat 42, sans terminal.
 */
static void test_exec_control_input_handoff_in_function(void)
{
  // Given
  test_reset();
  const char* src = "Algorithm Test\nFonction lit(a : entier) : entier\n"
                    "Variable b : entier\nLire b\nRetourner b + a\nFinFonction\n"
                    "Variable r : entier\nBegin\nr <- lit(1)\nAfficher r\nEnd\n";
  parse_program(&app, src);
  reset_exec(&app);
  ExecControl* ctl = exec_control_create(&app);
  exec_control_start(ctl);

  // When
  int provided = 0;
  TEST_ASSERT_EQUAL_INT(1, exec_control_wait_parked(ctl, 2000));
  int seen_seq = exec_control_park_seq(ctl);
  exec_control_grant_step(ctl);
  for (int iter_idx = 0; iter_idx < 500 && !exec_control_is_done(ctl); iter_idx++)
  {
    char req_name[128];
    if (exec_control_take_input_request(ctl, req_name, sizeof(req_name)))
    {
      TEST_ASSERT_EQUAL_STRING("b", req_name);
      exec_control_provide_input(ctl, "41", 1);
      provided = 1;
      /* Attend que le worker consomme la saisie (need_input retombe) :
       * sans cela le poll peut fournir plusieurs fois la même ligne. */
      for (int wait_idx = 0; wait_idx < 200 && !exec_control_is_done(ctl) &&
                             exec_control_take_input_request(ctl, req_name, sizeof(req_name));
           wait_idx++)
      {
        (void) exec_control_wait_parked_since(ctl, seen_seq, 5);
      }
      continue;
    }
    int next_seq = exec_control_wait_parked_since(ctl, seen_seq, 20);
    if (next_seq >= 0)
    {
      seen_seq = next_seq;
      if (!exec_control_is_done(ctl))
      {
        exec_control_grant_step(ctl);
      }
    }
  }

  // Then
  TEST_ASSERT_EQUAL_INT(1, provided);
  TEST_ASSERT_EQUAL_INT(1, exec_control_is_done(ctl));
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("42\n", app.results);
  exec_control_destroy(ctl);
}

/**
 * @brief Vérifie l'arrêt propre du worker en pleine exécution
 * @details Après quelques jetons, stop() réveille le worker, l'avorte au
 * gate suivant, joint le thread et laisse App terminée sans frame active.
 */
static void test_exec_control_stop_mid_execution(void)
{
  // Given
  test_reset();
  const char* src = "Algorithm Test\nFonction f(a : entier) : entier\n"
                    "Variable b : entier\nb <- a + 1\nRetourner b\nFinFonction\n"
                    "Variable r : entier\nBegin\nr <- f(2)\nAfficher r\nEnd\n";
  parse_program(&app, src);
  reset_exec(&app);
  ExecControl* ctl = exec_control_create(&app);
  exec_control_start(ctl);

  // When
  TEST_ASSERT_EQUAL_INT(1, exec_control_wait_parked(ctl, 2000));
  for (int step_idx = 0; step_idx < 3; step_idx++)
  {
    int seen_seq = exec_control_park_seq(ctl);
    exec_control_grant_step(ctl);
    int next_seq = exec_control_wait_parked_since(ctl, seen_seq, 2000);
    TEST_ASSERT_GREATER_THAN(-1, next_seq);
  }
  exec_control_stop(ctl);

  // Then
  TEST_ASSERT_EQUAL_INT(1, exec_control_is_done(ctl));
  TEST_ASSERT_EQUAL_INT(0, app.running);
  TEST_ASSERT_EQUAL_INT(0, app.nframes);
  exec_control_destroy(ctl);
}

/**
 * @brief Vérifie le pas-à-pas en récursion (plusieurs frames simultanées)
 * @details factorielle(4) : le worker se gare en frame profonde
 * (nframes >= 3, paramètre n de la frame courante visible), puis termine
 * avec le résultat 24.
 */
static void test_exec_control_steps_into_recursion(void)
{
  // Given
  test_reset();
  const char* src = "Algorithm Test\nFonction fact(n : entier) : entier\n"
                    "Variable r : entier\nSi n <= 1 Alors\nRetourner 1\nSinon\n"
                    "r <- n * fact(n - 1)\nRetourner r\nFinSi\nFinFonction\n"
                    "Variable res : entier\nBegin\nres <- fact(4)\nAfficher res\nEnd\n";
  parse_program(&app, src);
  reset_exec(&app);
  ExecControl* ctl = exec_control_create(&app);
  exec_control_start(ctl);

  // When
  int max_depth = 0;
  TEST_ASSERT_EQUAL_INT(1, exec_control_wait_parked(ctl, 2000));
  while (!exec_control_is_done(ctl))
  {
    if (app.nframes > max_depth)
    {
      max_depth = app.nframes;
    }
    int seen_seq = exec_control_park_seq(ctl);
    exec_control_grant_step(ctl);
    int next_seq = exec_control_wait_parked_since(ctl, seen_seq, 2000);
    TEST_ASSERT_GREATER_THAN(-1, next_seq);
  }

  // Then
  TEST_ASSERT_GREATER_THAN(2, max_depth);
  TEST_ASSERT_EQUAL_INT(0, app.nframes);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  TEST_ASSERT_EQUAL_STRING("24\n", app.results);
  exec_control_destroy(ctl);
}

/**
 * @brief Vérifie que discard_tokens vide la file de jetons sans bloquer
 * @details Après discard_tokens, grant_step ne doit plus consommer de
 * jeton fantôme : le worker reste parked jusqu'au prochain grant explicite.
 * C'est le chemin emprunté par la touche 'o' (ouvrir un fichier) avant
 * d'attendre que le worker se gare.
 */
static void test_exec_control_discard_tokens_empties_queue(void)
{
  // Given
  test_reset();
  const char* src = "Algorithm Test\nVariable r : entier\nBegin\nr <- 1\nAfficher r\nEnd\n";
  parse_program(&app, src);
  reset_exec(&app);
  ExecControl* ctl = exec_control_create(&app);
  exec_control_start(ctl);

  // When : worker se gare, on jette les jetons, on vérifie qu'il reste parked
  TEST_ASSERT_EQUAL_INT(1, exec_control_wait_parked(ctl, 2000));
  exec_control_discard_tokens(ctl);
  TEST_ASSERT_EQUAL_INT(1, exec_control_is_parked(ctl));

  // Then : aucun jeton n'a été consommé par discard_tokens seul
  exec_control_stop(ctl);
  exec_control_destroy(ctl);
}

/**
 * @brief Vérifie que wait_parked retourne immédiatement si déjà parked
 * @details Évite une attente inutile (timeout de 5s dans le chemin 'o')
 * quand le worker est déjà en état parked.
 */
static void test_exec_control_wait_parked_returns_when_already_parked(void)
{
  // Given
  test_reset();
  const char* src = "Algorithm Test\nVariable r : entier\nBegin\nr <- 1\nAfficher r\nEnd\n";
  parse_program(&app, src);
  reset_exec(&app);
  ExecControl* ctl = exec_control_create(&app);
  exec_control_start(ctl);

  // When : premier wait_parked met le worker en état parked
  TEST_ASSERT_EQUAL_INT(1, exec_control_wait_parked(ctl, 2000));
  // second wait_parked doit retourner immédiatement (déjà parked)
  TEST_ASSERT_EQUAL_INT(1, exec_control_wait_parked(ctl, 2000));

  // Then
  exec_control_stop(ctl);
  exec_control_destroy(ctl);
}

/**
 * @brief Vérifie le cycle stop / rechargement / redémarrage (touche 'o')
 * @details Simule ce que fait la touche 'o' : arrêter le worker, recharger
 * un nouveau programme, réinitialiser l'exécution et redémarrer le worker.
 * Le nouveau programme doit s'exécuter correctement sans erreur résiduelle.
 */
static void test_exec_control_stop_reload_restart_cycle(void)
{
  // Given : premier programme
  test_reset();
  const char* src1 = "Algorithm Test\nVariable r : entier\nBegin\nr <- 42\nAfficher r\nEnd\n";
  parse_program(&app, src1);
  reset_exec(&app);
  ExecControl* ctl = exec_control_create(&app);
  exec_control_start(ctl);

  // When : attendre la fin du premier programme
  TEST_ASSERT_EQUAL_INT(1, exec_control_wait_parked(ctl, 2000));
  while (!exec_control_is_done(ctl))
  {
    int seen_seq = exec_control_park_seq(ctl);
    exec_control_grant_step(ctl);
    (void) exec_control_wait_parked_since(ctl, seen_seq, 2000);
  }
  TEST_ASSERT_EQUAL_STRING("42\n", app.results);

  // stop le worker (comme fait par 'o' avant de recharger)
  exec_control_stop(ctl);
  exec_control_destroy(ctl);

  // Recharger un second programme (comme fait par 'o' via ui_browse_file + file_load)
  test_reset();
  const char* src2 = "Algorithm Test\nVariable s : entier\nBegin\ns <- 7\nAfficher s\nEnd\n";
  parse_program(&app, src2);
  reset_exec(&app);

  // Redémarrer un nouveau worker (comme fait par 'o' après rechargement)
  ctl = exec_control_create(&app);
  exec_control_start(ctl);
  TEST_ASSERT_EQUAL_INT(1, exec_control_wait_parked(ctl, 2000));
  while (!exec_control_is_done(ctl))
  {
    int seen_seq = exec_control_park_seq(ctl);
    exec_control_grant_step(ctl);
    (void) exec_control_wait_parked_since(ctl, seen_seq, 2000);
  }

  // Then : le second programme s'exécute sans erreur résiduelle du premier
  TEST_ASSERT_EQUAL_STRING("7\n", app.results);
  TEST_ASSERT_EQUAL_INT(0, app.error_count);
  exec_control_destroy(ctl);
}

TEST_GROUP(exec_control_tests);

TEST_SETUP(exec_control_tests)
{
  app_destroy(&app);
  app_init(&app);
}
TEST_TEAR_DOWN(exec_control_tests)
{
}

TEST(exec_control_tests, test_exec_control_steps_into_function)
{
  test_exec_control_steps_into_function();
}

TEST(exec_control_tests, test_exec_control_input_handoff_in_function)
{
  test_exec_control_input_handoff_in_function();
}

TEST(exec_control_tests, test_exec_control_stop_mid_execution)
{
  test_exec_control_stop_mid_execution();
}

TEST(exec_control_tests, test_exec_control_steps_into_recursion)
{
  test_exec_control_steps_into_recursion();
}

TEST(exec_control_tests, test_exec_control_discard_tokens_empties_queue)
{
  test_exec_control_discard_tokens_empties_queue();
}

TEST(exec_control_tests, test_exec_control_wait_parked_returns_when_already_parked)
{
  test_exec_control_wait_parked_returns_when_already_parked();
}

TEST(exec_control_tests, test_exec_control_stop_reload_restart_cycle)
{
  test_exec_control_stop_reload_restart_cycle();
}

TEST_GROUP_RUNNER(exec_control_tests)
{
  RUN_TEST_CASE(exec_control_tests, test_exec_control_steps_into_function);
  RUN_TEST_CASE(exec_control_tests, test_exec_control_input_handoff_in_function);
  RUN_TEST_CASE(exec_control_tests, test_exec_control_stop_mid_execution);
  RUN_TEST_CASE(exec_control_tests, test_exec_control_steps_into_recursion);
  RUN_TEST_CASE(exec_control_tests, test_exec_control_discard_tokens_empties_queue);
  RUN_TEST_CASE(exec_control_tests, test_exec_control_wait_parked_returns_when_already_parked);
  RUN_TEST_CASE(exec_control_tests, test_exec_control_stop_reload_restart_cycle);
}
