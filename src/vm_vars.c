/**
 * @file vm_vars.c
 * @brief Gestion des variables de la machine virtuelle
 * @details Recherche, création, suppression de variables, tableaux et enregistrements.
 * Protège l'invariant des frames (locaux vs globaux).
 */
#include "../include/app.h"
#include "../include/log.h"
#include "../include/utils.h"
#include "../include/vm_vars.h"
#include "../include/parser_utils.h"
#include "../include/expr.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

/* Déclaration anticipée : définie plus bas dans ce fichier, utilisée par
 * exec_decl_stmt. Retirée de vm_vars.h car interne à ce TU. */
static int type_from_str(const char* type_str);

/* Searches vars[slice_lo, slice_hi) backwards: within a frame the most
 * recently declared slot wins, which is where a shadowing local lives. */
static Var* find_var_in_slice(App* app, const char* name,
                              int slice_lo, // NOLINT(bugprone-easily-swappable-parameters)
                              int slice_hi)
{
  for (int var_idx = slice_hi - 1; var_idx >= slice_lo; var_idx--)
  {
    if (!strcmp(app->vars[var_idx].name, name))
    {
      return &app->vars[var_idx];
    }
  }
  return NULL;
}

/* Current lexical slice: the innermost call frame when inside a routine
 * (parameters + locals), every slot at top level. Declarations create or
 * reuse slots only in this slice, so a local can shadow a global. */
static Var* find_var_local(App* app, const char* name)
{
  int slice_lo = app->nframes > 0 ? app->frame_bases[app->nframes - 1] : 0;
  return find_var_in_slice(app, name, slice_lo, app->nvars);
}

/* Lexical lookup from inside a routine: current frame first, then the
 * globals below the first frame base (caller frames stay invisible). */
Var* find_var(App* app, const char* name)
{
  Var* var_ptr = find_var_local(app, name);
  if (var_ptr || app->nframes == 0)
  {
    return var_ptr;
  }
  return find_var_in_slice(app, name, 0, app->frame_bases[0]);
}

Var* add_var(App* app, const char* name, VType type)
{
  Var* var_ptr = find_var_local(app, name);
  if (var_ptr)
  {
    /* Scalar (re)declaration drops any array/record storage: the variable
     * becomes a plain scalar again. */
    free(var_ptr->elems);
    var_ptr->elems = NULL;
    var_ptr->array_dims[0] = 0;
    var_ptr->array_dims[1] = 0;
    var_ptr->record_type = -1;
    var_ptr->record_len = 0;
    if (var_ptr->type != type)
    {
      /* Type change on redeclaration: drop the old value instead of
       * reinterpreting its union bytes under the new type (e.g. int 65
       * later read as the string "A"). */
      memset(&var_ptr->val, 0, sizeof var_ptr->val);
      var_ptr->defined = 0;
    }
    var_ptr->type = type;
    if (type == V_INT)
    {
      var_ptr->val.type = V_INT;
    }
    else if (type == V_DOUBLE)
    {
      var_ptr->val.type = V_DOUBLE;
    }
    else if (type == V_STR)
    {
      var_ptr->val.type = V_STR;
    }
    else
    {
      var_ptr->val.type = V_BOOL;
    }
    return var_ptr;
  }
  if (app->nvars >= MAX_VARS)
  {
    return NULL;
  }
  var_ptr = &app->vars[app->nvars++];
  if (safe_strcpy(var_ptr->name, name, sizeof(var_ptr->name)) != 0)
  {
    /* Truncated names would silently collide: count it like other limits. */
    log_error_at(&app->logger, "variable name too long (truncated): %s", name);
    app->error_count++;
  }
  var_ptr->type = type;
  var_ptr->defined = 0;
  var_ptr->elems = NULL;
  var_ptr->array_dims[0] = 0;
  var_ptr->array_dims[1] = 0;
  var_ptr->record_type = -1;
  var_ptr->record_len = 0;
  memset(&var_ptr->val, 0, sizeof var_ptr->val);
  if (type == V_INT)
  {
    var_ptr->val.type = V_INT;
  }
  else if (type == V_DOUBLE)
  {
    var_ptr->val.type = V_DOUBLE;
  }
  else if (type == V_STR)
  {
    var_ptr->val.type = V_STR;
  }
  else
  {
    var_ptr->val.type = V_BOOL;
  }
  return var_ptr;
}

Var* add_array_var(App* app, const char* name, VType type, int dim1, int dim2, int record_type)
{
  if (dim1 <= 0 || dim1 > MAX_ARRAY_LEN)
  {
    return NULL;
  }
  if (dim2 < 0 || dim2 > MAX_ARRAY_LEN)
  {
    return NULL;
  }
  if (record_type >= app->nrecord_types || record_type < -1)
  {
    return NULL;
  }
  /* Total nombre d'enregistrements : dim1 pour 1D, dim1*dim2 pour 2D. */
  int total_records = dim1 * (dim2 > 0 ? dim2 : 1);
  /* Chaque élément stocke record_len valeurs quand c'est un tableau d'enregistrements,
   * sinon une seule valeur par élément. */
  int record_len = 1;
  if (record_type >= 0)
  {
    record_len = app->record_types[record_type].nfields;
  }
  int total_elems = total_records * record_len;
  Var* var_ptr = find_var_local(app, name);
  if (var_ptr && var_ptr->elems && var_ptr->array_dims[0] == dim1 &&
      var_ptr->array_dims[1] == dim2 && var_ptr->type == type &&
      var_ptr->record_type == record_type)
  {
    /* Même forme (type + dimensions + record_type) : préserver les éléments. */
    return var_ptr;
  }
  if (var_ptr)
  {
    free(var_ptr->elems);
    var_ptr->elems = NULL;
    var_ptr->array_dims[0] = 0;
    var_ptr->array_dims[1] = 0;
    var_ptr->record_type = -1;
    var_ptr->record_len = 0;
    var_ptr->type = type;
    var_ptr->defined = 0;
    memset(&var_ptr->val, 0, sizeof var_ptr->val);
    var_ptr->val.type = type;
  }
  else
  {
    var_ptr = add_var(app, name, type);
    if (!var_ptr)
    {
      return NULL;
    }
  }
  Value* elems = calloc((size_t) total_elems, sizeof(Value));
  if (!elems)
  {
    return NULL;
  }
  if (record_type >= 0)
  {
    const RecordType* rectype = &app->record_types[record_type];
    for (int rec_idx = 0; rec_idx < total_records; rec_idx++)
    {
      int base = rec_idx * record_len;
      for (int field_idx = 0; field_idx < record_len; field_idx++)
      {
        elems[base + field_idx].type = rectype->fields[field_idx].type;
      }
    }
    var_ptr->record_type = record_type;
    var_ptr->record_len = record_len;
  }
  else
  {
    for (int elem_idx = 0; elem_idx < total_elems; elem_idx++)
    {
      elems[elem_idx].type = type;
    }
  }
  var_ptr->elems = elems;
  var_ptr->array_dims[0] = dim1;
  var_ptr->array_dims[1] = dim2;
  var_ptr->defined = 1;
  return var_ptr;
}

void app_release_arrays(App* app)
{
  for (int var_idx = 0; var_idx < app->nvars; var_idx++)
  {
    free(app->vars[var_idx].elems);
    app->vars[var_idx].elems = NULL;
    app->vars[var_idx].array_dims[0] = 0;
    app->vars[var_idx].array_dims[1] = 0;
    app->vars[var_idx].record_type = -1;
    app->vars[var_idx].record_len = 0;
  }
}
int vm_find_routine(const App* app, const char* name)
{
  if (!name)
  {
    return -1;
  }
  for (int routine_idx = 0; routine_idx < app->nroutines; routine_idx++)
  {
    if (!strcmp(app->routines[routine_idx].name, name))
    {
      return routine_idx;
    }
  }
  return -1;
}

/* Heap copy of record field values (plain Values, no owned pointers). */
Value* copy_record_elems(const Value* elems, int count)
{
  if (count <= 0)
  {
    return NULL;
  }
  Value* copied = malloc((size_t) count * sizeof(Value));
  if (copied)
  {
    memcpy(copied, elems, (size_t) count * sizeof(Value));
  }
  return copied;
}

Var* add_record_var(App* app, const char* name, int record_type)
{
  if (record_type < 0 || record_type >= app->nrecord_types)
  {
    return NULL;
  }
  RecordType* rectype = &app->record_types[record_type];
  Var* var_ptr = find_var_local(app, name);
  if (var_ptr && var_ptr->record_type == record_type && var_ptr->elems)
  {
    /* Same-type redeclaration: preserve the field values. */
    return var_ptr;
  }
  Value* elems = calloc((size_t) rectype->nfields, sizeof(Value));
  if (!elems)
  {
    return NULL;
  }
  for (int field_idx = 0; field_idx < rectype->nfields; field_idx++)
  {
    elems[field_idx].type = rectype->fields[field_idx].type;
  }
  if (var_ptr)
  {
    free(var_ptr->elems);
    var_ptr->elems = elems;
    var_ptr->array_dims[0] = 0;
    var_ptr->array_dims[1] = 0;
    var_ptr->record_type = record_type;
    var_ptr->record_len = rectype->nfields;
    var_ptr->type = V_INT;
    memset(&var_ptr->val, 0, sizeof var_ptr->val);
    var_ptr->val.type = V_INT;
    var_ptr->defined = 1;
    return var_ptr;
  }
  if (app->nvars >= MAX_VARS)
  {
    free(elems);
    return NULL;
  }
  var_ptr = &app->vars[app->nvars++];
  memset(var_ptr, 0, sizeof *var_ptr);
  if (safe_strcpy(var_ptr->name, name, sizeof(var_ptr->name)) != 0)
  {
    log_error_at(&app->logger, "variable name too long (truncated): %s", name);
    app->error_count++;
  }
  var_ptr->type = V_INT;
  var_ptr->val.type = V_INT;
  var_ptr->elems = elems;
  var_ptr->array_dims[0] = 0;
  var_ptr->array_dims[1] = 0;
  var_ptr->record_type = record_type;
  var_ptr->record_len = rectype->nfields;
  var_ptr->defined = 1;
  return var_ptr;
}

/* Execute un ST_DECL pre-parse (parser_decl.c remplit decl_names/decl_type/
 * decl_type_array_len/decl_has_colon) : resolution du type elementaire
 * (scalaire ou enregistrement), puis creation des variables nommees.
 * Une taille par nom ("t[10]") prime sur celle du type ("tableau[10] ...") ;
 * sa syntaxe est validee ici token par token, dans l'ordre, comme avant.
 * Toute erreur est comptee et journalisee sans arret ; le pc n'avance pas
 * ici (step_one s'en charge, y compris sur le chemin type inconnu). */
void exec_decl_stmt(App* app, Stmt* stmt)
{
  if (!stmt->decl_has_colon)
  {
    log_error_at(&app->logger, "declaration without ':' before the type: %s", stmt->raw);
    app->error_count++;
    return;
  }
  int elem_type_candidate = type_from_str(stmt->decl_type);
  int elem_record_type = -1;
  if (elem_type_candidate < 0)
  {
    char record_name[64];
    trimmed_slice(stmt->decl_type, 0, strlen(stmt->decl_type), record_name, sizeof(record_name));
    elem_record_type = find_record_type(app, record_name);
  }
  if (elem_type_candidate < 0 && elem_record_type < 0)
  {
    log_error_at(&app->logger, "unknown type in declaration: %s", stmt->raw);
    app->error_count++;
    return;
  }
  VType elem_type = elem_type_candidate < 0 ? V_INT : (VType) elem_type_candidate;
  char names[512];
  safe_strcpy(names, stmt->decl_names, sizeof(names));
  char* save_decl_ptr = NULL;
  char* token = strtok_r(names, ",", &save_decl_ptr);
  while (token)
  {
    while (*token && isspace((unsigned char) *token))
    {
      token++;
    }
    char* end_ptr = token + strlen(token) - 1;
    while (end_ptr > token && isspace((unsigned char) *end_ptr))
    {
      *end_ptr-- = 0;
    }
    int token_dims[MAX_DIMS] = {0, 0};
    int token_ndims = 0;
    int token_invalid = 0;
    char* token_bracket = strchr(token, '[');
    if (token_bracket)
    {
      char* ptr = token_bracket;
      int dim_count = 0;
      *ptr = '\0'; /* truncate name at first '[' */
      ptr++;
      while (*ptr && dim_count < MAX_DIMS)
      {
        char* endptr = NULL;
        long parsed = strtol(ptr, &endptr, 10);
        if (endptr == ptr || *endptr != ']' || parsed <= 0 || parsed > MAX_ARRAY_LEN)
        {
          dim_count = -1;
          token_invalid = 1;
          break;
        }
        token_dims[dim_count++] = (int) parsed;
        ptr = endptr + 1; /* skip past ']' */
        if (*ptr == '[')
        {
          ptr++;
        }
        else if (*ptr != '\0')
        {
          dim_count = -1;
          token_invalid = 1;
          break;
        }
      }
      token_ndims = dim_count >= 0 ? dim_count : 0;
    }
    /* Combine per-name dims (prime) with type-level dims as fallback. */
    int dim1;
    if (token_ndims > 0)
    {
      dim1 = token_dims[0];
    }
    else if (stmt->decl_type_array_len > 0)
    {
      dim1 = stmt->decl_type_array_len;
    }
    else
    {
      dim1 = 0;
    }
    int dim2;
    if (token_ndims > 1)
    {
      dim2 = token_dims[1];
    }
    else if (token_ndims == 0)
    {
      dim2 = stmt->decl_type_array_len2;
    }
    else
    {
      dim2 = 0;
    }
    int type_invalid = token_ndims == 0 && stmt->decl_type_array_len < 0;
    if (token_invalid || type_invalid || dim1 < 0)
    {
      log_error_at(&app->logger, "invalid array size in declaration: %s", stmt->raw);
      app->error_count++;
    }
    else if (elem_record_type >= 0 && dim1 > 0)
    {
      if (strlen(token) == 0 || !add_array_var(app, token, elem_type, dim1, dim2, elem_record_type))
      {
        log_error_at(&app->logger, "too many variables: %s", token);
        app->error_count++;
      }
    }
    else if (elem_record_type >= 0)
    {
      if (strlen(token) == 0 || !add_record_var(app, token, elem_record_type))
      {
        log_error_at(&app->logger, "too many variables: %s", token);
        app->error_count++;
      }
    }
    else if (dim1 > 0)
    {
      if (strlen(token) == 0 || !add_array_var(app, token, elem_type, dim1, dim2, -1))
      {
        log_error_at(&app->logger, "too many variables: %s", token);
        app->error_count++;
      }
    }
    else if (strlen(token) > 0 && !add_var(app, token, elem_type))
    {
      log_error_at(&app->logger, "too many variables: %s", token);
      app->error_count++;
    }
    token = strtok_r(NULL, ",", &save_decl_ptr);
  }
}

/* Maps a declaration type spelling to its scalar VType, or -1 when the
 * spelling names no scalar type (e.g. a record type name such as "Point"):
 * the caller then resolves it against the record type registry, and only
 * counts an error when neither matches (no silent fallback to int). */
static int type_from_str(const char* type_str)
{
  char lower_type[64];
  safe_strcpy(lower_type, type_str, sizeof(lower_type));
  for (int char_idx = 0; lower_type[char_idx]; char_idx++)
  {
    lower_type[char_idx] = (char) tolower((unsigned char) lower_type[char_idx]);
  }
  if (strstr(lower_type, "entier") || strstr(lower_type, "integer"))
  {
    return V_INT;
  }
  /* Both accented and unaccented spellings are accepted (UTF-8 literals):
   * francophone users naturally write réel/chaîne/booléen. */
  if (strstr(lower_type, "reel") || strstr(lower_type, "réel") || strstr(lower_type, "real") ||
      strstr(lower_type, "double"))
  {
    return V_DOUBLE;
  }
  if (strstr(lower_type, "chaine") || strstr(lower_type, "chaîne") ||
      strstr(lower_type, "string") || strstr(lower_type, "caractere") ||
      strstr(lower_type, "caractère"))
  {
    return V_STR;
  }
  if (strstr(lower_type, "booleen") || strstr(lower_type, "booléen") ||
      strstr(lower_type, "boolean"))
  {
    return V_BOOL;
  }
  return -1;
}

/* Resolves an indexed target "name[i][j]" or "name[i]" to its element slot.
 * Counts exactly one error and returns NULL when brackets are malformed,
 * the variable is missing or not an array, an index is not an integer, or
 * it is out of bounds. For 2D arrays, layout is row-major: offset = i*dim2 + j. */
Value* resolve_array_slot(App* app, const char* target, Var** out_var)
{
  const char* bracket1 = strchr(target, '[');
  char name[64];
  size_t name_len = (size_t) (bracket1 - target);
  if (!bracket1 || name_len == 0 || name_len >= sizeof(name))
  {
    log_error_at(&app->logger, "malformed array target: %s", target);
    app->error_count++;
    return NULL;
  }
  memcpy(name, target, name_len);
  name[name_len] = '\0';
  while (name_len > 0 && isspace((unsigned char) name[name_len - 1]))
  {
    name[--name_len] = '\0';
  }
  const char* close1 = strchr(bracket1, ']');
  if (!close1)
  {
    log_error_at(&app->logger, "malformed array target: %s", target);
    app->error_count++;
    return NULL;
  }
  char index1_expr[512];
  size_t index1_len = (size_t) (close1 - (bracket1 + 1));
  if (index1_len == 0 || index1_len >= sizeof(index1_expr))
  {
    log_error_at(&app->logger, "malformed array target: %s", target);
    app->error_count++;
    return NULL;
  }
  memcpy(index1_expr, bracket1 + 1, index1_len);
  index1_expr[index1_len] = '\0';

  /* Optional second bracket for 2D: "name[i][j]". */
  const char* rest = close1 + 1;
  const char* bracket2 = NULL;
  const char* close2 = NULL;
  char index2_expr[512];
  size_t index2_len = 0;
  if (*rest == '[')
  {
    bracket2 = rest;
    close2 = strchr(bracket2, ']');
    if (!close2)
    {
      log_error_at(&app->logger, "malformed array target: %s", target);
      app->error_count++;
      return NULL;
    }
    index2_len = (size_t) (close2 - (bracket2 + 1));
    if (index2_len == 0 || index2_len >= sizeof(index2_expr))
    {
      log_error_at(&app->logger, "malformed array target: %s", target);
      app->error_count++;
      return NULL;
    }
    memcpy(index2_expr, bracket2 + 1, index2_len);
    index2_expr[index2_len] = '\0';
    rest = close2 + 1;
  }
  if (*rest != '\0')
  {
    log_error_at(&app->logger, "malformed array target: %s", target);
    app->error_count++;
    return NULL;
  }

  Var* var_ptr = find_var(app, name);
  if (!var_ptr || var_ptr->array_dims[0] == 0 || !var_ptr->elems)
  {
    log_error_at(&app->logger, "variable is not an array: %s", name);
    app->error_count++;
    return NULL;
  }
  int dim1 = var_ptr->array_dims[0];
  int dim2 = var_ptr->array_dims[1];

  Value index1_value = eval_expr(app, index1_expr);
  if (index1_value.type != V_INT)
  {
    log_error_at(&app->logger, "array index must be an integer: %s", target);
    app->error_count++;
    return NULL;
  }
  if (index1_value.i < 0 || index1_value.i >= dim1)
  {
    log_error_at(&app->logger, "array index out of bounds: %s", target);
    app->error_count++;
    return NULL;
  }

  int offset = index1_value.i;
  if (bracket2)
  {
    if (dim2 == 0)
    {
      log_error_at(&app->logger, "array index out of bounds: %s", target);
      app->error_count++;
      return NULL;
    }
    Value index2_value = eval_expr(app, index2_expr);
    if (index2_value.type != V_INT)
    {
      log_error_at(&app->logger, "array index must be an integer: %s", target);
      app->error_count++;
      return NULL;
    }
    if (index2_value.i < 0 || index2_value.i >= dim2)
    {
      log_error_at(&app->logger, "array index out of bounds: %s", target);
      app->error_count++;
      return NULL;
    }
    offset = (index1_value.i * dim2) + index2_value.i;
  }

  if (out_var)
  {
    *out_var = var_ptr;
  }
  return &var_ptr->elems[offset];
}

/* Resolves a field target "name.field" to its slot, like
 * resolve_array_slot for records: exactly one counted error and NULL on
 * a malformed target, a missing/non-record variable, or an unknown field
 * (fields are scalar here, so no chaining). */
Value* resolve_field_slot(App* app, const char* target, Var** out_var)
{
  const char* dot = strchr(target, '.');
  char name[64];
  char field[64];
  size_t name_len = (size_t) (dot - target);
  if (name_len == 0 || name_len >= sizeof(name))
  {
    log_error_at(&app->logger, "malformed field target: %s", target);
    app->error_count++;
    return NULL;
  }
  memcpy(name, target, name_len);
  name[name_len] = '\0';
  while (name_len > 0 && isspace((unsigned char) name[name_len - 1]))
  {
    name[--name_len] = '\0';
  }
  const char* field_ptr = dot + 1;
  while (isspace((unsigned char) *field_ptr))
  {
    field_ptr++;
  }
  size_t field_len = strlen(field_ptr);
  while (field_len > 0 && isspace((unsigned char) field_ptr[field_len - 1]))
  {
    field_len--;
  }
  if (field_len == 0 || field_len >= sizeof(field) || strchr(field_ptr, '.') ||
      strchr(field_ptr, '['))
  {
    log_error_at(&app->logger, "malformed field target: %s", target);
    app->error_count++;
    return NULL;
  }
  memcpy(field, field_ptr, field_len);
  field[field_len] = '\0';
  Var* var_ptr = find_var(app, name);
  if (!var_ptr || var_ptr->record_type < 0 || !var_ptr->elems)
  {
    log_error_at(&app->logger, "variable is not a record: %s", name);
    app->error_count++;
    return NULL;
  }
  RecordType* rectype = &app->record_types[var_ptr->record_type];
  for (int field_idx = 0; field_idx < rectype->nfields; field_idx++)
  {
    if (!strcmp(rectype->fields[field_idx].name, field))
    {
      if (out_var)
      {
        *out_var = var_ptr;
      }
      return &var_ptr->elems[field_idx];
    }
  }
  log_error_at(&app->logger, "record %s has no field %s", rectype->name, field);
  app->error_count++;
  return NULL;
}

/* Resolves an indexed field target "name[i].field" to its field slot within
 * an array of records: exactly one counted error and NULL on a malformed
 * target, a missing/non-array variable, a non-integer/out-of-bounds index,
 * or an unknown field. Layout: elems[offset * record_len + field_idx]. */
Value* resolve_array_field_slot(App* app, const char* target, Var** out_var)
{
  const char* bracket1 = strchr(target, '[');
  char name[64];
  size_t name_len = (size_t) (bracket1 - target);
  if (!bracket1 || name_len == 0 || name_len >= sizeof(name))
  {
    log_error_at(&app->logger, "malformed array field target: %s", target);
    app->error_count++;
    return NULL;
  }
  memcpy(name, target, name_len);
  name[name_len] = '\0';
  while (name_len > 0 && isspace((unsigned char) name[name_len - 1]))
  {
    name[--name_len] = '\0';
  }
  const char* close1 = strchr(bracket1, ']');
  if (!close1)
  {
    log_error_at(&app->logger, "malformed array field target: %s", target);
    app->error_count++;
    return NULL;
  }
  char index1_expr[512];
  size_t index1_len = (size_t) (close1 - (bracket1 + 1));
  if (index1_len == 0 || index1_len >= sizeof(index1_expr))
  {
    log_error_at(&app->logger, "malformed array field target: %s", target);
    app->error_count++;
    return NULL;
  }
  memcpy(index1_expr, bracket1 + 1, index1_len);
  index1_expr[index1_len] = '\0';
  const char* rest = close1 + 1;
  const char* dot = strchr(rest, '.');
  if (!dot)
  {
    log_error_at(&app->logger, "malformed array field target: %s", target);
    app->error_count++;
    return NULL;
  }
  const char* field_ptr = dot + 1;
  while (isspace((unsigned char) *field_ptr))
  {
    field_ptr++;
  }
  size_t field_len = strlen(field_ptr);
  while (field_len > 0 && isspace((unsigned char) field_ptr[field_len - 1]))
  {
    field_len--;
  }
  char field[64];
  if (field_len == 0 || field_len >= sizeof(field) || strchr(field_ptr, '.') ||
      strchr(field_ptr, '['))
  {
    log_error_at(&app->logger, "malformed array field target: %s", target);
    app->error_count++;
    return NULL;
  }
  memcpy(field, field_ptr, field_len);
  field[field_len] = '\0';
  if (*(dot + 1 + field_len) != '\0' && !isspace((unsigned char) *(dot + 1 + field_len)))
  {
    /* Extra trailing chars beyond the field name. */
    log_error_at(&app->logger, "malformed array field target: %s", target);
    app->error_count++;
    return NULL;
  }

  Var* var_ptr = find_var(app, name);
  if (!var_ptr || var_ptr->array_dims[0] == 0 || !var_ptr->elems || var_ptr->record_type < 0)
  {
    log_error_at(&app->logger, "variable is not an array of records: %s", name);
    app->error_count++;
    return NULL;
  }
  int dim1 = var_ptr->array_dims[0];
  Value index1_value = eval_expr(app, index1_expr);
  if (index1_value.type != V_INT)
  {
    log_error_at(&app->logger, "array index must be an integer: %s", target);
    app->error_count++;
    return NULL;
  }
  if (index1_value.i < 0 || index1_value.i >= dim1)
  {
    log_error_at(&app->logger, "array index out of bounds: %s", target);
    app->error_count++;
    return NULL;
  }
  RecordType* rectype = &app->record_types[var_ptr->record_type];
  int record_len = rectype->nfields;
  int field_idx = -1;
  for (int idx = 0; idx < record_len; idx++)
  {
    if (!strcmp(rectype->fields[idx].name, field))
    {
      field_idx = idx;
      break;
    }
  }
  if (field_idx < 0)
  {
    log_error_at(&app->logger, "record %s has no field %s", rectype->name, field);
    app->error_count++;
    return NULL;
  }
  if (out_var)
  {
    *out_var = var_ptr;
  }
  return &var_ptr->elems[(index1_value.i * record_len) + field_idx];
}

/* Trims surrounding blanks of text[begin, end) into out. */
void trimmed_slice(const char* text, size_t begin, size_t end, char* out, size_t out_size)
{
  /* Callers pass NUL-terminated text with begin/end inside it; the
   * analyzer cannot prove the source bytes are initialized. */
  /* NOLINTNEXTLINE(clang-analyzer-core.uninitialized.ArraySubscript) */
  while (begin < end && isspace((unsigned char) text[begin]))
  {
    begin++;
  }
  while (end > begin && isspace((unsigned char) text[end - 1]))
  {
    end--;
  }
  size_t len = end - begin;
  if (len >= out_size)
  {
    len = out_size - 1;
  }
  /* NOLINTNEXTLINE(clang-analyzer-unix.cstring.UninitializedRead) */
  memcpy(out, text + begin, len);
  out[len] = '\0';
}

int trimmed_is_identifier(const char* trimmed)
{
  unsigned char first = (unsigned char) trimmed[0];
  if (!isalpha(first) && trimmed[0] != '_' && first < 0x80)
  {
    return 0;
  }
  /* Callers pass buffers terminated by trimmed_slice; the analyzer does
   * not model that initialization across the helper boundary. */
  /* NOLINTNEXTLINE(clang-analyzer-core.uninitialized.Branch) */
  for (int char_idx = 1; trimmed[char_idx]; char_idx++)
  {
    unsigned char current = (unsigned char) trimmed[char_idx];
    if (!isalnum(current) && trimmed[char_idx] != '_' && current < 0x80)
    {
      return 0;
    }
  }
  return trimmed[0] != '\0';
}
