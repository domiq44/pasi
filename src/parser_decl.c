/**
 * @file parser_decl.c
 * @brief Pré-parsing syntaxique des déclarations de variables (ST_DECL)
 * @details Découpe la ligne `Variable ... : type` une seule fois au parsing
 * (noms, type élémentaire, taille tableau du type, présence du ':') dans
 * les champs decl_* du Stmt. La résolution sémantique du type et la
 * création des variables restent à l'exécution (exec_decl_stmt, vm_vars.c).
 */
#include "../include/app.h"
#include "../include/parser_decl.h"
#include "../include/parser_utils.h"
#include "../include/utils.h"
#include <ctype.h>
#include <string.h>
#include <strings.h>

void parse_decl_components(Stmt* cur_stmt, const char* tmp)
{
  safe_strcpy(cur_stmt->expr, tmp, sizeof(cur_stmt->expr));

  /* Segment des noms : après le premier mot (Variable/Var), avant le ':'.
   * Si le ':' est dans le premier mot ou absent, le segment est vide ou
   * court jusqu'a la fin de ligne (decl_has_colon tranche ensuite). */
  const char* name_ptr = tmp;
  while (*name_ptr && !isspace((unsigned char) *name_ptr))
  {
    name_ptr++;
  }
  while (*name_ptr && isspace((unsigned char) *name_ptr))
  {
    name_ptr++;
  }
  const char* colon = strchr(tmp, ':');
  cur_stmt->decl_has_colon = colon != NULL;
  cur_stmt->decl_type[0] = '\0';
  cur_stmt->decl_type_array_len = 0;
  cur_stmt->decl_type_array_len2 = 0;
  if (!colon)
  {
    safe_strcpy(cur_stmt->decl_names, name_ptr, sizeof(cur_stmt->decl_names));
    return;
  }
  {
    char names[512];
    size_t names_len = name_ptr < colon ? (size_t) (colon - name_ptr) : 0;
    memcpy(names, name_ptr, names_len);
    names[names_len] = '\0';
    trim(names);
    safe_strcpy(cur_stmt->decl_names, names, sizeof(cur_stmt->decl_names));
  }

  const char* type_ptr = colon + 1;
  while (*type_ptr && isspace((unsigned char) *type_ptr))
  {
    type_ptr++;
  }
  /* La taille peut vivre dans le type ("tableau[10] d'entier" ou
   * "tableau[3][4] d'entier" pour 2D) ; une taille par nom ("t[10]"),
   * parsee a l'execution par exec_decl_stmt, prime. */
  const char* elem_type_ptr = type_ptr;
  int type_array_len = 0;
  int type_array_len2 = 0;
  if (strncasecmp(type_ptr, "tableau", 7) == 0 || strncasecmp(type_ptr, "array", 5) == 0)
  {
    const char* bracket = strchr(type_ptr, '[');
    int parsed_size = bracket ? parse_array_size(bracket + 1) : -1;
    if (parsed_size > 0)
    {
      type_array_len = parsed_size;
      elem_type_ptr = strchr(bracket, ']') + 1;
      while (*elem_type_ptr && isspace((unsigned char) *elem_type_ptr))
      {
        elem_type_ptr++;
      }
      /* Optionnel : seconde dimension 2D "[M]" juste apres la premiere. */
      if (*elem_type_ptr == '[')
      {
        int parsed_size2 = parse_array_size(elem_type_ptr + 1);
        if (parsed_size2 > 0)
        {
          type_array_len2 = parsed_size2;
          elem_type_ptr = strchr(elem_type_ptr, ']') + 1;
          while (*elem_type_ptr && isspace((unsigned char) *elem_type_ptr))
          {
            elem_type_ptr++;
          }
        }
      }
      if (strncmp(elem_type_ptr, "d'", 2) == 0)
      {
        elem_type_ptr += 2;
      }
      else if (strncasecmp(elem_type_ptr, "de ", 3) == 0 ||
               strncasecmp(elem_type_ptr, "of ", 3) == 0)
      {
        elem_type_ptr += 3;
      }
      while (*elem_type_ptr && isspace((unsigned char) *elem_type_ptr))
      {
        elem_type_ptr++;
      }
    }
    else
    {
      type_array_len = -1;
    }
  }
  cur_stmt->decl_type_array_len = type_array_len;
  cur_stmt->decl_type_array_len2 = type_array_len2;
  char elem_type[512];
  safe_strcpy(elem_type, elem_type_ptr, sizeof(elem_type));
  trim(elem_type);
  safe_strcpy(cur_stmt->decl_type, elem_type, sizeof(cur_stmt->decl_type));
}
