/**
 * @file batch.c
 * @brief Exécution en mode batch (sans interface ncurses)
 * @details Lance l'exécution pas à pas du programme chargé dans App jusqu'à
 * terminaison. Les lignes Afficher sont écrites en flux sur stdout au fil de
 * l'exécution (aucune limite de taille), les erreurs comptées sont détaillées
 * sur stderr (ligne source + message), et le code retourné devient le code
 * de sortie du processus.
 */
#include "../include/batch.h"
#include "../include/vm.h"
#include <stdio.h>
#include <string.h>

int run_batch(App* app)
{
  app->output_fp = stdout;
  reset_exec(app);
  while (app->running)
  {
    step_one(app);
  }
  fflush(stdout);
  app->output_fp = NULL;
  /* One stderr line per stored error; main prints the total count. Parser
   * messages already embed their line ("line N: ..."), so avoid doubling. */
  for (int error_idx = 0; error_idx < app_stored_error_count(app); error_idx++)
  {
    const char* message = app_stored_error_message(app, error_idx);
    int error_line = app_stored_error_line(app, error_idx);
    if (error_line > 0 && strncmp(message, "line ", 5) != 0)
    {
      fprintf(stderr, "line %d: %s\n", error_line, message);
    }
    else
    {
      fprintf(stderr, "%s\n", message);
    }
  }
  return app->error_count > 0 ? 1 : 0;
}
