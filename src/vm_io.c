/**
 * @file vm_io.c
 * @brief Entrées/sorties de la machine virtuelle
 * @details Affichage (Afficher/Écrire), saisie (Lire), injection read_line.
 */
#include "../include/app.h"
#include "../include/log.h"
#include "../include/utils.h"
#include "../include/vm_io.h"
#include "../include/vm_vars.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Écrit une ligne dans le buffer de résultats (UI) ou directement sur
 * output_fp (mode batch streaming). Comptabilise une troncature une seule fois. */
void append_result(App* app, const char* str)
{
  /* Batch streaming: the line goes straight to output_fp with no size
   * limit, so results[] (and its truncation) only applies to the
   * interactive display buffer. A write failure is counted once. */
  if (app->output_fp)
  {
    int out_failed = fputs(str, app->output_fp) == EOF || fputc('\n', app->output_fp) == EOF;
    if (out_failed && !app->results_truncated)
    {
      app->results_truncated = 1;
      log_error_at(&app->logger, "failed to write output");
      app->error_count++;
    }
    return;
  }
  /* Count a truncation only once: after the buffer is full, further
   * appends are dropped silently instead of flooding error_count. */
  if (app->results_truncated)
  {
    return;
  }
  int truncated = safe_strcat(app->results, str, sizeof(app->results)) != 0;
  if (safe_strcat(app->results, "\n", sizeof(app->results)) != 0)
  {
    truncated = 1;
  }
  if (truncated)
  {
    app->results_truncated = 1;
    log_error_at(&app->logger, "Result buffer truncated");
    app->error_count++;
  }
}

/* Évalue la vérité d'une valeur de condition (bool, int, double acceptés). */
int value_truth(App* app, Value cond_val)
{
  if (cond_val.type == V_BOOL)
  {
    return cond_val.b;
  }
  if (cond_val.type == V_INT)
  {
    return cond_val.i != 0;
  }
  if (cond_val.type == V_DOUBLE)
  {
    return cond_val.d != 0;
  }
  log_error_at(&app->logger, "type error: string used as a condition");
  app->error_count++;
  return 0;
}

/* Nom lisible d'un type (pour messages d'erreur). */
static const char* type_name(VType type)
{
  if (type == V_INT)
  {
    return "entier/integer";
  }
  if (type == V_DOUBLE)
  {
    return "reel/real";
  }
  if (type == V_STR)
  {
    return "chaine/string";
  }
  return "booleen/boolean";
}

/* Affecte val à un slot déclaré en n'autorisant que les conversions sans perte :
 * int->double promotion, double entier dans [INT_MIN,INT_MAX]->int.
 * Retourne 1 si l'affectation a eu lieu. */
int assign_to_value(App* app, const char* target_name, Value* slot, VType declared, Value val)
{
  int accepted = 0;
  Value converted = val;
  if (declared == val.type)
  {
    accepted = 1;
  }
  else if (declared == V_INT && val.type == V_DOUBLE && val.d >= INT_MIN && val.d <= INT_MAX &&
           val.d == (double) (int) val.d)
  {
    memset(&converted, 0, sizeof converted);
    converted.type = V_INT;
    converted.i = (int) val.d;
    accepted = 1;
  }
  else if (declared == V_DOUBLE && val.type == V_INT)
  {
    memset(&converted, 0, sizeof converted);
    converted.type = V_DOUBLE;
    converted.d = val.i;
    accepted = 1;
  }
  if (!accepted)
  {
    log_error_at(&app->logger, "type error: cannot assign %s to variable %s of type %s",
                 type_name(val.type), target_name, type_name(declared));
    app->error_count++;
    return 0;
  }
  *slot = converted;
  return 1;
}

/* Variante pour variable déjà trouvée. */
int assign_value(App* app, Var* var_ptr, Value val)
{
  int done = assign_to_value(app, var_ptr->name, &var_ptr->val, var_ptr->type, val);
  if (done)
  {
    var_ptr->defined = 1;
  }
  return done;
}

/* Exécute l'instruction Lire : résout la cible (scalaire/index/champ),
 * appelle read_line injecté ou stdin, parse selon le type cible. */
void step_input(App* app, Stmt* stmt)
{
  Var* var_ptr = NULL;
  Value* slot = NULL;
  if (strchr(stmt->var, '[') && strchr(stmt->var, '.'))
  {
    slot = resolve_array_field_slot(app, stmt->var, &var_ptr);
    if (!slot)
    {
      app->pc++;
      return;
    }
  }
  else if (strchr(stmt->var, '['))
  {
    slot = resolve_array_slot(app, stmt->var, &var_ptr);
    if (!slot)
    {
      app->pc++;
      return;
    }
  }
  else if (strchr(stmt->var, '.'))
  {
    slot = resolve_field_slot(app, stmt->var, &var_ptr);
    if (!slot)
    {
      app->pc++;
      return;
    }
  }
  else
  {
    var_ptr = find_var(app, stmt->var);
    if (!var_ptr)
    {
      var_ptr = add_var(app, stmt->var, V_INT);
    }
    if (!var_ptr)
    {
      log_error_at(&app->logger, "too many variables: %s", stmt->var);
      app->error_count++;
      app->pc++;
      return;
    }
    if (var_ptr->array_dims[0] > 0)
    {
      log_error_at(&app->logger, "Lire: array variable requires an index: %s", stmt->var);
      app->error_count++;
      app->pc++;
      return;
    }
    slot = &var_ptr->val;
  }
  /* Effective slot type: array element type, record field type, or the
   * scalar variable type — slot->type carries it in all three cases. */
  VType target_type = slot->type;
  char buf[MAX_STR];
  buf[0] = 0;
  int have_input = 1;
  if (app->read_line)
  {
    /* Saisie injectee par la couche UI (echo/mvprintw/getnstr cote
     * ui_event.c) ou par un test : le coeur ne connait plus ncurses. */
    have_input = app->read_line(app->read_ctx, stmt->var, buf, MAX_STR - 1);
  }
  else
  {
    /* Repli batch (et tests sans lecteur injecte) : stdin ligne par ligne. */
    if (!fgets(buf, MAX_STR - 1, stdin))
    {
      have_input = 0;
    }
    else if (!strchr(buf, '\n'))
    {
      /* The physical line did not fit in the buffer (no newline read):
       * drain the rest of the line so the next Lire does not consume its
       * tail as a fresh input, and count the truncation once. A line of
       * exactly the buffer capacity spills only its newline: no error. */
      int has_extra = 0;
      int next_char = 0;
      while ((next_char = fgetc(stdin)) != EOF && next_char != '\n')
      {
        has_extra = 1;
      }
      if (has_extra)
      {
        log_error_at(&app->logger, "Lire: input line too long (truncated)");
        app->error_count++;
      }
    }
    size_t blen = strlen(buf);
    while (blen > 0 && (buf[blen - 1] == '\n' || buf[blen - 1] == '\r'))
    {
      buf[--blen] = 0;
    }
  }
  if (!have_input)
  {
    /* EOF is fatal: continuing would re-read EOF forever (assigning the
     * zero value each time) until the step budget finally stops the
     * program with a flood of repeated errors. */
    log_error_at(&app->logger, "Lire: premature end of input");
    app->error_count++;
    memset(slot, 0, sizeof *slot);
    slot->type = target_type;
    var_ptr->defined = 1;
    app->pc++;
    app->running = 0;
    return;
  }
  if (target_type == V_STR)
  {
    slot->type = V_STR;
    safe_strcpy(slot->s, buf, sizeof(slot->s));
  }
  else if (target_type == V_DOUBLE)
  {
    /* French decimal comma is accepted: 3,14 reads as 3.14. */
    for (int char_idx = 0; buf[char_idx]; char_idx++)
    {
      if (buf[char_idx] == ',')
      {
        buf[char_idx] = '.';
      }
    }
    char* endptr = NULL;
    errno = 0;
    double dval = strtod(buf, &endptr);
    while (endptr && *endptr && isspace((unsigned char) *endptr))
    {
      endptr++;
    }
    if (endptr == buf || (endptr && *endptr != '\0') || errno == ERANGE)
    {
      log_error_at(&app->logger, "Lire: invalid real input: %s", buf);
      app->error_count++;
      dval = 0;
    }
    slot->type = V_DOUBLE;
    slot->d = dval;
  }
  else if (target_type == V_BOOL)
  {
    char lowered[MAX_STR];
    safe_strcpy(lowered, buf, sizeof(lowered));
    for (int char_idx = 0; lowered[char_idx]; char_idx++)
    {
      lowered[char_idx] = (char) tolower((unsigned char) lowered[char_idx]);
    }
    int bool_val;
    if (!strcmp(lowered, "vrai") || !strcmp(lowered, "true"))
    {
      bool_val = 1;
    }
    else if (!strcmp(lowered, "faux") || !strcmp(lowered, "false"))
    {
      bool_val = 0;
    }
    else
    {
      char* endptr = NULL;
      errno = 0;
      long int_val = strtoll(buf, &endptr, 10);
      while (endptr && endptr < buf + sizeof(buf) && *endptr && isspace((unsigned char) *endptr))
      {
        endptr++;
      }
      if (endptr == buf || (endptr && *endptr != '\0') || errno == ERANGE)
      {
        log_error_at(&app->logger, "Lire: invalid boolean input: %s", buf);
        app->error_count++;
        int_val = 0;
      }
      bool_val = (int_val != 0);
    }
    slot->type = V_BOOL;
    slot->b = bool_val;
  }
  else
  {
    char* endptr = NULL;
    errno = 0;
    long long int_val = strtoll(buf, &endptr, 10);
    while (endptr && *endptr && isspace((unsigned char) *endptr))
    {
      endptr++;
    }
    if (endptr == buf || (endptr && *endptr != '\0') || errno == ERANGE)
    {
      log_error_at(&app->logger, "Lire: invalid integer input: %s", buf);
      app->error_count++;
      int_val = 0;
    }
    else if (int_val > INT_MAX || int_val < INT_MIN)
    {
      log_error_at(&app->logger, "Lire: integer overflow: %s", buf);
      app->error_count++;
      int_val = int_val > INT_MAX ? INT_MAX : INT_MIN;
    }
    slot->type = V_INT;
    slot->i = (int) int_val;
  }
  var_ptr->defined = 1;
  app->pc++;
}
