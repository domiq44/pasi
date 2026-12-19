/**
 * @file expr_utils.c
 * @brief Shared utilities for expression evaluation
 */
#include "../include/app.h"
#include "../include/log.h"
#include "../include/expr_utils.h"
#include "../include/utils.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void skipws(ExprParser* parser)
{
  while (*parser->ptr && isspace((unsigned char) *parser->ptr))
  {
    parser->ptr++;
  }
}

Value make_int(int value)
{
  Value result;
  memset(&result, 0, sizeof result);
  result.type = V_INT;
  result.i = value;
  return result;
}

Value make_dbl(double value)
{
  Value result;
  memset(&result, 0, sizeof result);
  result.type = V_DOUBLE;
  result.d = value;
  return result;
}

Value make_str(ExprParser* parser, App* app, const char* str)
{
  Value result;
  memset(&result, 0, sizeof result);
  result.type = V_STR;
  if (strlen(str) >= MAX_STR)
  {
    type_error(parser, app, "string value too long (truncated)");
  }
  strncpy(result.s, str, MAX_STR - 1);
  return result;
}

Value make_bool(int value)
{
  Value result;
  memset(&result, 0, sizeof result);
  result.type = V_BOOL;
  result.b = value;
  return result;
}

int is_ident_char(char character)
{
  return isalnum((unsigned char) character) || character == '_' ||
         (unsigned char) character >= 0x80;
}

void type_error(const ExprParser* parser, App* app, const char* message)
{
  if (!parser || !app || parser->skipping)
  {
    return;
  }
  log_error_at(&app->logger, "type error: %s", message);
  app->error_count++;
}

int is_numeric(Value value)
{
  return value.type == V_INT || value.type == V_DOUBLE;
}

double as_double(Value value)
{
  if (value.type == V_DOUBLE)
  {
    return value.d;
  }
  if (value.type == V_INT)
  {
    return value.i;
  }
  return 0;
}

Value checked_int(const ExprParser* parser, App* app, long long result, const char* operation)
{
  if (result > INT_MAX)
  {
    if (!parser->skipping)
    {
      log_error_at(&app->logger, "integer overflow in %s", operation);
      app->error_count++;
    }
    return make_int(INT_MAX);
  }
  if (result < INT_MIN)
  {
    if (!parser->skipping)
    {
      log_error_at(&app->logger, "integer overflow in %s", operation);
      app->error_count++;
    }
    return make_int(INT_MIN);
  }
  return make_int((int) result);
}

Value make_zero(ExprParser* parser, App* app, VType type)
{
  if (type == V_DOUBLE)
  {
    return make_dbl(0);
  }
  if (type == V_STR)
  {
    return make_str(parser, app, "");
  }
  if (type == V_BOOL)
  {
    return make_bool(0);
  }
  return make_int(0);
}

int logic_truth(const ExprParser* parser, App* app, Value value, const char* operation)
{
  if (value.type == V_BOOL)
  {
    return value.b;
  }
  if (value.type == V_INT)
  {
    return value.i != 0;
  }
  if (value.type == V_DOUBLE)
  {
    return value.d != 0;
  }
  type_error(parser, app, operation);
  return 0;
}

int consume_keyword(ExprParser* parser, const char* keyword)
{
  size_t keyword_len = strlen(keyword);
  if (!strncasecmp(parser->ptr, keyword, keyword_len) && !is_ident_char(parser->ptr[keyword_len]))
  {
    parser->ptr += keyword_len;
    return 1;
  }
  return 0;
}
