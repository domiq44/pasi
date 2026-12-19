#ifndef EXPR_UNARY_H
#define EXPR_UNARY_H

#include "app.h"
#include "expr_utils.h"

/**
 * @file expr_unary.h
 * @brief Opérateurs unaires d'expression (+, -, non/not)
 * @details parse_unary() gère les opérateurs unaires précédant une primaire.
 */

/**
 * @brief Analyse une expression unaire à la position courante du parseur.
 * @param parser[in,out] parseur d'expressions (non NULL).
 * @param app[in,out] contexte d'exécution (non NULL, lié au logger).
 * @return Value résultant de l'application de l'opérateur unaire (le cas échéant)
 *         sur l'opérande primaire suivant.
 */
Value parse_unary(ExprParser* parser, App* app);

#endif
