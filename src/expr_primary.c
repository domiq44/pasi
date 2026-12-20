/**
 * @file expr_primary.c
 * @brief Primary expression parsing (literals, variables, calls, grouping)
 */
#include "../include/app.h"
#include "../include/log.h"
#include "../include/expr_primary.h"
#include "../include/expr_binary.h"
#include "../include/expr_utils.h"
#include "../include/vm.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

Value parse_primary(ExprParser* parser, App* app)
{
  skipws(parser);
  if (*parser->ptr == '(')
  {
    parser->ptr++;
    Value value = parse_expr(parser, app);
    skipws(parser);
    if (*parser->ptr == ')')
    {
      parser->ptr++;
    }
    else
    {
      type_error(parser, app, "missing closing parenthesis");
    }
    return value;
  }
  if (*parser->ptr == '"')
  {
    parser->ptr++;
    char buf[MAX_STR];
    int char_idx = 0;
    while (*parser->ptr && *parser->ptr != '"' && char_idx < MAX_STR - 1)
    {
      if (*parser->ptr == '\\' && parser->ptr[1])
      {
        parser->ptr++;
        char escaped = *parser->ptr++;
        if (escaped == 'n')
        {
          escaped = '\n';
        }
        else if (escaped == 't')
        {
          escaped = '\t';
        }
        buf[char_idx++] = escaped;
      }
      else
      {
        buf[char_idx++] = *parser->ptr++;
      }
    }
    buf[char_idx] = 0;
    if (*parser->ptr == '"')
    {
      parser->ptr++;
    }
    else if (*parser->ptr == '\0')
    {
      type_error(parser, app, "unterminated string literal");
    }
    else
    {
      type_error(parser, app, "string literal too long");
      while (*parser->ptr && *parser->ptr != '"')
      {
        if (*parser->ptr == '\\' && parser->ptr[1])
        {
          parser->ptr++;
        }
        parser->ptr++;
      }
      if (*parser->ptr == '"')
      {
        parser->ptr++;
      }
    }
    return make_str(parser, app, buf);
  }
  if (isdigit((unsigned char) *parser->ptr) ||
      (*parser->ptr == '.' && isdigit((unsigned char) parser->ptr[1])))
  {
    char buf[128];
    int char_idx = 0;
    int truncated = 0;
    while (isdigit((unsigned char) *parser->ptr) || *parser->ptr == '.')
    {
      if (char_idx < (int) sizeof(buf) - 1)
      {
        buf[char_idx++] = *parser->ptr;
      }
      else
      {
        truncated = 1;
      }
      parser->ptr++;
    }
    if (*parser->ptr == 'e' || *parser->ptr == 'E')
    {
      const char* exponent_ptr = parser->ptr + 1;
      if (*exponent_ptr == '+' || *exponent_ptr == '-')
      {
        exponent_ptr++;
      }
      if (isdigit((unsigned char) *exponent_ptr))
      {
        if (char_idx < (int) sizeof(buf) - 1)
        {
          buf[char_idx++] = *parser->ptr;
        }
        else
        {
          truncated = 1;
        }
        parser->ptr++;
        if (*parser->ptr == '+' || *parser->ptr == '-')
        {
          if (char_idx < (int) sizeof(buf) - 1)
          {
            buf[char_idx++] = *parser->ptr;
          }
          else
          {
            truncated = 1;
          }
          parser->ptr++;
        }
        while (isdigit((unsigned char) *parser->ptr))
        {
          if (char_idx < (int) sizeof(buf) - 1)
          {
            buf[char_idx++] = *parser->ptr;
          }
          else
          {
            truncated = 1;
          }
          parser->ptr++;
        }
      }
    }
    buf[char_idx] = 0;
    if (truncated)
    {
      type_error(parser, app, "numeric literal too long");
    }
    if (strchr(buf, '.') || strchr(buf, 'e') || strchr(buf, 'E'))
    {
      char* endptr = NULL;
      errno = 0;
      double dval = strtod(buf, &endptr);
      if (endptr != buf + char_idx)
      {
        type_error(parser, app, "invalid real literal");
      }
      else if (errno == ERANGE)
      {
        type_error(parser, app, "real literal out of range");
      }
      return make_dbl(dval);
    }
    long long ival = strtoll(buf, NULL, 10);
    return checked_int(parser, app, ival, "integer literal");
  }
  if (isalpha((unsigned char) *parser->ptr) || *parser->ptr == '_' ||
      (unsigned char) *parser->ptr >= 0x80)
  {
    char name[128];
    int char_idx = 0;
    int truncated = 0;
    while (is_ident_char(*parser->ptr))
    {
      if (char_idx < (int) sizeof(name) - 1)
      {
        name[char_idx++] = *parser->ptr;
      }
      else
      {
        truncated = 1;
      }
      parser->ptr++;
    }
    name[char_idx] = 0;
    if (truncated)
    {
      type_error(parser, app, "identifier too long");
    }
    if (!strcasecmp(name, "Vrai") || !strcasecmp(name, "True"))
    {
      return make_bool(1);
    }
    if (!strcasecmp(name, "Faux") || !strcasecmp(name, "False"))
    {
      return make_bool(0);
    }
    const Var* var_ptr = find_var(app, name);
    skipws(parser);
    if (*parser->ptr == '.')
    {
      parser->ptr++;
      skipws(parser);
      char field_name[128];
      size_t field_len = 0;
      while (is_ident_char(*parser->ptr))
      {
        if (field_len + 1 < sizeof(field_name))
        {
          field_name[field_len++] = *parser->ptr;
        }
        parser->ptr++;
      }
      field_name[field_len] = '\0';
      if (field_len == 0)
      {
        type_error(parser, app, "missing field name after '.'");
        return make_int(0);
      }
      if (!var_ptr || var_ptr->record_type < 0 || !var_ptr->elems)
      {
        type_error(parser, app, "field access on a non-record variable");
        return make_int(0);
      }
      const RecordType* rectype = &app->record_types[var_ptr->record_type];
      for (int field_idx = 0; field_idx < rectype->nfields; field_idx++)
      {
        if (!strcmp(rectype->fields[field_idx].name, field_name))
        {
          return var_ptr->elems[field_idx];
        }
      }
      type_error(parser, app, "unknown record field");
      return make_int(0);
    }
    if (*parser->ptr == '(')
    {
      if (++parser->depth > MAX_PARSE_DEPTH)
      {
        parser->depth--;
        type_error(parser, app, "expression nesting too deep");
        return make_int(0);
      }
      int routine_idx = vm_find_routine(app, name);
      const Routine* routine = routine_idx >= 0 ? &app->routines[routine_idx] : NULL;
      int valid_call = routine && routine->ret_record < 0 && !parser->skipping;
      if (!routine)
      {
        type_error(parser, app, "undefined function");
      }
      else if (routine->ret_record >= 0)
      {
        type_error(parser, app, "record-valued function used as a scalar value");
      }
      CallArg call_args[MAX_ROUTINE_PARAMS];
      for (int arg_idx = 0; arg_idx < MAX_ROUTINE_PARAMS; arg_idx++)
      {
        memset(&call_args[arg_idx], 0, sizeof(CallArg));
        call_args[arg_idx].rec_type = -1;
      }
      int call_nargs = 0;
      int args_overflow = 0;
      parser->ptr++;
      skipws(parser);
      if (*parser->ptr != ')')
      {
        for (;;)
        {
          if (valid_call)
          {
            const char* scan = parser->ptr;
            char arg_name[128];
            size_t arg_len = 0;
            while (is_ident_char(*scan))
            {
              if (arg_len + 1 < sizeof(arg_name))
              {
                arg_name[arg_len++] = *scan;
              }
              scan++;
            }
            arg_name[arg_len] = '\0';
            const char* after_name = scan;
            while (isspace((unsigned char) *after_name))
            {
              after_name++;
            }
            const Var* arg_var = NULL;
            if (arg_len > 0 && (*after_name == ',' || *after_name == ')'))
            {
              arg_var = find_var(app, arg_name);
            }
            if (arg_var && arg_var->record_type >= 0 && arg_var->elems)
            {
              parser->ptr = after_name;
              if (call_nargs < MAX_ROUTINE_PARAMS)
              {
                CallArg* arg_slot = &call_args[call_nargs++];
                arg_slot->is_record = 1;
                arg_slot->rec_len = arg_var->record_len;
                arg_slot->rec_type = arg_var->record_type;
                arg_slot->rec_elems = malloc((size_t) arg_var->record_len * sizeof(Value));
                if (arg_slot->rec_elems)
                {
                  memcpy(arg_slot->rec_elems, arg_var->elems,
                         (size_t) arg_var->record_len * sizeof(Value));
                }
              }
              else
              {
                args_overflow = 1;
              }
            }
            else
            {
              Value arg_value = parse_expr(parser, app);
              if (call_nargs < MAX_ROUTINE_PARAMS)
              {
                call_args[call_nargs++].scalar = arg_value;
              }
              else
              {
                args_overflow = 1;
              }
            }
          }
          else
          {
            parse_expr(parser, app);
          }
          skipws(parser);
          if (*parser->ptr != ',')
          {
            break;
          }
          parser->ptr++;
          skipws(parser);
        }
      }
      skipws(parser);
      if (*parser->ptr == ')')
      {
        parser->ptr++;
      }
      parser->depth--;
      if (!valid_call)
      {
        return make_int(0);
      }
      if (args_overflow)
      {
        type_error(parser, app, "too many arguments in function call");
        vm_free_call_args(call_args, call_nargs);
        return make_int(0);
      }
      int executed = vm_execute_call(app, name, call_args, call_nargs);
      Value call_result = executed ? app->func_retval : make_zero(parser, app, routine->ret_type);
      vm_free_call_args(call_args, call_nargs);
      return call_result;
    }
    if (*parser->ptr == '[')
    {
      parser->ptr++;
      if (++parser->depth > MAX_PARSE_DEPTH)
      {
        parser->depth--;
        type_error(parser, app, "expression nesting too deep");
        return make_int(0);
      }
      Value index1_value = parse_expr(parser, app);
      parser->depth--;
      skipws(parser);
      if (*parser->ptr == ']')
      {
        parser->ptr++;
      }
      else
      {
        type_error(parser, app, "missing closing bracket");
      }
      if (!var_ptr || var_ptr->array_dims[0] == 0 || !var_ptr->elems)
      {
        type_error(parser, app, "variable is not an array");
        return make_int(0);
      }
      if (!var_ptr->defined && app->strict_vars && !parser->skipping)
      {
        log_error_at(&app->logger, "undefined variable: %s", name);
        app->error_count++;
        return make_zero(parser, app, var_ptr->type);
      }
      if (index1_value.type != V_INT)
      {
        type_error(parser, app, "array index must be an integer");
        return make_zero(parser, app, var_ptr->type);
      }
      if (index1_value.i < 0 || index1_value.i >= var_ptr->array_dims[0])
      {
        type_error(parser, app, "array index out of bounds");
        return make_zero(parser, app, var_ptr->type);
      }
      int dim2 = var_ptr->array_dims[1];
      int offset = index1_value.i;
      /* Optional second index for 2D: t[i][j] */
      skipws(parser);
      if (*parser->ptr == '[')
      {
        if (dim2 == 0)
        {
          type_error(parser, app, "array index out of bounds");
          return make_zero(parser, app, var_ptr->type);
        }
        parser->ptr++;
        if (++parser->depth > MAX_PARSE_DEPTH)
        {
          parser->depth--;
          type_error(parser, app, "expression nesting too deep");
          return make_int(0);
        }
        Value index2_value = parse_expr(parser, app);
        parser->depth--;
        skipws(parser);
        if (*parser->ptr == ']')
        {
          parser->ptr++;
        }
        else
        {
          type_error(parser, app, "missing closing bracket");
        }
        if (index2_value.type != V_INT)
        {
          type_error(parser, app, "array index must be an integer");
          return make_zero(parser, app, var_ptr->type);
        }
        if (index2_value.i < 0 || index2_value.i >= dim2)
        {
          type_error(parser, app, "array index out of bounds");
          return make_zero(parser, app, var_ptr->type);
        }
        offset = (index1_value.i * dim2) + index2_value.i;
      }
      /* Tableau d'enregistrements : t[i].champ ou rejet de t[i] seul. */
      if (var_ptr->record_type >= 0)
      {
        skipws(parser);
        if (*parser->ptr == '.')
        {
          parser->ptr++;
          skipws(parser);
          char field_name[128];
          size_t field_len = 0;
          while (is_ident_char(*parser->ptr))
          {
            if (field_len + 1 < sizeof(field_name))
            {
              field_name[field_len++] = *parser->ptr;
            }
            parser->ptr++;
          }
          field_name[field_len] = '\0';
          if (field_len == 0)
          {
            type_error(parser, app, "missing field name after '.'");
            return make_int(0);
          }
          const RecordType* rectype = &app->record_types[var_ptr->record_type];
          for (int field_idx = 0; field_idx < rectype->nfields; field_idx++)
          {
            if (!strcmp(rectype->fields[field_idx].name, field_name))
            {
              return var_ptr->elems[(offset * var_ptr->record_len) + field_idx];
            }
          }
          type_error(parser, app, "unknown record field");
          return make_int(0);
        }
        type_error(parser, app, "record used without a field name");
        return make_zero(parser, app, V_INT);
      }
      return var_ptr->elems[offset];
    }
    if (var_ptr && var_ptr->record_type >= 0)
    {
      type_error(parser, app, "record used without a field name");
      return make_zero(parser, app, V_INT);
    }
    if (var_ptr && var_ptr->array_dims[0] > 0)
    {
      type_error(parser, app, "array used without an index");
      return make_zero(parser, app, var_ptr->type);
    }
    if (var_ptr && var_ptr->record_type >= 0)
    {
      type_error(parser, app, "record used without a field name");
      return make_zero(parser, app, V_INT);
    }
    if (var_ptr && var_ptr->array_dims[0] > 0)
    {
      type_error(parser, app, "array used without an index");
      return make_zero(parser, app, var_ptr->type);
    }
    if (var_ptr && var_ptr->defined)
    {
      return var_ptr->val;
    }
    if (app->strict_vars && !parser->skipping)
    {
      log_error_at(&app->logger, "undefined variable: %s", name);
      app->error_count++;
    }
    if (var_ptr)
    {
      return make_zero(parser, app, var_ptr->type);
    }
    return make_int(0);
  }
  if (*parser->ptr == '\0')
  {
    type_error(parser, app, "unexpected end of expression");
    return make_int(0);
  }
  type_error(parser, app, "unexpected character in expression");
  parser->ptr++;
  return make_int(0);
}
