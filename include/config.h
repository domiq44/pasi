/**
 * @file config.h
 * @brief Gestion du fichier de configuration utilisateur
 * @details Génère un fichier de config par défaut au premier lancement
 * et le relit à chaque démarrage pour appliquer les personnalisations.
 */
#ifndef CONFIG_H
#define CONFIG_H

#include "../include/log.h"

/* Valeurs de couleur autonomes (meme ordre que les constantes ncurses
 * COLOR_* de 0 a 7, transmises telles quelles a init_pair) : ce module
 * n'a donc pas besoin de <ncurses.h> et peut etre lie au coeur sans UI. */
enum
{
  CFG_COLOR_BLACK = 0,
  CFG_COLOR_RED = 1,
  CFG_COLOR_GREEN = 2,
  CFG_COLOR_YELLOW = 3,
  CFG_COLOR_BLUE = 4,
  CFG_COLOR_MAGENTA = 5,
  CFG_COLOR_CYAN = 6,
  CFG_COLOR_WHITE = 7,
};

typedef struct
{
  /* UI colors */
  int code_fg, code_bg;
  int var_fg, var_bg;
  int result_fg, result_bg;
  int status_fg, status_bg;

  /* Syntax highlighting colors */
  int kw_fg, kw_bg;           /* Keywords (control flow, declarations, I/O) */
  int type_fg, type_bg;       /* Type names (entier, reel, chaine, etc.) */
  int str_fg, str_bg;         /* String literals */
  int num_fg, num_bg;         /* Numbers (integers, floats) */
  int op_fg, op_bg;           /* Operators (+, -, *, /, %, =, <>, <=, >=, <, >, <-) */
  int var_fg2, var_bg2;       /* Variable identifiers */
  int bool_fg, bool_bg;       /* Boolean literals (Vrai, Faux, True, False) */
  int builtin_fg, builtin_bg; /* Built-in functions/constants */
  int comment_fg, comment_bg; /* Comments */

  /* Shortcuts */
  char key_step;
  char key_run;
  char key_pause;
  char key_reset;
  char key_quit;
  char key_open;
  char key_breakpoint;
  char key_clear_breakpoints;
  char key_step_over;
  char key_speed_up;
  char key_speed_down;
  char key_wrap;
  char key_help;
  char key_copy_code;
  char key_copy_vars;
  char key_copy_results;
  char key_copy_selection;
  char key_clear_selection;

  /* Dernier répertoire exploré à l'ouverture d'un fichier (répertoire
   * par défaut du navigateur au prochain lancement). */
  char last_dir[512];
} Config;

void config_defaults(Config* cfg);
int config_color_from_name(const char* name);
int config_color_is_valid(const char* name);
const char* config_color_name(int color);
int config_load(Config* cfg, Logger* logger);
int config_save(const Config* cfg, Logger* logger);
const char* config_get_path(void);
/* Retourne le dernier répertoire enregistré (ou "." si non défini). */
const char* config_get_last_dir(const Config* cfg);
/* Enregistre dir comme dernier répertoire et persiste le fichier de config.
 * Retourne 0 en cas de succès, -1 sinon. */
int config_set_last_dir(Config* cfg, const char* dir, Logger* logger);

#endif
