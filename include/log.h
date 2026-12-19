#ifndef LOG_H
#define LOG_H
#include <stdio.h>

/* Logger injecte dans App (voir app.h) : `file` recoit les messages quand
 * il est non-NULL, `app` (un App*, passe en void* pour garder cet en-tete
 * autonome) recoit une copie de chaque erreur dans son anneau de diagnostics. */
typedef struct
{
  FILE* file;
  void* app;
} Logger;

/* Lie un Logger explicite a son App. logger->file est deja defini par
 * l'appelant (fichier ouvert ou NULL en mode pas de fichier). */
void logger_bind_app(Logger* logger, void* app);

void log_info_at(Logger* logger, const char* fmt, ...);
void log_warn_at(Logger* logger, const char* fmt, ...);
void log_error_at(Logger* logger, const char* fmt, ...);
void log_trace_at(Logger* logger, const char* fmt, ...);
#endif
