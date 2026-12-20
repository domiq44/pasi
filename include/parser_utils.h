/**
 * @file parser_utils.h
 * @brief Utilitaires partagés du parser
 * @details Fonctions utilitaires communes à tous les sous-modules du parser
 * (identifiants, mots-clés, troncation, types scalaires).
 */
#ifndef PARSER_UTILS_H
#define PARSER_UTILS_H

#include "app.h"

#ifdef __cplusplus
extern "C"
{
#endif

  /* Copies the next identifier-like token into out (bounded, truncation
   * counted), advancing *cursor past it. Returns 0 when no token starts. */
  int copy_next_token(App* app, const char** cursor, char* out, size_t out_size, const char* what);

  /* Copies text[begin, end) trimmed into out (bounded, truncation counted). */
  void copy_trimmed_range(App* app, const char* text, size_t begin, size_t end, char* out,
                          size_t out_size, const char* what);

  /* Counts one truncation error (also recorded in the diagnostics ring). */
  void count_truncation(App* app, const char* what);

  /* Scalar type spelling -> VType or -1. */
  int scalar_type_from_name(const char* type_name);

  /* Parses the size right after '[', requiring the closing bracket and a
   * value in (0, MAX_ARRAY_LEN]; -1 when malformed. Shared by the parser
   * (decl type prefix) and the VM (per-name sizes at execution). */
  int parse_array_size(const char* after_bracket);

  /* Identifier character classes. */
  int is_unsupported_ident_start(char character);
  int is_unsupported_ident_char(char character);

  /* Skips leading blanks. */
  const char* skip_blanks(const char* ptr);

  /* True for a definition header "<keyword> <name>" optionally followed by
   * '(' (parameters), ':' (return type) or end of line. */
  int starts_definition_with(const char* buf, const char* keyword);

  /* True when the whole line is just this closing keyword (blanks allowed). */
  int is_closing_line(const char* buf, const char* keyword);

  /* True for a type definition header: "Type <name> est ...", "is", ':' or '='. */
  int is_type_definition(const char* buf);

  /* Finds a keyword in a lowercased line, ignoring string literals. */
  const char* find_keyword_outside_string(const char* text, const char* keyword);

  /* True for whole-line comments: //, # or slash-star openers after blanks. */
  int is_comment_line(const char* raw);

  /* Trims surrounding blanks of str. */
  void trim(char* str);

  /* True for a return statement ("Retourner ..." / "Return ..."). */
  int is_return_statement(const char* buf);

  /* True for a bare call statement ("foo(x)"). */
  int is_call_statement(const char* buf);

  /* Finds a record type index by name. */
  int find_record_type(const App* app, const char* name);

#ifdef __cplusplus
}
#endif

#endif /* PARSER_UTILS_H */
