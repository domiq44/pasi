#ifndef EXPR_BINARY_H
#define EXPR_BINARY_H

#include "app.h"
#include "expr_utils.h"

Value parse_expr(ExprParser* parser, App* app);

Value eval_expr(App* app, const char* expr);

#endif
