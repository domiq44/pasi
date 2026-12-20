#include "../include/app.h"
#include "support/test_common.h"
#include "unity_fixture.h"

static void run_all_tests(void)
{
  RUN_TEST_GROUP(batch_tests);
  RUN_TEST_GROUP(config_tests);
  RUN_TEST_GROUP(expr_tests);
  RUN_TEST_GROUP(expr_binary_tests);
  RUN_TEST_GROUP(expr_primary_tests);
  RUN_TEST_GROUP(expr_unary_tests);
  RUN_TEST_GROUP(expr_utils_tests);
  RUN_TEST_GROUP(file_tests);
  RUN_TEST_GROUP(file_browser_tests);
  RUN_TEST_GROUP(log_tests);
  RUN_TEST_GROUP(parser_tests);
  RUN_TEST_GROUP(parser_blocks_tests);
  RUN_TEST_GROUP(parser_classify_tests);
  RUN_TEST_GROUP(parser_decl_tests);
  RUN_TEST_GROUP(parser_extract_tests);
  RUN_TEST_GROUP(parser_normalize_tests);
  RUN_TEST_GROUP(parser_records_tests);
  RUN_TEST_GROUP(parser_routines_tests);
  RUN_TEST_GROUP(parser_utils_tests);
#ifndef ALGO_NO_UI
  RUN_TEST_GROUP(clipboard_tests);
  RUN_TEST_GROUP(exec_control_tests);
  RUN_TEST_GROUP(resize_tests);
  RUN_TEST_GROUP(ui_tests);
  RUN_TEST_GROUP(ui_event_tests);
#endif
  RUN_TEST_GROUP(utils_tests);
  RUN_TEST_GROUP(vm_tests);
  RUN_TEST_GROUP(vm_errors_tests);
  RUN_TEST_GROUP(vm_io_tests);
  RUN_TEST_GROUP(vm_routines_tests);
  RUN_TEST_GROUP(vm_vars_tests);
}

int main(void)
{
  UNITY_BEGIN();
  run_all_tests();
  return UNITY_END();
}
