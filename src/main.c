#include "ccode/app.h"

int main(int argc, char **argv) {
  ccode_app_t app;
  int rc = ccode_app_init(&app);

  if (rc != 0) {
    return rc;
  }

  rc = ccode_app_run(&app, argc, argv);
  ccode_app_shutdown(&app);
  return rc;
}
