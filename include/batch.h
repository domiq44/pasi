#ifndef BATCH_H
#define BATCH_H

#include "../include/app.h"

/**
 * @file batch.h
 * @brief Exécution en mode batch (sans interface ncurses)
 * @details run_batch() exécute le programme chargé dans app et écrit les
 * résultats sur stdout. C'est le seul chemin d'exécution du build cœur-seul
 * (pasi-batch, compilé avec -DALGO_NO_UI).
 */

/**
 * @brief Exécute le programme chargé dans app en mode batch.
 * @param app[in,out] contexte d'exécution (non NULL, batch doit être activé).
 * @return 0 si aucune erreur n'a été enregistrée (parse ou exécution), 1 sinon.
 * @details Les résultats des instructions Afficher sont écrits sur stdout
 *         (via app->output_fp). Le code de sortie reflète les erreurs. Aucune
 *         dépendance ncurses.
 */
int run_batch(App* app);

#endif
