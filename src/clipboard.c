/**
 * @file clipboard.c
 * @brief Gestion du presse-papier système (xclip/pbcopy)
 * @details Copie du code, variables, résultats ou sélection courante.
 */
#include "../include/clipboard.h"
#include "../include/app.h"
#include "../include/config.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* Ouvre un flux vers l'outil presse-papiers système (xclip, puis pbcopy).
 * Retourne NULL (dégradation silencieuse) si aucun n'est disponible. */
static FILE* clip_open(void)
{
  if (access("/usr/bin/xclip", X_OK) == 0)
  {
    /* popen is used for clipboard integration; these are trusted commands */
    /* NOLINTNEXTLINE(bugprone-command-processor) */
    return popen("xclip -selection clipboard", "w");
  }
  if (access("/usr/bin/pbcopy", X_OK) == 0)
  {
    /* NOLINTNEXTLINE(bugprone-command-processor) */
    return popen("pbcopy", "w");
  }
  return NULL;
}

static void write_clip_value(FILE* clip, Value elem)
{
  if (elem.type == V_INT)
  {
    fprintf(clip, "%d", elem.i);
  }
  else if (elem.type == V_DOUBLE)
  {
    fprintf(clip, "%.10g", elem.d);
  }
  else if (elem.type == V_STR)
  {
    fprintf(clip, "%s", elem.s);
  }
  else
  {
    fprintf(clip, "%s", elem.b ? "Vrai" : "Faux");
  }
}

/* One clipboard line for a record variable: name:Type{field=value,...}. */
static void write_clip_record(FILE* clip, const App* app, const Var* var_ptr)
{
  if (var_ptr->record_type < 0 || var_ptr->record_type >= app->nrecord_types)
  {
    fprintf(clip, "%s:<record>\n", var_ptr->name);
    return;
  }
  const RecordType* rectype = &app->record_types[var_ptr->record_type];
  fprintf(clip, "%s:%s{", var_ptr->name, rectype->name);
  int field_count = var_ptr->record_len < rectype->nfields ? var_ptr->record_len : rectype->nfields;
  for (int field_idx = 0; field_idx < field_count; field_idx++)
  {
    if (field_idx > 0)
    {
      fprintf(clip, ",");
    }
    fprintf(clip, "%s=", rectype->fields[field_idx].name);
    write_clip_value(clip, var_ptr->elems[field_idx]);
  }
  fprintf(clip, "}\n");
}

/* One clipboard line for a variable: record as name:Type{field=value,...},
 * array as name[len]=value,..., scalar as name=value. Shared by the
 * selection and full-copy paths; exposed for unit tests. */
void clipboard_format_var(FILE* clip, const App* app, const Var* var_ptr)
{
  if (var_ptr->record_type >= 0 && var_ptr->elems)
  {
    write_clip_record(clip, app, var_ptr);
  }
  else if (var_ptr->array_dims[0] > 0 && var_ptr->elems)
  {
    int total = var_ptr->array_dims[0] * (var_ptr->array_dims[1] > 0 ? var_ptr->array_dims[1] : 1);
    if (var_ptr->array_dims[1] > 0)
    {
      fprintf(clip, "%s[%d][%d]=", var_ptr->name, var_ptr->array_dims[0], var_ptr->array_dims[1]);
    }
    else
    {
      fprintf(clip, "%s[%d]=", var_ptr->name, var_ptr->array_dims[0]);
    }
    for (int elem_idx = 0; elem_idx < total; elem_idx++)
    {
      if (elem_idx > 0)
      {
        fprintf(clip, ",");
      }
      write_clip_value(clip, var_ptr->elems[elem_idx]);
    }
    fprintf(clip, "\n");
  }
  else if (var_ptr->val.type == V_INT)
  {
    fprintf(clip, "%s=%d\n", var_ptr->name, var_ptr->val.i);
  }
  else if (var_ptr->val.type == V_DOUBLE)
  {
    fprintf(clip, "%s=%.10g\n", var_ptr->name, var_ptr->val.d);
  }
  else if (var_ptr->val.type == V_STR)
  {
    fprintf(clip, "%s=%s\n", var_ptr->name, var_ptr->val.s);
  }
  else
  {
    fprintf(clip, "%s=%s\n", var_ptr->name, var_ptr->val.b ? "Vrai" : "Faux");
  }
}

static void clip_copy_selection(FocusPanel focus, App* app, int sel_start, int sel_end)
{
  FILE* clip = clip_open();
  if (!clip)
  {
    return;
  }
  if (sel_start < 0 || sel_end < 0)
  {
    pclose(clip);
    return;
  }
  int start = sel_start < sel_end ? sel_start : sel_end;
  int end = sel_start < sel_end ? sel_end : sel_start;
  if (focus == FOCUS_CODE) /* Code */
  {
    for (int i = start; i <= end && i < app->nstmts; i++)
    {
      fprintf(clip, "%s\n", app->stmts[i].raw);
    }
  }
  else if (focus == FOCUS_VARS) /* Variables */
  {
    for (int i = start; i <= end && i < app->nvars; i++)
    {
      Var* var_ptr = &app->vars[i];
      clipboard_format_var(clip, app, var_ptr);
    }
  }
  else if (focus == FOCUS_RESULTS) /* Results */
  {
    char copy[4096];
    snprintf(copy, sizeof(copy), "%s", app->results);
    char* lines[256];
    int num_lines = 0;
    char* save = NULL;
    char* token = strtok_r(copy, "\n", &save);
    while (token && num_lines < 256)
    {
      lines[num_lines++] = token;
      token = strtok_r(NULL, "\n", &save);
    }
    for (int i = start; i <= end && i < num_lines; i++)
    {
      fprintf(clip, "%s\n", lines[i]);
    }
  }
  pclose(clip);
}

static void clip_copy_all(App* app, int key, const Config* cfg)
{
  FILE* clip = clip_open();
  if (!clip)
  {
    return;
  }
  if (key == cfg->key_copy_code)
  {
    for (int stmt_idx = 0; stmt_idx < app->nstmts; stmt_idx++)
    {
      fprintf(clip, "%s\n", app->stmts[stmt_idx].raw);
    }
  }
  else if (key == cfg->key_copy_vars)
  {
    for (int var_idx = 0; var_idx < app->nvars; var_idx++)
    {
      Var* var_ptr = &app->vars[var_idx];
      clipboard_format_var(clip, app, var_ptr);
    }
  }
  else
  {
    fprintf(clip, "%s\n", app->results);
  }
  pclose(clip);
}

/* Public API */
void copy_selection_to_clipboard(FocusPanel focus, App* app, int sel_start, int sel_end)
{
  clip_copy_selection(focus, app, sel_start, sel_end);
}

void handle_clipboard(App* app, int key, const Config* cfg)
{
  clip_copy_all(app, key, cfg);
}
