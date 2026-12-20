/**
 * @file parser_records.c
 * @brief Parsing des définitions d'enregistrements
 * @details Extraction du nom du type, parsing des champs, validation.
 */
#include "../include/app.h"
#include "../include/log.h"
#include "../include/parser_records.h"
#include "../include/parser_utils.h"
#include "../include/parser_classify.h"
#include "../include/utils.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Extrait le nom du type depuis "Enregistrement Nom", "Record Nom"
 * ou "Type Nom est ...". */
int parse_record_header_name(App* app, const char* line, char* name_out, size_t name_size)
{
  const char* ptr = line;
  char keyword[32];
  if (!copy_next_token(app, &ptr, keyword, sizeof(keyword), "record keyword"))
  {
    return 0;
  }
  if (!strcasecmp(keyword, "type"))
  {
    if (!copy_next_token(app, &ptr, name_out, name_size, "record type name"))
    {
      return 0;
    }
  }
  else if (!copy_next_token(app, &ptr, name_out, name_size, "record type name"))
  {
    return 0;
  }
  return name_out[0] != '\0';
}

/* Parse une ligne de champ dans une définition d'enregistrement ("Variable x : reel"
 * ou bare "x : reel", noms séparés par virgule partagent le type) dans
 * rectype. Types inconnus ou types enregistrement sont comptés : les champs
 * sont scalaires par conception du sous-ensemble supporté. */
void parse_record_field(App* app, const char* line, RecordType* rectype)
{
  char lower[512];
  safe_strcpy(lower, line, sizeof(lower));
  for (int char_idx = 0; lower[char_idx]; char_idx++)
  {
    lower[char_idx] = (char) tolower((unsigned char) lower[char_idx]);
  }
  const char* ptr = line;
  if (starts_with_keyword(lower, "variable") || starts_with_keyword(lower, "variables") ||
      starts_with_keyword(lower, "declare"))
  {
    while (*ptr && !isspace((unsigned char) *ptr))
    {
      ptr++;
    }
  }
  const char* colon = strchr(ptr, ':');
  if (!colon)
  {
    log_error_at(&app->logger, "malformed record field: %s", line);
    app->error_count++;
    return;
  }
  char type_name[64];
  copy_trimmed_range(app, line, (size_t) (colon + 1 - line), strlen(line), type_name,
                     sizeof(type_name), "record field type");
  int field_type = scalar_type_from_name(type_name);
  if (field_type < 0)
  {
    log_error_at(&app->logger, "record fields must have a scalar type: %s", line);
    app->error_count++;
    return;
  }
  const char* names_ptr = ptr;
  while (names_ptr < colon)
  {
    char field_name[64];
    if (!copy_next_token(app, &names_ptr, field_name, sizeof(field_name), "record field name"))
    {
      break;
    }
    while (names_ptr < colon && *names_ptr != ',')
    {
      names_ptr++;
    }
    if (*names_ptr == ',')
    {
      names_ptr++;
    }
    int duplicate = 0;
    for (int field_idx = 0; field_idx < rectype->nfields; field_idx++)
    {
      if (!strcmp(rectype->fields[field_idx].name, field_name))
      {
        duplicate = 1;
      }
    }
    if (duplicate)
    {
      log_error_at(&app->logger, "duplicate record field: %s", field_name);
      app->error_count++;
      continue;
    }
    if (rectype->nfields >= MAX_RECORD_FIELDS)
    {
      log_error_at(&app->logger, "too many record fields in %s", rectype->name);
      app->error_count++;
      return;
    }
    RecordField* field = &rectype->fields[rectype->nfields++];
    safe_strcpy(field->name, field_name, sizeof(field->name));
    field->type = (VType) field_type;
  }
}
