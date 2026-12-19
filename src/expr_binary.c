/**
 * @file expr_binary.c
 * @brief Binary expression parsing (*, /, %, +, -, comparisons, et/and, ou/or)
 */
#include "../include/app.h"
#include "../include/log.h"
#include "../include/expr_binary.h"
#include "../include/expr_unary.h"
#include "../include/utils.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

static Value parse_mul(ExprParser* parser, App* app)
{
  Value value = parse_unary(parser, app);
  for (;;)
  {
    skipws(parser);
    if (*parser->ptr == '*')
    {
      parser->ptr++;
      Value right = parse_unary(parser, app);
      if (!is_numeric(value) || !is_numeric(right))
      {
        type_error(parser, app, "multiplication on a non-numeric operand");
        return make_int(0);
      }
      if (value.type == V_DOUBLE || right.type == V_DOUBLE)
      {
        value = make_dbl(as_double(value) * as_double(right));
      }
      else
      {
        value = checked_int(parser, app, (long long) value.i * right.i, "multiplication");
      }
    }
    else if (*parser->ptr == '/')
    {
      parser->ptr++;
      Value right = parse_unary(parser, app);
      if (!is_numeric(value) || !is_numeric(right))
      {
        type_error(parser, app, "division on a non-numeric operand");
        return make_dbl(0);
      }
      double right_val = as_double(right);
      if (right_val == 0)
      {
        if (!parser->skipping)
        {
          log_error_at(&app->logger, "division by zero");
          app->error_count++;
        }
        return make_dbl(0);
      }
      value = make_dbl(as_double(value) / right_val);
    }
    else if (*parser->ptr == '%' || consume_keyword(parser, "mod"))
    {
      if (*parser->ptr == '%')
      {
        parser->ptr++;
      }
      Value right = parse_unary(parser, app);
      if (value.type != V_INT || right.type != V_INT)
      {
        type_error(parser, app, "modulo requires integer operands");
        return make_int(0);
      }
      if (right.i == 0)
      {
        if (!parser->skipping)
        {
          log_error_at(&app->logger, "modulo by zero");
          app->error_count++;
        }
        return make_int(0);
      }
      if (value.i == INT_MIN && right.i == -1)
      {
        if (!parser->skipping)
        {
          log_error_at(&app->logger, "integer overflow in modulo");
          app->error_count++;
        }
        return make_int(0);
      }
      value = make_int(value.i % right.i);
    }
    else if (consume_keyword(parser, "div"))
    {
      Value right = parse_unary(parser, app);
      if (value.type != V_INT || right.type != V_INT)
      {
        type_error(parser, app, "integer division requires integer operands");
        return make_int(0);
      }
      if (right.i == 0)
      {
        if (!parser->skipping)
        {
          log_error_at(&app->logger, "integer division by zero");
          app->error_count++;
        }
        return make_int(0);
      }
      if (value.i == INT_MIN && right.i == -1)
      {
        if (!parser->skipping)
        {
          log_error_at(&app->logger, "integer overflow in div");
          app->error_count++;
        }
        return make_int(INT_MIN);
      }
      value = make_int(value.i / right.i);
    }
    else
    {
      break;
    }
  }
  return value;
}

static Value parse_add(ExprParser* parser, App* app)
{
  Value value = parse_mul(parser, app);
  for (;;)
  {
    skipws(parser);
    if (*parser->ptr == '+')
    {
      parser->ptr++;
      Value right = parse_mul(parser, app);
      if (value.type == V_STR || right.type == V_STR)
      {
        char buf[MAX_STR * 2];
        buf[0] = 0;
        char tmp[64];
        if (value.type == V_STR)
        {
          safe_strcat(buf, value.s, sizeof(buf));
        }
        else if (value.type == V_INT)
        {
          snprintf(tmp, sizeof(tmp), "%d", value.i);
          safe_strcat(buf, tmp, sizeof(buf));
        }
        else if (value.type == V_DOUBLE)
        {
          snprintf(tmp, sizeof(tmp), "%.10g", value.d);
          safe_strcat(buf, tmp, sizeof(buf));
        }
        else
        {
          safe_strcat(buf, value.b ? "Vrai" : "Faux", sizeof(buf));
        }
        if (right.type == V_STR)
        {
          safe_strcat(buf, right.s, sizeof(buf));
        }
        else if (right.type == V_INT)
        {
          snprintf(tmp, sizeof(tmp), "%d", right.i);
          safe_strcat(buf, tmp, sizeof(buf));
        }
        else if (right.type == V_DOUBLE)
        {
          snprintf(tmp, sizeof(tmp), "%.10g", right.d);
          safe_strcat(buf, tmp, sizeof(buf));
        }
        else
        {
          safe_strcat(buf, right.b ? "Vrai" : "Faux", sizeof(buf));
        }
        value = make_str(parser, app, buf);
      }
      else if (value.type == V_BOOL || right.type == V_BOOL)
      {
        type_error(parser, app, "addition on a boolean operand");
        return make_int(0);
      }
      else if (value.type == V_DOUBLE || right.type == V_DOUBLE)
      {
        value = make_dbl(as_double(value) + as_double(right));
      }
      else
      {
        value = checked_int(parser, app, (long long) value.i + right.i, "addition");
      }
    }
    else if (*parser->ptr == '-')
    {
      parser->ptr++;
      Value right = parse_mul(parser, app);
      if (!is_numeric(value) || !is_numeric(right))
      {
        type_error(parser, app, "subtraction on a non-numeric operand");
        return make_int(0);
      }
      if (value.type == V_DOUBLE || right.type == V_DOUBLE)
      {
        value = make_dbl(as_double(value) - as_double(right));
      }
      else
      {
        value = checked_int(parser, app, (long long) value.i - right.i, "subtraction");
      }
    }
    else
    {
      break;
    }
  }
  return value;
}

static Value parse_cmp(ExprParser* parser, App* app)
{
  skipws(parser);
  if (consume_keyword(parser, "non") || consume_keyword(parser, "not"))
  {
    if (++parser->depth > MAX_PARSE_DEPTH)
    {
      parser->depth--;
      type_error(parser, app, "expression nesting too deep");
      return make_bool(0);
    }
    Value value = parse_cmp(parser, app);
    parser->depth--;
    if (value.type == V_STR)
    {
      type_error(parser, app, "non on a string operand");
      return make_bool(0);
    }
    int truth = logic_truth(parser, app, value, "non on a string operand");
    return make_bool(!truth);
  }
  Value value = parse_add(parser, app);
  for (;;)
  {
    skipws(parser);
    int operator = 0;
    if (*parser->ptr == '=')
    {
      operator = 1;
      parser->ptr++;
    }
    else if (*parser->ptr == '<' && parser->ptr[1] == '>')
    {
      operator = 2;
      parser->ptr += 2;
    }
    else if (*parser->ptr == '<' && parser->ptr[1] == '=')
    {
      operator = 3;
      parser->ptr += 2;
    }
    else if (*parser->ptr == '>' && parser->ptr[1] == '=')
    {
      operator = 4;
      parser->ptr += 2;
    }
    else if (*parser->ptr == '<')
    {
      operator = 5;
      parser->ptr++;
    }
    else if (*parser->ptr == '>')
    {
      operator = 6;
      parser->ptr++;
    }
    else
    {
      break;
    }
    Value right = parse_add(parser, app);
    int res = 0;
    int comparable = (is_numeric(value) && is_numeric(right)) ||
                     (value.type == V_BOOL && right.type == V_BOOL) ||
                     (value.type == V_STR && right.type == V_STR);
    if (!comparable)
    {
      type_error(parser, app, "comparison of incompatible types");
    }
    double left_val = 0;
    double right_val = 0;
    if (is_numeric(value) && is_numeric(right))
    {
      left_val = as_double(value);
      right_val = as_double(right);
    }
    else if (value.type == V_BOOL && right.type == V_BOOL)
    {
      left_val = value.b;
      right_val = right.b;
    }
    if (value.type == V_STR && right.type == V_STR)
    {
      int cmp = strcmp(value.s, right.s);
      if (operator == 1)
      {
        res = (cmp == 0);
      }
      else if (operator == 2)
      {
        res = (cmp != 0);
      }
      else if (operator == 5)
      {
        res = (cmp < 0);
      }
      else if (operator == 6)
      {
        res = (cmp > 0);
      }
      else if (operator == 3)
      {
        res = (cmp <= 0);
      }
      else if (operator == 4)
      {
        res = (cmp >= 0);
      }
    }
    else if (comparable)
    {
      if (operator == 1)
      {
        res = (left_val == right_val);
      }
      else if (operator == 2)
      {
        res = (left_val != right_val);
      }
      else if (operator == 3)
      {
        res = (left_val <= right_val);
      }
      else if (operator == 4)
      {
        res = (left_val >= right_val);
      }
      else if (operator == 5)
      {
        res = (left_val < right_val);
      }
      else if (operator == 6)
      {
        res = (left_val > right_val);
      }
    }
    value = make_bool(res);
  }
  return value;
}

static Value parse_and(ExprParser* parser, App* app)
{
  Value value = parse_cmp(parser, app);
  for (;;)
  {
    skipws(parser);
    if (consume_keyword(parser, "et") || consume_keyword(parser, "and"))
    {
      int left_truth = logic_truth(parser, app, value, "et/and on a string operand");
      if (!left_truth)
      {
        int was_skipping = parser->skipping;
        parser->skipping = 1;
        (void) parse_cmp(parser, app);
        parser->skipping = was_skipping;
        value = make_bool(0);
      }
      else
      {
        Value right = parse_cmp(parser, app);
        value = make_bool(logic_truth(parser, app, right, "et/and on a string operand"));
      }
    }
    else
    {
      break;
    }
  }
  return value;
}

static Value parse_or(ExprParser* parser, App* app)
{
  Value value = parse_and(parser, app);
  for (;;)
  {
    skipws(parser);
    if (consume_keyword(parser, "ou") || consume_keyword(parser, "or"))
    {
      int left_truth = logic_truth(parser, app, value, "ou/or on a string operand");
      if (left_truth)
      {
        int was_skipping = parser->skipping;
        parser->skipping = 1;
        (void) parse_and(parser, app);
        parser->skipping = was_skipping;
        value = make_bool(1);
      }
      else
      {
        Value right = parse_and(parser, app);
        value = make_bool(logic_truth(parser, app, right, "ou/or on a string operand"));
      }
    }
    else
    {
      break;
    }
  }
  return value;
}

Value parse_expr(ExprParser* parser, App* app)
{
  if (++parser->depth > MAX_PARSE_DEPTH)
  {
    parser->depth--;
    type_error(parser, app, "expression nesting too deep");
    return make_int(0);
  }
  Value value = parse_or(parser, app);
  parser->depth--;
  return value;
}

Value eval_expr(App* app, const char* expr)
{
  logger_bind_app(&app->logger, app);
  ExprParser parser_state = {expr, 0, 0};
  ExprParser* parser = &parser_state;
  Value value = parse_expr(parser, app);
  skipws(parser);
  if (*parser->ptr != '\0')
  {
    type_error(parser, app, "unexpected trailing characters in expression");
  }
  return value;
}
