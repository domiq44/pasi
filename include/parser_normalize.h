/**
 * @file parser_normalize.h
 * @brief Normalisation des mots-clés anglais vers français
 * @details Remplace les mots-clés anglais (algorithm, declare, for, while, etc.)
 * par leurs équivalents français en dehors des chaînes de caractères.
 */
#ifndef PARSER_NORMALIZE_H
#define PARSER_NORMALIZE_H

#include "app.h"

/* Réécrit les mots-clés anglais vers français en dehors des chaînes,
 * dans dst (toujours NUL-terminé, au maximum dst_size octets).
 * Retourne 1 si la source n'a pas tenu et sa queue a été tronquée. */
int normalize_keywords(const char* src, char* dst, size_t dst_size);

#endif /* PARSER_NORMALIZE_H */
