/**
 * @file parser_routines.c
 * @brief Parsing des définitions de routines (fonctions/procédures)
 * @details Extraction du nom, paramètres, type de retour. Résolution des types
 * après enregistrement de tous les types d'enregistrements.
 */
#include "../include/app.h"
#include "../include/log.h"
#include "../include/parser_routines.h"
#include "../include/parser_utils.h"
#include "../include/utils.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Parse un en-tête de routine ("Fonction nom(a : entier) : reel" /
 * "Procedure nom(...)") dans routine (types scalaires résolus plus tard,
 * une fois tous les types d'enregistrements connus). */
void parse_routine_header(App* app, const char* line, Routine* routine, int is_function)
{
  memset(routine, 0, sizeof *routine);
  routine->is_function = is_function;
  routine->ret_type = V_INT;
  routine->ret_record = -1;
  const char* ptr = line;
  while (*ptr && !isspace((unsigned char) *ptr))
  {
    ptr++;
  }
  if (!copy_next_token(app, &ptr, routine->name, sizeof(routine->name), "routine name"))
  {
    return;
  }
  const char* params_begin = NULL;
  const char* params_end = NULL;
  while (*ptr && isspace((unsigned char) *ptr))
  {
    ptr++;
  }
  if (*ptr == '(')
  {
    params_begin = ptr + 1;
    int depth = 1;
    const char* scan = params_begin;
    while (*scan && depth > 0)
    {
      if (*scan == '(')
      {
        depth++;
      }
      else if (*scan == ')')
      {
        depth--;
      }
      scan++;
    }
    params_end = depth == 0 ? scan - 1 : scan;
    ptr = scan;
  }
  if (params_begin && params_end > params_begin)
  {
    const char* param_ptr = params_begin;
    while (param_ptr < params_end)
    {
      const char* comma = param_ptr;
      int bracket_depth = 0;
      while (comma < params_end)
      {
        if (*comma == '(' || *comma == '[')
        {
          bracket_depth++;
        }
        else if (*comma == ')' || *comma == ']')
        {
          bracket_depth--;
        }
        else if (*comma == ',' && bracket_depth == 0)
        {
          break;
        }
        comma++;
      }
      if (routine->nparams >= MAX_ROUTINE_PARAMS)
      {
        log_error_at(&app->logger, "too many parameters in routine %s", routine->name);
        app->error_count++;
        break;
      }
      RoutineParam* param = &routine->params[routine->nparams];
      memset(param, 0, sizeof *param);
      param->record_type = -1;
      param->type = V_INT;
      const char* param_colon = NULL;
      for (const char* scan = param_ptr; scan < comma; scan++)
      {
        if (*scan == ':')
        {
          param_colon = scan;
          break;
        }
      }
      if (param_colon)
      {
        copy_trimmed_range(app, line, (size_t) (param_ptr - line), (size_t) (param_colon - line),
                           param->name, sizeof(param->name), "parameter name");
        copy_trimmed_range(app, line, (size_t) (param_colon + 1 - line), (size_t) (comma - line),
                           param->type_name, sizeof(param->type_name), "parameter type");
      }
      else
      {
        copy_trimmed_range(app, line, (size_t) (param_ptr - line), (size_t) (comma - line),
                           param->name, sizeof(param->name), "parameter name");
      }
      routine->nparams++;
      param_ptr = comma + 1;
    }
  }
  while (*ptr && isspace((unsigned char) *ptr))
  {
    ptr++;
  }
  if (*ptr == ':')
  {
    ptr++;
  }
  copy_trimmed_range(app, ptr, 0, strlen(ptr), routine->ret_type_name,
                     sizeof(routine->ret_type_name), "routine return type");
}

/* Résout les noms de types déclarés de tous les paramètres et types de retour
 * maintenant que tous les types d'enregistrements sont enregistrés. Types
 * inconnus comptés ici (par routine, à sa ligne d'en-tête) ; les appels
 * re-vérifient avant de pousser un cadre via vm_execute_call. */
void resolve_routine_types(App* app)
{
  for (int routine_idx = 0; routine_idx < app->nroutines; routine_idx++)
  {
    Routine* routine = &app->routines[routine_idx];
    int def_idx = routine->body_start - 1;
    app->current_src_line =
        def_idx >= 0 && def_idx < app->nstmts ? app->stmts[def_idx].src_line : 0;
    for (int param_idx = 0; param_idx < routine->nparams; param_idx++)
    {
      RoutineParam* param = &routine->params[param_idx];
      int record_idx = find_record_type(app, param->type_name);
      if (record_idx >= 0)
      {
        param->record_type = record_idx;
        continue;
      }
      int scalar_type = scalar_type_from_name(param->type_name);
      if (scalar_type >= 0)
      {
        param->type = (VType) scalar_type;
        param->record_type = -1;
      }
      else
      {
        log_error_at(&app->logger, "unknown parameter type in routine %s: %s", routine->name,
                     param->type_name);
        app->error_count++;
      }
    }
    if (routine->is_function && routine->ret_type_name[0])
    {
      int record_idx = find_record_type(app, routine->ret_type_name);
      if (record_idx >= 0)
      {
        routine->ret_record = record_idx;
      }
      else
      {
        int scalar_type = scalar_type_from_name(routine->ret_type_name);
        if (scalar_type >= 0)
        {
          routine->ret_type = (VType) scalar_type;
        }
        else
        {
          log_error_at(&app->logger, "unknown return type in routine %s: %s", routine->name,
                       routine->ret_type_name);
          app->error_count++;
        }
      }
    }
  }
}
