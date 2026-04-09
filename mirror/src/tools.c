#include <string.h>

#include "ccode/tool.h"

#include "ccode/utils/stddefs.h"

#define CCODE_TOOL_ENTRY(name, source_module) { name, source_module },
static const ccode_tool_t k_tools[] = {
#include "tool_registry.inc"
};
#undef CCODE_TOOL_ENTRY

const ccode_tool_t *ccode_tool_registry(size_t *count) {
  if (count != NULL) {
    *count = sizeof(k_tools) / sizeof(k_tools[0]);
  }

  return k_tools;
}

const ccode_tool_t *ccode_find_tool(const char *name) {
  size_t i;

  if (name == NULL || *name == '\0') {
    return NULL;
  }

  for (i = 0; i < sizeof(k_tools) / sizeof(k_tools[0]); ++i) {
    if (ccode_tool_matches_name(&k_tools[i], name)) {
      return &k_tools[i];
    }
  }

  return NULL;
}

void ccode_print_tool_list(void) {
  size_t i;
  size_t count = sizeof(k_tools) / sizeof(k_tools[0]);

  printf("Registered tools (%zu)\n", count);
  for (i = 0; i < count; ++i) {
    printf("  %-24s %s\n", k_tools[i].name, k_tools[i].source_module);
  }
}
