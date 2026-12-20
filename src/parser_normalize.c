/**
 * @file parser_normalize.c
 * @brief Normalisation des mots-clés anglais vers français
 * @details Remplace les mots-clés anglais (algorithm, declare, for, while, etc.)
 * par leurs équivalents français en dehors des chaînes de caractères.
 */
#include "../include/app.h"
#include "../include/log.h"
#include "../include/parser_normalize.h"
#include "../include/utils.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Rewrites English keywords to their French equivalents outside string
 * literals, into dst (always NUL-terminated, at most dst_size bytes).
 * Returns 1 when the source did not fit and its tail was dropped. */
int normalize_keywords(const char* src, char* dst, size_t dst_size)
{
  static const char* keys[][2] = {
      {"algorithm", "algorithme"},
      {"declare", "variable"},
      {"integer", "entier"},
      {"real", "reel"},
      {"string", "chaine"},
      {"boolean", "booleen"},
      {"output", "afficher"},
      {"print", "afficher"},
      {"for", "pour"},
      {"from", "de"},
      {"to", "a"},
      {"next", "finpour"},
      {"begin", "debut"},
      {"end", "fin"},
      {"while", "tantque"},
      {"do", "faire"},
      {"if", "si"},
      {"then", "alors"},
      {"else", "sinon"},
      {"endif", "finsi"},
      {"endwhile", "fintantque"},
      {"endfor", "finpour"},
      {"repeat", "repeter"},
      {"until", "jusqu'a"},
      {"read", "lire"},
      {"step", "pas"},
      {NULL, NULL},
  };
  size_t norm_idx = 0;
  size_t char_idx = 0;
  int in_str = 0;
  size_t limit = dst_size > 0 ? dst_size - 1 : 0;
  while (src[char_idx] && norm_idx < limit)
  {
    if (in_str && src[char_idx] == '\\' && src[char_idx + 1])
    {
      dst[norm_idx++] = src[char_idx++];
      dst[norm_idx++] = src[char_idx++];
      continue;
    }
    if (src[char_idx] == '"')
    {
      in_str = !in_str;
      dst[norm_idx++] = src[char_idx++];
      continue;
    }
    if (in_str)
    {
      dst[norm_idx++] = src[char_idx++];
      continue;
    }
    int matched = 0;
    for (int k = 0; keys[k][0]; k++)
    {
      size_t key_len = strlen(keys[k][0]);
      if (!strncasecmp(src + char_idx, keys[k][0], key_len) &&
          !isalnum((unsigned char) src[char_idx + key_len]) && src[char_idx + key_len] != '_' &&
          (unsigned char) src[char_idx + key_len] < 0x80)
      {
        size_t repl_len = strlen(keys[k][1]);
        if (norm_idx + repl_len > limit)
        {
          repl_len = limit - norm_idx;
        }
        for (size_t j = 0; j < repl_len; j++)
        {
          dst[norm_idx++] = keys[k][1][j];
        }
        char_idx += (int) key_len;
        matched = 1;
        break;
      }
    }
    if (!matched)
    {
      dst[norm_idx++] = src[char_idx++];
    }
  }
  dst[norm_idx] = 0;
  return src[char_idx] != '\0';
}
