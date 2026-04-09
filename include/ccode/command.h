#ifndef CCODE_COMMAND_H
#define CCODE_COMMAND_H

#include <stddef.h>

struct ccode_app;

typedef struct ccode_command {
  const char *name;
  const char *source_module;
} ccode_command_t;

int ccode_command_matches_name(const ccode_command_t *command, const char *name);
const ccode_command_t *ccode_command_registry(size_t *count);
const ccode_command_t *ccode_find_command(const char *name);
void ccode_print_command_list(void);
int ccode_dispatch_command(struct ccode_app *app, int argc, char **argv);

#endif
