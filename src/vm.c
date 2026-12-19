/**
 * @file vm.c
 * @brief Machine virtuelle d'exécution du pseudo-code
 * @details Implémente step_one() pour exécuter pas à pas les statements,
 * gère les boucles, les conditions et délègue variables/routines/E-S/erreurs
 * aux modules dédiés.
 */
#include "../include/app.h"
#include "../include/expr.h"
#include "../include/log.h"
#include "../include/utils.h"
#include "../include/vm.h"
#include "../include/vm_vars.h"
#include "../include/vm_routines.h"
#include "../include/vm_io.h"
#include "../include/vm_errors.h"
#include "../include/parser_utils.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

void reset_exec(App* app)
{
  app->nframes = 0;
  clear_record_retval(app);
  memset(&app->func_retval, 0, sizeof app->func_retval);
  app->func_retval.type = V_INT;
  app->pc = 0;
  app->running = 1;
  app->steps = 0;
  app->results_truncated = 0;
  app->results[0] = 0;
  for (int stmt_idx = 0; stmt_idx < app->nstmts; stmt_idx++)
  {
    app->stmts[stmt_idx].initialized = 0;
  }
}

int step_one(App* app)
{
  if (app->pc < 0 || app->pc >= app->nstmts)
  {
    app->running = 0;
    return 0;
  }
  if (!app->running)
  {
    return 0;
  }
  logger_bind_app(&app->logger, app);
  if (app->max_steps > 0)
  {
    if (app->steps >= app->max_steps)
    {
      log_error_at(&app->logger, "step limit exceeded (%ld steps)", app->max_steps);
      app->error_count++;
      app->running = 0;
      return 0;
    }
    app->steps++;
  }
  if (app->step_gate && !app->step_gate(app->step_gate_ctx))
  {
    app->running = 0;
    return 0;
  }
  Stmt* stmt = &app->stmts[app->pc];
  app->current_src_line = stmt->src_line;
  switch (stmt->type)
  {
  case ST_DECL:
  {
    /* Syntaxe pre-parsee au parsing (parser_decl.c) ; resolution du type
     * et creation des variables deleguees a exec_decl_stmt (vm_vars.c). */
    exec_decl_stmt(app, stmt);
    app->pc++;
    break;
  }
  case ST_ASSIGN:
  {
    if (strchr(stmt->var, '['))
    {
      Var* elem_owner = NULL;
      Value* slot = resolve_array_slot(app, stmt->var, &elem_owner);
      if (!slot)
      {
        app->pc++;
        break;
      }
      Value elem_val = eval_expr(app, stmt->expr);
      assign_to_value(app, stmt->var, slot, elem_owner->type, elem_val);
      app->pc++;
      break;
    }
    if (strchr(stmt->var, '.'))
    {
      Var* field_owner = NULL;
      Value* slot = resolve_field_slot(app, stmt->var, &field_owner);
      if (!slot)
      {
        app->pc++;
        break;
      }
      Value field_val = eval_expr(app, stmt->expr);
      assign_to_value(app, stmt->var, slot, slot->type, field_val);
      app->pc++;
      break;
    }
    Var* var_ptr = find_var(app, stmt->var);
    if (!var_ptr && app->strict_vars)
    {
      log_error_at(&app->logger, "Assignment to undeclared variable: %s", stmt->var);
      app->error_count++;
      app->pc++;
      break;
    }
    if (var_ptr && var_ptr->record_type >= 0)
    {
      /* Record assignment: copy from a same-type record variable, or
       * from a call to a routine returning this record type. */
      char rhs[512];
      trimmed_slice(stmt->expr, 0, strlen(stmt->expr), rhs, sizeof(rhs));
      int handled = 0;
      if (trimmed_is_identifier(rhs))
      {
        const Var* source = find_var(app, rhs);
        if (source && source->record_type == var_ptr->record_type && source->elems)
        {
          Value* copied = copy_record_elems(source->elems, source->record_len);
          if (copied)
          {
            free(var_ptr->elems);
            var_ptr->elems = copied;
            var_ptr->defined = 1;
            handled = 1;
          }
        }
      }
      else
      {
        const char* call_open = strchr(rhs, '(');
        char call_name[64];
        int routine_idx = -1;
        if (call_open)
        {
          trimmed_slice(rhs, 0, (size_t) (call_open - rhs), call_name, sizeof(call_name));
          routine_idx = vm_find_routine(app, call_name);
        }
        if (routine_idx >= 0 && app->routines[routine_idx].ret_record == var_ptr->record_type)
        {
          CallArg call_args[MAX_ROUTINE_PARAMS];
          int call_nargs = 0;
          int whole_call = 0;
          char parsed_name[64];
          int parsed = parse_call_args(app, rhs, parsed_name, sizeof(parsed_name), call_args,
                                       &call_nargs, &whole_call);
          if (parsed && whole_call && vm_execute_call(app, parsed_name, call_args, call_nargs) &&
              app->record_retval_type == var_ptr->record_type && app->record_retval)
          {
            Value* copied = copy_record_elems(app->record_retval, app->record_retval_len);
            if (copied)
            {
              free(var_ptr->elems);
              var_ptr->elems = copied;
              var_ptr->record_len = app->record_retval_len;
              var_ptr->defined = 1;
              handled = 1;
            }
          }
          vm_free_call_args(call_args, call_nargs);
          clear_record_retval(app);
        }
      }
      if (!handled)
      {
        log_error_at(&app->logger, "cannot assign this value to record variable: %s", stmt->var);
        app->error_count++;
      }
      app->pc++;
      break;
    }
    if (var_ptr && var_ptr->array_dims[0] > 0)
    {
      log_error_at(&app->logger, "cannot assign a scalar value to array: %s", stmt->var);
      app->error_count++;
      app->pc++;
      break;
    }
    Value val = eval_expr(app, stmt->expr);
    if (!var_ptr)
    {
      /* Implicit declaration (non-strict mode): adopt the value's type. */
      var_ptr = add_var(app, stmt->var, val.type);
      if (!var_ptr)
      {
        log_error_at(&app->logger, "too many variables: %s", stmt->var);
        app->error_count++;
        app->pc++;
        break;
      }
      var_ptr->val = val;
      var_ptr->defined = 1;
      app->pc++;
      break;
    }
    assign_value(app, var_ptr, val);
    app->pc++;
    break;
  }
  case ST_IF:
  {
    Value cond_val = eval_expr(app, stmt->cond);
    int truth = value_truth(app, cond_val);
    if (!truth)
    {
      /* jump_false is -1 for an unclosed block (reported at parse time):
       * fall through instead of jumping to stmts[-1]. */
      app->pc = stmt->jump_false >= 0 ? stmt->jump_false : app->pc + 1;
    }
    else
    {
      app->pc++;
    }
    break;
  }
  case ST_ELSE:
  {
    /* jump stays -1 for an orphan Sinon (reported at parse time). */
    app->pc = stmt->jump >= 0 ? stmt->jump : app->pc + 1;
    break;
  }
  case ST_ENDIF:
    app->pc++;
    break;
  case ST_WHILE:
  {
    Value cond_val = eval_expr(app, stmt->cond);
    int truth = value_truth(app, cond_val);
    if (!truth)
    {
      /* jump_false is -1 for an unclosed block (reported at parse time):
       * fall through instead of jumping to stmts[-1]. */
      app->pc = stmt->jump_false >= 0 ? stmt->jump_false : app->pc + 1;
    }
    else
    {
      app->pc++;
    }
    break;
  }
  case ST_ENDWHILE:
  {
    /* jump stays -1 for an orphan FinTantQue (reported at parse time). */
    int while_idx = stmt->jump;
    if (while_idx >= 0)
    {
      /* Reset FOR initialized flags in the loop body so nested FOR loops
       * re-initialize when the outer WHILE restarts. */
      for (int k = while_idx + 1; k < app->pc; k++)
      {
        if (app->stmts[k].type == ST_FOR)
        {
          app->stmts[k].initialized = 0;
        }
      }
    }
    app->pc = while_idx >= 0 ? while_idx : app->pc + 1;
    break;
  }
  case ST_FOR:
  {
    Var* var_ptr = find_var(app, stmt->var);
    if (!var_ptr)
    {
      if (app->strict_vars)
      {
        log_error_at(&app->logger, "FOR loop variable undeclared: %s", stmt->var);
        app->error_count++;
        app->pc = stmt->jump_false >= 0 ? stmt->jump_false : app->pc + 1;
        break;
      }
      var_ptr = add_var(app, stmt->var, V_INT);
      if (!var_ptr)
      {
        /* Variable table full (MAX_VARS): add_var returned NULL.
         * Counting the error and skipping the loop body mirrors the
         * other add_var call sites instead of dereferencing NULL. */
        log_error_at(&app->logger, "too many variables: %s", stmt->var);
        app->error_count++;
        app->pc = stmt->jump_false >= 0 ? stmt->jump_false : app->pc + 1;
        break;
      }
    }
    if (!stmt->initialized)
    {
      Value start_val = eval_expr(app, stmt->start);
      if (!assign_value(app, var_ptr, start_val))
      {
        app->pc = (stmt->jump_false >= 0) ? stmt->jump_false : app->pc + 1;
        break;
      }
      stmt->initialized = 1;
    }
    if (stmt->step_expr[0] != '\0')
    {
      Value step_eval = eval_expr(app, stmt->step_expr);
      int step_int;
      if (step_eval.type == V_INT)
      {
        step_int = step_eval.i;
      }
      else if (step_eval.type == V_DOUBLE && step_eval.d >= INT_MIN && step_eval.d <= INT_MAX &&
               step_eval.d == (double) (int) step_eval.d)
      {
        step_int = (int) step_eval.d;
      }
      else
      {
        log_error_at(&app->logger, "type error: FOR step is not an integer");
        app->error_count++;
        app->pc = (stmt->jump_false >= 0) ? stmt->jump_false : app->pc + 1;
        break;
      }
      if (step_int == 0)
      {
        /* Le parser a déjà compté cette erreur et force step a 1 : on
         * preserve cette valeur pour ne pas casser la boucle. */
      }
      else
      {
        stmt->step = step_int;
      }
    }
    Value end_val = eval_expr(app, stmt->end);
    int end_int;
    if (end_val.type == V_INT)
    {
      end_int = end_val.i;
    }
    else if (end_val.type == V_DOUBLE && end_val.d >= INT_MIN && end_val.d <= INT_MAX &&
             end_val.d == (double) (int) end_val.d)
    {
      end_int = (int) end_val.d;
    }
    else
    {
      log_error_at(&app->logger, "type error: FOR end bound is not an integer");
      app->error_count++;
      app->pc = (stmt->jump_false >= 0) ? stmt->jump_false : app->pc + 1;
      break;
    }
    int var_int;
    if (var_ptr->val.type == V_INT)
    {
      var_int = var_ptr->val.i;
    }
    else if (var_ptr->val.type == V_DOUBLE)
    {
      var_int = (int) var_ptr->val.d;
    }
    else
    {
      /* Reading .i/.d here would reinterpret inactive union bytes. */
      log_error_at(&app->logger, "type error: FOR loop variable %s is not numeric", var_ptr->name);
      app->error_count++;
      app->pc = (stmt->jump_false >= 0) ? stmt->jump_false : app->pc + 1;
      break;
    }
    int step_val = stmt->step;
    int done = (step_val >= 0) ? (var_int > end_int) : (var_int < end_int);
    if (done)
    {
      if (stmt->jump_false >= 0)
      {
        app->pc = stmt->jump_false;
      }
      else
      {
        app->pc++;
      }
    }
    else
    {
      app->pc++;
    }
    break;
  }
  case ST_ENDFOR:
  {
    int for_idx = stmt->jump;
    if (for_idx >= 0 && for_idx < app->nstmts)
    {
      Var* loop_var = find_var(app, app->stmts[for_idx].var);
      int abort_loop = 0;
      int step_val = app->stmts[for_idx].step;
      if (loop_var)
      {
        if (loop_var->val.type == V_INT)
        {
          long long next_val = (long long) loop_var->val.i + step_val;
          if (next_val > INT_MAX || next_val < INT_MIN)
          {
            log_error_at(&app->logger, "integer overflow in FOR loop variable %s", loop_var->name);
            app->error_count++;
            abort_loop = 1;
          }
          else
          {
            loop_var->val.i = (int) next_val;
          }
        }
        else if (loop_var->val.type == V_DOUBLE)
        {
          loop_var->val.d += step_val;
        }
        else
        {
          log_error_at(&app->logger, "type error: FOR loop variable %s is not numeric",
                       loop_var->name);
          app->error_count++;
          abort_loop = 1;
        }
      }
      if (abort_loop)
      {
        app->pc++;
        break;
      }
      for (int k = for_idx + 1; k <= app->pc; k++)
      {
        if (app->stmts[k].type == ST_FOR)
        {
          app->stmts[k].initialized = 0;
        }
      }
      app->pc = for_idx;
    }
    else
    {
      app->pc++;
    }
    break;
  }
  case ST_REPEAT:
    app->pc++;
    break;
  case ST_UNTIL:
  {
    Value cond_val = eval_expr(app, stmt->cond);
    int truth = value_truth(app, cond_val);
    if (!truth)
    {
      /* repeat_idx stays -1 for an orphan Jusqu'a (reported at parse time). */
      int repeat_idx = stmt->repeat_idx;
      if (repeat_idx >= 0 && repeat_idx < app->nstmts)
      {
        /* Reset FOR initialized flags in the loop body so nested FOR loops
         * re-initialize when the outer REPEAT restarts. */
        for (int k = repeat_idx + 1; k < app->pc; k++)
        {
          if (app->stmts[k].type == ST_FOR)
          {
            app->stmts[k].initialized = 0;
          }
        }
      }
      app->pc = (repeat_idx >= 0 && repeat_idx < app->nstmts) ? repeat_idx : app->pc + 1;
    }
    else
    {
      app->pc++;
    }
    break;
  }
  case ST_PRINT:
  {
    char expr[512];
    safe_strcpy(expr, stmt->expr, sizeof(expr));
    char line[1024];
    line[0] = 0;
    int line_truncated = 0;
    /* Split arguments on commas that are neither inside a string literal nor
     * inside parentheses, so Afficher "a,b", ("x,y") stays two arguments.
     * (Splitting on every comma used to cut strings: "a,b" printed "a 0".) */
    int in_string = 0;
    int parenthesis_depth = 0;
    int token_count = 0;
    char* token_start = expr;
    for (int expr_idx = 0;; expr_idx++)
    {
      char current_char = expr[expr_idx];
      if (in_string && current_char == '\\' && expr[expr_idx + 1])
      {
        expr_idx++;
        continue;
      }
      if (current_char == '"')
      {
        in_string = !in_string;
      }
      else if (!in_string && current_char == '(')
      {
        parenthesis_depth++;
      }
      else if (!in_string && current_char == ')' && parenthesis_depth > 0)
      {
        parenthesis_depth--;
      }
      int is_separator = current_char == ',' && !in_string && parenthesis_depth == 0;
      int is_end = current_char == '\0';
      if (!is_separator && !is_end)
      {
        continue;
      }
      if (is_separator)
      {
        expr[expr_idx] = '\0';
      }
      char* token = token_start;
      while (*token && isspace((unsigned char) *token))
      {
        token++;
      }
      if (*token)
      {
        if (token_count > 0 && safe_strcat(line, " ", sizeof(line)) != 0)
        {
          line_truncated = 1;
        }
        Value val = eval_expr(app, token);
        char buf[MAX_STR];
        if (val.type == V_INT)
        {
          snprintf(buf, sizeof(buf), "%d", val.i);
        }
        else if (val.type == V_DOUBLE)
        {
          snprintf(buf, sizeof(buf), "%.10g", val.d);
        }
        else if (val.type == V_STR)
        {
          safe_strcpy(buf, val.s, sizeof(buf));
        }
        else
        {
          safe_strcpy(buf, val.b ? "Vrai" : "Faux", sizeof(buf));
        }
        if (safe_strcat(line, buf, sizeof(line)) != 0)
        {
          line_truncated = 1;
        }
        token_count++;
      }
      if (is_end)
      {
        break;
      }
      token_start = expr + expr_idx + 1;
    }
    if (line_truncated)
    {
      log_error_at(&app->logger, "Afficher line too long (truncated)");
      app->error_count++;
    }
    append_result(app, line);
    app->pc++;
    break;
  }
  case ST_INPUT:
  {
    step_input(app, stmt);
    break;
  }
  case ST_ROUTINE_DEF:
    /* Main flow skips the body (jump past the closing statement);
     * calls enter it explicitly with a pushed frame. */
    app->pc = stmt->jump >= 0 ? stmt->jump : app->pc + 1;
    break;
  case ST_RECORD_DEF:
  case ST_RECORD_END:
    app->pc++;
    break;
  case ST_ROUTINE_END:
  {
    if (app->nframes > 0)
    {
      const Routine* routine = &app->routines[app->call_routine_stack[app->nframes - 1]];
      set_default_retval(app, routine);
      finish_frame_return(app);
    }
    else
    {
      app->pc++;
    }
    break;
  }
  case ST_RETURN:
  {
    if (app->nframes == 0)
    {
      log_error_at(&app->logger, "return statement outside a function");
      app->error_count++;
      app->pc++;
      break;
    }
    const Routine* routine = &app->routines[app->call_routine_stack[app->nframes - 1]];
    if (routine->ret_record >= 0)
    {
      char source_name[512];
      trimmed_slice(stmt->expr, 0, strlen(stmt->expr), source_name, sizeof(source_name));
      const Var* source = trimmed_is_identifier(source_name) ? find_var(app, source_name) : NULL;
      clear_record_retval(app);
      if (source && source->record_type == routine->ret_record && source->elems)
      {
        app->record_retval = copy_record_elems(source->elems, source->record_len);
        app->record_retval_len = source->record_len;
        app->record_retval_type = routine->ret_record;
      }
      else
      {
        log_error_at(&app->logger, "record return requires a record variable of that type");
        app->error_count++;
        set_default_retval(app, routine);
      }
    }
    else if (routine->is_function)
    {
      Value returned = eval_expr(app, stmt->expr);
      Value converted;
      memset(&converted, 0, sizeof converted);
      converted.type = routine->ret_type;
      if (assign_to_value(app, "<return>", &converted, routine->ret_type, returned))
      {
        app->func_retval = converted;
      }
      else
      {
        set_default_retval(app, routine);
      }
    }
    else if (stmt->expr[0] != '\0')
    {
      log_error_at(&app->logger, "procedure return with a value");
      app->error_count++;
    }
    finish_frame_return(app);
    break;
  }
  case ST_CALL:
  {
    CallArg call_args[MAX_ROUTINE_PARAMS];
    int call_nargs = 0;
    char call_name[64];
    int parsed =
        parse_call_args(app, stmt->raw, call_name, sizeof(call_name), call_args, &call_nargs, NULL);
    if (parsed)
    {
      vm_execute_call(app, call_name, call_args, call_nargs);
    }
    else if (call_nargs == 0)
    {
      log_error_at(&app->logger, "malformed procedure call: %s", stmt->raw);
      app->error_count++;
    }
    vm_free_call_args(call_args, call_nargs);
    app->pc++;
    break;
  }
  default:
    app->pc++;
    break;
  }
  log_trace_at(&app->logger, "pc=%d stmt=%s", app->pc,
               (app->pc < app->nstmts ? app->stmts[app->pc].raw : "<end>"));
  if (app->pc >= app->nstmts)
  {
    app->running = 0;
  }
  return 1;
}
