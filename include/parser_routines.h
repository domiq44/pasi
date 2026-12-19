/**
 * @file parser_routines.h
 * @brief Parsing des définitions de routines (fonctions/procédures)
 * @details Extraction du nom, paramètres, type de retour. Résolution des types
 * après enregistrement de tous les types d'enregistrements.
 */
#ifndef PARSER_ROUTINES_H
#define PARSER_ROUTINES_H

#include "app.h"

/* Parse un en-tête de routine ("Fonction nom(a : entier) : reel" /
 * "Procedure nom(...)") dans routine (types scalaires résolus plus tard). */
void parse_routine_header(App* app, const char* line, Routine* routine, int is_function);

/* Résout les noms de types déclarés de tous les paramètres et types de retour
 * maintenant que tous les types d'enregistrements sont enregistrés. */
void resolve_routine_types(App* app);

#endif /* PARSER_ROUTINES_H */
