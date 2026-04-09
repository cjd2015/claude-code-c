#ifndef CCODE_MIRROR_INCLUDE_CCODE_COMMANDS_H
#define CCODE_MIRROR_INCLUDE_CCODE_COMMANDS_H

#include <stddef.h>

typedef struct ccode_command {
  const char *name;
  const char *source_module;
} ccode_command_t;

int ccode_command_matches_name(const ccode_command_t *command, const char *name);
const ccode_command_t *ccode_command_registry(size_t *count);
const ccode_command_t *ccode_find_command(const char *name);
void ccode_print_command_list(void);

#endif
