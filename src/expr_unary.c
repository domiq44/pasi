/**
 * @file expr_unary.c
 * @brief Unary expression parsing (+, -, non/not)
 */
#include "../include/app.h"
#include "../include/expr_unary.h"
#include "../include/expr_primary.h"
#include <ctype.h>

Value parse_unary(ExprParser* parser, App* app)
{
  skipws(parser);
  while (*parser->ptr == '+')
  {
    parser->ptr++;
    skipws(parser);
  }
  if (*parser->ptr == '-')
  {
    parser->ptr++;
    if (++parser->depth > MAX_PARSE_DEPTH)
    {
      parser->depth--;
      type_error(parser, app, "expression nesting too deep");
      return make_int(0);
    }
    Value value = parse_unary(parser, app);
    parser->depth--;
    if (value.type == V_DOUBLE)
    {
      return make_dbl(-value.d);
    }
    if (value.type == V_INT)
    {
      return checked_int(parser, app, -(long long) value.i, "unary minus");
    }
    type_error(parser, app, "unary minus on a non-numeric operand");
    return make_int(0);
  }
  if (consume_keyword(parser, "non") || consume_keyword(parser, "not"))
  {
    if (++parser->depth > MAX_PARSE_DEPTH)
    {
      parser->depth--;
      type_error(parser, app, "expression nesting too deep");
      return make_bool(0);
    }
    Value value = parse_unary(parser, app);
    parser->depth--;
    if (value.type == V_STR)
    {
      type_error(parser, app, "non on a string operand");
      return make_bool(0);
    }
    int truth = 0;
    if (value.type == V_BOOL)
    {
      truth = value.b;
    }
    else if (value.type == V_INT)
    {
      truth = (value.i != 0);
    }
    else
    {
      truth = (value.d != 0);
    }
    return make_bool(!truth);
  }
  return parse_primary(parser, app);
}
