/**
 * @file parser_records.h
 * @brief Parsing des définitions d'enregistrements
 * @details Extraction du nom du type, parsing des champs, validation.
 */
#ifndef PARSER_RECORDS_H
#define PARSER_RECORDS_H

#include "app.h"

/* Extrait le nom du type depuis "Enregistrement Nom", "Record Nom"
 * ou "Type Nom est ...". */
int parse_record_header_name(App* app, const char* line, char* name_out, size_t name_size);

/* Parse une ligne de champ dans une définition d'enregistrement
 * ("Variable x : reel" ou "x : reel", noms séparés par virgule). */
void parse_record_field(App* app, const char* line, RecordType* rectype);

#endif /* PARSER_RECORDS_H */
