/**
 * @file main.c
 * @brief Point d'entrée et contrôleur d'exécution de l'interpréteur
 * @details CLI, chargement fichier, orchestration batch/UI.
 */
#include "../include/app.h"
#include "../include/config.h"
#include "../include/log.h"
#include "../include/expr.h"
#include "../include/parser.h"
#include "../include/vm.h"
#ifndef ALGO_NO_UI
#include "../include/ui.h"
#include "../include/clipboard.h"
#include "../include/resize.h"
#endif
#include "../include/file.h"
#include "../include/batch.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <sys/wait.h>
#include <unistd.h>

/* Pointeur vers le contexte App alloue dynamiquement. Utilise par
 * close_log_file (enregistre via atexit) pour fermer proprement le fichier
 * de log a la sortie du processus. L'allocation dynamique permet, a terme,
 * d'instancier plusieurs contextes App dans un meme processus (multi-instance)
 * au lieu d'etre limite a un seul App statique. */
static App* app_ptr;

static void close_log_file(void)
{
  if (app_ptr && app_ptr->logger.file)
  {
    fclose(app_ptr->logger.file);
    app_ptr->logger.file = NULL;
  }
}

/* ---------- CLI ---------- */

/* ---------- entry point ---------- */

int main(int argc, char** argv)
{
  app_ptr = calloc(1, sizeof(App));
  if (!app_ptr)
  {
    fprintf(stderr, "%s: allocation memoire impossible\n", argv[0]);
    return 1;
  }
  app_ptr->max_steps = DEFAULT_MAX_STEPS;
  int arg_idx = 1;
  const char* file_path = NULL;
  int status = 0;
  int cleanup = 0;
  while (arg_idx < argc && !cleanup)
  {
    if (!strcmp(argv[arg_idx], "--help") || !strcmp(argv[arg_idx], "-h"))
    {
      printf("Pasi %s\n", PASI_VERSION);
      printf("Usage: %s [--log file] [--strict] [--batch] [--max-steps n] pseudo.txt\n", argv[0]);
      printf("\n");
      printf("Options:\n");
      printf("  --log file    Activer la journalisation dans le fichier specifie\n");
      printf("  --strict      Activer le mode strict (erreurs sur variables non declarees)\n");
      printf("  --batch       Execution sans interface ncurses (resultat sur stdout)\n");
      printf("  --max-steps n Plafond d'etapes d'execution (0 = illimite, defaut %d)\n",
             DEFAULT_MAX_STEPS);
      printf("  --help, -h    Afficher cette aide\n");
      printf("\n");
      printf("Executes un fichier de pseudo-code avec interface ncurses.\n");
      printf("Appuyez sur [espace] pour pas a pas, [a] pour auto, [q] pour quitter.\n");
      cleanup = 1;
      status = 0;
      break;
    }
    if (!strcmp(argv[arg_idx], "--version") || !strcmp(argv[arg_idx], "-v"))
    {
      printf("Pasi %s\n", PASI_VERSION);
      cleanup = 1;
      status = 0;
      break;
    }
    if (!strcmp(argv[arg_idx], "--log"))
    {
      if (arg_idx + 1 >= argc)
      {
        fprintf(stderr, "%s: --log requires a file argument\n", argv[0]);
        cleanup = 1;
        status = 1;
        break;
      }
      if (app_ptr->logger.file)
      {
        fclose(app_ptr->logger.file);
        app_ptr->logger.file = NULL;
      }
      app_ptr->logger.file = fopen(argv[arg_idx + 1], "w");
      if (!app_ptr->logger.file)
      {
        fprintf(stderr, "%s: impossible d'ouvrir le fichier de log: %s\n", argv[0],
                argv[arg_idx + 1]);
        cleanup = 1;
        status = 1;
        break;
      }
      logger_bind_app(&app_ptr->logger, app_ptr);
      atexit(close_log_file);
      arg_idx += 2;
    }
    else if (!strcmp(argv[arg_idx], "--strict"))
    {
      app_ptr->strict_vars = 1;
      arg_idx++;
    }
    else if (!strcmp(argv[arg_idx], "--batch"))
    {
      app_ptr->batch = 1;
      arg_idx++;
    }
    else if (!strcmp(argv[arg_idx], "--max-steps"))
    {
      if (arg_idx + 1 >= argc)
      {
        fprintf(stderr, "%s: --max-steps requires an argument\n", argv[0]);
        cleanup = 1;
        status = 1;
        break;
      }
      char* endptr = NULL;
      long parsed_steps = strtol(argv[arg_idx + 1], &endptr, 10);
      if (endptr == argv[arg_idx + 1] || *endptr != '\0' || parsed_steps < 0)
      {
        fprintf(stderr, "%s: --max-steps requires a non-negative integer\n", argv[0]);
        cleanup = 1;
        status = 1;
        break;
      }
      app_ptr->max_steps = parsed_steps;
      arg_idx += 2;
    }
    else if (argv[arg_idx][0] == '-' && argv[arg_idx][1] != '\0')
    {
      fprintf(stderr, "%s: option inconnue: %s\n", argv[0], argv[arg_idx]);
      cleanup = 1;
      status = 1;
      break;
    }
    else if (file_path)
    {
      fprintf(stderr, "%s: un seul fichier pseudo-code attendu: %s\n", argv[0], argv[arg_idx]);
      cleanup = 1;
      status = 1;
      break;
    }
    else
    {
      file_path = argv[arg_idx];
      arg_idx++;
    }
  }
  if (!cleanup && file_path && file_load(file_path, app_ptr) != 0)
  {
    cleanup = 1;
    status = 1;
  }
  if (!cleanup && app_ptr->batch)
  {
    if (!file_path)
    {
      fprintf(stderr, "%s: mode batch requiert un fichier pseudo-code: pseudo.txt\n", argv[0]);
      cleanup = 1;
      status = 1;
    }
    else
    {
      status = run_batch(app_ptr);
      if (status != 0)
      {
        fprintf(stderr, "%s: %d error(s) during execution\n", argv[0], app_ptr->error_count);
      }
      cleanup = 1;
    }
  }
  if (!cleanup)
  {
#ifdef ALGO_NO_UI
    /* Build coeur seul (make pasi-batch) : aucune UI ncurses, le mode
     * batch ci-dessus est la seule voie d'execution. */
    fprintf(stderr, "%s: interface desactivee dans ce build, utiliser --batch\n", argv[0]);
    status = 1;
#else
    Config cfg;
    config_load(&cfg, &app_ptr->logger);
    if (ui_init(&cfg) != 0)
    {
      fprintf(stderr, "%s: impossible d'initialiser l'interface ncurses\n", argv[0]);
      status = 1;
    }
    else
    {
      ui_run(app_ptr, &cfg);
      ui_cleanup();
      status = 0;
    }
#endif
  }

  if (app_ptr->logger.file)
  {
    fclose(app_ptr->logger.file);
    app_ptr->logger.file = NULL;
  }
  free(app_ptr);
  app_ptr = NULL;
  return status;
}
