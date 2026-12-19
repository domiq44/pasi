/**
 * @file parser_classify.c
 * @brief Classification des lignes de pseudo-code
 * @details Détermine le type de statement (ST_IF, ST_FOR, ST_ASSIGN, etc.)
 * sans analyser le contenu détaillé.
 */
#include "../include/app.h"
#include "../include/log.h"
#include "../include/parser_classify.h"
#include "../include/parser_utils.h"
#include "../include/utils.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int contains_arrow_outside_string(const char* text)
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
    }
    else if (!in_string && text[idx] == '<' && text[idx + 1] == '-')
    {
      return 1;
    }
  }
  return 0;
}

static int has_assignment_equals(const char* text)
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
    if (in_string || text[idx] != '=')
    {
      continue;
    }
    int is_comparison = 0;
    if (idx > 0 && (text[idx - 1] == '<' || text[idx - 1] == '>' || text[idx - 1] == '=' ||
                    text[idx - 1] == '!'))
    {
      is_comparison = 1;
    }
    if (text[idx + 1] == '=')
    {
      is_comparison = 1;
    }
    if (!is_comparison)
    {
      return 1;
    }
  }
  return 0;
}

int classify(const char* line)
{
  char line_buf[512];
  safe_strcpy(line_buf, line, sizeof(line_buf));
  for (int i = 0; line_buf[i]; i++)
  {
    unsigned char current_byte = (unsigned char) line_buf[i];
    unsigned char next_byte = (unsigned char) line_buf[i + 1];
    if (current_byte == 0xC3 && next_byte == 0x89)
    {
      line_buf[i + 1] = (char) 0xA9;
    }
    else if (current_byte == 0xC3 && next_byte == 0x80)
    {
      line_buf[i + 1] = (char) 0xA0;
    }
    else
    {
      line_buf[i] = (char) tolower(current_byte);
    }
  }
  if (is_comment_line(line_buf))
  {
    return ST_NOP;
  }
  if (starts_with_keyword(line_buf, "variable") || starts_with_keyword(line_buf, "variables") ||
      starts_with_keyword(line_buf, "declare"))
  {
    return ST_DECL;
  }
  if (starts_with_keyword(line_buf, "pour") || starts_with_keyword(line_buf, "for"))
  {
    return ST_FOR;
  }
  if (starts_with_keyword(line_buf, "si"))
  {
    return ST_IF;
  }
  if (!strcmp(line_buf, "sinon"))
  {
    return ST_ELSE;
  }
  if (starts_with_keyword(line_buf, "finsi"))
  {
    return ST_ENDIF;
  }
  if (starts_with_keyword(line_buf, "tantque"))
  {
    return ST_WHILE;
  }
  if (starts_with_keyword(line_buf, "fintantque"))
  {
    return ST_ENDWHILE;
  }
  if (starts_with_keyword(line_buf, "finpour") || starts_with_keyword(line_buf, "next"))
  {
    return ST_ENDFOR;
  }
  if (starts_with_keyword(line_buf, "repeter") || starts_with_keyword(line_buf, "repeat"))
  {
    return ST_REPEAT;
  }
  if (starts_with_keyword(line_buf, "jusqu") || starts_with_keyword(line_buf, "until"))
  {
    return ST_UNTIL;
  }
  if (starts_with_keyword(line_buf, "afficher") || starts_with_keyword(line_buf, "ecrire") ||
      starts_with_keyword(line_buf, "écrire") || starts_with_keyword(line_buf, "output"))
  {
    return ST_PRINT;
  }
  if (starts_with_keyword(line_buf, "lire") || starts_with_keyword(line_buf, "read"))
  {
    return ST_INPUT;
  }
  int block_kind = unsupported_block_kind(line_buf);
  if (block_kind == 1)
  {
    return ST_ROUTINE_DEF;
  }
  if (block_kind == 2)
  {
    return ST_RECORD_DEF;
  }
  int closer_kind = unsupported_closer_kind(line_buf);
  if (closer_kind == 1)
  {
    return ST_ROUTINE_END;
  }
  if (closer_kind == 2)
  {
    return ST_RECORD_END;
  }
  if (is_return_statement(line_buf))
  {
    return ST_RETURN;
  }
  if (is_type_definition(line_buf))
  {
    return ST_UNSUPPORTED;
  }
  if (is_call_statement(line_buf))
  {
    return ST_CALL;
  }
  if (contains_arrow_outside_string(line_buf))
  {
    return ST_ASSIGN;
  }
  if (has_assignment_equals(line_buf))
  {
    return ST_ASSIGN;
  }
  if (!strcmp(line_buf, "debut") || !strcmp(line_buf, "fin") ||
      starts_with_keyword(line_buf, "algorithme"))
  {
    return ST_NOP;
  }
  return ST_NOP;
}
