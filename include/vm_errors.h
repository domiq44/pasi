/**
 * @file vm_errors.h
 * @brief Gestion des erreurs de la machine virtuelle
 * @details Anneau circulaire d'erreurs stockées (messages + lignes sources).
 */
#ifndef VM_ERRORS_H
#define VM_ERRORS_H

#include "app.h"

/**
 * @brief Remet à zéro l'anneau d'erreurs stockées.
 * @param app[in,out] contexte d'exécution (non NULL).
 * @details nerror_stored = 0, error_next = 0. Les messages existants restent
 *         en mémoire mais sont écrasés à la prochaine écriture.
 */
void app_clear_errors(App* app);

/**
 * @brief Enregistre un message d'erreur avec la ligne source courante.
 * @param app[in,out] contexte d'exécution (non NULL, lié au logger).
 * @param message[in] message d'erreur (non NULL).
 * @details Écrit dans l'anneau circulaire (écrase la plus ancienne si plein,
 *         capacité MAX_STORED_ERRORS). La ligne source courante (app->current_src_line)
 *         est associée. Incrémente nerror_stored jusqu'à saturation.
 */
void app_record_error(App* app, const char* message);

/**
 * @brief Nombre d'erreurs stockées dans l'anneau.
 * @param app[in] contexte d'exécution (non NULL).
 * @return nombre d'erreurs stockées (saturé à MAX_STORED_ERRORS).
 */
int app_stored_error_count(const App* app);

/**
 * @brief Message de l'erreur stockée d'index logique.
 * @param app[in] contexte d'exécution (non NULL).
 * @param index[in] index logique (0 = plus ancienne).
 * @return chaîne du message, ou NULL si l'index est hors bornes.
 */
const char* app_stored_error_message(const App* app, int index);

/**
 * @brief Ligne source de l'erreur stockée d'index logique.
 * @param app[in] contexte d'exécution (non NULL).
 * @param index[in] index logique (0 = plus ancienne).
 * @return numéro de ligne source, ou -1 si l'index est hors bornes.
 */
int app_stored_error_line(const App* app, int index);

/**
 * @brief Slot interne de l'anneau pour un index logique.
 * @param app[in] contexte d'exécution (non NULL).
 * @param index[in] index logique (0 = plus ancienne).
 * @return numéro de slot physique dans l'anneau circulaire.
 */
int stored_error_slot(const App* app, int index);

#endif /* VM_ERRORS_H */
