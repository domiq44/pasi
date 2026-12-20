/**
 * @file utils.c
 * @brief Implémentation des utilitaires de manipulation de chaînes
 * @details Implémente safe_strcpy et safe_strcat déclarés dans utils.h.
 * Toutes les opérations garantissent un terminateur null et aucun débordement.
 */
#include "../include/utils.h"
#include <stdio.h>
#include <string.h>

int safe_strcpy(char* dst, const char* src, size_t dstsize)
{
  if (dstsize == 0)
  {
    return 0;
  }
  size_t srclen = strlen(src);
  int truncated = (srclen >= dstsize) ? 1 : 0;
  snprintf(dst, dstsize, "%s", src);
  dst[dstsize - 1] = '\0';
  return truncated;
}

int safe_strcat(char* dst, const char* src, size_t dstsize)
{
  size_t len = strlen(dst);
  if (len >= dstsize - 1)
  {
    return 1;
  }
  size_t srclen = strlen(src);
  int truncated = ((len + srclen) >= dstsize) ? 1 : 0;
  snprintf(dst + len, dstsize - len, "%s", src);
  return truncated;
}
