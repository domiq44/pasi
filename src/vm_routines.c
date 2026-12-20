/**
 * @file vm_routines.c
 * @brief Exécution des routines (fonctions/procédures) de la machine virtuelle
 * @details Gestion de la pile d'appels, frames, paramètres, valeurs de retour
 * et récursion.
 */
#include "../include/app.h"
#include "../include/log.h"
#include "../include/utils.h"
#include "../include/vm_call.h"
#include "../include/vm_vars.h"
#include "../include/expr.h"
#include "../include/vm_io.h"
#include "../include/vm.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

/* Drops the innermost call frame: its slots (params + locals) are freed
 * and nvars returns to the frame base, leaving globals untouched. */
static void pop_frame(App* app)
{
  if (app->nframes <= 0)
  {
    return;
  }
  int base = app->frame_bases[app->nframes - 1];
  for (int var_idx = base; var_idx < app->nvars; var_idx++)
  {
    free(app->vars[var_idx].elems);
    app->vars[var_idx].elems = NULL;
    app->vars[var_idx].array_dims[0] = 0;
    app->vars[var_idx].array_dims[1] = 0;
    app->vars[var_idx].record_type = -1;
    app->vars[var_idx].record_len = 0;
  }
  app->nvars = base;
  app->nframes--;
}

/* Pops the current frame and resumes the caller statement. */
void finish_frame_return(App* app)
{
  int return_pc = app->call_return_pcs[app->nframes - 1];
  pop_frame(app);
  app->pc = return_pc;
}

/* Empties the record return value (heap). */
void clear_record_retval(App* app)
{
  free(app->record_retval);
  app->record_retval = NULL;
  app->record_retval_len = 0;
  app->record_retval_type = -1;
}

/* Default return register for a fallthrough (no Retourner): zero in the
 * declared return type, zeroed fields for a record return. */
void set_default_retval(App* app, const Routine* routine)
{
  clear_record_retval(app);
  memset(&app->func_retval, 0, sizeof app->func_retval);
  app->func_retval.type =
      routine->is_function && routine->ret_record < 0 ? routine->ret_type : V_INT;
  if (routine->ret_record >= 0 && routine->ret_record < app->nrecord_types)
  {
    RecordType* rectype = &app->record_types[routine->ret_record];
    app->record_retval = calloc((size_t) rectype->nfields, sizeof(Value));
    if (app->record_retval)
    {
      for (int field_idx = 0; field_idx < rectype->nfields; field_idx++)
      {
        app->record_retval[field_idx].type = rectype->fields[field_idx].type;
      }
      app->record_retval_len = rectype->nfields;
      app->record_retval_type = routine->ret_record;
    }
  }
}

/* Lossless scalar conversions accepted by assign_to_value, factored out
 * so call validation can check arguments before pushing a frame. */
static int scalar_type_compatible(VType declared, Value val)
{
  if (declared == val.type)
  {
    return 1;
  }
  if (declared == V_INT && val.type == V_DOUBLE && val.d >= INT_MIN && val.d <= INT_MAX &&
      val.d == (double) (int) val.d)
  {
    return 1;
  }
  return declared == V_DOUBLE && val.type == V_INT;
}

/* Evaluates one textual call argument: a bare record variable is copied
 * as a record argument, anything else goes through eval_expr. */
static int eval_call_arg_string(App* app, const char* arg_text, CallArg* out_arg)
{
  char trimmed[512];
  trimmed_slice(arg_text, 0, strlen(arg_text), trimmed, sizeof(trimmed));
  memset(out_arg, 0, sizeof *out_arg);
  out_arg->scalar.type = V_INT;
  out_arg->rec_type = -1;
  if (trimmed_is_identifier(trimmed))
  {
    const Var* var_ptr = find_var(app, trimmed);
    if (var_ptr && var_ptr->record_type >= 0 && var_ptr->elems)
    {
      out_arg->is_record = 1;
      out_arg->rec_len = var_ptr->record_len;
      out_arg->rec_type = var_ptr->record_type;
      out_arg->rec_elems = copy_record_elems(var_ptr->elems, var_ptr->record_len);
      return out_arg->rec_elems != NULL || var_ptr->record_len == 0;
    }
  }
  out_arg->scalar = eval_expr(app, trimmed);
  return 1;
}

/* Parses "name(arg, ...)" from text: extracts the routine name and
 * evaluates each top-level argument (strings and nested ()/[] aware).
 * Returns 0 (with the copies made so far in args, nargs set) when the
 * parenthesised list is malformed or overflows MAX_ROUTINE_PARAMS. */
int parse_call_args(App* app, const char* text, char* name_out, size_t name_size, CallArg* args,
                    int* nargs_out, // NOLINT(bugprone-easily-swappable-parameters)
                    int* whole_out) // NOLINT(bugprone-easily-swappable-parameters)
{
  *nargs_out = 0;
  if (whole_out)
  {
    *whole_out = 0;
  }
  const char* open_ptr = strchr(text, '(');
  if (!open_ptr)
  {
    return 0;
  }
  trimmed_slice(text, 0, (size_t) (open_ptr - text), name_out, name_size);
  if (!trimmed_is_identifier(name_out))
  {
    return 0;
  }
  int depth = 0;
  int in_string = 0;
  const char* close_ptr = NULL;
  for (const char* scan = open_ptr; *scan; scan++)
  {
    if (in_string)
    {
      if (*scan == '\\' && scan[1])
      {
        scan++;
      }
      else if (*scan == '"')
      {
        in_string = 0;
      }
      continue;
    }
    if (*scan == '"')
    {
      in_string = 1;
    }
    else if (*scan == '(' || *scan == '[')
    {
      depth++;
    }
    else if (*scan == ')' || *scan == ']')
    {
      depth--;
      if (depth == 0)
      {
        close_ptr = scan;
        break;
      }
    }
  }
  if (!close_ptr || *close_ptr != ')')
  {
    return 0;
  }
  if (whole_out)
  {
    const char* rest = close_ptr + 1;
    while (isspace((unsigned char) *rest))
    {
      rest++;
    }
    *whole_out = *rest == '\0';
  }
  const char* args_begin = open_ptr + 1;
  if (args_begin == close_ptr)
  {
    return 1;
  }
  int nargs = 0;
  int paren_depth = 0;
  int in_arg_string = 0;
  const char* arg_begin = args_begin;
  for (const char* scan = args_begin;; scan++)
  {
    int at_end = scan == close_ptr;
    if (!at_end)
    {
      if (in_arg_string)
      {
        if (*scan == '\\' && scan[1])
        {
          scan++;
        }
        else if (*scan == '"')
        {
          in_arg_string = 0;
        }
        continue;
      }
      if (*scan == '"')
      {
        in_arg_string = 1;
        continue;
      }
      if (*scan == '(' || *scan == '[')
      {
        paren_depth++;
        continue;
      }
      if (*scan == ')' || *scan == ']')
      {
        paren_depth--;
        continue;
      }
      if (*scan != ',' || paren_depth != 0)
      {
        continue;
      }
    }
    char arg_text[512];
    trimmed_slice(text, (size_t) (arg_begin - text), (size_t) (scan - text), arg_text,
                  sizeof(arg_text));
    if (arg_text[0] == '\0')
    {
      return 0;
    }
    if (nargs >= MAX_ROUTINE_PARAMS)
    {
      log_error_at(&app->logger, "too many arguments in call to %s", name_out);
      app->error_count++;
      *nargs_out = nargs;
      return 0;
    }
    if (!eval_call_arg_string(app, arg_text, &args[nargs]))
    {
      log_error_at(&app->logger, "cannot evaluate an argument in call to %s", name_out);
      app->error_count++;
      *nargs_out = nargs;
      return 0;
    }
    nargs++;
    if (at_end)
    {
      break;
    }
    arg_begin = scan + 1;
  }
  *nargs_out = nargs;
  return 1;
}

void vm_free_call_args(CallArg* args, int nargs)
{
  for (int arg_idx = 0; arg_idx < nargs; arg_idx++)
  {
    free(args[arg_idx].rec_elems);
    args[arg_idx].rec_elems = NULL;
  }
}

/* Pushes a call frame: parameter slots are appended in order (copies for
 * records), callers have already validated count and types. */
static int push_frame(App* app, int routine_idx, const CallArg* args, int return_pc)
{
  const Routine* routine = &app->routines[routine_idx];
  if (app->nframes >= MAX_CALL_DEPTH)
  {
    log_error_at(&app->logger, "call depth exceeded in routine %s", routine->name);
    app->error_count++;
    return 0;
  }
  if (app->nvars + routine->nparams > MAX_VARS)
  {
    log_error_at(&app->logger, "too many variables in call to %s", routine->name);
    app->error_count++;
    return 0;
  }
  app->frame_bases[app->nframes] = app->nvars;
  app->call_return_pcs[app->nframes] = return_pc;
  app->call_routine_stack[app->nframes] = routine_idx;
  app->nframes++;
  for (int param_idx = 0; param_idx < routine->nparams; param_idx++)
  {
    const RoutineParam* param = &routine->params[param_idx];
    Var* slot = &app->vars[app->nvars++];
    memset(slot, 0, sizeof *slot);
    safe_strcpy(slot->name, param->name, sizeof(slot->name));
    slot->record_type = -1;
    if (param->record_type >= 0)
    {
      slot->type = V_INT;
      slot->val.type = V_INT;
      slot->record_type = param->record_type;
      /* Callers fill every argument (memset + setters in expr.c/vm.c) but
       * the analyzer cannot see through the public vm_execute_call entry. */
      /* NOLINTNEXTLINE(clang-analyzer-core.uninitialized.Assign) */
      slot->record_len = args[param_idx].rec_len;
      slot->elems = copy_record_elems(args[param_idx].rec_elems, args[param_idx].rec_len);
      slot->defined = 1;
    }
    else
    {
      slot->type = param->type;
      slot->val.type = param->type;
      if (assign_to_value(app, slot->name, &slot->val, param->type, args[param_idx].scalar))
      {
        slot->defined = 1;
      }
    }
  }
  return 1;
}

/* Point d'entrée public pour exécuter un appel de routine (depuis ST_CALL
 * ou une expression de fonction). Valide args, pousse frame, exécute corps
 * imbriqué via step_one() en boucle, dépile, restaure pc. */
int vm_execute_call(App* app, const char* name, CallArg* args, int nargs)
{
  int routine_idx = vm_find_routine(app, name);
  if (routine_idx < 0)
  {
    log_error_at(&app->logger, "undefined routine: %s", name);
    app->error_count++;
    return 0;
  }
  const Routine* routine = &app->routines[routine_idx];
  if (nargs != routine->nparams)
  {
    log_error_at(&app->logger, "wrong number of arguments for routine %s", name);
    app->error_count++;
    return 0;
  }
  for (int param_idx = 0; param_idx < nargs; param_idx++)
  {
    const RoutineParam* param = &routine->params[param_idx];
    int mismatch = 0;
    if (param->record_type >= 0)
    {
      mismatch = !args[param_idx].is_record || args[param_idx].rec_type != param->record_type;
    }
    else if (args[param_idx].is_record)
    {
      mismatch = 1;
    }
    else
    {
      mismatch = !scalar_type_compatible(param->type, args[param_idx].scalar);
    }
    if (mismatch)
    {
      log_error_at(&app->logger, "argument %d type mismatch in call to %s", param_idx + 1, name);
      app->error_count++;
      return 0;
    }
  }
  set_default_retval(app, routine);
  int saved_pc = app->pc;
  int entered_depth = app->nframes;
  if (!push_frame(app, routine_idx, args, saved_pc))
  {
    app->pc = saved_pc;
    return 0;
  }
  app->pc = routine->body_start;
  /* Nested execution: step_one advances the callee (and deeper calls
   * recurse the same way, which is what makes recursion work). The
   * caller pc saved in the frame is whatever statement called, so a
   * caller step_one resumes by its own pc++ after we restore it here. */
  while (app->nframes > entered_depth && app->running && app->pc >= 0 && app->pc < app->nstmts)
  {
    if (!step_one(app))
    {
      break;
    }
  }
  while (app->nframes > entered_depth)
  {
    pop_frame(app);
  }
  app->pc = saved_pc;
  return 1;
}
