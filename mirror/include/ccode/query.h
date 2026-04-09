#ifndef CCODE_MIRROR_INCLUDE_CCODE_QUERY_H
#define CCODE_MIRROR_INCLUDE_CCODE_QUERY_H

#include <stddef.h>

typedef enum ccode_query_action {
  CCODE_QUERY_ACTION_REPLY = 0,
  CCODE_QUERY_ACTION_SUGGEST_TOOL = 1
} ccode_query_action_t;

struct ccode_tool;

typedef struct ccode_query_request {
  const char *prompt;
  size_t command_count;
  size_t tool_count;
  size_t transcript_message_count;
} ccode_query_request_t;

typedef struct ccode_query_result {
  ccode_query_action_t action;
  const struct ccode_tool *selected_tool;
  char *assistant_text;
} ccode_query_result_t;

const char *ccode_query_action_name(ccode_query_action_t action);
int ccode_query_run(
  const ccode_query_request_t *request,
  ccode_query_result_t *result
);
void ccode_query_result_dispose(ccode_query_result_t *result);

#endif
