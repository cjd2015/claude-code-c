#include "ccode/command.h"

#include "ccode/utils/stddefs.h"

#define CCODE_COMMAND_ENTRY(name, source_module) { name, source_module },
static const ccode_command_t k_commands[] = {
#include "command_registry.inc"
};
#undef CCODE_COMMAND_ENTRY

const ccode_command_t *ccode_command_registry(size_t *count) {
  if (count != NULL) {
    *count = sizeof(k_commands) / sizeof(k_commands[0]);
  }

  return k_commands;
}

const ccode_command_t *ccode_find_command(const char *name) {
  size_t i;
  const char *needle = name;

  if (needle == NULL || *needle == '\0') {
    return NULL;
  }

  if (*needle == '/') {
    needle++;
  }

  for (i = 0; i < sizeof(k_commands) / sizeof(k_commands[0]); ++i) {
    if (strcmp(k_commands[i].name, needle) == 0) {
      return &k_commands[i];
    }
  }

  return NULL;
}

void ccode_print_command_list(void) {
  size_t i;
  size_t count = sizeof(k_commands) / sizeof(k_commands[0]);

  printf("Registered commands (%zu)\n", count);
  for (i = 0; i < count; ++i) {
    printf("  %-24s %s\n", k_commands[i].name, k_commands[i].source_module);
  }
}
