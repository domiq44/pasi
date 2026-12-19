#ifndef EXPR_PRIMARY_H
#define EXPR_PRIMARY_H

#include "app.h"
#include "expr_utils.h"

/**
 * @file expr_primary.h
 * @brief Expressions primaires (littéraux, variables, accès champs/tableaux, appels)
 * @details parse_primary() est le point d'entrée de la grammaire primaire du
 * parseur d'expressions récursif-descendant.
 */

/**
 * @brief Analyse une expression primaire à la position courante du parseur.
 * @param parser[in,out] parseur d'expressions (non NULL).
 * @param app[in,out] contexte d'exécution (non NULL, lié au logger).
 * @return Value résultant de l'évaluation de la primaire (littéral, variable,
 *         champ d'enregistrement, élément de tableau ou appel de routine).
 */
Value parse_primary(ExprParser* parser, App* app);

#endif
