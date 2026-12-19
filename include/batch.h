#ifndef BATCH_H
#define BATCH_H

#include "../include/app.h"

/* Exécute le programme chargé dans app en mode batch (sans UI).
 * Retourne 0 si aucune erreur n'a été enregistrée (parse ou exécution),
 * 1 sinon. Les résultats sont écrits sur stdout. */
int run_batch(App* app);

#endif
