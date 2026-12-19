#include "../../include/app.h"
#include "../../include/vm.h"
#include <string.h>
#include <unity.h>

App app;

void app_init(App* app)
{
  memset(app, 0, sizeof(*app));
  app->running = 1;
}

void app_destroy(App* app)
{
  app_release_arrays(app);
  clear_record_retval(app);
}

void test_reset_app(void)
{
  app_destroy(&app);
  app_init(&app);
}
