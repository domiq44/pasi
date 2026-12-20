#ifndef EXPR_BINARY_H
#define EXPR_BINARY_H

#include "app.h"
#include "expr_utils.h"

/**
 * @file expr_binary.h
 * @brief Opérateurs binaires d'expression (*, /, %, +, -, comparaisons, et/and, ou/or)
 * @details Définit parse_expr() (parseur récursif-descendant avec priorités)
 * et eval_expr() (point d'entrée d'évaluation d'une expression complète).
 */

/**
 * @brief Analyse une expression binaire complète à la position courante du parseur.
 * @param parser[in,out] parseur d'expressions (non NULL).
 * @param app[in,out] contexte d'exécution (non NULL, lié au logger).
 * @return Value résultant de l'évaluation de l'expression binaire (avec priorités
 *         d'opérateurs respectées).
 */
Value parse_expr(ExprParser* parser, App* app);

/**
 * @brief Évalue une expression pseudo-code passée sous forme de chaîne.
 * @param app[in,out] contexte d'exécution (non NULL, lié au logger).
 * @param expr[in] chaîne d'expression à évaluer (non NULL, terminée par '\0').
 * @return Value représentant le résultat de l'évaluation. En cas d'erreur,
 *         une erreur est comptée et journalisée, et une valeur neutre est retournée.
 */
Value eval_expr(App* app, const char* expr);

#endif
