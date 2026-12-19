/**
 * @file parser_blocks.c
 * @brief Matching et validation des blocs de contrôle
 * @details Pile typée pour Si/Sinon/FinSi, TantQue/FinTantQue, Pour/FinPour,
 * Repeter/Jusqu'a. Détection des blocs orphelins, croisés, non fermés.
 */
#include "../include/app.h"
#include "../include/log.h"
#include "../include/parser_blocks.h"
#include "../include/parser_utils.h"
#include "../include/parser_classify.h"
#include "../include/utils.h"
#include <stdio.h>

/* Effectue le matching des blocs après que tous les statements sont classifiés
 * et que les routines/enregistrements sont résolus. Remplit les champs jump/
 * jump_false/repeat_idx, comptabilise les erreurs. */
void match_blocks(App* app)
{
  enum
  {
    MAX_BLOCK_STACK = 1024,
  };
  int block_stack[MAX_BLOCK_STACK];
  StmtType block_stack_types[MAX_BLOCK_STACK];
  int block_stack_ptr = 0;
  for (int stmt_idx = 0; stmt_idx < app->nstmts; stmt_idx++)
  {
    app->current_src_line = app->stmts[stmt_idx].src_line;
    StmtType stmt_type = app->stmts[stmt_idx].type;
    if (stmt_type == ST_IF || stmt_type == ST_WHILE || stmt_type == ST_FOR ||
        stmt_type == ST_REPEAT)
    {
      if (block_stack_ptr >= MAX_BLOCK_STACK)
      {
        log_error_at(&app->logger, "line %d: too many nested blocks",
                     app->stmts[stmt_idx].src_line);
        app->error_count++;
      }
      else
      {
        block_stack[block_stack_ptr] = stmt_idx;
        block_stack_types[block_stack_ptr] = stmt_type;
        block_stack_ptr++;
      }
    }
    else if (stmt_type == ST_ELSE)
    {
      if (block_stack_ptr == 0 || block_stack_types[block_stack_ptr - 1] != ST_IF ||
          app->stmts[block_stack[block_stack_ptr - 1]].jump >= 0)
      {
        log_error_at(&app->logger, "line %d: Sinon without matching Si",
                     app->stmts[stmt_idx].src_line);
        app->error_count++;
      }
      else
      {
        app->stmts[block_stack[block_stack_ptr - 1]].jump = stmt_idx;
      }
    }
    else if (stmt_type == ST_ENDIF)
    {
      if (block_stack_ptr == 0 || block_stack_types[block_stack_ptr - 1] != ST_IF)
      {
        log_error_at(&app->logger, "line %d: FinSi without matching Si",
                     app->stmts[stmt_idx].src_line);
        app->error_count++;
      }
      else
      {
        int if_idx = block_stack[--block_stack_ptr];
        int else_idx = app->stmts[if_idx].jump;
        if (else_idx >= 0 && app->stmts[else_idx].type == ST_ELSE)
        {
          app->stmts[if_idx].jump_false = else_idx + 1;
          app->stmts[else_idx].jump = stmt_idx + 1;
        }
        else
        {
          app->stmts[if_idx].jump_false = stmt_idx + 1;
        }
      }
    }
    else if (stmt_type == ST_ENDWHILE)
    {
      if (block_stack_ptr == 0 || block_stack_types[block_stack_ptr - 1] != ST_WHILE)
      {
        log_error_at(&app->logger, "line %d: FinTantQue without matching TantQue",
                     app->stmts[stmt_idx].src_line);
        app->error_count++;
      }
      else
      {
        int while_idx = block_stack[--block_stack_ptr];
        app->stmts[while_idx].jump_false = stmt_idx + 1;
        app->stmts[stmt_idx].jump = while_idx;
      }
    }
    else if (stmt_type == ST_ENDFOR)
    {
      if (block_stack_ptr == 0 || block_stack_types[block_stack_ptr - 1] != ST_FOR)
      {
        log_error_at(&app->logger, "line %d: FinPour without matching Pour",
                     app->stmts[stmt_idx].src_line);
        app->error_count++;
      }
      else
      {
        int for_idx = block_stack[--block_stack_ptr];
        app->stmts[for_idx].initialized = 0;
        app->stmts[for_idx].jump_false = stmt_idx + 1;
        app->stmts[stmt_idx].jump = for_idx;
      }
    }
    else if (stmt_type == ST_UNTIL)
    {
      if (block_stack_ptr == 0 || block_stack_types[block_stack_ptr - 1] != ST_REPEAT)
      {
        log_error_at(&app->logger, "line %d: Jusqu'a without matching Repeter",
                     app->stmts[stmt_idx].src_line);
        app->error_count++;
      }
      else
      {
        int repeat_idx = block_stack[--block_stack_ptr];
        app->stmts[stmt_idx].jump = repeat_idx + 1;
        app->stmts[stmt_idx].repeat_idx = repeat_idx;
      }
    }
  }
  while (block_stack_ptr > 0)
  {
    int open_idx = block_stack[--block_stack_ptr];
    app->current_src_line = app->stmts[open_idx].src_line;
    log_error_at(&app->logger, "line %d: unclosed block: %s", app->stmts[open_idx].src_line,
                 app->stmts[open_idx].raw);
    app->error_count++;
  }
}

/* Vérifie la présence du Fin/End final (dernier statement non-commentaire). */
void check_final_fin(App* app)
{
  int has_final_fin = 0;
  int last_idx = app->nstmts - 1;
  while (last_idx >= 0 && is_comment_line(app->stmts[last_idx].raw))
  {
    last_idx--;
  }
  if (last_idx >= 0 && app->stmts[last_idx].type == ST_NOP)
  {
    char lowered[512];
    safe_strcpy(lowered, app->stmts[last_idx].raw, sizeof(lowered));
    trim(lowered);
    for (int lower_idx = 0; lowered[lower_idx]; lower_idx++)
    {
      unsigned char current_byte = (unsigned char) lowered[lower_idx];
      unsigned char next_byte = (unsigned char) lowered[lower_idx + 1];
      if (current_byte == 0xC3 && next_byte == 0x89)
      {
        lowered[lower_idx + 1] = (char) 0xA9;
      }
      else if (current_byte == 0xC3 && next_byte == 0x80)
      {
        lowered[lower_idx + 1] = (char) 0xA0;
      }
      else
      {
        lowered[lower_idx] = (char) tolower(current_byte);
      }
    }
    has_final_fin = starts_with_keyword(lowered, "fin") || starts_with_keyword(lowered, "end");
  }
  if (!has_final_fin)
  {
    if (app->nstmts > 0)
    {
      app->current_src_line = app->stmts[app->nstmts - 1].src_line;
    }
    log_error_at(&app->logger, "missing final Fin/End");
    app->error_count++;
  }
}
