#ifndef CCODE_TOOL_H
#define CCODE_TOOL_H

#include <stddef.h>

struct ccode_app;

typedef struct ccode_tool {
  const char *name;
  const char *source_module;
} ccode_tool_t;

typedef struct ccode_tool_result {
  int success;
  int exit_code;
  char *output;
} ccode_tool_result_t;

int ccode_tool_matches_name(const ccode_tool_t *tool, const char *name);
const ccode_tool_t *ccode_tool_registry(size_t *count);
const ccode_tool_t *ccode_find_tool(const char *name);
const ccode_tool_t *ccode_find_tool_by_name(const char *name);
const ccode_tool_t *ccode_find_tool_mentioned(const char *text);
void ccode_print_tool_list(void);
void ccode_tool_result_dispose(ccode_tool_result_t *result);
int ccode_execute_tool(
  struct ccode_app *app,
  const char *name,
  const char *payload,
  ccode_tool_result_t *result,
  int echo_output
);
int ccode_invoke_tool(struct ccode_app *app, const char *name, const char *payload);

#endif
