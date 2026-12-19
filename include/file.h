#ifndef FILE_H
#define FILE_H

#include "../include/app.h"

/* Charge un fichier de pseudo-code et le parse dans app.
 * Retourne 0 en cas de succès, -1 en cas d'erreur (fichier introuvable,
 * trop grand, ou échec du parsing). Les erreurs sont journalisées via
 * log_error_at(&app->logger, ...). */
int file_load(const char* path, App* app);

#endif
