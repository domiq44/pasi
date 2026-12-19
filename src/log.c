/**
 * @file log.c
 * @brief Journalisation des messages et des erreurs comptées
 * @details Écrit les messages horodatés dans le fichier du Logger, et copie
 * chaque erreur dans l'anneau de diagnostics de l'App liée au Logger
 * (logger_bind_app), pour l'affichage batch/UI. Aucun état global de
 * processus n'est maintenu : tout passe par le Logger injecte.
 */
#include "../include/log.h"
#include "../include/vm.h"
#include <stdarg.h>
#include <time.h>

typedef enum
{
  LOG_INFO,
  LOG_WARN,
  LOG_ERROR,
  LOG_TRACE,
} LogLevel;

void logger_bind_app(Logger* logger, void* app)
{
  if (!logger)
  {
    return;
  }
  logger->app = app;
}

static const char* log_level_str(LogLevel level)
{
  switch (level)
  {
  case LOG_INFO:
    return "INFO";
  case LOG_WARN:
    return "WARN";
  case LOG_ERROR:
    return "ERROR";
  case LOG_TRACE:
    return "TRACE";
  }
  return "UNKNOWN";
}

static void log_write_to(FILE* file, LogLevel level, const char* fmt, va_list args)
{
  if (!file)
  {
    return;
  }
  time_t now = time(NULL);
  struct tm tm_buf;
  localtime_r(&now, &tm_buf);
  char timestamp[64];
  strftime(timestamp, sizeof timestamp, "%Y-%m-%d %H:%M:%S", &tm_buf);
  fprintf(file, "%s %s - ", timestamp, log_level_str(level));
  vfprintf(file, fmt, args);
  fprintf(file, "\n");
  fflush(file);
}

static void log_at(Logger* logger, LogLevel level, const char* fmt, va_list args)
{
  if (level == LOG_ERROR && logger && logger->app)
  {
    /* Record a copy for the App diagnostics ring before log_write
     * consumes the va_list (va_copy keeps args usable afterwards). */
    char message[MAX_ERROR_MSG];
    va_list copy;
    va_copy(copy, args);
    vsnprintf(message, sizeof(message), fmt, copy);
    va_end(copy);
    app_record_error((App*) logger->app, message);
  }
  FILE* file = (logger && logger->file) ? logger->file : NULL;
  log_write_to(file, level, fmt, args);
}

void log_info_at(Logger* logger, const char* fmt, ...)
{
  va_list args;
  va_start(args, fmt);
  log_at(logger, LOG_INFO, fmt, args);
  va_end(args);
}

void log_warn_at(Logger* logger, const char* fmt, ...)
{
  va_list args;
  va_start(args, fmt);
  log_at(logger, LOG_WARN, fmt, args);
  va_end(args);
}

void log_error_at(Logger* logger, const char* fmt, ...)
{
  va_list args;
  va_start(args, fmt);
  log_at(logger, LOG_ERROR, fmt, args);
  va_end(args);
}

void log_trace_at(Logger* logger, const char* fmt, ...)
{
  va_list args;
  va_start(args, fmt);
  log_at(logger, LOG_TRACE, fmt, args);
  va_end(args);
}
