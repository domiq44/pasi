/**
 * @file parser_extract.h
 * @brief Extraction des composants des statements
 * @details Parse les champs var/expr/cond/start/end/step depuis le texte
 * brut pour chaque type de statement (assignation, Si, TantQue, Pour, etc.).
 */
#ifndef PARSER_EXTRACT_H
#define PARSER_EXTRACT_H

#include "app.h"

/* Extrait les composants du statement courant (déjà classifié) depuis tmp
 * (ligne trimmée, sans commentaire) et low (version lowercasée). Remplit
 * les champs var/expr/cond/start/end/step/vtype de cur_stmt. */
void extract_stmt_components(App* app, Stmt* cur_stmt, const char* tmp, const char* low);

#endif /* PARSER_EXTRACT_H */
