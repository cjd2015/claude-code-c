#ifndef CCODE_CLI_PRINT_H
#define CCODE_CLI_PRINT_H

#include <stdbool.h>

typedef struct ccode_app_state ccode_app_state_t;

int ccode_run_headless(
  const char *input_prompt,
  ccode_app_state_t *app_state,
  int argc,
  char **argv
);

#endif