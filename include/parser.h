#ifndef PARSER_H
#define PARSER_H

#include "app.h"
#include "parser_classify.h"
#include "parser_normalize.h"
#include "parser_records.h"
#include "parser_routines.h"
#include "parser_blocks.h"
#include "parser_extract.h"

void parse_program(App* app, const char* src);

#endif
