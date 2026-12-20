/**
 * @file parser_extract.c
 * @brief Extraction des composants des statements
 * @details Parse les champs var/expr/cond/start/end/step depuis le texte
 * brut pour chaque type de statement (assignation, Si, TantQue, Pour, etc.).
 */
#include "../include/app.h"
#include "../include/log.h"
#include "../include/parser_decl.h"
#include "../include/parser_extract.h"
#include "../include/parser_utils.h"
#include "../include/utils.h"
#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Extrait les composants du statement courant (déjà classifié) depuis tmp
 * (ligne trimmée, sans commentaire) et low (version lowercasée). Remplit
 * les champs var/expr/cond/start/end/step/vtype de cur_stmt. */
void extract_stmt_components(App* app, Stmt* cur_stmt, const char* tmp, const char* low)
{
  if (cur_stmt->type == ST_DECL)
  {
    parse_decl_components(cur_stmt, tmp);
  }
  else if (cur_stmt->type == ST_ASSIGN)
  {
    char token[512];
    safe_strcpy(token, tmp, sizeof(token));
    char* arrow = strstr(token, "<-");
    if (arrow)
    {
      *arrow = 0;
      char var[64];
      if (safe_strcpy(var, token, sizeof(var)) != 0)
      {
        count_truncation(app, "variable name");
      }
      trim(var);
      safe_strcpy(cur_stmt->var, var, sizeof(cur_stmt->var));
      char* expr_ptr = arrow + 2;
      trim(expr_ptr);
      safe_strcpy(cur_stmt->expr, expr_ptr, sizeof(cur_stmt->expr));
    }
    else
    {
      char* eq_pos = strchr(token, '=');
      if (eq_pos)
      {
        *eq_pos = 0;
        char var[64];
        if (safe_strcpy(var, token, sizeof(var)) != 0)
        {
          count_truncation(app, "variable name");
        }
        trim(var);
        safe_strcpy(cur_stmt->var, var, sizeof(cur_stmt->var));
        char* expr_ptr = eq_pos + 1;
        trim(expr_ptr);
        safe_strcpy(cur_stmt->expr, expr_ptr, sizeof(cur_stmt->expr));
      }
    }
  }
  else if (cur_stmt->type == ST_IF)
  {
    char token[512];
    safe_strcpy(token, tmp, sizeof(token));
    char* parse_ptr = token;
    while (*parse_ptr && !isspace((unsigned char) *parse_ptr))
    {
      parse_ptr++;
    }
    while (*parse_ptr && isspace((unsigned char) *parse_ptr))
    {
      parse_ptr++;
    }
    const char* alors_ptr = find_keyword_outside_string(low, "alors");
    ptrdiff_t off = alors_ptr ? (alors_ptr - low) : (ptrdiff_t) strlen(low);
    ptrdiff_t startidx = parse_ptr - token;
    int condlen = (int) (off - startidx);
    if (condlen < 0)
    {
      condlen = 0;
    }
    char cond[512];
    strncpy(cond, token + startidx, condlen);
    cond[condlen] = 0;
    trim(cond);
    safe_strcpy(cur_stmt->cond, cond, sizeof(cur_stmt->cond));
  }
  else if (cur_stmt->type == ST_WHILE)
  {
    char low2[512];
    safe_strcpy(low2, low, sizeof(low2));
    const char* faire_ptr = find_keyword_outside_string(low2, "faire");
    ptrdiff_t off = faire_ptr ? (faire_ptr - low2) : (ptrdiff_t) strlen(low2);
    const char* parse_ptr = tmp;
    while (*parse_ptr && !isspace((unsigned char) *parse_ptr))
    {
      parse_ptr++;
    }
    while (*parse_ptr && isspace((unsigned char) *parse_ptr))
    {
      parse_ptr++;
    }
    ptrdiff_t startidx = parse_ptr - tmp;
    int condlen = (int) (off - startidx);
    if (condlen < 0)
    {
      condlen = 0;
    }
    char cond[512];
    strncpy(cond, tmp + startidx, condlen);
    cond[condlen] = 0;
    trim(cond);
    safe_strcpy(cur_stmt->cond, cond, sizeof(cur_stmt->cond));
  }
  else if (cur_stmt->type == ST_FOR)
  {
    char token[512];
    safe_strcpy(token, tmp, sizeof(token));
    char* parse_ptr = token;
    while (*parse_ptr && !isspace((unsigned char) *parse_ptr))
    {
      parse_ptr++;
    }
    while (*parse_ptr && isspace((unsigned char) *parse_ptr))
    {
      parse_ptr++;
    }
    char var[64];
    int var_idx = 0;
    int var_truncated = 0;
    while (*parse_ptr && !isspace((unsigned char) *parse_ptr))
    {
      if (var_idx < (int) sizeof(var) - 1)
      {
        var[var_idx++] = *parse_ptr;
      }
      else
      {
        var_truncated = 1;
      }
      parse_ptr++;
    }
    var[var_idx] = 0;
    if (var_truncated)
    {
      count_truncation(app, "FOR loop variable name");
    }
    safe_strcpy(cur_stmt->var, var, sizeof(cur_stmt->var));
    while (*parse_ptr && isspace((unsigned char) *parse_ptr))
    {
      parse_ptr++;
    }
    if (*parse_ptr == '<')
    {
      parse_ptr++;
      if (*parse_ptr == '-')
      {
        parse_ptr++;
      }
    }
    while (*parse_ptr && isspace((unsigned char) *parse_ptr))
    {
      parse_ptr++;
    }
    if (!strncasecmp(parse_ptr, "de", 2))
    {
      parse_ptr += 2;
      while (*parse_ptr && isspace((unsigned char) *parse_ptr))
      {
        parse_ptr++;
      }
    }
    char start[128];
    var_idx = 0;
    int start_truncated = 0;
    while (*parse_ptr)
    {
      if ((*parse_ptr == ' ' || *parse_ptr == '\t') &&
          (parse_ptr[1] == 't' || parse_ptr[1] == 'T') &&
          (parse_ptr[2] == 'o' || parse_ptr[2] == 'O') &&
          (parse_ptr[3] == ' ' || parse_ptr[3] == '\t' || parse_ptr[3] == 0))
      {
        break;
      }
      if ((*parse_ptr == ' ' || *parse_ptr == '\t') &&
          (parse_ptr[1] == 'a' || parse_ptr[1] == 'A') &&
          (parse_ptr[2] == ' ' || parse_ptr[2] == '\t' || parse_ptr[2] == 0))
      {
        break;
      }
      if ((*parse_ptr == ' ' || *parse_ptr == '\t') &&
          (parse_ptr[1] == 'p' || parse_ptr[1] == 'P') &&
          (parse_ptr[2] == 'a' || parse_ptr[2] == 'A') &&
          (parse_ptr[3] == 's' || parse_ptr[3] == 'S') &&
          (parse_ptr[4] == ' ' || parse_ptr[4] == '\t' || parse_ptr[4] == 0))
      {
        break;
      }
      if (var_idx < (int) sizeof(start) - 1)
      {
        start[var_idx++] = *parse_ptr;
      }
      else
      {
        start_truncated = 1;
      }
      parse_ptr++;
    }
    start[var_idx] = 0;
    if (start_truncated)
    {
      count_truncation(app, "FOR start bound");
    }
    trim(start);
    safe_strcpy(cur_stmt->start, start, sizeof(cur_stmt->start));
    while (*parse_ptr && isspace((unsigned char) *parse_ptr))
    {
      parse_ptr++;
    }
    if (!strncasecmp(parse_ptr, "to", 2))
    {
      parse_ptr += 2;
    }
    else if (*parse_ptr == 'a' || *parse_ptr == 'A')
    {
      parse_ptr++;
    }
    while (*parse_ptr && isspace((unsigned char) *parse_ptr))
    {
      parse_ptr++;
    }
    char end[128];
    var_idx = 0;
    int end_truncated = 0;
    while (*parse_ptr)
    {
      if ((*parse_ptr == ' ' || *parse_ptr == '\t') &&
          (parse_ptr[1] == 'p' || parse_ptr[1] == 'P') &&
          (parse_ptr[2] == 'a' || parse_ptr[2] == 'A') &&
          (parse_ptr[3] == 's' || parse_ptr[3] == 'S') &&
          (parse_ptr[4] == ' ' || parse_ptr[4] == '\t' || parse_ptr[4] == 0))
      {
        break;
      }
      if (var_idx < (int) sizeof(end) - 1)
      {
        end[var_idx++] = *parse_ptr;
      }
      else
      {
        end_truncated = 1;
      }
      parse_ptr++;
    }
    end[var_idx] = 0;
    if (end_truncated)
    {
      count_truncation(app, "FOR end bound");
    }
    trim(end);
    safe_strcpy(cur_stmt->end, end, sizeof(cur_stmt->end));
    while (*parse_ptr && isspace((unsigned char) *parse_ptr))
    {
      parse_ptr++;
    }
    if ((*parse_ptr == 'p' || *parse_ptr == 'P') && (parse_ptr[1] == 'a' || parse_ptr[1] == 'A') &&
        (parse_ptr[2] == 's' || parse_ptr[2] == 'S'))
    {
      parse_ptr += 3;
      while (*parse_ptr && isspace((unsigned char) *parse_ptr))
      {
        parse_ptr++;
      }
      /* Lire l'expression de pas jusqu'au mot-clé Faire ou fin de ligne.
       * Stocke aussi le texte dans step_expr pour évaluation à l'exécution
       * (pas i, pas (2 + 1), pas 2 * i, etc.). */
      char step_rest[256];
      safe_strcpy(step_rest, parse_ptr, sizeof(step_rest));
      char step_rest_lower[256];
      safe_strcpy(step_rest_lower, step_rest, sizeof(step_rest_lower));
      for (size_t k = 0; step_rest_lower[k]; k++)
      {
        step_rest_lower[k] = (char) tolower((unsigned char) step_rest_lower[k]);
      }
      const char* faire_idx = find_keyword_outside_string(step_rest_lower, "faire");
      size_t copy_len = faire_idx ? (size_t) (faire_idx - step_rest_lower) : strlen(step_rest);
      char step_str[128];
      var_idx = 0;
      int step_truncated = 0;
      if (copy_len >= sizeof(step_str) - 1)
      {
        copy_len = sizeof(step_str) - 1;
        step_truncated = 1;
      }
      for (size_t k = 0; k < copy_len; k++)
      {
        step_str[var_idx++] = step_rest[k];
      }
      step_str[var_idx] = 0;
      if (step_truncated)
      {
        count_truncation(app, "FOR step expression");
      }
      trim(step_str);
      safe_strcpy(cur_stmt->step_expr, step_str, sizeof(cur_stmt->step_expr));

      char* step_end = NULL;
      long step_val = strtol(cur_stmt->step_expr, &step_end, 10);
      if (step_end == cur_stmt->step_expr || (step_end && *step_end != '\0'))
      {
        /* Expression non littérale : évaluation reportée à l'exécution. */
        cur_stmt->step = 1;
      }
      else if (step_val > INT_MAX || step_val < INT_MIN)
      {
        log_error_at(&app->logger, "FOR step out of range: %s", cur_stmt->step_expr);
        app->error_count++;
        cur_stmt->step = step_val > INT_MAX ? INT_MAX : INT_MIN;
      }
      else
      {
        cur_stmt->step = (int) step_val;
        if (cur_stmt->step == 0)
        {
          /* A zero step would never progress: count an error and fall
           * back to 1 so execution still terminates. */
          log_error_at(&app->logger, "FOR step cannot be zero");
          app->error_count++;
          cur_stmt->step = 1;
        }
      }
    }
    char end_expr[128];
    safe_strcpy(end_expr, cur_stmt->end, sizeof(end_expr));
    char end_lower[128];
    safe_strcpy(end_lower, end_expr, sizeof(end_lower));
    for (int k = 0; end_lower[k]; k++)
    {
      end_lower[k] = (char) tolower((unsigned char) end_lower[k]);
    }
    const char* faire_idx = find_keyword_outside_string(end_lower, "faire");
    if (faire_idx)
    {
      end_expr[faire_idx - end_lower] = 0;
      trim(end_expr);
      safe_strcpy(cur_stmt->end, end_expr, sizeof(cur_stmt->end));
    }
  }
  else if (cur_stmt->type == ST_RETURN)
  {
    const char* parse_ptr = tmp;
    while (*parse_ptr && !isspace((unsigned char) *parse_ptr))
    {
      parse_ptr++;
    }
    while (*parse_ptr && isspace((unsigned char) *parse_ptr))
    {
      parse_ptr++;
    }
    safe_strcpy(cur_stmt->expr, parse_ptr, sizeof(cur_stmt->expr));
  }
  else if (cur_stmt->type == ST_PRINT)
  {
    const char* parse_ptr = tmp;
    while (*parse_ptr && !isspace((unsigned char) *parse_ptr))
    {
      parse_ptr++;
    }
    while (*parse_ptr && isspace((unsigned char) *parse_ptr))
    {
      parse_ptr++;
    }
    safe_strcpy(cur_stmt->expr, parse_ptr, sizeof(cur_stmt->expr));
  }
  else if (cur_stmt->type == ST_INPUT)
  {
    const char* parse_ptr = tmp;
    while (*parse_ptr && !isspace((unsigned char) *parse_ptr))
    {
      parse_ptr++;
    }
    while (*parse_ptr && isspace((unsigned char) *parse_ptr))
    {
      parse_ptr++;
    }
    if (safe_strcpy(cur_stmt->var, parse_ptr, sizeof(cur_stmt->var)) != 0)
    {
      count_truncation(app, "variable name");
    }
  }
  else if (cur_stmt->type == ST_UNTIL)
  {
    const char* parse_ptr = tmp;
    while (*parse_ptr && !isspace((unsigned char) *parse_ptr))
    {
      parse_ptr++;
    }
    int first_word_ends_apostrophe = parse_ptr > tmp && parse_ptr[-1] == '\'';
    while (*parse_ptr && isspace((unsigned char) *parse_ptr))
    {
      parse_ptr++;
    }
    if (first_word_ends_apostrophe && (parse_ptr[0] == 'a' || parse_ptr[0] == 'A') &&
        (parse_ptr[1] == '\0' || isspace((unsigned char) parse_ptr[1])))
    {
      parse_ptr++;
    }
    while (*parse_ptr && isspace((unsigned char) *parse_ptr))
    {
      parse_ptr++;
    }
    safe_strcpy(cur_stmt->cond, parse_ptr, sizeof(cur_stmt->cond));
  }
}
