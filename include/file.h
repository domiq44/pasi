#ifndef FILE_H
#define FILE_H

#include "../include/app.h"

/**
 * @file file.h
 * @brief Chargement de fichiers de pseudo-code source
 * @details Lit un fichier disque et le parse dans le contexte App.
 */

/**
 * @brief Charge un fichier de pseudo-code et le parse dans app.
 * @param path[in] chemin du fichier à charger (non NULL).
 * @param app[in,out] contexte d'exécution (non NULL).
 * @return 0 en cas de succès, -1 en cas d'erreur (fichier introuvable,
 *         trop grand, ou échec du parsing).
 * @details Les erreurs sont journalisées via
 *         log_error_at(&app->logger, ...). Le contenu est chargé dans
 *         app->code_lines et analysé par parse_program().
 */
int file_load(const char* path, App* app);

#endif
