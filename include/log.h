/**
 * @file log.h
 * @brief Journalisation injectée dans le contexte App
 * @details Le Logger est lié à un App via logger_bind_app(). Les messages
 * sont écrits sur logger->file si non-NULL, et chaque erreur est également
 * copiée dans l'anneau de diagnostics de l'App.
 */
#ifndef LOG_H
#define LOG_H
#include <stdio.h>

/**
 * @brief Structure de logger injectée dans App.
 * @details file : flux de sortie des messages (NULL si aucun fichier de log).
 *          app : pointeur vers l'App propriétaire (passe en void* pour garder
 *          cet en-tête autonome). Chaque erreur est copiée dans l'anneau
 *          de diagnostics de l'App via ce lien.
 */
typedef struct
{
  FILE* file;
  void* app;
} Logger;

/**
 * @brief Lie un Logger explicite à son App.
 * @param logger[in,out] logger à lier (non NULL).
 * @param app[in] contexte App propriétaire (non NULL).
 * @details logger->file doit déjà être défini par l'appelant (fichier ouvert
 *          ou NULL en mode sans fichier de log).
 */
void logger_bind_app(Logger* logger, void* app);

/**
 * @brief Journalise un message de niveau INFO.
 * @param logger[in,out] logger cible (non NULL).
 * @param fmt[in] format printf (non NULL).
 * @param ... arguments de format.
 */
void log_info_at(Logger* logger, const char* fmt, ...);

/**
 * @brief Journalise un message de niveau WARN.
 * @param logger[in,out] logger cible (non NULL).
 * @param fmt[in] format printf (non NULL).
 * @param ... arguments de format.
 */
void log_warn_at(Logger* logger, const char* fmt, ...);

/**
 * @brief Journalise un message de niveau ERROR (compté dans l'anneau de l'App).
 * @param logger[in,out] logger cible (non NULL).
 * @param fmt[in] format printf (non NULL).
 * @param ... arguments de format.
 */
void log_error_at(Logger* logger, const char* fmt, ...);

/**
 * @brief Journalise un message de niveau TRACE.
 * @param logger[in,out] logger cible (non NULL).
 * @param fmt[in] format printf (non NULL).
 * @param ... arguments de format.
 */
void log_trace_at(Logger* logger, const char* fmt, ...);
#endif
