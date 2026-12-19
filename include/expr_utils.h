#ifndef EXPR_UTILS_H
#define EXPR_UTILS_H

#include "app.h"

typedef struct
{
  const char* ptr;
  int skipping;
  int depth;
} ExprParser;

enum
{
  MAX_PARSE_DEPTH = 128,
};

void skipws(ExprParser* parser);
Value make_int(int value);
Value make_dbl(double value);
Value make_str(ExprParser* parser, App* app, const char* str);
Value make_bool(int value);
Value make_zero(ExprParser* parser, App* app, VType type);
int is_numeric(Value value);
double as_double(Value value);
Value checked_int(const ExprParser* parser, App* app, long long result, const char* operation);
int logic_truth(const ExprParser* parser, App* app, Value value, const char* operation);
int consume_keyword(ExprParser* parser, const char* keyword);
void type_error(const ExprParser* parser, App* app, const char* message);
int is_ident_char(char character);

#endif
