/**
 * @file parser_decl.h
 * @brief Pré-parsing syntaxique des déclarations de variables (ST_DECL)
 * @details Découpe la ligne `Variable ... : type` une seule fois au parsing
 * (noms, type élémentaire, taille tableau du type, présence du ':') dans
 * les champs decl_* du Stmt. La résolution sémantique du type et la
 * création des variables restent à l'exécution (exec_decl_stmt, vm_vars.c).
 */
#ifndef PARSER_DECL_H
#define PARSER_DECL_H

#include "app.h"

/* Remplit les champs decl_* de cur_stmt depuis tmp (ligne trimmée, sans
 * commentaire) : segment des noms après le mot-clé Variable/Var, type
 * élémentaire après retrait du préfixe tableau[N] d'/de/of le cas échéant,
 * taille tableau du type (0 scalaire, >0 taille, -1 invalide) et
 * decl_has_colon. Aucun comptage d'erreur ici : les erreurs de déclaration
 * sont comptées à l'exécution, dans l'ordre du programme. */
void parse_decl_components(Stmt* cur_stmt, const char* tmp);

#endif /* PARSER_DECL_H */
