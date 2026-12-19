#include "../../include/app.h"
#include "../../include/vm.h"
#include <unity.h>

App app;

void test_reset_app(void)
{
  app_destroy(&app);
  app_init(&app);
}
