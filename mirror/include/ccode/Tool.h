#ifndef CCODE_MIRROR_INCLUDE_CCODE_TOOL_H
#define CCODE_MIRROR_INCLUDE_CCODE_TOOL_H

#include <stddef.h>

typedef struct ccode_tool {
  const char *name;
  const char *source_module;
} ccode_tool_t;

int ccode_tool_matches_name(const ccode_tool_t *tool, const char *name);
const ccode_tool_t *ccode_tool_registry(size_t *count);
const ccode_tool_t *ccode_find_tool(const char *name);
const ccode_tool_t *ccode_find_tool_by_name(const char *name);
const ccode_tool_t *ccode_find_tool_mentioned(const char *text);

#endif
