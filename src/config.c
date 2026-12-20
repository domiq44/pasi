/**
 * @file config.c
 * @brief Gestion du fichier de configuration utilisateur
 * @details Les champs sont décrits par le tableau config_fields
 * (section, clé, offset, type) : load/save/validation l'itèrent au lieu
 * de longues chaînes if/else. Une valeur invalide (couleur inconnue,
 * raccourci vide) conserve la valeur par défaut et est signalée via
 * log_warn_at. Ce module ne dépend plus de <ncurses.h> (constantes
 * CFG_COLOR_* de config.h, mêmes valeurs que COLOR_*).
 */
#include "../include/config.h"
#include "../include/log.h"
#include "../include/utils.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static void config_path_buf(char* buf, size_t size)
{
  const char* xdg = getenv("XDG_CONFIG_HOME");
  if (xdg && xdg[0])
  {
    snprintf(buf, size, "%s/pasi/config.ini", xdg);
  }
  else
  {
    const char* home = getenv("HOME");
    if (!home)
    {
      home = ".";
    }
    snprintf(buf, size, "%s/.config/pasi/config.ini", home);
  }
}

const char* config_get_path(void)
{
  static char buf[512];
  config_path_buf(buf, sizeof(buf));
  return buf;
}

void config_defaults(Config* cfg)
{
  /* UI colors */
  cfg->code_fg = CFG_COLOR_BLUE;
  cfg->code_bg = CFG_COLOR_BLACK;
  cfg->var_fg = CFG_COLOR_GREEN;
  cfg->var_bg = CFG_COLOR_BLACK;
  cfg->result_fg = CFG_COLOR_YELLOW;
  cfg->result_bg = CFG_COLOR_BLACK;
  cfg->status_fg = CFG_COLOR_WHITE;
  cfg->status_bg = CFG_COLOR_BLACK;
  cfg->kw_fg = CFG_COLOR_CYAN;
  cfg->kw_bg = CFG_COLOR_BLACK;
  cfg->type_fg = CFG_COLOR_MAGENTA;
  cfg->type_bg = CFG_COLOR_BLACK;
  cfg->str_fg = CFG_COLOR_GREEN;
  cfg->str_bg = CFG_COLOR_BLACK;
  cfg->num_fg = CFG_COLOR_YELLOW;
  cfg->num_bg = CFG_COLOR_BLACK;
  cfg->op_fg = CFG_COLOR_RED;
  cfg->op_bg = CFG_COLOR_BLACK;
  cfg->var_fg2 = CFG_COLOR_WHITE;
  cfg->var_bg2 = CFG_COLOR_BLACK;
  cfg->bool_fg = CFG_COLOR_CYAN;
  cfg->bool_bg = CFG_COLOR_BLACK;
  cfg->builtin_fg = CFG_COLOR_MAGENTA;
  cfg->builtin_bg = CFG_COLOR_BLACK;
  cfg->comment_fg = CFG_COLOR_BLUE;
  cfg->comment_bg = CFG_COLOR_BLACK;
  /* Shortcuts */
  cfg->key_step = ' ';
  cfg->key_run = 'a';
  cfg->key_pause = 'p';
  cfg->key_reset = 'r';
  cfg->key_quit = 'q';
  cfg->key_open = 'o';
  cfg->key_breakpoint = 'b';
  cfg->key_clear_breakpoints = 'B';
  cfg->key_step_over = 'n';
  cfg->key_speed_up = '+';
  cfg->key_speed_down = '-';
  cfg->key_wrap = 'w';
  cfg->key_help = 'h';
  cfg->key_copy_code = '1';
  cfg->key_copy_vars = '2';
  cfg->key_copy_results = '3';
  cfg->key_copy_selection = 3;   /* Ctrl+C */
  cfg->key_clear_selection = 27; /* Escape */
  strncpy(cfg->last_dir, ".", sizeof(cfg->last_dir) - 1);
  cfg->last_dir[sizeof(cfg->last_dir) - 1] = '\0';
}

typedef enum
{
  CFG_FIELD_COLOR,
  CFG_FIELD_KEY,
  CFG_FIELD_STR,
} ConfigFieldKind;

typedef struct
{
  const char* section;
  const char* key;
  size_t offset;
  ConfigFieldKind kind;
} ConfigField;

/* Ordre = ordre historique du fichier (affichage/groupement a l'ecriture). */
static const ConfigField config_fields[] = {
    {"colors", "code_fg", offsetof(Config, code_fg), CFG_FIELD_COLOR},
    {"colors", "code_bg", offsetof(Config, code_bg), CFG_FIELD_COLOR},
    {"colors", "var_fg", offsetof(Config, var_fg), CFG_FIELD_COLOR},
    {"colors", "var_bg", offsetof(Config, var_bg), CFG_FIELD_COLOR},
    {"colors", "result_fg", offsetof(Config, result_fg), CFG_FIELD_COLOR},
    {"colors", "result_bg", offsetof(Config, result_bg), CFG_FIELD_COLOR},
    {"colors", "status_fg", offsetof(Config, status_fg), CFG_FIELD_COLOR},
    {"colors", "status_bg", offsetof(Config, status_bg), CFG_FIELD_COLOR},
    {"colors", "kw_fg", offsetof(Config, kw_fg), CFG_FIELD_COLOR},
    {"colors", "kw_bg", offsetof(Config, kw_bg), CFG_FIELD_COLOR},
    {"colors", "type_fg", offsetof(Config, type_fg), CFG_FIELD_COLOR},
    {"colors", "type_bg", offsetof(Config, type_bg), CFG_FIELD_COLOR},
    {"colors", "str_fg", offsetof(Config, str_fg), CFG_FIELD_COLOR},
    {"colors", "str_bg", offsetof(Config, str_bg), CFG_FIELD_COLOR},
    {"colors", "num_fg", offsetof(Config, num_fg), CFG_FIELD_COLOR},
    {"colors", "num_bg", offsetof(Config, num_bg), CFG_FIELD_COLOR},
    {"colors", "op_fg", offsetof(Config, op_fg), CFG_FIELD_COLOR},
    {"colors", "op_bg", offsetof(Config, op_bg), CFG_FIELD_COLOR},
    {"colors", "var_fg2", offsetof(Config, var_fg2), CFG_FIELD_COLOR},
    {"colors", "var_bg2", offsetof(Config, var_bg2), CFG_FIELD_COLOR},
    {"colors", "bool_fg", offsetof(Config, bool_fg), CFG_FIELD_COLOR},
    {"colors", "bool_bg", offsetof(Config, bool_bg), CFG_FIELD_COLOR},
    {"colors", "builtin_fg", offsetof(Config, builtin_fg), CFG_FIELD_COLOR},
    {"colors", "builtin_bg", offsetof(Config, builtin_bg), CFG_FIELD_COLOR},
    {"colors", "comment_fg", offsetof(Config, comment_fg), CFG_FIELD_COLOR},
    {"colors", "comment_bg", offsetof(Config, comment_bg), CFG_FIELD_COLOR},
    {"shortcuts", "step", offsetof(Config, key_step), CFG_FIELD_KEY},
    {"shortcuts", "run", offsetof(Config, key_run), CFG_FIELD_KEY},
    {"shortcuts", "pause", offsetof(Config, key_pause), CFG_FIELD_KEY},
    {"shortcuts", "reset", offsetof(Config, key_reset), CFG_FIELD_KEY},
    {"shortcuts", "quit", offsetof(Config, key_quit), CFG_FIELD_KEY},
    {"shortcuts", "open", offsetof(Config, key_open), CFG_FIELD_KEY},
    {"shortcuts", "breakpoint", offsetof(Config, key_breakpoint), CFG_FIELD_KEY},
    {"shortcuts", "clear_breakpoints", offsetof(Config, key_clear_breakpoints), CFG_FIELD_KEY},
    {"shortcuts", "step_over", offsetof(Config, key_step_over), CFG_FIELD_KEY},
    {"shortcuts", "speed_up", offsetof(Config, key_speed_up), CFG_FIELD_KEY},
    {"shortcuts", "speed_down", offsetof(Config, key_speed_down), CFG_FIELD_KEY},
    {"shortcuts", "wrap", offsetof(Config, key_wrap), CFG_FIELD_KEY},
    {"shortcuts", "help", offsetof(Config, key_help), CFG_FIELD_KEY},
    {"shortcuts", "copy_code", offsetof(Config, key_copy_code), CFG_FIELD_KEY},
    {"shortcuts", "copy_vars", offsetof(Config, key_copy_vars), CFG_FIELD_KEY},
    {"shortcuts", "copy_results", offsetof(Config, key_copy_results), CFG_FIELD_KEY},
    {"shortcuts", "copy_selection", offsetof(Config, key_copy_selection), CFG_FIELD_KEY},
    {"shortcuts", "clear_selection", offsetof(Config, key_clear_selection), CFG_FIELD_KEY},
    {"browser", "last_dir", offsetof(Config, last_dir), CFG_FIELD_STR},
};

static const struct
{
  const char* name;
  int color;
} config_color_names[] = {
    {"black", CFG_COLOR_BLACK},   {"red", CFG_COLOR_RED},     {"green", CFG_COLOR_GREEN},
    {"yellow", CFG_COLOR_YELLOW}, {"blue", CFG_COLOR_BLUE},   {"magenta", CFG_COLOR_MAGENTA},
    {"cyan", CFG_COLOR_CYAN},     {"white", CFG_COLOR_WHITE},
};

int config_color_is_valid(const char* name)
{
  if (!name)
  {
    return 0;
  }
  for (size_t idx = 0; idx < sizeof(config_color_names) / sizeof(config_color_names[0]); idx++)
  {
    if (strcmp(name, config_color_names[idx].name) == 0)
    {
      return 1;
    }
  }
  return 0;
}

int config_color_from_name(const char* name)
{
  if (!name)
  {
    return CFG_COLOR_WHITE;
  }
  for (size_t idx = 0; idx < sizeof(config_color_names) / sizeof(config_color_names[0]); idx++)
  {
    if (strcmp(name, config_color_names[idx].name) == 0)
    {
      return config_color_names[idx].color;
    }
  }
  return CFG_COLOR_WHITE;
}

const char* config_color_name(int color)
{
  for (size_t idx = 0; idx < sizeof(config_color_names) / sizeof(config_color_names[0]); idx++)
  {
    if (config_color_names[idx].color == color)
    {
      return config_color_names[idx].name;
    }
  }
  return "white";
}

static char parse_key_value(const char* val)
{
  /* Valeur vide ou blanche uniquement : le trim amont laisse alors un '\n'
   * residuel, a traiter comme absent. */
  while (val && (*val == ' ' || *val == '\t' || *val == '\n' || *val == '\r'))
  {
    val++;
  }
  if (!val || !val[0])
  {
    return 0;
  }
  if (strcmp(val, "space") == 0)
  {
    return ' ';
  }
  if (strcmp(val, "escape") == 0)
  {
    return 27;
  }
  if (strcmp(val, "ctrl_c") == 0)
  {
    return 3;
  }
  return val[0];
}

static void config_apply_str(char* dst, size_t dst_size, const char* val);

static void config_apply_value(Config* cfg, const ConfigField* field, const char* val,
                               Logger* logger)
{
  char* dst = (char*) cfg + field->offset;
  if (field->kind == CFG_FIELD_COLOR)
  {
    if (!config_color_is_valid(val))
    {
      log_warn_at(logger, "config: unknown color '%s' for %s.%s, keeping default", val,
                  field->section, field->key);
      return;
    }
    *(int*) dst = config_color_from_name(val);
  }
  else if (field->kind == CFG_FIELD_STR)
  {
    config_apply_str(dst, 512, val);
  }
  else
  {
    char key_val = parse_key_value(val);
    if (key_val == 0)
    {
      log_warn_at(logger, "config: empty shortcut for %s.%s, keeping default", field->section,
                  field->key);
      return;
    }
    *dst = key_val;
  }
}

static void config_apply_str(char* dst, size_t dst_size, const char* val)
{
  if (!val || !val[0])
  {
    return;
  }
  /* Ignorer les valeurs ne contenant que des espaces/tabs/nouvelles lignes
   * (ex. "last_dir=" suivi d'un saut de ligne). */
  const char* pos = val;
  while (*pos == ' ' || *pos == '\t' || *pos == '\n' || *pos == '\r')
  {
    pos++;
  }
  if (!pos[0])
  {
    return;
  }
  strncpy(dst, val, dst_size - 1);
  dst[dst_size - 1] = '\0';
}

int config_load(Config* cfg, Logger* logger)
{
  config_defaults(cfg);
  char path[512];
  config_path_buf(path, sizeof(path));

  FILE* file = fopen(path, "r");
  if (!file)
  {
    /* Premier lancement : créer le fichier avec les défauts */
    config_save(cfg, logger);
    return 1;
  }

  char line[256];
  char section[64] = "";
  while (fgets(line, sizeof(line), file))
  {
    char* parse_ptr = line;
    while (*parse_ptr == ' ' || *parse_ptr == '\t')
    {
      parse_ptr++;
    }
    if (*parse_ptr == '#' || *parse_ptr == ';' || *parse_ptr == '\n' || *parse_ptr == '\0')
    {
      continue;
    }
    if (*parse_ptr == '[')
    {
      const char* end_ptr = strchr(parse_ptr, ']');
      if (end_ptr)
      {
        size_t len = (size_t) (end_ptr - parse_ptr - 1);
        if (len < sizeof(section))
        {
          memcpy(section, parse_ptr + 1, len);
          section[len] = '\0';
        }
      }
      continue;
    }
    char* eq_pos = strchr(parse_ptr, '=');
    if (!eq_pos)
    {
      continue;
    }
    *eq_pos = '\0';
    char* key = parse_ptr;
    char* val = eq_pos + 1;
    /* trim trailing whitespace on key */
    char* key_end = key + strlen(key) - 1;
    while (key_end > key &&
           (*key_end == ' ' || *key_end == '\t' || *key_end == '\n' || *key_end == '\r'))
    {
      *key_end-- = '\0';
    }
    while (*val == ' ' || *val == '\t')
    {
      val++;
    }
    char* val_end = val + strlen(val) - 1;
    while (val_end > val &&
           (*val_end == ' ' || *val_end == '\t' || *val_end == '\n' || *val_end == '\r'))
    {
      *val_end-- = '\0';
    }

    for (size_t idx = 0; idx < sizeof(config_fields) / sizeof(config_fields[0]); idx++)
    {
      const ConfigField* field = &config_fields[idx];
      if (strcmp(section, field->section) == 0 && strcmp(key, field->key) == 0)
      {
        config_apply_value(cfg, field, val, logger);
        break;
      }
    }
  }
  fclose(file);
  return 0;
}

int config_save(const Config* cfg, Logger* logger)
{
  (void) logger;
  char path[512];
  config_path_buf(path, sizeof(path));

  /* créer le répertoire parent (et ses ancêtres manquants) */
  char dir[512];
  safe_strcpy(dir, path, sizeof(dir));
  char* slash = strrchr(dir, '/');
  if (slash)
  {
    *slash = '\0';
    for (char* dir_ptr = dir + 1; *dir_ptr; dir_ptr++)
    {
      if (*dir_ptr == '/')
      {
        *dir_ptr = '\0';
        mkdir(dir, 0755);
        *dir_ptr = '/';
      }
    }
    mkdir(dir, 0755);
  }

  FILE* file = fopen(path, "w");
  if (!file)
  {
    return -1;
  }

  const char* current_section = NULL;
  for (size_t idx = 0; idx < sizeof(config_fields) / sizeof(config_fields[0]); idx++)
  {
    const ConfigField* field = &config_fields[idx];
    if (field->section != current_section)
    {
      /* Nouvelle section : ligne vide de separation avant [shortcuts]. */
      if (current_section)
      {
        fprintf(file, "\n");
      }
      fprintf(file, "[%s]\n", field->section);
      current_section = field->section;
    }
    const char* src = (const char*) cfg + field->offset;
    if (field->kind == CFG_FIELD_COLOR)
    {
      fprintf(file, "%s=%s\n", field->key, config_color_name(*(const int*) src));
    }
    else if (field->kind == CFG_FIELD_STR)
    {
      fprintf(file, "%s=%s\n", field->key, src);
    }
    else if (strcmp(field->key, "step") == 0 && *src == ' ')
    {
      fprintf(file, "step=space\n");
    }
    else if (strcmp(field->key, "clear_selection") == 0 && *src == 27)
    {
      fprintf(file, "clear_selection=escape\n");
    }
    else if (strcmp(field->key, "copy_selection") == 0 && *src == 3)
    {
      fprintf(file, "copy_selection=ctrl_c\n");
    }
    else
    {
      fprintf(file, "%s=%c\n", field->key, *src);
    }
  }
  fclose(file);
  return 0;
}

const char* config_get_last_dir(const Config* cfg)
{
  if (!cfg || !cfg->last_dir[0])
  {
    return ".";
  }
  return cfg->last_dir;
}

int config_set_last_dir(Config* cfg, const char* dir, Logger* logger)
{
  if (!cfg || !dir || !dir[0])
  {
    return -1;
  }
  strncpy(cfg->last_dir, dir, sizeof(cfg->last_dir) - 1);
  cfg->last_dir[sizeof(cfg->last_dir) - 1] = '\0';
  return config_save(cfg, logger);
}
