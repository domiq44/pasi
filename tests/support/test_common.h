#ifndef TEST_COMMON_H
#define TEST_COMMON_H

#define UNITY_INCLUDE_DOUBLE 1

#include <unistd.h>
#include <sys/stat.h>
#include <unity.h>
#include <unity_fixture.h>

#include "../../include/app.h"
#include "../../include/parser.h"
#include "../../include/vm.h"
#include "../../include/vm_vars.h"
#include "../../include/vm_routines.h"
#include "../../include/vm_io.h"
#include "../../include/vm_errors.h"
#include "../../include/log.h"
#include "../../include/config.h"
#include "../../include/utils.h"
#include "../../include/file.h"
#include "../../include/file_browser.h"
#include "../../include/batch.h"
#include "../../include/expr.h"
#include "../../include/expr_utils.h"
#include "../../include/expr_primary.h"
#include "../../include/expr_unary.h"
#include "../../include/expr_binary.h"
#include "../../include/parser_utils.h"
#include "../../include/parser_classify.h"
#include "../../include/parser_normalize.h"
#include "../../include/parser_records.h"
#include "../../include/parser_routines.h"
#include "../../include/parser_blocks.h"
#include "../../include/parser_decl.h"
#include "../../include/parser_extract.h"
#include "../../include/ui.h"
#include "../../include/exec_control.h"
#include "../../include/clipboard.h"
#include "../../include/resize.h"

extern App app;

void app_init(App* app);
void app_destroy(App* app);

#endif
