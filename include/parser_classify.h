/**
 * @file parser_classify.h
 * @brief Classification des lignes de pseudo-code
 * @details Détermine le type de statement (ST_IF, ST_FOR, ST_ASSIGN, etc.)
 * sans analyser le contenu détaillé.
 */
#ifndef PARSER_CLASSIFY_H
#define PARSER_CLASSIFY_H

#include "app.h"

/* Classifie une ligne (déjà normalisée en minuscules, sans commentaire).
 * Retourne le type de statement correspondant. */
int classify(const char* line);

/* Helpers exposed for parse_program block tracking. */
int starts_with_keyword(const char* buf, const char* keyword);
int unsupported_block_kind(const char* buf);
int unsupported_closer_kind(const char* buf);

#endif /* PARSER_CLASSIFY_H */
