#ifndef PARSER_H
#define PARSER_H

#include "app.h"
#include "parser_classify.h"
#include "parser_normalize.h"
#include "parser_records.h"
#include "parser_routines.h"
#include "parser_blocks.h"
#include "parser_extract.h"

/**
 * @file parser.h
 * @brief Analyseur syntaxique du pseudo-code
 * @details Orchestre la classification, normalisation EN→FR, extraction des
 * composants, parsing des routines/enregistrements et matching des blocs.
 * parse_program() est le point d'entrée unique.
 */

/**
 * @brief Analyse un programme pseudo-code source et remplit le contexte App.
 * @param app[in,out] contexte d'exécution (non NULL). Les tableaux,
 *         enregistrements et routines précédents sont libérés/réinitialisés.
 * @param src[in] texte source du programme (non NULL, terminé par '\0').
 * @details Aucune valeur de retour : les erreurs de parsing sont comptées dans
 *         app->error_count et journalisées via le logger lié à l'app. Le nombre
 *         d'instructions résultant est accessible via app->nstmts et le code
 *         brut via app->code_lines[] / app->ncode.
 */
void parse_program(App* app, const char* src);

#endif
