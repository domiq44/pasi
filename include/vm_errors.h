/**
 * @file vm_errors.h
 * @brief Gestion des erreurs de la machine virtuelle
 * @details Anneau circulaire d'erreurs stockées (messages + lignes sources).
 */
#ifndef VM_ERRORS_H
#define VM_ERRORS_H

#include "app.h"

/* Remet à zéro l'anneau d'erreurs stockées. */
void app_clear_errors(App* app);

/* Enregistre un message d'erreur avec la ligne source courante (current_src_line). */
void app_record_error(App* app, const char* message);

/* Nombre d'erreurs stockées. */
int app_stored_error_count(const App* app);

/* Message de l'erreur stockée d'index (0 = plus ancienne). */
const char* app_stored_error_message(const App* app, int index);

/* Ligne source de l'erreur stockée d'index. */
int app_stored_error_line(const App* app, int index);

/* Slot interne de l'anneau pour un index logique. */
int stored_error_slot(const App* app, int index);

#endif /* VM_ERRORS_H */
