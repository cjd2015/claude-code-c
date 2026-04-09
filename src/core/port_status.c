#include <string.h>

#include "ccode/port_status.h"

#include "ccode/generated/manifest_stats.h"
#include "ccode/utils/stddefs.h"

#define CCODE_CORE_MODULE_ENTRY(key, source_module, mapped_source, mapped_header, category, status, stub_symbol) \
  { key, source_module, mapped_source, mapped_header, category, status, stub_symbol },
static const ccode_core_module_t k_core_modules[] = {
#include "core_module_registry.inc"
};
#undef CCODE_CORE_MODULE_ENTRY

const ccode_core_module_t *ccode_core_module_registry(size_t *count) {
  if (count != NULL) {
    *count = sizeof(k_core_modules) / sizeof(k_core_modules[0]);
  }

  return k_core_modules;
}

const ccode_core_module_t *ccode_find_core_module(const char *key) {
  size_t i;

  if (key == NULL || *key == '\0') {
    return NULL;
  }

  for (i = 0; i < sizeof(k_core_modules) / sizeof(k_core_modules[0]); ++i) {
    if (strcmp(k_core_modules[i].key, key) == 0) {
      return &k_core_modules[i];
    }
  }

  return NULL;
}

void ccode_print_port_status(void) {
  size_t i;
  size_t count = sizeof(k_core_modules) / sizeof(k_core_modules[0]);

  printf("claude-code-c port status\n");
  printf("  mapped source files : %d\n", CCODE_PORT_SOURCE_FILE_COUNT);
  printf("  commands            : %d\n", CCODE_PORT_COMMAND_COUNT);
  printf("  tools               : %d\n", CCODE_PORT_TOOL_COUNT);
  printf("  core modules        : %d\n", CCODE_PORT_CORE_MODULE_COUNT);
  printf("\n");
  printf("Core migration queue\n");

  for (i = 0; i < count; ++i) {
    printf("  %-18s %-16s %s\n",
           k_core_modules[i].key,
           k_core_modules[i].status,
           k_core_modules[i].source_module);
  }
}

int ccode_print_core_module_detail(const char *key) {
  const ccode_core_module_t *module = ccode_find_core_module(key);

  if (module == NULL) {
    fprintf(stderr, "unknown core module: %s\n", key != NULL ? key : "(null)");
    return 1;
  }

  printf("core module: %s\n", module->key);
  printf("  source        : %s\n", module->source_module);
  printf("  mapped source : %s\n", module->mapped_source);
  printf("  mapped header : %s\n", module->mapped_header);
  printf("  category      : %s\n", module->category);
  printf("  status        : %s\n", module->status);
  printf("  stub symbol   : %s\n", module->stub_symbol);
  return 0;
}
