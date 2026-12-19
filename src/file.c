/**
 * @file file.c
 * @brief Chargement de fichiers de pseudo-code
 * @details Ouvre un fichier source, lit son contenu et le parse dans l'instance App.
 */
#include "../include/file.h"
#include "../include/parser.h"
#include "../include/log.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

enum FileLimits
{
  FILE_CHUNK_SIZE = 65536,           /* lecture par morceaux de 64 Ko */
  FILE_MAX_SIZE = 100 * 1024 * 1024, /* garde-fou contre l'allocation infinie */
};

int file_load(const char* path, App* app)
{
  logger_bind_app(&app->logger, app);
  FILE* file = fopen(path, "r");
  if (!file)
  {
    fprintf(stderr, "%s: impossible d'ouvrir le fichier: %s\n", "pseudo", path);
    log_error_at(&app->logger, "impossible d'ouvrir le fichier: %s", path);
    return -1;
  }
  strncpy(app->source_file, path, sizeof(app->source_file) - 1);
  app->source_file[sizeof(app->source_file) - 1] = '\0';

  /* Lecture par morceaux dans un buffer dynamique qui croît selon les besoins.
   * Remplace le buffer statique de 1 Mio qui rejetait les fichiers trop volumineux.
   * parse_program reçoit ensuite le contenu complet comme avant (API inchangée). */
  size_t capacity = (size_t) FILE_CHUNK_SIZE;
  size_t length = 0;
  char* buffer = malloc(capacity);
  if (!buffer)
  {
    fclose(file);
    fprintf(stderr, "pseudo: allocation memoire impossible pour %s\n", path);
    log_error_at(&app->logger, "allocation memoire impossible pour %s", path);
    return -1;
  }

  size_t bytes_read;
  /* clearerr garantit que le stream est dans un etat propre avant la lecture
   * (clang-analyzer ne peut pas le deduire statiquement apres fopen). */
  clearerr(file);
  while (!feof(file))
  {
    // NOLINTNEXTLINE(clang-analyzer-unix.Stream) - clearerr + feof garantissent un etat propre
    bytes_read = fread(buffer + length, 1, (size_t) FILE_CHUNK_SIZE, file);
    if (bytes_read == 0)
    {
      break;
    }
    length += bytes_read;
    if (length + (size_t) FILE_CHUNK_SIZE + 1 > capacity)
    {
      size_t new_capacity = capacity * 2;
      if (new_capacity > (size_t) FILE_MAX_SIZE)
      {
        new_capacity = (size_t) FILE_MAX_SIZE;
      }
      /* new_capacity doit pouvoir accueillir le contenu lu plus le '\0' */
      if (new_capacity <= length + 1)
      {
        free(buffer);
        fclose(file);
        fprintf(stderr, "pseudo: file too large (limit %zu bytes): %s\n", (size_t) FILE_MAX_SIZE,
                path);
        log_error_at(&app->logger, "fichier trop grand (limite %zu octets): %s",
                     (size_t) FILE_MAX_SIZE, path);
        return -1;
      }
      char* new_buffer = realloc(buffer, new_capacity);
      if (!new_buffer)
      {
        free(buffer);
        fclose(file);
        fprintf(stderr, "pseudo: allocation memoire impossible pour %s\n", path);
        log_error_at(&app->logger, "allocation memoire impossible pour %s", path);
        return -1;
      }
      buffer = new_buffer;
      capacity = new_capacity;
    }
  }

  /* fread retourne 0 en fin de fichier ou en cas d'erreur.
   * feof(file) distingue les deux : si ce n'est pas EOF, c'est une erreur de lecture. */
  if (!feof(file) && ferror(file))
  {
    free(buffer);
    fclose(file);
    fprintf(stderr, "pseudo: erreur de lecture de %s\n", path);
    log_error_at(&app->logger, "erreur de lecture de %s", path);
    return -1;
  }

  fclose(file);
  buffer[length] = '\0';

  parse_program(app, buffer);
  free(buffer);
  return 0;
}
