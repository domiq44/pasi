/**
 * @file app.c
 * @brief Cycle de vie et manipulation de base du contexte App
 * @details Initialisation, destruction et remise à zéro de l'état d'exécution
 * du contexte partagé entre le parser, la VM et l'UI.
 */
#include "../include/app.h"
#include "../include/log.h"
#include "../include/vm_vars.h"
#include "../include/vm_call.h"
#include <string.h>

/**
 * @brief Initialise un contexte App fraîchement alloué.
 * @param app[in,out] contexte d'exécution (non NULL, déjà alloué).
 * @details Met toute la structure à zéro, active l'exécution (running = 1)
 * et définit le budget de pas par défaut (DEFAULT_MAX_STEPS).
 */
void app_init(App* app)
{
  memset(app, 0, sizeof(*app));
  app->running = 1;
  app->max_steps = DEFAULT_MAX_STEPS;
}

/**
 * @brief Détruit un contexte App et libère ses ressources heap.
 * @param app[in,out] contexte d'exécution (non NULL).
 * @details Libère les tableaux et enregistrements (app_release_arrays) ainsi
 *         que la valeur de retour d'enregistrement (clear_record_retval).
 */
void app_destroy(App* app)
{
  app_release_arrays(app);
  clear_record_retval(app);
}
