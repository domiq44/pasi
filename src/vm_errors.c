/**
 * @file vm_errors.c
 * @brief Gestion des erreurs de la machine virtuelle
 * @details Anneau circulaire d'erreurs stockées (messages + lignes sources).
 */
#include "../include/app.h"
#include "../include/log.h"
#include "../include/utils.h"
#include "../include/vm_errors.h"
#include <string.h>

/* Remet à zéro l'anneau d'erreurs stockées. */
void app_clear_errors(App* app)
{
  app->nerror_stored = 0;
  app->error_next = 0;
  app->current_src_line = 0;
  app->error_messages[0][0] = '\0';
  app->error_lines[0] = 0;
}

/* Enregistre un message d'erreur avec la ligne source courante (current_src_line). */
void app_record_error(App* app, const char* message)
{
  safe_strcpy(app->error_messages[app->error_next], message,
              sizeof(app->error_messages[app->error_next]));
  app->error_lines[app->error_next] = app->current_src_line;
  app->error_next = (app->error_next + 1) % MAX_STORED_ERRORS;
  if (app->nerror_stored < MAX_STORED_ERRORS)
  {
    app->nerror_stored++;
  }
}

/* Slot interne de l'anneau pour un index logique. */
int stored_error_slot(const App* app, int index)
{
  int oldest = app->error_next - app->nerror_stored;
  if (oldest < 0)
  {
    oldest += MAX_STORED_ERRORS;
  }
  return (oldest + index) % MAX_STORED_ERRORS;
}

/* Nombre d'erreurs stockées. */
int app_stored_error_count(const App* app)
{
  return app->nerror_stored;
}

/* Message de l'erreur stockée d'index (0 = plus ancienne). */
const char* app_stored_error_message(const App* app, int index)
{
  if (index < 0 || index >= app->nerror_stored)
  {
    return "";
  }
  return app->error_messages[stored_error_slot(app, index)];
}

/* Ligne source de l'erreur stockée d'index. */
int app_stored_error_line(const App* app, int index)
{
  if (index < 0 || index >= app->nerror_stored)
  {
    return 0;
  }
  return app->error_lines[stored_error_slot(app, index)];
}
