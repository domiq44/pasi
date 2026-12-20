/**
 * @file parser_utils.c
 * @brief Utilitaires partagés du parser
 * @details Implémentation des fonctions utilitaires communes.
 */
#include "../include/app.h"
#include "../include/log.h"
#include "../include/parser_utils.h"
#include "../include/parser_classify.h"
#include "../include/utils.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Copies the next identifier-like token into out (bounded, truncation
 * counted), advancing *cursor past it. Returns 0 when no token starts. */
int copy_next_token(App* app, const char** cursor, char* out, size_t out_size, const char* what)
{
  const char* ptr = *cursor;
  while (*ptr && isspace((unsigned char) *ptr))
  {
    ptr++;
  }
  if (!is_unsupported_ident_start(*ptr))
  {
    return 0;
  }
  size_t out_idx = 0;
  int truncated = 0;
  while (is_unsupported_ident_char(*ptr))
  {
    if (out_idx + 1 < out_size)
    {
      out[out_idx++] = *ptr;
    }
    else
    {
      truncated = 1;
    }
    ptr++;
  }
  out[out_idx] = '\0';
  if (truncated)
  {
    count_truncation(app, what);
  }
  *cursor = ptr;
  return 1;
}

/* Copies text[begin, end) trimmed into out (bounded, truncation counted). */
void copy_trimmed_range(App* app, const char* text, size_t begin, size_t end, char* out,
                        size_t out_size, const char* what)
{
  while (begin < end && isspace((unsigned char) text[begin]))
  {
    begin++;
  }
  while (end > begin && isspace((unsigned char) text[end - 1]))
  {
    end--;
  }
  size_t len = end - begin;
  if (len >= out_size)
  {
    count_truncation(app, what);
    len = out_size - 1;
  }
  memcpy(out, text + begin, len);
  out[len] = '\0';
}

/* Counts one truncation error (also recorded in the diagnostics ring). */
void count_truncation(App* app, const char* what)
{
  log_error_at(&app->logger, "%s too long (truncated)", what);
  app->error_count++;
}

/* Parses the size right after '[', requiring the closing bracket and a
 * value in (0, MAX_ARRAY_LEN]; returns -1 when malformed. */
int parse_array_size(const char* after_bracket)
{
  char* endptr = NULL;
  long parsed = strtol(after_bracket, &endptr, 10);
  if (endptr == after_bracket || *endptr != ']' || parsed <= 0 || parsed > MAX_ARRAY_LEN)
  {
    return -1;
  }
  return (int) parsed;
}

/* Scalar type spelling -> VType or -1 (mirrors type_from_str in vm.c for
 * header fields/parameters, where no statement executes yet). */
int scalar_type_from_name(const char* type_name)
{
  char lower_type[64];
  safe_strcpy(lower_type, type_name, sizeof(lower_type));
  for (int char_idx = 0; lower_type[char_idx]; char_idx++)
  {
    lower_type[char_idx] = (char) tolower((unsigned char) lower_type[char_idx]);
  }
  if (strstr(lower_type, "entier") || strstr(lower_type, "integer"))
  {
    return V_INT;
  }
  if (strstr(lower_type, "reel") || strstr(lower_type, "réel") || strstr(lower_type, "real") ||
      strstr(lower_type, "double"))
  {
    return V_DOUBLE;
  }
  if (strstr(lower_type, "chaine") || strstr(lower_type, "chaîne") ||
      strstr(lower_type, "string") || strstr(lower_type, "caractere") ||
      strstr(lower_type, "caractère"))
  {
    return V_STR;
  }
  if (strstr(lower_type, "booleen") || strstr(lower_type, "booléen") ||
      strstr(lower_type, "boolean"))
  {
    return V_BOOL;
  }
  return -1;
}

/* Identifier character classes for the unsupported-construct patterns
 * below, applied to lowercased lines. Bytes >= 0x80 are the UTF-8 bytes of
 * accented letters, which are allowed in identifiers. */
int is_unsupported_ident_start(char character)
{
  unsigned char current_byte = (unsigned char) character;
  return isalpha(current_byte) || character == '_' || current_byte >= 0x80;
}

int is_unsupported_ident_char(char character)
{
  unsigned char current_byte = (unsigned char) character;
  return isalnum(current_byte) || character == '_' || current_byte >= 0x80;
}

const char* skip_blanks(const char* ptr)
{
  while (*ptr && isspace((unsigned char) *ptr))
  {
    ptr++;
  }
  return ptr;
}

/* True for a definition header "<keyword> <name>" optionally followed by
 * '(' (parameters), ':' (return type) or end of line. Requiring a name
 * keeps assignments to variables named e.g. "fonction" ("fonction <- 5")
 * out of this pattern. */
int starts_definition_with(const char* buf, const char* keyword)
{
  if (!starts_with_keyword(buf, keyword))
  {
    return 0;
  }
  const char* ptr = skip_blanks(buf + strlen(keyword));
  if (!is_unsupported_ident_start(*ptr))
  {
    return 0;
  }
  while (is_unsupported_ident_char(*ptr))
  {
    ptr++;
  }
  ptr = skip_blanks(ptr);
  return *ptr == '(' || *ptr == ':' || *ptr == '\0';
}

/* True when the whole line is just this closing keyword (blanks allowed),
 * so that an assignment to a variable named e.g. "finfonction" is kept
 * out of the closing pattern. */
int is_closing_line(const char* buf, const char* keyword)
{
  if (!starts_with_keyword(buf, keyword))
  {
    return 0;
  }
  return *skip_blanks(buf + strlen(keyword)) == '\0';
}

/* True for a type definition header: "Type <name> est ...", "is", ':' or
 * '='. A variable named "type" being assigned ("type <- 5") is not one:
 * after the name the pattern requires est/is/':'/'='. */
int is_type_definition(const char* buf)
{
  if (!starts_with_keyword(buf, "type"))
  {
    return 0;
  }
  const char* ptr = skip_blanks(buf + strlen("type"));
  if (!is_unsupported_ident_start(*ptr))
  {
    return 0;
  }
  while (is_unsupported_ident_char(*ptr))
  {
    ptr++;
  }
  ptr = skip_blanks(ptr);
  return starts_with_keyword(ptr, "est") || starts_with_keyword(ptr, "is") || *ptr == ':' ||
         *ptr == '=';
}

/* Finds a keyword in a lowercased line, ignoring string literals (with
 * escaped quotes) and requiring word boundaries on both sides, so that
 * e.g. the word "alors" inside a string literal of a Si condition is not
 * mistaken for the Alors keyword. Returns a pointer into text or NULL. */
const char* find_keyword_outside_string(const char* text, const char* keyword)
{
  size_t keyword_len = strlen(keyword);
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
    if (in_string)
    {
      continue;
    }
    if (strncmp(text + idx, keyword, keyword_len) != 0)
    {
      continue;
    }
    int before_ok = idx == 0 || (!isalnum((unsigned char) text[idx - 1]) && text[idx - 1] != '_' &&
                                 (unsigned char) text[idx - 1] < 0x80);
    char next_char = text[idx + keyword_len];
    int after_ok = next_char == '\0' || (!isalnum((unsigned char) next_char) && next_char != '_' &&
                                         (unsigned char) next_char < 0x80);
    if (before_ok && after_ok)
    {
      return text + idx;
    }
  }
  return NULL;
}

/* True when buf starts with keyword followed by a word boundary (end of
 * string or a non-identifier character), so identifiers that merely start
 * with a keyword ("format", "lireMontant", "pourquoi") are not mistaken
 * for statements when they are assigned to. */
int starts_with_keyword(const char* buf, const char* keyword)
{
  size_t keyword_len = strlen(keyword);
  if (strncmp(buf, keyword, keyword_len) != 0)
  {
    return 0;
  }
  char next_char = buf[keyword_len];
  return next_char == '\0' || (!isalnum((unsigned char) next_char) && next_char != '_' &&
                               (unsigned char) next_char < 0x80);
}

/* Block kind opened by an unsupported definition header on a lowercased
 * line: 1 for routine definitions (Fonction/Procedure and English),
 * 2 for record definitions (Enregistrement/Record, including a Type
 * definition mentioning one), 0 when the line opens no such block. */
int unsupported_block_kind(const char* buf)
{
  if (starts_definition_with(buf, "fonction") || starts_definition_with(buf, "function") ||
      starts_definition_with(buf, "procedure") || starts_definition_with(buf, "procédure"))
  {
    return 1;
  }
  if (starts_definition_with(buf, "enregistrement") || starts_definition_with(buf, "record"))
  {
    return 2;
  }
  if (is_type_definition(buf) && (find_keyword_outside_string(buf, "enregistrement") != NULL ||
                                  find_keyword_outside_string(buf, "record") != NULL))
  {
    return 2;
  }
  return 0;
}

/* Block kind closed by a lone closing keyword: 1 for FinFonction /
 * FinProcedure and English equivalents, 2 for FinEnregistrement / EndRecord,
 * 0 otherwise. */
int unsupported_closer_kind(const char* buf)
{
  if (is_closing_line(buf, "finfonction") || is_closing_line(buf, "finprocedure") ||
      is_closing_line(buf, "endfunction") || is_closing_line(buf, "endprocedure"))
  {
    return 1;
  }
  if (is_closing_line(buf, "finenregistrement") || is_closing_line(buf, "endrecord"))
  {
    return 2;
  }
  return 0;
}

/* Finds a record type index by name. */
int find_record_type(const App* app, const char* name)
{
  if (!name)
  {
    return -1;
  }
  for (int type_idx = 0; type_idx < app->nrecord_types; type_idx++)
  {
    if (!strcmp(app->record_types[type_idx].name, name))
    {
      return type_idx;
    }
  }
  return -1;
}

/* True for whole-line comments: //, # or slash-star openers after blanks. */
int is_comment_line(const char* raw)
{
  while (*raw && isspace((unsigned char) *raw))
  {
    raw++;
  }
  return strncmp(raw, "//", 2) == 0 || raw[0] == '#' || strncmp(raw, "/*", 2) == 0;
}

/* Trims surrounding blanks of str. */
void trim(char* str)
{
  char* start = str;
  while (*start && isspace((unsigned char) *start))
  {
    start++;
  }
  if (start != str)
  {
    memmove(str, start, strlen(start) + 1);
  }
  size_t len = strlen(str);
  while (len > 0 && isspace((unsigned char) str[len - 1]))
  {
    str[--len] = 0;
  }
}

/* True for a return statement ("Retourner ..." / "Return ..."). An
 * assignment to a variable named "retourner" ("retourner <- 5") is not
 * one: '<' or '=' right after the keyword excludes it. */
int is_return_statement(const char* buf)
{
  const char* ptr = NULL;
  if (starts_with_keyword(buf, "retourner"))
  {
    ptr = buf + strlen("retourner");
  }
  else if (starts_with_keyword(buf, "return"))
  {
    ptr = buf + strlen("return");
  }
  else
  {
    return 0;
  }
  ptr = skip_blanks(ptr);
  if (ptr[0] == '<' && ptr[1] == '-')
  {
    return 0;
  }
  return *ptr != '=';
}

/* True when the statement is a bare call: an identifier followed by '(',
 * e.g. "foo(x)". Supported statements starting with an identifier are
 * assignments, whose target is never followed by '('; structural keywords
 * (Si, Pour, ...) are classified before this pattern. */
int is_call_statement(const char* buf)
{
  const char* ptr = buf;
  if (!is_unsupported_ident_start(*ptr))
  {
    return 0;
  }
  while (is_unsupported_ident_char(*ptr))
  {
    ptr++;
  }
  ptr = skip_blanks(ptr);
  return *ptr == '(';
}
