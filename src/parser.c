/**
 * @file parser.c
 * @brief Analyseur syntaxique du pseudo-code
 * @details Orchestre la classification, normalisation, extraction des composants,
 * parsing des routines/enregistrements et matching des blocs.
 */
#include "../include/app.h"
#include "../include/log.h"
#include "../include/parser.h"
#include "../include/parser_utils.h"
#include "../include/utils.h"
#include "../include/vm.h"
#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Strips a trailing // or # comment outside string literals, in place. A
 * backslash-escaped quote does not toggle the string state. A comment at
 * the very start of the (trimmed) line is kept: whole-line comments stay
 * visible as COMMENT statements. */
static void strip_inline_comment(char* text)
{
  int in_string = 0;
  for (int idx = 0; text[idx]; idx++)
  {
    if (in_string && text[idx] == '\\' && text[idx + 1])
    {
      idx++;
      continue;
    }
    if (text[idx] == '"')
    {
      in_string = !in_string;
      continue;
    }
    if (!in_string && idx > 0 && (text[idx] == '#' || (text[idx] == '/' && text[idx + 1] == '/')))
    {
      text[idx] = '\0';
      return;
    }
  }
}

void parse_program(App* app, const char* src)
{
  app_release_arrays(app);
  app->nstmts = 0;
  app->ncode = 0;
  app->nvars = 0;
  app->error_count = 0;
  logger_bind_app(&app->logger, app);
  app_clear_errors(app);
  app->nrecord_types = 0;
  app->nroutines = 0;
  app->nframes = 0;
  free(app->record_retval);
  app->record_retval = NULL;
  app->record_retval_len = 0;
  app->record_retval_type = -1;
  memset(&app->func_retval, 0, sizeof app->func_retval);
  app->func_retval.type = V_INT;
  size_t src_len = strlen(src);
  /* Allocation dynamique des buffers de travail pour lever la limite de
   * taille des sources et rendre parse_program reentrant (aucun buffer
   * statique partage entre appels). Dimensionne sur la taille reelle de la
   * source : le nombre de lignes/segments est borne par src_len. */
  int* seq_src_lines = malloc((src_len + 1) * sizeof(int));
  int* orig_token_len = malloc((src_len + 1) * sizeof(int));
  char** orig_lines = (char**) malloc((src_len + 1) * sizeof(char*));
  char* tmpo = malloc(src_len + 1);
  /* normalize_keywords peut produire une chaine plus longue que l'entree
   * (ex: print -> afficher, do -> faire). Prevoir une marge de 2x + 1. */
  char* norm = malloc((src_len * 2) + 1);
  char* buf = malloc((src_len * 2) + 1);
  if (!seq_src_lines || !orig_token_len || !orig_lines || !tmpo || !norm || !buf)
  {
    free(seq_src_lines);
    free(orig_token_len);
    free((void*) orig_lines);
    free(tmpo);
    free(norm);
    free(buf);
    log_error_at(&app->logger, "allocation memoire impossible pour le parsing");
    app->error_count++;
    return;
  }
  for (size_t i = 0; i <= src_len; i++)
  {
    orig_lines[i] = malloc(512);
    if (!orig_lines[i])
    {
      for (size_t j = 0; j < i; j++)
      {
        free(orig_lines[j]);
      }
      free((void*) orig_lines);
      free(seq_src_lines);
      free(orig_token_len);
      free(tmpo);
      free(norm);
      free(buf);
      log_error_at(&app->logger, "allocation memoire impossible pour le parsing");
      app->error_count++;
      return;
    }
  }
  /* Physical (1-based) line number of each strtok token, in order. strtok
   * skips empty lines, so a plain counter would drift after blank lines;
   * this scan counts every '\n' while skipping zero-length segments the
   * same way strtok does. Sequence indexes align with the orig/norm loops
   * below (normalization never creates or removes a segment). */
  int seq_count = 0;
  int physical_line = 1;
  const char* scan_ptr = src;
  while (*scan_ptr)
  {
    const char* segment_start = scan_ptr;
    while (*scan_ptr && *scan_ptr != '\n')
    {
      scan_ptr++;
    }
    if (scan_ptr > segment_start)
    {
      if (seq_count < (int) (src_len + 1))
      {
        seq_src_lines[seq_count] = physical_line;
      }
      seq_count++;
    }
    if (*scan_ptr == '\n')
    {
      scan_ptr++;
      physical_line++;
    }
  }
  /* seq_count may exceed the storage capacity on oversized inputs. */
  int seq_stored = seq_count < (int) (src_len + 1) ? seq_count : (int) (src_len + 1);
  /* split lines */
  /* original lines for display */
  int norig = 0;
  safe_strcpy(tmpo, src, src_len + 1);
  char* save1 = NULL;
  char* orig_line = strtok_r(tmpo, "\n", &save1);
  while (orig_line && norig < (int) (src_len + 1))
  {
    orig_token_len[norig] = (int) strlen(orig_line);
    if (strlen(orig_line) > 511)
    {
      app->current_src_line = norig < seq_stored ? seq_src_lines[norig] : norig + 1;
      count_truncation(app, "source line");
    }
    char token[512];
    strncpy(token, orig_line, 511);
    token[511] = 0;
    size_t len = strlen(token);
    while (len > 0 && (token[len - 1] == '\n' || token[len - 1] == '\r' ||
                       isspace((unsigned char) token[len - 1])))
    {
      token[--len] = 0;
    }
    safe_strcpy(orig_lines[norig++], token, 512);
    orig_line = strtok_r(NULL, "\n", &save1);
  }
  /* normalize English pseudo-code keywords to French */
  if (normalize_keywords(src, norm, (src_len * 2) + 1) != 0)
  {
    count_truncation(app, "normalized source");
  }
  safe_strcpy(buf, norm, (src_len * 2) + 1);
  char* save2 = NULL;
  char* line = strtok_r(buf, "\n", &save2);
  int seq_idx = 0;
  /* Definition blocks: while inside a record definition, field lines feed
   * the type registry and stay ST_NOP; while inside a routine definition,
   * body lines keep their real types (executed by calls) and only the
   * matching closer ends the block. Main flow jumps over routine bodies
   * via the header statement's jump (set in the post-pass below). */
  int in_record_def = 0;
  int current_record_idx = -1;
  int in_routine_def = 0;
  int current_routine_idx = -1;
  while (line && app->nstmts < MAX_STMTS)
  {
    int stmt_src_line = seq_idx < seq_stored ? seq_src_lines[seq_idx] : seq_idx + 1;
    if (strlen(line) > 511 && (seq_idx >= norig || orig_token_len[seq_idx] <= 511))
    {
      /* Keyword expansion pushed this line past 511 although the source
       * line fit (already counted above when it did not). */
      app->current_src_line = stmt_src_line;
      count_truncation(app, "source line");
    }
    seq_idx++;
    char tmp[512];
    strncpy(tmp, line, 511);
    tmp[511] = 0;
    char disp[512];
    if (app->ncode < norig && app->ncode >= 0 && app->ncode < MAX_LINES)
    {
      safe_strcpy(disp, orig_lines[app->ncode], sizeof(disp));
    }
    else
    {
      safe_strcpy(disp, tmp, sizeof(disp));
    }
    size_t disp_len = strlen(disp);
    while (disp_len > 0 && isspace((unsigned char) disp[disp_len - 1]))
    {
      disp[--disp_len] = 0;
    }
    trim(tmp);
    strip_inline_comment(tmp);
    if (strlen(tmp) > 0)
    {
      int code_idx = app->ncode;
      if (code_idx >= 0 && code_idx < MAX_LINES)
      {
        safe_strcpy(app->code_lines[code_idx], disp, sizeof(app->code_lines[0]));
        app->ncode = code_idx + 1;
      }
      app->stmts[app->nstmts].type = classify(tmp);
      app->stmts[app->nstmts].src_line = stmt_src_line;
      app->current_src_line = stmt_src_line;
      safe_strcpy(app->stmts[app->nstmts].raw, disp, sizeof(app->stmts[app->nstmts].raw));
      app->stmts[app->nstmts].jump = -1;
      app->stmts[app->nstmts].jump_false = -1;
      app->stmts[app->nstmts].repeat_idx = -1;
      app->stmts[app->nstmts].initialized = 0;
      memset(app->stmts[app->nstmts].var, 0, sizeof app->stmts[app->nstmts].var);
      memset(app->stmts[app->nstmts].expr, 0, sizeof app->stmts[app->nstmts].expr);
      memset(app->stmts[app->nstmts].cond, 0, sizeof app->stmts[app->nstmts].cond);
      memset(app->stmts[app->nstmts].start, 0, sizeof app->stmts[app->nstmts].start);
      memset(app->stmts[app->nstmts].end, 0, sizeof app->stmts[app->nstmts].end);
      memset(app->stmts[app->nstmts].step_expr, 0, sizeof app->stmts[app->nstmts].step_expr);
      memset(app->stmts[app->nstmts].vtype, 0, sizeof app->stmts[app->nstmts].vtype);
      app->stmts[app->nstmts].step = 1;
      char line_buf[512];
      safe_strcpy(line_buf, tmp, sizeof(line_buf));
      char low[512];
      safe_strcpy(low, tmp, sizeof(low));
      for (int lower_i = 0; low[lower_i]; lower_i++)
      {
        low[lower_i] = (char) tolower((unsigned char) low[lower_i]);
      }
      /* Definition blocks (routines/records): register headers, feed
       * record fields, and keep routine bodies executable by calls. */
      int stmt_block_kind = unsupported_block_kind(low);
      int stmt_closer_kind = unsupported_closer_kind(low);
      Stmt* cur_stmt = &app->stmts[app->nstmts];
      if (in_record_def)
      {
        if (stmt_closer_kind == 2)
        {
          cur_stmt->type = ST_RECORD_END;
          in_record_def = 0;
          current_record_idx = -1;
        }
        else
        {
          if (current_record_idx >= 0)
          {
            parse_record_field(app, tmp, &app->record_types[current_record_idx]);
          }
          cur_stmt->type = ST_NOP;
        }
      }
      else if (in_routine_def)
      {
        if (stmt_closer_kind == 1)
        {
          cur_stmt->type = ST_ROUTINE_END;
          if (current_routine_idx >= 0)
          {
            app->routines[current_routine_idx].body_end = app->nstmts;
          }
          in_routine_def = 0;
          current_routine_idx = -1;
        }
        else if (stmt_block_kind > 0)
        {
          log_error_at(&app->logger, "nested definitions are not supported");
          app->error_count++;
          cur_stmt->type = ST_NOP;
        }
      }
      else if (cur_stmt->type == ST_ROUTINE_DEF)
      {
        int is_function =
            starts_with_keyword(low, "fonction") || starts_with_keyword(low, "function");
        if (app->nroutines >= MAX_ROUTINES)
        {
          log_error_at(&app->logger, "too many routine definitions");
          app->error_count++;
          current_routine_idx = -1;
        }
        else
        {
          current_routine_idx = app->nroutines++;
          Routine* routine = &app->routines[current_routine_idx];
          parse_routine_header(app, tmp, routine, is_function);
          routine->body_start = app->nstmts + 1;
          routine->body_end = -1;
          for (int prev_idx = 0; prev_idx < current_routine_idx; prev_idx++)
          {
            if (!strcmp(app->routines[prev_idx].name, routine->name))
            {
              log_error_at(&app->logger, "duplicate routine definition: %s", routine->name);
              app->error_count++;
              break;
            }
          }
        }
        in_routine_def = 1;
      }
      else if (cur_stmt->type == ST_RECORD_DEF)
      {
        char record_name[64];
        int name_ok = parse_record_header_name(app, tmp, record_name, sizeof(record_name));
        if (!name_ok || app->nrecord_types >= MAX_RECORD_TYPES)
        {
          log_error_at(&app->logger, "%s",
                       !name_ok ? "record definition without a type name"
                                : "too many record types");
          app->error_count++;
          current_record_idx = -1;
        }
        else
        {
          if (find_record_type(app, record_name) >= 0)
          {
            log_error_at(&app->logger, "duplicate record type: %s", record_name);
            app->error_count++;
          }
          current_record_idx = app->nrecord_types++;
          RecordType* rectype = &app->record_types[current_record_idx];
          memset(rectype, 0, sizeof *rectype);
          safe_strcpy(rectype->name, record_name, sizeof(rectype->name));
        }
        in_record_def = 1;
      }
      else if (cur_stmt->type == ST_ROUTINE_END)
      {
        log_error_at(&app->logger, "routine closing without a definition");
        app->error_count++;
      }
      else if (cur_stmt->type == ST_RECORD_END)
      {
        log_error_at(&app->logger, "record closing without a definition");
        app->error_count++;
      }
      else if (cur_stmt->type == ST_UNSUPPORTED)
      {
        log_error_at(&app->logger, "type definitions are not supported");
        app->error_count++;
      }
      /* Extract statement components using the new sub-module */
      extract_stmt_components(app, cur_stmt, tmp, low);
      app->nstmts++;
    }
    line = strtok_r(NULL, "\n", &save2);
  }
  if (line)
  {
    app->current_src_line = seq_idx < seq_stored ? seq_src_lines[seq_idx] : seq_idx + 1;
    log_error_at(&app->logger, "too many statements (MAX_STMTS exceeded)");
    app->error_count++;
  }

  /* Routine post-pass: resolve parameter/return type names against the
   * record registry, point each header jump past its closer so main flow
   * skips bodies, and count unclosed definitions once. */
  resolve_routine_types(app);
  if (in_record_def)
  {
    log_error_at(&app->logger, "unclosed record definition");
    app->error_count++;
  }
  for (int routine_idx = 0; routine_idx < app->nroutines; routine_idx++)
  {
    Routine* routine = &app->routines[routine_idx];
    int def_idx = routine->body_start - 1;
    if (routine->body_end < 0)
    {
      app->current_src_line =
          def_idx >= 0 && def_idx < app->nstmts ? app->stmts[def_idx].src_line : 0;
      log_error_at(&app->logger, "unclosed routine definition: %s", routine->name);
      app->error_count++;
    }
    if (def_idx >= 0 && def_idx < app->nstmts)
    {
      app->stmts[def_idx].jump = routine->body_end >= 0 ? routine->body_end + 1 : app->nstmts;
    }
  }

  /* Block matching with validation: a typed stack ensures each closer matches
   * the innermost opener. Orphan, crossed or unclosed blocks are reported via
   * error_count/log_error and leave jump fields at -1; the VM guards against
   * those values so execution terminates instead of jumping to stmts[-1]. */
  match_blocks(app);

  /* Final Fin/End check */
  check_final_fin(app);

  /* Liberation des buffers de travail alloues dynamiquement. */
  for (size_t i = 0; i <= src_len; i++)
  {
    free(orig_lines[i]);
  }
  free((void*) orig_lines);
  free(seq_src_lines);
  free(orig_token_len);
  free(tmpo);
  free(norm);
  free(buf);
}
