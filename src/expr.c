/**
 * @file expr.c
 * @brief Expression evaluator orchestrator
 * @details Delegates to sub-modules: expr_utils, expr_primary, expr_unary, expr_binary
 */
#include "../include/app.h"
#include "../include/expr.h"

/* All implementation is in sub-modules:
 * - expr_utils.c: shared utilities (ExprParser, skipws, make_*, type_error, etc.)
 * - expr_primary.c: primary expressions (literals, variables, field/array access, calls)
 * - expr_unary.c: unary operators (+, -, non/not)
 * - expr_binary.c: binary operators (*, /, %, +, -, cmp, et/and, ou/or)
 * - eval_expr() is defined in expr_binary.c
 */
